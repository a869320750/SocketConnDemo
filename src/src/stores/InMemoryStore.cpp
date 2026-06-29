#include "InMemoryStore.hpp"
#include <sstream>
#include <random>
#include <algorithm>

namespace relaykit {

InMemoryStore::InMemoryStore() = default;

std::string_view InMemoryStore::name() const {
    return "InMemoryStore";
}

std::string InMemoryStore::store(const Bytes& data) {
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<int> dist(0, 15);

    std::stringstream ss;
    ss << std::hex;
    for (int i = 0; i < 16; ++i) ss << dist(rng);
    std::string id = ss.str();

    std::lock_guard<std::mutex> lock(mutex_);
    entries_[id] = Entry{data, false, 0, ""};
    total_stored_++;
    return id;
}

std::vector<PendingMessage> InMemoryStore::fetch_pending(size_t max_count) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<PendingMessage> result;
    for (auto& [id, entry] : entries_) {
        if (!entry.forwarded && result.size() < max_count) {
            result.push_back({id, entry.data});
        }
    }
    return result;
}

void InMemoryStore::mark_sent(std::string_view msg_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = entries_.find(msg_id);
    if (it != entries_.end()) {
        it->second.forwarded = true;
    }
}

void InMemoryStore::mark_failed(std::string_view msg_id, std::string_view reason) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = entries_.find(msg_id);
    if (it != entries_.end()) {
        it->second.retry_count++;
        it->second.error_msg = std::string(reason);
    }
}

size_t InMemoryStore::pending_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::count_if(entries_.begin(), entries_.end(),
        [](const auto& p) { return !p.second.forwarded; });
}

void InMemoryStore::initialize() {
    // Nothing to do
}

size_t InMemoryStore::total_stored() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return total_stored_;
}

Bytes InMemoryStore::get(std::string_view msg_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = entries_.find(msg_id);
    if (it != entries_.end()) {
        return it->second.data;
    }
    return {};
}

} // namespace relaykit
