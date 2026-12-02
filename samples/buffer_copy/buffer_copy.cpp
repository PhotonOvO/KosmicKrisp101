#include "framework/buffer.hpp"
#include "samples/sample.hpp"
#include "samples/buffer_copy/copy_data.hpp"

namespace kk101 {

void run_buffer_copy(Context& context)
{
    constexpr VkDeviceSize byte_count = buffer_copy::byte_count;

    HostBuffer source(context, byte_count, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    HostBuffer destination(context, byte_count, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    buffer_copy::initialize(source.bytes(), destination.bytes());

    context.submit_and_wait([&](VkCommandBuffer command) {
        // Submission makes prior coherent host writes available to the device.
        const VkBufferCopy region{0, 0, byte_count};
        vkCmdCopyBuffer(command, source.handle(), destination.handle(), 1, &region);

        // Make transfer writes visible to CPU reads. Coherent memory removes the
        // need for invalidate, but does not remove the barrier or completion wait.
        VkBufferMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.buffer = destination.handle();
        barrier.size = byte_count;
        vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_PIPELINE_STAGE_HOST_BIT, 0, 0, nullptr, 1, &barrier, 0, nullptr);
    });

    buffer_copy::verify(destination.bytes());
}

} // namespace kk101
