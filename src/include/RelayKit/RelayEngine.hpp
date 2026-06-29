#pragma once

#include "Channel.hpp"
#include "Store.hpp"
#include "Message.hpp"
#include <memory>
#include <thread>
#include <atomic>
#include <chrono>

namespace relaykit {

/**
 * @brief 引擎配置——组装你的中继场景
 *
 * 使用 RelayKit 时你需要配置以下组件：
 *   - ingress  输入通道（数据从哪里来）
 *   - egress   输出通道（数据往哪里去）
 *   - store    持久化存储（数据暂时存哪里）
 *   - new_message  消息工厂（引擎需要创建消息实例时调用）
 *
 * 例子：
 * @code
 * RelayConfig config;
 * config.ingress = std::make_unique<TcpServerChannel>("server", 60000);
 * config.egress  = std::make_unique<TcpClientChannel>("client", "10.0.0.1", 70000);
 * config.store   = std::make_unique<SqliteStore>("relay.db");
 * config.new_message = []() { return std::make_unique<MyMessage>(); };
 * config.poll_interval = 1s;
 * @endcode
 */
struct RelayConfig {
    std::unique_ptr<Channel> ingress;                   ///< 输入通道 —— 数据从哪来？（TCP服务端/串口/MQTT等）
    std::unique_ptr<Channel> egress;                    ///< 输出通道 —— 数据往哪发？（TCP客户端/MQTT等）
    std::unique_ptr<Store>   store;                     ///< 持久化存储 —— 数据暂存哪里？（SQLite/CSV/DB2等）
    MessageFactory           new_message;               ///< 消息工厂 —— 如何创建自定义消息实例

    std::chrono::milliseconds poll_interval{1000};      ///< 轮询间隔（毫秒），默认1秒
    size_t max_pending_per_poll{100};                    ///< 每次轮询最多取出的待转发消息数
};

/**
 * @brief 存储转发中继引擎
 *
 * 核心引擎，负责：
 *   1. 启动输入通道，收到数据时自动 parse → 持久化 → 立即转发
 *   2. 启动轮询线程，定时检查 Store 中是否有未转发的消息，继续发送
 *   3. 提供运行状态查询
 *
 * 一句话：@n
 *   ingress 收到数据 → Message::from_wire → Store::store → egress 发出去@n
 *   轮询线程 → Store::fetch_pending → Message::from_storage → egress 发出去
 *
 * 用法：
 * @code
 * RelayEngine engine(RelayConfig{...});
 * engine.start();
 * // ... 等待或做其他事情 ...
 * engine.stop();
 * @endcode
 */
class RelayEngine {
public:
    /**
     * @brief 构造引擎
     * @param config 引擎配置（包含 ingress / egress / store / new_message）
     *
     * 构造后引擎尚未启动，需要调用 start()。
     */
    explicit RelayEngine(RelayConfig config);

    /**
     * @brief 析构函数，自动调用 stop()
     */
    ~RelayEngine();

    /**
     * @brief 启动引擎
     *
     * 依次执行：
     *   1. store->initialize()  初始化存储
     *   2. ingress->start()     启动输入通道
     *   3. 注册 on_data 回调，收到数据时自动处理
     *   4. egress->start()      启动输出通道
     *   5. 启动轮询线程，定时检查待转发消息
     */
    void start();

    /**
     * @brief 停止引擎
     *
     * 依次执行：
     *   1. 停止 ingress 和 egress 通道
     *   2. 停止轮询线程
     *
     * 已在处理中的消息会继续完成，未处理的消息留在 Store 中，下次启动继续。
     */
    void stop();

    /**
     * @brief 引擎状态快照
     */
    struct Status {
        bool running = false;           ///< 引擎是否在运行
        size_t pending_count = 0;       ///< Store 中待转发的消息数
        size_t total_forwarded = 0;     ///< 累计成功转发数
        size_t total_failed = 0;        ///< 累计失败数
    };

    /**
     * @brief 查询引擎状态
     * @return Status 包含运行状态、待转发数、累计转发/失败数的快照
     */
    Status status() const;

private:
    /**
     * @brief 收到数据时的处理函数
     * @param data 收到的原始字节
     *
     * 流程：Message::from_wire → is_valid → Store::store → Message::to_wire → egress::send
     */
    void on_data_received(const Bytes& data);

    /**
     * @brief 轮询线程主循环
     *
     * 定期调用 Store::fetch_pending()，取出待转发消息并发送。
     */
    void poll_loop();

    /**
     * @brief 生成唯一ID
     * @return std::string 16位十六进制随机字符串
     */
    static std::string generate_id();

    RelayConfig config_;
    std::thread io_thread_;
    std::thread poll_thread_;
    std::atomic<bool> running_{false};

    std::atomic<size_t> total_forwarded_{0};
    std::atomic<size_t> total_failed_{0};
};

} // namespace relaykit
