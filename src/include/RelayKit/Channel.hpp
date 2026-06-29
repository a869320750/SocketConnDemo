#pragma once

#include "Message.hpp"
#include <functional>
#include <memory>
#include <string_view>

namespace relaykit {

/**
 * @brief 通信通道回调函数集合
 *
 * 引擎通过这些回调与 Channel 交互。@n
 * 你需要在 Channel 的实现中按事件触发对应的回调。
 *
 * 典型流程：
 *   1. 通道建立连接 → on_connected()
 *   2. 收到数据     → on_data(bytes)
 *   3. 连接断开     → on_disconnected()
 *   4. 发生错误     → on_error(msg)
 */
struct ChannelCallbacks {
    std::function<void(const Bytes&)> on_data;              ///< 收到数据时触发，参数为收到的原始字节
    std::function<void(std::string_view)> on_error;         ///< 发生错误时触发，参数为错误描述
    std::function<void()> on_connected;                     ///< 连接建立时触发（TCP连接成功/监听启动）
    std::function<void()> on_disconnected;                  ///< 连接断开时触发
};

/**
 * @brief 通信通道抽象基类——由用户继承实现
 *
 * 定义数据进出通道的统一接口。所有通信方式（TCP、UDP、串口、MQTT等）
 * 都通过此抽象接入框架。
 *
 * 需要实现的方法：
 *   - name()      返回通道名称（用于日志/监控）
 *   - start()     启动通道（开始监听或连接）
 *   - stop()      停止通道
 *   - send()      发送原始字节出去
 *   - is_alive()  通道是否健康
 *
 * 收到数据时需调用 callbacks_.on_data() 通知引擎。
 *
 * 内置实现：
 *   - TcpServerChannel  TCP 服务端
 *   - TcpClientChannel  TCP 客户端
 *
 * 自定义实现例子 —— 串口通道：
 * @code
 * class SerialChannel : public Channel {
 *     void start() override {
 *         serial_.open(port_, baud_);
 *         callbacks_.on_connected();
 *         std::thread([this] {
 *             while (running_) {
 *                 Bytes buf(256);
 *                 size_t n = serial_.read(buf);
 *                 buf.resize(n);
 *                 callbacks_.on_data(buf);
 *             }
 *         }).detach();
 *     }
 *     void send(const Bytes& data) override { serial_.write(data); }
 *     // ...
 * };
 * @endcode
 */
class Channel {
public:
    virtual ~Channel() = default;

    /**
     * @brief 返回通道名称
     * @return std::string_view 通道标识（如 "ingress-server"、"tcp-client"）
     *
     * 用于日志、监控和 MessageContext::source_channel。
     */
    virtual std::string_view name() const = 0;

    /**
     * @brief 启动通道
     *
     * TCP 服务端：开始监听端口@n
     * TCP 客户端：开始连接远程服务器@n
     * 串口：打开串口@n
     *
     * 启动成功后应触发 callbacks_.on_connected()。
     * 启动失败应抛出异常或通过 callbacks_.on_error() 通知。
     */
    virtual void start() = 0;

    /**
     * @brief 停止通道
     *
     * 关闭所有连接、释放资源。
     * 停止后应触发 callbacks_.on_disconnected()。
     */
    virtual void stop() = 0;

    /**
     * @brief 发送原始字节
     * @param data 要发送的字节数据
     *
     * 引擎在转发消息时调用此方法。
     * 实现时需保证线程安全（可能从多个线程同时调用）。
     *
     * @note 发送失败应抛出异常，引擎会捕获并标记消息发送失败。
     */
    virtual void send(const Bytes& data) = 0;

    /**
     * @brief 注册回调函数
     * @param cb 包含 on_data / on_error / on_connected / on_disconnected 的回调结构
     *
     * 引擎在 start() 之前调用此方法注册回调。
     * 你需要在 Channel 的实现中保存这些回调，并在恰当的时候调用它们。
     */
    void set_callbacks(const ChannelCallbacks& cb) { callbacks_ = cb; }

    /**
     * @brief 检查通道是否健康
     * @return true  通道正常运行
     * @return false 通道已断开或异常
     */
    virtual bool is_alive() const = 0;

protected:
    ChannelCallbacks callbacks_;    ///< 保存的回调函数，子类直接使用
};

} // namespace relaykit
