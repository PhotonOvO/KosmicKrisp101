#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <functional>
#include <string_view>

namespace kk101 {

void check(VkResult result, std::string_view operation);

struct Options {
    bool validation = false;
    bool require_kosmickrisp = false;
};

// Owns a headless Vulkan instance, device and command pool. Must outlive buffers.
class Context final {
public:
    explicit Context(const Options& options);
    ~Context();
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;

    [[nodiscard]] VkDevice device() const { return device_; }
    [[nodiscard]] VkPhysicalDevice physical_device() const { return physical_device_; }
    [[nodiscard]] uint32_t memory_type(uint32_t bits, VkMemoryPropertyFlags flags) const;

    // Records one command buffer, submits, and waits before returning.
    void submit_and_wait(const std::function<void(VkCommandBuffer)>& record) const;

private:
    void initialize(const Options& options);
    void cleanup() noexcept;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkPhysicalDevice physical_device_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue queue_ = VK_NULL_HANDLE;
    VkCommandPool pool_ = VK_NULL_HANDLE;
    uint32_t queue_family_ = 0;
};

} // namespace kk101
