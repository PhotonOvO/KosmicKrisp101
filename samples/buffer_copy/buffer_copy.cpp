#include "framework/buffer.hpp"
#include "samples/sample.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace kk101 {

void run_buffer_copy(Context& context)
{
    constexpr std::size_t element_count = 1024;
    constexpr VkDeviceSize byte_count = element_count * sizeof(uint32_t);
    std::array<uint32_t, element_count> expected{};
    for (std::size_t i = 0; i < expected.size(); ++i)
        expected[i] = static_cast<uint32_t>(i) * 17U + 3U;

    HostBuffer source(context, byte_count, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    HostBuffer destination(context, byte_count, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    const auto expected_bytes = std::as_bytes(std::span{expected});
    std::ranges::copy(expected_bytes, source.bytes().begin());
    // Every destination byte starts different from its expected value.
    for (std::size_t i = 0; i < expected_bytes.size(); ++i)
        destination.bytes()[i] = expected_bytes[i] ^ std::byte{0xff};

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

    std::array<uint32_t, element_count> actual{};
    std::memcpy(actual.data(), destination.bytes().data(), static_cast<std::size_t>(byte_count));
    for (std::size_t i = 0; i < expected.size(); ++i)
        if (actual[i] != expected[i])
            throw std::runtime_error("Readback mismatch at element " + std::to_string(i));
    std::cout << "Copied " << byte_count << " bytes (" << element_count << " uint32 values)\n"
              << "First values: " << actual[0] << ", " << actual[1] << ", " << actual[2] << "\n"
              << "PASS: every element matches\n";
}

} // namespace kk101
