#pragma once

#include "RelayKit/Store.hpp"
#include <fstream>
#include <mutex>
#include <string>
#include <unordered_map>

namespace relaykit {

/**
 * @brief CSV 文件存储——纯文本可读的存储方案
 *
 * 所有消息存储在一个 CSV 文件中。
 * 适合调试、小数据量场景，或需要直接用文本编辑器查看数据的场合。
 *
 * CSV 格式（每行一条消息）：
 *   id,data(hex),forwarded(0/1),retry_count,error_msg
 *
 * 使用方式：
 * @code
 * auto store = std::make_unique<CsvStore>("messages.csv");
 * @endcode
 *
 * @note 不适合高并发或大数据量场景，建议小数据量或调试时使用。
 */
class CsvStore : public Store {
public:
    /**
     * @brief 构造 CSV 存储
     * @param file_path CSV 文件路径
     */
    explicit CsvStore(std::string_view file_path);
    ~CsvStore() override;

    std::string_view name() const override;
    std::string store(const Bytes& data) override;
    std::vector<PendingMessage> fetch_pending(size_t max_count = 100) override;
    void mark_sent(std::string_view msg_id) override;
    void mark_failed(std::string_view msg_id, std::string_view reason) override;
    size_t pending_count() const override;

    /**
     * @brief 初始化 CSV 存储
     *
     * 如果文件已存在则加载已有数据。
     */
    void initialize() override;

private:
    /**
     * @brief 从 CSV 文件加载已有数据到内存
     */
    void load_from_file();

    /**
     * @brief 将内存中的数据追加写入 CSV 文件
     */
    void flush_to_file();

    /**
     * @brief 转义 CSV 字符串中的特殊字符
     * @param s 原始字符串
     * @return 转义后的字符串
     */
    std::string escape_csv(const std::string& s) const;

    /**
     * @brief 生成16位随机消息ID
     * @return std::string 十六进制字符串
     */
    std::string generate_id();

    std::string file_path_;         // CSV 文件路径
    mutable std::mutex mutex_;      // 线程安全锁

    /**
     * @brief 内部存储条目
     */
    struct Entry {
        Bytes data;             // 存储的原始字节
        bool forwarded = false; // 是否已转发
        int retry_count = 0;    // 重试次数
        std::string error_msg;  // 错误信息
    };

    std::unordered_map<std::string, Entry> entries_;  // ID → Entry 的映射
};

} // namespace relaykit
