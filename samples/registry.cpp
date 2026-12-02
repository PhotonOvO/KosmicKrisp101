#include "samples/sample.hpp"

#include <array>

namespace kk101 {

std::span<const Sample> samples()
{
    static constexpr std::array entries{
        Sample{"buffer_copy", "Copy 1024 uint32 values on the GPU and verify readback", run_buffer_copy,
#ifdef KK101_HAS_METAL4
            run_buffer_copy_metal4
#else
            nullptr
#endif
        },
    };
    return entries;
}

} // namespace kk101
