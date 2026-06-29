#pragma once

#include "RelayKit/Store.hpp"
#include <map>
#include <mutex>

namespace relaykit {

/**
 * @brief 内存存储——用于测试
 *
 * 所有数据存储在 std::map 中，程序退出即丢失。
 * 主要用于单元测试和功能验证，不适合生产环境。
 *
 * 使用方式：
 * @code
 * auto store = std::make_unique<InMemoryStore>();
 * // 用于测试时验证数据是否被正确存储和转发
 * assert(store->total_stored() == 1);
 * assert(store->pending_count() == 0);
 * @endcode
 */
class InMemoryStore : public Store {
public:
    InMemoryStore();

    std::string_view name() const override;
    std::string store(const Bytes& data) override;
    std::vector<PendingMessage> fetch_pending(size_t max_count = 100) override;
    void mark_sent(std::string_view msg_id) override;
    void mark_failed(std::string_view msg_id, std::string_view reason) override;
    size_t pending_count() const override;
    void initialize() override;

    /**
     * @brief 获取总共存储的消息数（含已转发的）
     * @return size_t 累计存储的消息条数
     *
     * 仅用于测试时验证 Store::store 是否被正确调用。
     */
    size_t total_stored() const;

    /**
     * @brief 按消息ID获取存储的原始字节
     * @param msg_id 消息ID
     * @return Bytes 存储的字节，不存在时返回空
     *
     * 仅用于测试时验证存储的内容是否正确。
     */
    Bytes get(std::string_view msg_id) const;

private:
    /**
     * @brief 内部存储条目
     */
    struct Entry {
        Bytes data;             // 存储的原始字节
        bool forwarded = false; // 是否已转发
        int retry_count = 0;    // 重试次数
        std::string error_msg;  // 错误信息
    };

    mutable std::mutex mutex_;
    std::map<std::string, Entry, std::less<>> entries_;
    size_t total_stored_ = 0;
};

} // namespace relaykit
