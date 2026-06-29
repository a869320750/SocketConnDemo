#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <functional>
#include <memory>
#include <string_view>

namespace relaykit {

/**
 * @brief 原始字节类型
 *
 * 框架中所有收发、存储的原始数据均使用此类型。
 * 通信通道收到的是 Bytes，入库的是 Bytes，发出去的也是 Bytes。
 */
using Bytes = std::vector<char>;

/**
 * @brief 消息上下文——由框架自动填充
 *
 * 引擎收到数据后会自动创建 MessageContext 并填入来源通道、时间戳和消息ID。
 * 用户在自己的 Message::from_wire() 被调用前不需要关心此结构。
 */
struct MessageContext {
    std::string source_channel;                                         ///< 来源通道名称（如 "ingress-server"）
    std::chrono::system_clock::time_point received_at;                  ///< 框架收到数据的时间戳
    std::string message_id;                                             ///< 框架自动生成的全局唯一消息ID（16位十六进制）
};

/**
 * @brief 消息抽象基类——由用户继承实现
 *
 * 这是框架最核心的抽象。用户需要继承此类，实现四个纯虚函数，
 * 定义数据在三种形态之间的转换逻辑。
 *
 * 三种数据形态：
 *   from_wire() ← 从信道收到的原始字节（网络/串口等）
 *   to_wire()   → 发往信道的原始字节
 *   to_storage() → 存入持久化存储的字节
 *   from_storage() ← 从持久化存储读出的字节
 *
 * 典型用法：
 * @code
 * class MyMessage : public Message {
 *     void from_wire(const Bytes& raw) override {
 *         // 解析收到的二进制协议
 *     }
 *     Bytes to_storage() const override {
 *         // 序列化为 JSON/XML/二进制存入数据库
 *     }
 *     void from_storage(const Bytes& data) override {
 *         // 从数据库恢复
 *     }
 *     Bytes to_wire() const override {
 *         // 序列化为目标系统的协议格式发送
 *     }
 * };
 * @endcode
 */
class Message {
public:
    virtual ~Message() = default;

    // ── 上下文访问 ──

    /**
     * @brief 获取消息上下文
     * @return const MessageContext& 包含来源通道、时间戳、消息ID
     *
     * 上下文由框架在收到数据时自动填充，用户可在 from_wire() 中读取。
     */
    const MessageContext& context() const { return ctx_; }

    /**
     * @brief 设置消息上下文
     * @param ctx 要设置的上下文
     *
     * 一般情况下不需要手动调用，框架会在收到数据时自动设置。
     */
    void set_context(const MessageContext& ctx) { ctx_ = ctx; }

    // ── 必须实现的四个函数 ──

    /**
     * @brief 将收到的原始字节解析为消息体（必须实现）
     * @param raw 从通信通道收到的原始字节
     *
     * 引擎收到数据后首先调用此函数。你需要在这里解析连线协议，
     * 将解析结果存入派生类的成员变量。
     *
     * 例子：
     * @code
     * void from_wire(const Bytes& raw) override {
     *     temperature = std::stod(std::string(raw.data(), raw.size()));
     * }
     * @endcode
     */
    virtual void from_wire(const Bytes& raw) = 0;

    /**
     * @brief 将消息体序列化为存储字节（必须实现）
     * @return Bytes 可以存入 Store 的字节序列
     *
     * 引擎在 from_wire() 之后调用此函数，将解析后的消息持久化。
     * 你可以输出 JSON、Protocol Buffers、自定义二进制等任意格式。
     * 输出会作为 PendingMessage::data 传给 Store::store()。
     *
     * @note 如果输入输出格式不同，to_storage() 可以和 to_wire() 不同。
     */
    virtual Bytes to_storage() const = 0;

    /**
     * @brief 从存储字节恢复消息体（必须实现）
     * @param data 从 Store 读出的原始字节
     *
     * 引擎轮询待转发数据时调用此函数，将存储的字节恢复为消息对象。
     * 这是 to_storage() 的逆操作。
     */
    virtual void from_storage(const Bytes& data) = 0;

    /**
     * @brief 将消息体序列化为发送字节（必须实现）
     * @return Bytes 可以通过通信通道发出的字节序列
     *
     * 引擎在转发时调用此函数，将消息体转为连线协议格式发出。
     * 输出会传给 Channel::send()。
     *
     * @note 如果输入输出协议相同，to_wire() 可以直接返回 from_wire() 收到的原始数据。
     */
    virtual Bytes to_wire() const = 0;

    // ── 可选覆写的函数 ──

    /**
     * @brief 校验消息完整性
     * @return true  消息有效，继续处理
     * @return false 消息无效，丢弃不入库
     *
     * 引擎在 from_wire() 之后、入库之前调用。
     * 如果返回 false，引擎会丢弃此消息并打印日志。
     */
    virtual bool is_valid() const { return true; }

    /**
     * @brief 获取消息类型名称
     * @return std::string_view 用于日志和监控的消息类型标识
     */
    virtual std::string_view type_name() const { return "Message"; }

    /**
     * @brief 克隆消息（用于重试场景）
     * @return std::unique_ptr<Message> 消息的深拷贝
     *
     * 引擎会在需要重试时调用此方法。默认实现会调用 clone_impl()。
     */
    virtual std::unique_ptr<Message> clone() const {
        auto m = std::unique_ptr<Message>(clone_impl());
        m->ctx_ = ctx_;
        return m;
    }

    /**
     * @brief 估算消息大小（字节），用于流量监控
     * @return size_t 消息的大致字节数
     */
    virtual size_t size() const { return 0; }

private:
    MessageContext ctx_;

protected:
    /**
     * @brief 克隆实现（必须实现，clone() 的内部调用）
     * @return Message* 指向新克隆消息的原始指针
     *
     * CRTP 模式：返回 new MyMessage(*this);
     */
    virtual Message* clone_impl() const = 0;
};

/**
 * @brief 消息工厂类型
 *
 * 用户配置引擎时需要提供一个工厂函数，
 * 当引擎需要创建新消息实例时调用此工厂。
 *
 * 例子：
 * @code
 * config.new_message = []() { return std::make_unique<MyMessage>(); };
 * @endcode
 */
using MessageFactory = std::function<std::unique_ptr<Message>()>;

} // namespace relaykit
