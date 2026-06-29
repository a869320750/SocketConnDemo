# Socket2010 — 通信中间件

> 这是职业生涯的第一个项目。本质上是一个 **消息转发 + 持久化模块**。
> 运行在 **L2 级（过程控制级）**，WinForms 界面只是点一下启动就跑，
> 人就可以走了，完全可以做成 Windows 服务。

---

## 📋 设计文档

### 1. 系统定位

```
                    ┌──────────────────────────────────┐
                    │      Socket2010 通信中间件         │
                    │    (消息转发 + 持久化)              │
                    │                                  │
         TCP  ◄──►  ┌─────────────────┐               │
        外部发送方    │ Socket Server    │               │
                    │ (1个监听线程)     │               │
                    │ 监听到→起线程接收  │──► 解析报文    │
                    └──────────────────┘    │          │
                                           ▼          │
                                   ┌──────────────┐   │
                                   │ DB Write      │──►──► DB2
                                   │ (DB2 INSERT/  │   │   (T_SJ_SLAG_RESULT)
                                   │  UPDATE)      │   │
                                   └──────────────┘   │
                                           ▲          │
                                   ┌───────┴───────┐  │
                                   │ DB Read       │  │
                                   │ (轮询 T_SEND_ │  │
                                   │  L2_DATA)     │  │
                                   └───────┬───────┘  │
                                           │          │
                                   ┌───────▼───────┐  │
                                   │ Socket Client  │──►── TCP 发送到
                                   │ (连别人服务端)  │      外部目标系统
                                   └───────────────┘  │
                    ┌──────────────────┐              │
                    │ Shared Memory    │   ← 运行状态广播
                    │ (MemoryMappedFile)│              │
                    └──────────────────┘              │
                    └──────────────────────────────────┘
```

**一句话：外部发来的数据，收进来存库，再从库拿出来发出去。**

### 2. 线程模型

```
                    ┌─────────────────────┐
                    │     Main Thread      │
                    │  (WinForms 启动入口)  │
                    │  启动后就没界面什么事了 │
                    └──────────┬──────────┘
                               │
            ┌──────────────────┼──────────────────┐
            ▼                  ▼                  ▼
    ┌───────────────┐  ┌───────────────┐  ┌──────────────┐
    │ 监听线程       │  │ 定时器线程     │  │ 状态上报线程  │
    │ SocketServer  │  │ Timer Tick    │  │ CheckRunning │
    │ Accept 客户   │  │ 轮询DB发数据   │  │ 共享内存     │
    └───────┬───────┘  └───────────────┘  └──────────────┘
            │
            ▼ 每来一个连接起一个线程
    ┌───────────────┐
    │ 接收线程1     │──► 解析报文 → 写入DB
    ├───────────────┤
    │ 接收线程2     │──► 解析报文 → 写入DB
    ├───────────────┤
    │ ...           │
    └───────────────┘
```

WinForms 界面就是个启动触发器，点一下启动，线程跑起来人就可以走了。
界面本身只是方便现场人员看一眼日志和连接状态，完全可以做成无界面的 Windows 服务。

### 3. 模块职责

#### 3.1 `HMIL2Comm/` — WinForms 启动入口

| 文件 | 职责 |
|------|------|
| `Program.cs` | 启动入口，**Mutex 防重复启动** |
| `HMIL2Comm.cs` | 主窗体，启动后台线程后就没什么事了 |

#### 3.2 `BLL/` — 业务逻辑层

| 文件 | 职责 |
|------|------|
| `MessageBLL.cs` | 接收数据的 **CRUD** — `T_SJ_SLAG_RESULT` 表（80+字段）的 INSERT/UPDATE/SELECT/DELETE |
| `TSendL2DataBLL.cs` | 发送数据的**轮询+发送状态管理** — `T_SEND_L2_DATA` 表的 SELECT/UPDATE |
| `LogFiles.cs` | 日志写入工具类 |
| `CommonShow.cs` | 反射打印对象所有属性（调试用） |

**`MessageBLL` 核心逻辑：**
```
收到报文 → 解析 → 查 desno 是否存在？
  ├─ 不存在 → INSERT 新记录
  └─ 存在   → UPDATE 已有记录
→ 发送数据变更通知 (T_XT_DATA_NOTIFICATION)
```

**特殊逻辑：**
- `desno` 首位为 `'2'` 时**跳过处理**
- 从 Oracle 迁移到 DB2 时 SQL 语句做了适配（`:` 参数 → `?` 参数）

#### 3.3 `Model/` — 数据模型

| 文件 | 说明 |
|------|------|
| `Header.cs` | 通信报文头（11个字段，固定 64 字节） |
| `HeaderAndMessage.cs` | 报文头 + 报文体组合 |
| `TSendL2DataModel.cs` | 待发送数据模型（desno + 扒渣状态 + 发送状态） |

#### 3.4 `SocketComponent/` — 通信组件

| 文件 | 职责 |
|------|------|
| `SocketServer.cs` | **TCP 服务器** — 监听 HMI 客户端连接（监听队列 10） |
| `SocketClient.cs` | **TCP 客户端** — 向目标系统发送数据包 |
| `Receive.cs` | 数据**接收+解析引擎** — 引擎入口 `Enginstart()` |
| `Send.cs` | 数据**发送引擎** — 带重连、重发机制的发送器 |
| `DataTransform.cs` | 字节工具 — `StringToBytes()`、`IntToBytes()` |
| `CheckMappedFiles.cs` | **共享内存** — 通过 `MemoryMappedFile` 向其他进程广播运行状态 |
| `Deletes.cs` | 委托定义 — `EditCboUsers`、`SetConnectionStatus` |

### 4. 通信协议

#### 4.1 报文格式（TCP 二进制协议）



#### 4.2 心跳机制
- 心跳报文编号 `999999`
- 收到心跳只打日志，不触发业务处理

### 6. 共享内存机制

通过 `MemoryMappedFile` 向操作系统广播状态：

| 共享内存名 | 内容 | 用途 |
|-----------|------|------|
| `OS` | 当前时间编码 (ddhhmmss) | 标识程序是否在运行 |
| `CS` | true/false | 标识网络连接状态 |

每秒更新一次，供其他监控进程读取。



### 8. 待发送数据模型 (T_SEND_L2_DATA)

### 9. 防重复启动

```csharp
Mutex mutex = new Mutex(true, Process.GetCurrentProcess().ProcessName, out isAppRunning);
if (!isAppRunning)
{
    MessageBox.Show("本程序已经在运行");
    Environment.Exit(1);
}
```

---

## 🗺️ 数据流全图

```mermaid
flowchart TD
    HMI["HMI (L1 操作室)"] -->|TCP 实时数据上报| RECV[Receive 接收引擎]
    
    subgraph MIDDLEWARE ["Socket2010 通信中间件"]
        RECV -->|解析报文头| HEADER[Header 解析]
        RECV -->|解析数据体| PARSE[ParsingData]
        PARSE -->|Message 80+字段| BLL
    
        subgraph BLL ["BLL 业务层"]
            MB[MessageBLL] -->|INSERT/UPDATE| DB[(DB2)]
            TB[TSendL2DataBLL] -->|轮询 SELECT| DB
            TB -->|标记已读 UPDATE| DB
        end
        
        DB -->|待发送数据| SEND[Send 发送引擎]
        SEND -->|SocketClient| TARGET[目标系统 L1/L3]
        
        CHECK[CheckMappedFiles] -->|MemoryMappedFile| OS[共享内存]
    end
    
    LOG[LogFiles 日志] -->|文件日志| FILE[(../log/*.txt)]
    
    style DB fill:#f9f,stroke:#333
    style MIDDLEWARE fill:#e6f3ff,stroke:#333
```

---