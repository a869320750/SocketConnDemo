#pragma once

#include "Message.hpp"
#include <vector>
#include <string_view>

namespace relaykit {

/**
 * @brief 从 Store 中取出的一条待转发消息
 *
 * fetch_pending() 的返回值。包含消息的唯一ID和存储的原始字节。
 */
struct PendingMessage {
    std::string id;     ///< 消息唯一ID（由 Store::store() 返回）
    Bytes data;         ///< 消息的存储字节（之前由 Message::to_storage() 产出）
};

/**
 * @brief 持久化存储抽象基类——由用户继承实现
 *
 * 定义消息持久化的统一接口。所有存储方式（SQLite、CSV、DB2、内存等）
 * 都通过此抽象接入框架。
 *
 * 每条消息存储时至少包含以下逻辑字段：
 *   唯一ID | 原始字节(BLOB) | 是否已转发(bool) | 创建时间 | 重试次数 | 错误信息
 *
 * 需要实现的方法：
 *   - initialize()     初始化（建表/建文件）
 *   - store()          存入一条消息，返回唯一ID
 *   - fetch_pending()  取出所有尚未转发的消息
 *   - mark_sent()      标记消息为已转发
 *   - mark_failed()    标记消息为发送失败
 *   - pending_count()  待转发消息数量
 *   - name()           存储名称
 *
 * 内置实现：
 *   - SqliteStore    SQLite 数据库（推荐，开箱即用）
 *   - CsvStore       CSV 文件（纯文本可读）
 *   - InMemoryStore  内存存储（仅用于测试）
 *
 * 自定义实现例子——TXT 文件存储：
 * @code
 * class TxtStore : public Store {
 *     std::string store(const Bytes& data) override {
 *         auto id = generate_id();
 *         file_ << id << "," << data.size() << std::endl;
 *         return id;
 *     }
 *     std::vector<PendingMessage> fetch_pending(size_t max) override {
 *         // 从文件中读取未发送的行
 *     }
 *     void mark_sent(std::string_view id) override {
 *         // 在文件中标记该行已发送
 *     }
 *     // ...
 * };
 * @endcode
 */
class Store {
public:
    virtual ~Store() = default;

    /**
     * @brief 返回存储名称
     * @return std::string_view 如 "SqliteStore"、"CsvStore"
     */
    virtual std::string_view name() const = 0;

    /**
     * @brief 初始化存储（建表、建文件等）
     *
     * 引擎 start() 时调用。
     * 在这里创建数据库表、CSV 文件头、或建立连接池。
     */
    virtual void initialize() = 0;

    /**
     * @brief 存入一条待转发消息
     * @param data 消息的存储字节（Message::to_storage() 的输出）
     * @return std::string 框架自动生成的消息唯一ID
     *
     * 存入时 forwarded 状态默认为 false。
     */
    virtual std::string store(const Bytes& data) = 0;

    /**
     * @brief 获取所有待转发（未发送）的消息
     * @param max_count 最多取出的条数，默认100
     * @return std::vector<PendingMessage> 待转发的消息列表
     *
     * 引擎轮询线程定期调用。返回的消息会被引擎逐个转发并标记。
     */
    virtual std::vector<PendingMessage> fetch_pending(size_t max_count = 100) = 0;

    /**
     * @brief 标记消息为已成功转发
     * @param msg_id store() 返回的消息ID
     *
     * 引擎成功发送后调用。标记后该消息不再出现在 fetch_pending() 中。
     */
    virtual void mark_sent(std::string_view msg_id) = 0;

    /**
     * @brief 标记消息为发送失败
     * @param msg_id store() 返回的消息ID
     * @param reason 失败原因描述
     *
     * 引擎发送失败后调用。可基于重试次数实现重发逻辑。
     */
    virtual void mark_failed(std::string_view msg_id, std::string_view reason) = 0;

    /**
     * @brief 获取当前待转发消息数量
     * @return size_t 未转发的消息总数
     */
    virtual size_t pending_count() const = 0;
};

} // namespace relaykit
