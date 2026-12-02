#include "framework/buffer.hpp"

#include <limits>
#include <stdexcept>

namespace kk101 {

HostBuffer::HostBuffer(const Context& context, VkDeviceSize size, VkBufferUsageFlags usage)
    : device_(context.device()), size_(static_cast<std::size_t>(size))
{
    if (size == 0 || size > std::numeric_limits<std::size_t>::max())
        throw std::runtime_error("Invalid host buffer size");
    try {
        VkBufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        info.size = size;
        info.usage = usage;
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateBuffer(device_, &info, nullptr, &buffer_), "Create buffer");
        VkMemoryRequirements requirements{};
        vkGetBufferMemoryRequirements(device_, buffer_, &requirements);
        VkMemoryAllocateInfo allocation{};
        allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocation.allocationSize = requirements.size;
        allocation.memoryTypeIndex = context.memory_type(requirements.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        check(vkAllocateMemory(device_, &allocation, nullptr, &memory_), "Allocate buffer memory");
        check(vkBindBufferMemory(device_, buffer_, memory_, 0), "Bind buffer memory");
        void* mapped = nullptr;
        check(vkMapMemory(device_, memory_, 0, size, 0, &mapped), "Map buffer memory");
        mapped_ = static_cast<std::byte*>(mapped);
    } catch (...) {
        cleanup();
        throw;
    }
}

void HostBuffer::cleanup() noexcept
{
    if (mapped_ != nullptr)
        vkUnmapMemory(device_, memory_);
    if (buffer_ != VK_NULL_HANDLE)
        vkDestroyBuffer(device_, buffer_, nullptr);
    if (memory_ != VK_NULL_HANDLE)
        vkFreeMemory(device_, memory_, nullptr);
}

HostBuffer::~HostBuffer() { cleanup(); }

} // namespace kk101
