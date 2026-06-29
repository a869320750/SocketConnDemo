#pragma once

/**
 * @file RelayKit.hpp
 * @brief RelayKit 框架统一入口头文件
 *
 * 只需包含此文件即可使用框架的所有公开接口。
 *
 * 使用方式：
 *   1. 继承 Message 实现自己的消息类（定义 from_wire / to_storage / from_storage / to_wire）
 *   2. 选择或实现 Channel（TCP服务端/客户端等）
 *   3. 选择或实现 Store（SQLite/CSV/内存等）
 *   4. 组装 RelayConfig 传给 RelayEngine，调用 start()
 *
 * 详细说明见各子头文件。
 */

#include "Message.hpp"
#include "Channel.hpp"
#include "Store.hpp"
#include "RelayEngine.hpp"
