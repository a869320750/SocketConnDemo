#pragma once

#include "RelayKit/Store.hpp"
#include <sqlite3.h>
#include <memory>
#include <mutex>
#include <string>

namespace relaykit {

/**
 * @brief SQLite 持久化存储——推荐的生产环境方案
 *
 * 使用 SQLite 数据库作为存储后端。数据库文件路径由构造函数指定。
 * 零配置，开箱即用。
 *
 * 自动创建的表结构（relay_messages）：
 *   id          TEXT PRIMARY KEY  — 消息唯一ID
 *   data        BLOB              — 消息的存储字节
 *   created_at  TEXT              — 创建时间
 *   forwarded   INTEGER           — 0=未转发 1=已转发
 *   forwarded_at TEXT             — 转发时间
 *   retry_count INTEGER           — 重试次数
 *   error_msg   TEXT              — 错误信息
 *
 * 使用方式：
 * @code
 * auto store = std::make_unique<SqliteStore>("/path/to/relay.db");
 * @endcode
 */
class SqliteStore : public Store {
public:
    /**
     * @brief 构造 SQLite 存储
     * @param db_path SQLite 数据库文件路径（如 "relay.db"）
     */
    explicit SqliteStore(std::string_view db_path);
    ~SqliteStore() override;

    std::string_view name() const override;
    std::string store(const Bytes& data) override;
    std::vector<PendingMessage> fetch_pending(size_t max_count = 100) override;
    void mark_sent(std::string_view msg_id) override;
    void mark_failed(std::string_view msg_id, std::string_view reason) override;
    size_t pending_count() const override;

    /**
     * @brief 初始化 SQLite 数据库
     *
     * 打开数据库文件并创建 relay_messages 表（如不存在）。
     * 引擎 start() 时自动调用。
     */
    void initialize() override;

private:
    /**
     * @brief 执行一条 SQL 语句
     * @param sql 要执行的 SQL
     *
     * 用于内部建表等操作。
     */
    void exec(const std::string& sql);

    /**
     * @brief 生成16位随机消息ID
     * @return std::string 十六进制字符串
     */
    std::string generate_id();

    std::string db_path_;           // 数据库文件路径
    sqlite3* db_ = nullptr;         // SQLite 数据库句柄
    mutable std::mutex mutex_;      // 线程安全锁
};

} // namespace relaykit
