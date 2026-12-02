#pragma once

#include "framework/context.hpp"

#include <cstddef>
#include <span>

namespace kk101 {

// Dedicated, persistently mapped HOST_VISIBLE | HOST_COHERENT allocation.
// Intentionally simple for the first samples; device-local memory can be added later.
class HostBuffer final {
public:
    HostBuffer(const Context& context, VkDeviceSize size, VkBufferUsageFlags usage);
    ~HostBuffer();
    HostBuffer(const HostBuffer&) = delete;
    HostBuffer& operator=(const HostBuffer&) = delete;
    [[nodiscard]] VkBuffer handle() const { return buffer_; }
    [[nodiscard]] std::span<std::byte> bytes() { return {mapped_, size_}; }
    [[nodiscard]] std::span<const std::byte> bytes() const { return {mapped_, size_}; }

private:
    void cleanup() noexcept;
    VkDevice device_;
    VkBuffer buffer_ = VK_NULL_HANDLE;
    VkDeviceMemory memory_ = VK_NULL_HANDLE;
    std::byte* mapped_ = nullptr;
    std::size_t size_;
};

} // namespace kk101
