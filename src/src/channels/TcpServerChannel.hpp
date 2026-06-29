#pragma once

#include "RelayKit/Channel.hpp"
#include <asio.hpp>
#include <thread>
#include <atomic>
#include <memory>
#include <set>

namespace relaykit {

/**
 * @brief TCP 服务端通道——监听端口，接收外部连接
 *
 * 继承自 Channel，作为框架的输入通道使用。
 *
 * 实现的功能：
 *   - 监听指定 TCP 端口
 *   - 接受多个客户端连接（每个连接独立读取）
 *   - 收到数据时通过 on_data 回调通知引擎
 *   - 支持向所有已连接客户端广播数据（send）
 *
 * 使用方式：
 * @code
 * auto chan = std::make_unique<TcpServerChannel>("my-server", 60000);
 * // 作为输入通道：chan 收到的数据 → 引擎 → 存库 → 转发
 * @endcode
 */
class TcpServerChannel : public Channel {
public:
    /**
     * @brief 构造 TCP 服务端
     * @param name 通道名称（用于日志/监控）
     * @param port 监听端口（填 0 表示让操作系统自动分配）
     */
    TcpServerChannel(std::string_view name, uint16_t port);
    ~TcpServerChannel() override;

    std::string_view name() const override;

    /**
     * @brief 启动 TCP 服务端
     *
     * 开始监听端口，异步接受连接。
     * 成功时触发 on_connected，失败时抛出异常或触发 on_error。
     */
    void start() override;

    /**
     * @brief 停止 TCP 服务端
     *
     * 关闭 acceptor 和所有客户端连接。
     */
    void stop() override;

    /**
     * @brief 向所有已连接的客户端广播数据
     * @param data 要发送的原始字节
     *
     * 遍历所有会话依次发送。某个会话发送失败不影响其他会话。
     */
    void send(const Bytes& data) override;

    /**
     * @brief 检查服务端是否在运行
     * @return true  服务端正常运行
     * @return false 服务端已停止
     */
    bool is_alive() const override;

    /**
     * @brief 获取实际监听端口
     * @return uint16_t 端口号
     *
     * 构造时传 port=0 时，系统会自动分配端口，通过此方法获取实际端口。
     */
    uint16_t port() const;

private:
    /**
     * @brief 异步接受新连接
     *
     * 使用 asio::acceptor::async_accept，每 accept 一个就启动一个 session。
     */
    void do_accept();

    /**
     * @brief 启动一个新连接的会话
     * @param socket 刚刚 accept 的 socket 对象
     *
     * 将会话加入 sessions_ 列表后开始异步读取数据。
     */
    void start_session(asio::ip::tcp::socket socket);

    /**
     * @brief 异步读取客户端数据
     * @param sock 客户端 socket 的共享指针
     *
     * 持续读取直到连接断开。每读到一次数据就触发 on_data 回调。
     * 连接断开后自动从 sessions_ 中移除。
     */
    void do_read(std::shared_ptr<asio::ip::tcp::socket> sock);

    std::string name_;                                  // 通道名称
    uint16_t port_;                                     // 监听端口
    asio::io_context io_;                               // asio IO 上下文
    asio::ip::tcp::acceptor acceptor_;                  // TCP 接受器
    std::thread thread_;                                // IO 线程
    std::atomic<bool> running_{false};                  // 运行标志

    std::mutex sessions_mutex_;                         // 会话列表锁
    std::vector<std::shared_ptr<asio::ip::tcp::socket>> sessions_;  // 当前连接的客户端列表
};

} // namespace relaykit
