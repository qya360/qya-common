#include "ipc/framed_io.h"

#include <windows.h>

#include <algorithm>

namespace qya::comm::ipc {

namespace {

bool writeAll(HANDLE handle, const std::uint8_t* data, std::size_t size)
{
    std::size_t offset = 0;
    while (offset < size) {
        const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(size - offset, 1u << 20));
        DWORD written = 0;
        if (!WriteFile(handle, data + offset, chunk, &written, nullptr) || written == 0) {
            return false;
        }
        offset += written;
    }
    return true;
}

bool readAll(HANDLE handle, std::uint8_t* data, std::size_t size)
{
    std::size_t offset = 0;
    while (offset < size) {
        const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(size - offset, 1u << 20));
        DWORD read = 0;
        if (!ReadFile(handle, data + offset, chunk, &read, nullptr) || read == 0) {
            return false;
        }
        offset += read;
    }
    return true;
}

void putU32(std::uint8_t* out, std::uint32_t value)
{
    out[0] = static_cast<std::uint8_t>(value & 0xFFu);
    out[1] = static_cast<std::uint8_t>((value >> 8) & 0xFFu);
    out[2] = static_cast<std::uint8_t>((value >> 16) & 0xFFu);
    out[3] = static_cast<std::uint8_t>((value >> 24) & 0xFFu);
}

std::uint32_t getU32(const std::uint8_t* in)
{
    return static_cast<std::uint32_t>(in[0]) | (static_cast<std::uint32_t>(in[1]) << 8) |
           (static_cast<std::uint32_t>(in[2]) << 16) | (static_cast<std::uint32_t>(in[3]) << 24);
}

} // namespace

bool writeFrame(void* handle, std::uint32_t type, const std::uint8_t* payload, std::size_t size)
{
    if (handle == nullptr || size > kMaxFramePayload || (size > 0 && payload == nullptr)) {
        return false;
    }
    std::uint8_t header[kFrameHeaderSize] = {};
    putU32(header, kFrameMagic);
    const std::uint16_t typeValue = static_cast<std::uint16_t>(type);
    header[4] = static_cast<std::uint8_t>(typeValue & 0xFFu);
    header[5] = static_cast<std::uint8_t>((typeValue >> 8) & 0xFFu);
    header[6] = 0;
    header[7] = 0;
    putU32(header + 8, static_cast<std::uint32_t>(size));
    if (!writeAll(static_cast<HANDLE>(handle), header, kFrameHeaderSize)) {
        return false;
    }
    if (size > 0 && !writeAll(static_cast<HANDLE>(handle), payload, size)) {
        return false;
    }
    return true;
}

bool writeFrame(void* handle, std::uint32_t type, const std::vector<std::uint8_t>& payload)
{
    return writeFrame(handle, type, payload.data(), payload.size());
}

bool readFrame(void* handle, std::uint32_t& type, std::vector<std::uint8_t>& payload)
{
    if (handle == nullptr) {
        return false;
    }
    std::uint8_t header[kFrameHeaderSize] = {};
    if (!readAll(static_cast<HANDLE>(handle), header, kFrameHeaderSize)) {
        return false;
    }
    if (getU32(header) != kFrameMagic) {
        return false;
    }
    const std::uint16_t typeValue = static_cast<std::uint16_t>(header[4]) |
                                    static_cast<std::uint16_t>(static_cast<std::uint16_t>(header[5]) << 8);
    const std::uint32_t length = getU32(header + 8);
    if (length > kMaxFramePayload) {
        return false;
    }
    payload.resize(length);
    if (length > 0 && !readAll(static_cast<HANDLE>(handle), payload.data(), length)) {
        payload.clear();
        return false;
    }
    type = static_cast<std::uint32_t>(typeValue);
    return true;
}

} // namespace qya::comm::ipc