#pragma once

#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>

#include <functional>

namespace kk101 {

// Owns Metal objects through completion. No Vulkan instance/device is created.
class MetalContext final {
public:
    MetalContext();
    MetalContext(const MetalContext&) = delete;
    MetalContext& operator=(const MetalContext&) = delete;

    [[nodiscard]] MTL::Device* device() const { return device_.get(); }
    void submit_and_wait(MTL::ResidencySet* residency,
                         const std::function<void(MTL4::CommandBuffer*)>& record) const;

private:
    // Declared first so the pool drains after all owned Metal objects are released.
    NS::SharedPtr<NS::AutoreleasePool> pool_;
    NS::SharedPtr<MTL::Device> device_;
    NS::SharedPtr<MTL4::CommandQueue> queue_;
};

} // namespace kk101
