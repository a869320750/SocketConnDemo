# RelayKit — 存储转发中继框架

> 一个极简的 **存储转发（Store-and-Forward）** 数据中继框架。
> 帮你做一件事：**收到数据 → 存库保底 → 转发出去**。至于数据长啥样、从哪收、往哪发、存哪里，你说了算。

---

## 1. 设计原则

| 原则 | 说明 |
|------|------|
| **薄** | 框架只定义接口和引擎，不绑定任何协议和存储 |
| **你说了算** | 消息结构、通信方式、存储介质，全部由你的实现决定 |
| **不操心** | 消息过滤、健康上报、管理界面…这些不是框架的事 |

## 2. 三个抽象接口

### 2.1 Channel — 通信通道

只管收发字节流，不关心内容。

```cpp
namespace relaykit {

struct ChannelCallbacks {
    std::function<void(const Bytes&)> on_data;       // 收到原始字节
    std::function<void(std::string_view)> on_error;
    std::function<void()> on_connected;
    std::function<void()> on_disconnected;
};

class Channel {
public:
    virtual ~Channel() = default;
    virtual std::string_view name() const = 0;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual void send(const Bytes& data) = 0;         // 发原始字节
    void set_callbacks(const ChannelCallbacks& cb);
    virtual bool is_alive() const = 0;
};

}
```

### 2.2 Store — 持久化存储

只管存字节、取字节、标记状态，不关心内容。

```cpp
namespace relaykit {

class Store {
public:
    virtual ~Store() = default;
    virtual std::string_view name() const = 0;

    /// 存入一条待转发消息 (原始字节)
    virtual void store(const Bytes& data) = 0;

    /// 获取待转发数据 (forwarded=false)
    virtual std::vector<Bytes> fetch_pending(size_t max_count = 100) = 0;

    /// 标记已转发 / 失败
    virtual void mark_sent(std::string_view msg_id) = 0;
    virtual void mark_failed(std::string_view msg_id, std::string_view reason) = 0;

    virtual size_t pending_count() const = 0;
    virtual void initialize() = 0;
};

}
```

**每条记录至少包含：** 唯一ID、原始字节、是否已转发、创建时间。具体 schema 由实现者自定。

### 2.3 Message — 消息体（你来定义）

框架不定义消息结构，只定义一个抽象接口。**你派生自己的消息类，实现四个方法。**

```cpp
namespace relaykit {

/// 消息上下文 (框架填充)
struct MessageContext {
    std::string source_channel;                    // 来源通道
    std::chrono::system_clock::time_point received_at;
    std::string message_id;                        // 框架生成的唯一ID
};

/// 消息抽象 — 你来实现
class Message {
public:
    virtual ~Message() = default;

    /// context 框架负责维护
    const MessageContext& context() const { return ctx_; }
    void set_context(const MessageContext& ctx) { ctx_ = ctx; }

    // ── 你必须实现的四个方法 ──

    /// ① 输入格式 → 填充消息体 (收到数据时调用)
    virtual void from_wire(const Bytes& raw) = 0;

    /// ② 消息体 → 存储格式 (入库时调用)
    virtual Bytes to_storage() const = 0;

    /// ③ 存储格式 → 填充消息体 (从库读出时调用)
    virtual void from_storage(const Bytes& data) = 0;

    /// ④ 消息体 → 输出格式 (转发时调用)
    virtual Bytes to_wire() const = 0;

    // ── 可选 ──

    /// 校验消息完整性
    virtual bool is_valid() const { return true; }

    /// 消息类型标识 (用于日志/监控)
    virtual std::string_view type_name() const { return "Message"; }

private:
    MessageContext ctx_;
};

}
```

> **为什么这四步？**
>
> ```
> from_wire(bytes)     to_storage()
> 输入字节 ───────► 消息对象 ───────► 存储字节
>                     │
> from_storage(bytes) │ to_wire()
> 存储字节 ───────► 消息对象 ───────► 输出字节
> ```
>
> 输入格式和输出格式可以不同。比如输入是二进制协议，入库存 JSON，输出又转成另一种协议 — 完全由你的 `from_wire` / `to_wire` / `to_storage` / `from_storage` 决定。

## 3. 引擎

### 3.1 RelayEngine

```cpp
namespace relaykit {

using MessageFactory = std::function<std::unique_ptr<Message>()>;

struct RelayConfig {
    std::unique_ptr<Channel> ingress;               // 输入通道
    std::unique_ptr<Channel> egress;                // 输出通道
    std::unique_ptr<Store>   store;                 // 持久化

    MessageFactory new_message;                     // 创建消息实例

    std::chrono::milliseconds poll_interval{1000};
    size_t max_pending_per_poll{100};
};

class RelayEngine {
public:
    explicit RelayEngine(RelayConfig config);
    void start();
    void stop();

    struct Status {
        bool running;
        size_t pending_count;
        size_t total_forwarded;
        size_t total_failed;
    };
    Status status() const;
};

}
```

### 3.2 数据流

```
收到字节 ──► Channel::on_data
                  │
                  ▼
         factory() → new ConcreteMessage
                  │
                  ▼
         msg.from_wire(raw)    (输入格式 → 消息体)
                  │
                  ▼
         store.store(msg.to_storage())   (消息体 → 存储格式, 入库)
                  │
                  ├────► egress.send(msg.to_wire())   (立即尝试转发)
                  │         │
                  │         ▼
                  │    store.mark_sent()  成功→标记已发
                  │
                  ▼
         [Poller 定时器]
                  │
                  ▼
         store.fetch_pending() → Bytes[]
                  │
                  ▼  对每一条
         factory() → new ConcreteMessage
         msg.from_storage(stored_bytes)   (存储格式 → 消息体)
         egress.send(msg.to_wire())       (消息体 → 输出格式, 发送)
         store.mark_sent(msg.context().message_id)
```

### 3.3 线程模型

```
main()
  │
  ├── IO Thread (asio):  ingress 通道事件 → 解析 → 存库 → 转发
  │
  ├── Poll Thread:       定时 fetch_pending → 解析 → 发送 → 标记
  │
  └── 你的代码:          随便你在其他线程做什么
```

## 4. 你只需要做三件事

### 4.1 定义自己的消息类

```cpp
// SteelMessage.hpp — 钢铁行业铁水数据
#include <RelayKit/RelayKit.hpp>
using namespace relaykit;

class SteelMessage : public Message {
public:
    // 你的业务字段
    std::string desno;
    std::string steelgrade;
    double temperature;

    // 四个必须实现的方法
    void from_wire(const Bytes& raw) override {
        // 解析 TCP 收到的二进制协议 → 填充 desno, steelgrade, temperature
    }

    Bytes to_storage() const override {
        // 序列化为 JSON，存入 SQLite
        return json{{"desno", desno}, {"steelgrade", steelgrade},
                    {"temp", temperature}}.dump();
    }

    void from_storage(const Bytes& data) override {
        // 从 JSON 恢复
        auto j = json::parse(data);
        desno = j["desno"];
        steelgrade = j["steelgrade"];
        temperature = j["temp"];
    }

    Bytes to_wire() const override {
        // 转成目标系统的协议格式发出去
        return encode_to_target_protocol(desno, steelgrade, temperature);
    }
};
```

### 4.2 选或实现一个 Store

```cpp
// 用 SQLite（内置实现）
auto store = std::make_unique<SqliteStore>("relay.db");

// 或用 CSV（内置实现）
auto store = std::make_unique<CsvStore>("data.csv");

// 或自己实现一个 TxtStore（就几十行）
class TxtStore : public Store { /* ... */ };
```

### 4.3 选或实现 Channel

```cpp
// TCP 服务端（内置）
auto ingress = std::make_unique<TcpServerChannel>("server", 60000);

// TCP 客户端（内置）
auto egress = std::make_unique<TcpClientChannel>("client", "10.0.0.1", 70000);

// 或自己实现（串口、MQTT、UDP、文件监控…）
class SerialChannel : public Channel { /* ... */ };
```

### 4.4 组装启动

```cpp
int main() {
    RelayEngine engine(RelayConfig{
        .ingress    = std::make_unique<TcpServerChannel>("server", 60000),
        .egress     = std::make_unique<TcpClientChannel>("client", "10.0.0.1", 70000),
        .store      = std::make_unique<SqliteStore>("relay.db"),
        .new_message = [] { return std::make_unique<SteelMessage>(); },
        .poll_interval = 1s,
    });

    engine.start();
    std::this_thread::sleep_for(std::chrono::hours(24));
}
```

## 5. 你的 Message 还能加什么

你问我除了那四个函数还有什么可以加的，我建议这些**可选**的：

| 方法 | 用处 |
|------|------|
| `is_valid()` | 收到数据后检查完整性，无效的直接丢弃不存库 |
| `type_name()` | 日志和监控里区分不同消息类型 |
| `clone()` | 重试场景：发失败后克隆一份重新入队 |
| `size()` | 统计消息大小，做流量监控 |

但不加也不影响核心功能。

## 6. 目录结构

```
src/
├── README.md
├── CMakeLists.txt
├── include/RelayKit/
│   ├── RelayKit.hpp       # 统一入口
│   ├── Channel.hpp        # 通道抽象
│   ├── Store.hpp          # 存储抽象
│   ├── Message.hpp        # 消息抽象
│   └── RelayEngine.hpp    # 引擎
├── src/
│   ├── RelayEngine.cpp
│   ├── channels/
│   │   ├── TcpServerChannel.hpp/cpp
│   │   └── TcpClientChannel.hpp/cpp
│   └── stores/
│       ├── SqliteStore.hpp/cpp
│       └── CsvStore.hpp/cpp
├── examples/
│   ├── socket2010_compat.cpp   # 原版兼容示例
│   └── simple_relay.cpp
└── legacy/                    # 原版 C# 源码
```

## 7. 与原版的对应关系

| 原版 C# | 现在 |
|---------|------|
| `Receive.cs` 解析报文 | `SteelMessage::from_wire()` |
| `Send.cs` 组包发送 | `SteelMessage::to_wire()` |
| `MessageBLL.cs` SQL 写入 | `Store::store()` + `SteelMessage::to_storage()` |
| `TSendL2DataBLL.cs` 轮询读取 | `Store::fetch_pending()` + `SteelMessage::from_storage()` |
| 硬编码 AP001 / SB2S12 | `SteelMessage::to_wire()` 里自己处理 |
| WinForms 界面 | 不需要，main 里组装 |

## 8. 技术选型

| 组件 | 选型 |
|------|------|
| C++ 标准 | C++20 |
| 异步 I/O | asio (standalone) |
| SQLite | 自带 C API |
| 构建 | CMake |
| 日志 | 不留依赖，用户自己决定 |
| 测试 | doctest |
