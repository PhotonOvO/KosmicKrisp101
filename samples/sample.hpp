#pragma once

#include "framework/context.hpp"

#include <span>
#include <string_view>

namespace kk101 {

class MetalContext;

struct Sample {
    std::string_view name;
    std::string_view description;
    void (*run)(Context&);
    void (*run_metal4)(MetalContext&) = nullptr;
};

[[nodiscard]] std::span<const Sample> samples();
void run_buffer_copy(Context& context);
void run_buffer_copy_metal4(MetalContext& context);

} // namespace kk101
