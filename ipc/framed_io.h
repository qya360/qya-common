#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace qya::comm::ipc {

// 管道上的通用长度前缀二进制帧。消息类型由上层协议定义（例如搜索协议、能力调用协议），
// 通用通讯层不感知具体业务枚举。阻塞读取，遇 EOF / 断管 / 帧损坏返回 false。
bool writeFrame(void* handle, std::uint32_t type, const std::uint8_t* payload, std::size_t size);
bool writeFrame(void* handle, std::uint32_t type, const std::vector<std::uint8_t>& payload);
bool readFrame(void* handle, std::uint32_t& type, std::vector<std::uint8_t>& payload);

constexpr std::uint32_t kFrameMagic = 0x31535951u; // "QYS1"
constexpr std::size_t kFrameHeaderSize = 12;
constexpr std::uint32_t kMaxFramePayload = 128u * 1024u * 1024u;

} // namespace qya::comm::ipc