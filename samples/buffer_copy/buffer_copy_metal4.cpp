#include "framework/metal4/context.hpp"
#include "samples/buffer_copy/copy_data.hpp"
#include "samples/sample.hpp"

#include <stdexcept>

namespace kk101 {

void run_buffer_copy_metal4(MetalContext& context)
{
    constexpr auto byte_count = buffer_copy::byte_count;
    auto* device = context.device();
    auto source = NS::TransferPtr(device->newBuffer(byte_count, MTL::ResourceStorageModeShared));
    auto destination = NS::TransferPtr(device->newBuffer(byte_count, MTL::ResourceStorageModeShared));
    if (!source || !destination || !source->contents() || !destination->contents())
        throw std::runtime_error("Cannot allocate shared Metal buffers");
    buffer_copy::initialize({static_cast<std::byte*>(source->contents()), byte_count},
                            {static_cast<std::byte*>(destination->contents()), byte_count});

    auto descriptor = NS::TransferPtr(MTL::ResidencySetDescriptor::alloc()->init());
    if (!descriptor)
        throw std::runtime_error("Cannot create residency descriptor");
    descriptor->setInitialCapacity(2);
    NS::Error* error = nullptr;
    auto residency = NS::TransferPtr(device->newResidencySet(descriptor.get(), &error));
    if (!residency)
        throw std::runtime_error("Cannot create Metal residency set");
    residency->addAllocation(source.get());
    residency->addAllocation(destination.get());
    residency->commit();

    // Metal 4 does not retain resources: these owners and residency stay alive
    // until submit_and_wait observes completion, even on a GPU error.
    context.submit_and_wait(residency.get(), [&](MTL4::CommandBuffer* command) {
        auto* encoder = command->computeCommandEncoder(); // Autoreleased; pool owns it.
        if (encoder == nullptr)
            throw std::runtime_error("Cannot create Metal 4 compute encoder");
        encoder->copyFromBuffer(source.get(), 0, destination.get(), 0, byte_count);
        encoder->endEncoding();
    });

    // Shared storage: CPU reads only after GPU completion, with no managed-memory blit.
    buffer_copy::verify({static_cast<const std::byte*>(destination->contents()), byte_count});
}

} // namespace kk101
