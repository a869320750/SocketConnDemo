#include "RelayKit/RelayEngine.hpp"
#include <iostream>
#include <sstream>
#include <random>
#include <iomanip>

namespace relaykit {

RelayEngine::RelayEngine(RelayConfig config)
    : config_(std::move(config))
{
}

RelayEngine::~RelayEngine() {
    stop();
}

void RelayEngine::start() {
    if (running_) return;
    running_ = true;

    // Initialize store
    config_.store->initialize();

    // Wire ingress channel: on receive → store + try forward
    if (config_.ingress) {
        auto ingress = config_.ingress.get();
        ingress->set_callbacks(ChannelCallbacks{
            .on_data = [this](const Bytes& data) { on_data_received(data); },
            .on_error = [](std::string_view err) {
                std::cerr << "[RelayKit] ingress error: " << err << std::endl;
            },
            .on_connected = nullptr,
            .on_disconnected = nullptr,
        });
        ingress->start();
    }

    // Start egress channel
    if (config_.egress) {
        config_.egress->start();
    }

    // Start polling thread
    poll_thread_ = std::thread(&RelayEngine::poll_loop, this);
}

void RelayEngine::stop() {
    if (!running_) return;
    running_ = false;

    if (config_.ingress) config_.ingress->stop();
    if (config_.egress)  config_.egress->stop();

    if (poll_thread_.joinable()) poll_thread_.join();
    if (io_thread_.joinable()) io_thread_.join();
}

void RelayEngine::on_data_received(const Bytes& data) {
    // Create concrete message via factory
    auto msg = config_.new_message();
    if (!msg) {
        std::cerr << "[RelayKit] new_message factory returned nullptr" << std::endl;
        return;
    }

    // Fill context
    MessageContext ctx;
    ctx.source_channel = config_.ingress ? std::string(config_.ingress->name()) : "unknown";
    ctx.received_at = std::chrono::system_clock::now();
    ctx.message_id = generate_id();
    msg->set_context(ctx);

    try {
        // ① Parse wire bytes into message
        msg->from_wire(data);

        // ② Validate
        if (!msg->is_valid()) {
            std::cerr << "[RelayKit] message validation failed: " << ctx.message_id << std::endl;
            return;
        }

        // ③ Persist
        auto storage_data = msg->to_storage();
        auto msg_id = config_.store->store(storage_data);

        // ④ Try immediate forward
        if (config_.egress) {
            auto wire_data = msg->to_wire();
            config_.egress->send(wire_data);
            config_.store->mark_sent(msg_id);
            total_forwarded_++;
        }
    } catch (const std::exception& e) {
        std::cerr << "[RelayKit] on_data error: " << e.what() << std::endl;
        total_failed_++;
    }
}

void RelayEngine::poll_loop() {
    while (running_) {
        try {
            auto pending = config_.store->fetch_pending(config_.max_pending_per_poll);
            for (auto& p : pending) {
                if (!running_) break;

                auto msg = config_.new_message();
                if (!msg) continue;

                try {
                    msg->from_storage(p.data);
                    auto wire_data = msg->to_wire();
                    config_.egress->send(wire_data);
                    config_.store->mark_sent(p.id);
                    total_forwarded_++;
                } catch (const std::exception& e) {
                    config_.store->mark_failed(p.id, e.what());
                    total_failed_++;
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "[RelayKit] poll error: " << e.what() << std::endl;
        }

        // Sleep between polls
        for (int i = 0; i < 10 && running_; ++i) {
            std::this_thread::sleep_for(config_.poll_interval / 10);
        }
    }
}

RelayEngine::Status RelayEngine::status() const {
    return Status{
        .running = running_.load(),
        .pending_count = config_.store ? config_.store->pending_count() : 0,
        .total_forwarded = total_forwarded_.load(),
        .total_failed = total_failed_.load(),
    };
}

std::string RelayEngine::generate_id() {
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<int> dist(0, 15);

    std::stringstream ss;
    ss << std::hex;
    for (int i = 0; i < 16; ++i) {
        ss << dist(rng);
    }
    return ss.str();
}

} // namespace relaykit
