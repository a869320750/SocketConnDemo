/// RelayKit example — In-Memory Relay
///
/// Tests the core relay logic without network dependencies:
/// 1. Uses InMemoryStore
/// 2. Custom EchoMessage (bytes in → bytes out)
/// 3. Functional mock channels via callbacks
/// 4. Verifies store → forward cycle

#include <RelayKit/RelayKit.hpp>
#include <InMemoryStore.hpp>
#include <iostream>
#include <cassert>
#include <thread>
#include <chrono>

using namespace relaykit;

// ── Custom message: just wraps raw bytes ──
class EchoMessage : public Message {
public:
    Bytes payload;

    void from_wire(const Bytes& raw) override {
        payload = raw;
    }

    Bytes to_storage() const override {
        // Store as-is
        return payload;
    }

    void from_storage(const Bytes& data) override {
        payload = data;
    }

    Bytes to_wire() const override {
        return payload;
    }

    bool is_valid() const override {
        return !payload.empty();
    }

    std::string_view type_name() const override { return "EchoMessage"; }
    size_t size() const override { return payload.size(); }

protected:
    Message* clone_impl() const override {
        auto m = new EchoMessage();
        m->payload = payload;
        return m;
    }
};

// ── Mock channel for testing ──
class MockChannel : public Channel {
public:
    std::string name_;

    MockChannel(std::string_view name) : name_(name) {
        sent_.reserve(64);
    }

    std::string_view name() const override { return name_; }
    void start() override { running_ = true; }
    void stop() override { running_ = false; }
    void send(const Bytes& data) override {
        std::lock_guard<std::mutex> lock(mtx_);
        sent_.push_back(data);
    }
    bool is_alive() const override { return running_; }

    size_t sent_count() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return sent_.size();
    }

    Bytes last_sent() const {
        std::lock_guard<std::mutex> lock(mtx_);
        if (sent_.empty()) return {};
        return sent_.back();
    }

    /// Simulate receiving data (triggers on_data callback)
    void inject(const Bytes& data) {
        if (callbacks_.on_data) {
            callbacks_.on_data(data);
        }
    }

private:
    bool running_ = false;
    mutable std::mutex mtx_;
    std::vector<Bytes> sent_;
};

// ── Main test ──
int main() {
    std::cout << "=== RelayKit Simple Relay Test ===" << std::endl;

    // Create mock channels
    auto ingress = std::make_unique<MockChannel>("test-ingress");
    auto egress  = std::make_unique<MockChannel>("test-egress");
    auto store   = std::make_unique<InMemoryStore>();

    // Keep raw pointers for testing
    auto ingress_ptr = ingress.get();
    auto egress_ptr  = egress.get();
    auto store_ptr   = store.get();

    // Configure engine
    RelayConfig config;
    config.ingress = std::move(ingress);
    config.egress  = std::move(egress);
    config.store   = std::move(store);
    config.new_message = []() { return std::make_unique<EchoMessage>(); };
    config.poll_interval = std::chrono::milliseconds(100);

    // Start engine
    RelayEngine engine(std::move(config));
    engine.start();

    // Test 1: Inject data → verify it gets stored and forwarded
    std::cout << "Test 1: Basic relay..." << std::endl;
    Bytes test_data = {'H', 'e', 'l', 'l', 'o'};
    ingress_ptr->inject(test_data);

    // Give engine time to process
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    assert(store_ptr->total_stored() == 1);
    assert(store_ptr->pending_count() == 0);  // Was forwarded immediately
    assert(egress_ptr->sent_count() == 1);

    Bytes result = egress_ptr->last_sent();
    assert(result == test_data);
    std::cout << "  PASS: data stored and forwarded" << std::endl;

    // Test 2: Multiple messages
    std::cout << "Test 2: Multiple messages..." << std::endl;
    Bytes data2 = {'W', 'o', 'r', 'l', 'd'};
    ingress_ptr->inject(data2);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    assert(store_ptr->total_stored() == 2);
    assert(egress_ptr->sent_count() == 2);
    std::cout << "  PASS: both messages processed" << std::endl;

    // Test 3: Engine status
    std::cout << "Test 3: Engine status..." << std::endl;
    auto status = engine.status();
    assert(status.running == true);
    assert(status.total_forwarded >= 2);
    std::cout << "  PASS: status OK (forwarded=" << status.total_forwarded
              << ", pending=" << status.pending_count << ")" << std::endl;

    // Test 4: Invalid message (empty payload) should be rejected
    std::cout << "Test 4: Invalid message rejected..." << std::endl;
    ingress_ptr->inject({});
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    assert(store_ptr->total_stored() == 2);  // Not incremented
    std::cout << "  PASS: empty data rejected" << std::endl;

    // Cleanup
    engine.stop();

    std::cout << "\n=== All tests passed! ===" << std::endl;
    return 0;
}
