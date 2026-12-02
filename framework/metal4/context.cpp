#include "framework/metal4/context.hpp"

#include <condition_variable>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>

namespace kk101 {

MetalContext::MetalContext()
    : pool_(NS::TransferPtr(NS::AutoreleasePool::alloc()->init())),
      device_(NS::TransferPtr(MTL::CreateSystemDefaultDevice()))
{
    if (!device_ || !device_->supportsFamily(MTL::GPUFamilyMetal4))
        throw std::runtime_error("Metal 4 is unavailable; use a supported Mac with macOS 26+");
    queue_ = NS::TransferPtr(device_->newMTL4CommandQueue());
    if (!queue_)
        throw std::runtime_error("Cannot create Metal 4 command queue");
    std::cout << "Device: " << device_->name()->utf8String() << '\n';
}

void MetalContext::submit_and_wait(MTL::ResidencySet* residency,
    const std::function<void(MTL4::CommandBuffer*)>& record) const
{
    // Bound temporary encoder lifetime to one submission, also for future loops.
    auto submission_pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
    // Each submission owns its allocator until GPU completion; never reset early.
    auto allocator = NS::TransferPtr(device_->newCommandAllocator());
    auto command = NS::TransferPtr(device_->newCommandBuffer());
    auto options = NS::TransferPtr(MTL4::CommitOptions::alloc()->init());
    if (!allocator || !command || !options || residency == nullptr)
        throw std::runtime_error("Cannot prepare Metal 4 submission");

    command->beginCommandBuffer(allocator.get());
    command->useResidencySet(residency);
    record(command.get());
    command->endCommandBuffer();

    struct Completion {
        std::mutex mutex;
        std::condition_variable changed;
        bool done = false;
        bool failed = false;
        NS::Integer error_code = 0;
    };
    auto completion = std::make_shared<Completion>();
    // Feedback is delivered after workload completion, including failed work.
    // Unlike polling a success-only event, this also reports GPU execution errors.
    options->addFeedbackHandler(MTL4::CommitFeedbackHandlerFunction{
        [completion](MTL4::CommitFeedback* feedback) {
            std::lock_guard lock(completion->mutex);
            if (auto* error = feedback->error()) {
                completion->failed = true;
                completion->error_code = error->code();
            }
            completion->done = true;
            completion->changed.notify_one();
        }});
    const MTL4::CommandBuffer* commands[] = {command.get()};
    queue_->commit(commands, 1, options.get());
    std::unique_lock lock(completion->mutex);
    completion->changed.wait(lock, [&] { return completion->done; });
    if (completion->failed)
        throw std::runtime_error("Metal 4 GPU submission failed, error " + std::to_string(completion->error_code));
}

} // namespace kk101
