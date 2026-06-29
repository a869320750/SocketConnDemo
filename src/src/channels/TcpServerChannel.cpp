#include "TcpServerChannel.hpp"
#include <iostream>

namespace relaykit {

TcpServerChannel::TcpServerChannel(std::string_view name, uint16_t port)
    : name_(name)
    , port_(port)
    , acceptor_(io_)
{
}

TcpServerChannel::~TcpServerChannel() {
    stop();
}

std::string_view TcpServerChannel::name() const {
    return name_;
}

void TcpServerChannel::start() {
    if (running_) return;
    running_ = true;

    try {
        asio::ip::tcp::endpoint endpoint(asio::ip::tcp::v4(), port_);
        acceptor_.open(endpoint.protocol());
        acceptor_.set_option(asio::ip::tcp::acceptor::reuse_address(true));
        acceptor_.bind(endpoint);
        acceptor_.listen(128);

        // If port was 0, get the actual assigned port
        if (port_ == 0) {
            port_ = acceptor_.local_endpoint().port();
        }

        if (callbacks_.on_connected)
            callbacks_.on_connected();

        do_accept();
        thread_ = std::thread([this] { io_.run(); });
    } catch (const std::exception& e) {
        running_ = false;
        if (callbacks_.on_error)
            callbacks_.on_error(e.what());
    }
}

void TcpServerChannel::stop() {
    if (!running_) return;
    running_ = false;

    asio::post(io_, [this] {
        acceptor_.close();
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        for (auto& s : sessions_) {
            if (s->is_open()) {
                s->close();
            }
        }
        sessions_.clear();
    });

    io_.stop();
    if (thread_.joinable()) thread_.join();

    if (callbacks_.on_disconnected)
        callbacks_.on_disconnected();
}

void TcpServerChannel::send(const Bytes& data) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    for (auto& s : sessions_) {
        try {
            asio::write(*s, asio::buffer(data));
        } catch (...) {
            // Ignore write errors for individual sessions
        }
    }
}

bool TcpServerChannel::is_alive() const {
    return running_;
}

uint16_t TcpServerChannel::port() const {
    return port_;
}

void TcpServerChannel::do_accept() {
    if (!running_) return;

    acceptor_.async_accept([this](std::error_code ec, asio::ip::tcp::socket socket) {
        if (!ec) {
            start_session(std::move(socket));
        }
        do_accept();
    });
}

void TcpServerChannel::start_session(asio::ip::tcp::socket socket) {
    auto sock = std::make_shared<asio::ip::tcp::socket>(std::move(socket));

    {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        sessions_.push_back(sock);
    }

    do_read(sock);
}

void TcpServerChannel::do_read(std::shared_ptr<asio::ip::tcp::socket> sock) {
    if (!running_) return;

    auto buf = std::make_shared<std::vector<char>>(4096);
    sock->async_read_some(asio::buffer(*buf),
        [this, sock, buf](std::error_code ec, size_t length) {
            if (!ec && length > 0) {
                buf->resize(length);
                if (callbacks_.on_data)
                    callbacks_.on_data(*buf);
                do_read(sock);
            } else {
                // Connection closed or error
                std::lock_guard<std::mutex> lock(sessions_mutex_);
                auto it = std::find(sessions_.begin(), sessions_.end(), sock);
                if (it != sessions_.end()) {
                    sessions_.erase(it);
                }
            }
        });
}

} // namespace relaykit
