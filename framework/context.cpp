#include "framework/context.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace kk101 {

void check(VkResult result, std::string_view operation)
{
    if (result != VK_SUCCESS)
        throw std::runtime_error(std::string(operation) + ": VkResult " + std::to_string(result));
}

Context::Context(const Options& options)
{
    try {
        initialize(options);
    } catch (...) {
        cleanup();
        throw;
    }
}

void Context::initialize(const Options& options)
{
    uint32_t count = 0;
    check(vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr), "Count instance extensions");
    std::vector<VkExtensionProperties> extensions(count);
    check(vkEnumerateInstanceExtensionProperties(nullptr, &count, extensions.data()), "List instance extensions");
    const auto has_extension = [&](std::string_view name) {
        return std::ranges::any_of(extensions, [&](const auto& e) { return name == e.extensionName; });
    };
    std::vector<const char*> enabled_extensions;
    VkInstanceCreateFlags flags = 0;
    if (has_extension(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
        enabled_extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
        flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    }

    constexpr const char* validation_layer = "VK_LAYER_KHRONOS_validation";
    if (options.validation) {
        check(vkEnumerateInstanceLayerProperties(&count, nullptr), "Count layers");
        std::vector<VkLayerProperties> layers(count);
        check(vkEnumerateInstanceLayerProperties(&count, layers.data()), "List layers");
        if (!std::ranges::any_of(layers, [&](const auto& layer) {
                return std::string_view(layer.layerName) == validation_layer;
            }))
            throw std::runtime_error("Requested VK_LAYER_KHRONOS_validation is unavailable");
    }

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "KosmicKrisp101";
    app.apiVersion = VK_API_VERSION_1_2;
    VkInstanceCreateInfo instance_info{};
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &app;
    instance_info.flags = flags;
    instance_info.enabledExtensionCount = static_cast<uint32_t>(enabled_extensions.size());
    instance_info.ppEnabledExtensionNames = enabled_extensions.data();
    instance_info.enabledLayerCount = options.validation ? 1U : 0U;
    instance_info.ppEnabledLayerNames = options.validation ? &validation_layer : nullptr;
    check(vkCreateInstance(&instance_info, nullptr, &instance_), "Create instance (Vulkan 1.2 required)");

    check(vkEnumeratePhysicalDevices(instance_, &count, nullptr), "Count devices");
    std::vector<VkPhysicalDevice> devices(count);
    check(vkEnumeratePhysicalDevices(instance_, &count, devices.data()), "List devices");
    for (auto candidate : devices) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(candidate, &properties);
        if (properties.apiVersion < VK_API_VERSION_1_2)
            continue;
        VkPhysicalDeviceDriverProperties driver{};
        driver.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;
        VkPhysicalDeviceProperties2 properties2{};
        properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        properties2.pNext = &driver;
        vkGetPhysicalDeviceProperties2(candidate, &properties2);
        if (options.require_kosmickrisp && driver.driverID != VK_DRIVER_ID_MESA_KOSMICKRISP)
            continue;
        uint32_t family_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &family_count, nullptr);
        std::vector<VkQueueFamilyProperties> families(family_count);
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &family_count, families.data());
        for (uint32_t i = 0; i < family_count; ++i) {
            // Graphics queues also support transfer. Future compute/graphics samples share this queue.
            if (families[i].queueCount > 0 &&
                (families[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) ==
                    (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) {
                physical_device_ = candidate;
                queue_family_ = i;
                std::cout << "Device: " << properties.deviceName << "\nDriver: "
                          << driver.driverName << " (" << driver.driverInfo << ")\n";
                break;
            }
        }
        if (physical_device_ != VK_NULL_HANDLE)
            break;
    }
    if (physical_device_ == VK_NULL_HANDLE)
        throw std::runtime_error(options.require_kosmickrisp
            ? "No Vulkan 1.2 KosmicKrisp device with a graphics+compute queue. Check VK_DRIVER_FILES."
            : "No Vulkan 1.2 device with a graphics+compute queue");

    const float priority = 1.0F;
    VkDeviceQueueCreateInfo queue_info{};
    queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queueFamilyIndex = queue_family_;
    queue_info.queueCount = 1;
    queue_info.pQueuePriorities = &priority;
    check(vkEnumerateDeviceExtensionProperties(physical_device_, nullptr, &count, nullptr), "Count device extensions");
    extensions.resize(count);
    check(vkEnumerateDeviceExtensionProperties(physical_device_, nullptr, &count, extensions.data()), "List device extensions");
    // The extension name is a literal so beta portability headers are not required.
    constexpr const char* portability = "VK_KHR_portability_subset";
    const bool needs_portability = has_extension(portability);
    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = 1;
    device_info.pQueueCreateInfos = &queue_info;
    device_info.enabledExtensionCount = needs_portability ? 1U : 0U;
    device_info.ppEnabledExtensionNames = needs_portability ? &portability : nullptr;
    check(vkCreateDevice(physical_device_, &device_info, nullptr, &device_), "Create device");
    vkGetDeviceQueue(device_, queue_family_, 0, &queue_);
    VkCommandPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_info.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    pool_info.queueFamilyIndex = queue_family_;
    check(vkCreateCommandPool(device_, &pool_info, nullptr, &pool_), "Create command pool");
}

uint32_t Context::memory_type(uint32_t bits, VkMemoryPropertyFlags flags) const
{
    VkPhysicalDeviceMemoryProperties properties{};
    vkGetPhysicalDeviceMemoryProperties(physical_device_, &properties);
    for (uint32_t i = 0; i < properties.memoryTypeCount; ++i)
        if ((bits & (1U << i)) != 0 && (properties.memoryTypes[i].propertyFlags & flags) == flags)
            return i;
    throw std::runtime_error("No compatible memory type for requested buffer properties");
}

void Context::submit_and_wait(const std::function<void(VkCommandBuffer)>& record) const
{
    VkCommandBufferAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocation.commandPool = pool_;
    allocation.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocation.commandBufferCount = 1;
    VkCommandBuffer command = VK_NULL_HANDLE;
    check(vkAllocateCommandBuffers(device_, &allocation, &command), "Allocate command buffer");
    VkFence fence = VK_NULL_HANDLE;
    bool submitted = false;
    try {
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(command, &begin), "Begin command buffer");
        record(command);
        check(vkEndCommandBuffer(command), "End command buffer");
        VkFenceCreateInfo fence_info{};
        fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        check(vkCreateFence(device_, &fence_info, nullptr, &fence), "Create fence");
        VkSubmitInfo submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &command;
        check(vkQueueSubmit(queue_, 1, &submit, fence), "Submit copy");
        submitted = true;
        check(vkWaitForFences(device_, 1, &fence, VK_TRUE, UINT64_MAX), "Wait for fence");
    } catch (...) {
        if (submitted)
            (void)vkDeviceWaitIdle(device_);
        if (fence != VK_NULL_HANDLE)
            vkDestroyFence(device_, fence, nullptr);
        vkFreeCommandBuffers(device_, pool_, 1, &command);
        throw;
    }
    vkDestroyFence(device_, fence, nullptr);
    vkFreeCommandBuffers(device_, pool_, 1, &command);
}

void Context::cleanup() noexcept
{
    if (device_ != VK_NULL_HANDLE) {
        (void)vkDeviceWaitIdle(device_);
        if (pool_ != VK_NULL_HANDLE)
            vkDestroyCommandPool(device_, pool_, nullptr);
        vkDestroyDevice(device_, nullptr);
    }
    if (instance_ != VK_NULL_HANDLE)
        vkDestroyInstance(instance_, nullptr);
}

Context::~Context() { cleanup(); }

} // namespace kk101
