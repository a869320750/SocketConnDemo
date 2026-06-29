#pragma once

#include "RelayKit/Channel.hpp"
#include <asio.hpp>
#include <thread>
#include <atomic>
#include <mutex>

namespace relaykit {

/**
 * @brief TCP 客户端通道——连接到远程服务器
 *
 * 继承自 Channel，作为框架的输出通道使用。
 *
 * 实现的功能：
 *   - 连接到指定的远程 TCP 服务器
 *   - 发送数据（send）
 *   - 可选的接收数据能力（do_read）
 *
 * 使用方式：
 * @code
 * auto chan = std::make_unique<TcpClientChannel>("target", "10.0.0.1", 70000);
 * // 作为输出通道：引擎处理完数据后通过 chan.send() 发送出去
 * @endcode
 */
class TcpClientChannel : public Channel {
public:
    /**
     * @brief 构造 TCP 客户端
     * @param name 通道名称（用于日志/监控）
     * @param host 目标服务器地址（IP 或域名）
     * @param port 目标服务器端口
     */
    TcpClientChannel(std::string_view name, std::string_view host, uint16_t port);
    ~TcpClientChannel() override;

    std::string_view name() const override;

    /**
     * @brief 启动 TCP 客户端
     *
     * 连接到远程服务器，启动 IO 线程。
     */
    void start() override;

    /**
     * @brief 停止 TCP 客户端
     *
     * 关闭 socket 和 IO 线程。
     */
    void stop() override;

    /**
     * @brief 向远程服务器发送数据
     * @param data 要发送的原始字节
     *
     * 如果当前未连接，会自动尝试连接后再发送。
     * 线程安全（内部有锁）。
     * 发送失败时抛出异常，引擎会捕获并标记消息失败。
     */
    void send(const Bytes& data) override;

    /**
     * @brief 检查是否已连接且正常运行
     * @return true  已连接
     * @return false 未连接或已断开
     */
    bool is_alive() const override;

private:
    /**
     * @brief 连接到远程服务器（阻塞操作）
     *
     * 使用 asio::resolver 解析地址后连接。
     * 成功时触发 on_connected。
     */
    void do_connect();

    /**
     * @brief 异步读取远程服务器发来的数据
     *
     * 如果是双向通信场景，收到的数据会通过 on_data 回调上报。
     */
    void do_read();

    std::string name_;              // 通道名称
    std::string host_;              // 目标地址
    uint16_t port_;                 // 目标端口
    asio::io_context io_;           // asio IO 上下文
    asio::ip::tcp::socket socket_;  // TCP socket
    std::thread thread_;            // IO 线程
    std::atomic<bool> running_{false};  // 运行标志
    std::mutex send_mutex_;         // 发送锁（保证线程安全）
};

} // namespace relaykit
