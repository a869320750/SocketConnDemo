#include "TcpClientChannel.hpp"
#include <iostream>

namespace relaykit {

TcpClientChannel::TcpClientChannel(std::string_view name, std::string_view host, uint16_t port)
    : name_(name)
    , host_(host)
    , port_(port)
    , socket_(io_)
{
}

TcpClientChannel::~TcpClientChannel() {
    stop();
}

std::string_view TcpClientChannel::name() const {
    return name_;
}

void TcpClientChannel::start() {
    if (running_) return;
    running_ = true;

    try {
        do_connect();
        thread_ = std::thread([this] { io_.run(); });
    } catch (const std::exception& e) {
        running_ = false;
        if (callbacks_.on_error)
            callbacks_.on_error(e.what());
    }
}

void TcpClientChannel::stop() {
    if (!running_) return;
    running_ = false;

    asio::post(io_, [this] {
        if (socket_.is_open()) {
            socket_.close();
        }
    });

    io_.stop();
    if (thread_.joinable()) thread_.join();

    if (callbacks_.on_disconnected)
        callbacks_.on_disconnected();
}

void TcpClientChannel::send(const Bytes& data) {
    std::lock_guard<std::mutex> lock(send_mutex_);
    try {
        if (!socket_.is_open()) {
            do_connect();
        }
        asio::write(socket_, asio::buffer(data));
    } catch (const std::exception& e) {
        if (callbacks_.on_error)
            callbacks_.on_error(std::string("send failed: ") + e.what());
        throw;
    }
}

bool TcpClientChannel::is_alive() const {
    return running_ && socket_.is_open();
}

void TcpClientChannel::do_connect() {
    if (socket_.is_open()) {
        socket_.close();
    }

    asio::ip::tcp::resolver resolver(io_);
    auto endpoints = resolver.resolve(host_, std::to_string(port_));
    asio::connect(socket_, endpoints);

    if (callbacks_.on_connected)
        callbacks_.on_connected();

    do_read();
}

void TcpClientChannel::do_read() {
    if (!running_) return;

    auto buf = std::make_shared<std::vector<char>>(4096);
    socket_.async_read_some(asio::buffer(*buf),
        [this, buf](std::error_code ec, size_t length) {
            if (!ec && length > 0) {
                buf->resize(length);
                if (callbacks_.on_data)
                    callbacks_.on_data(*buf);
                do_read();
            }
        });
}

} // namespace relaykit
