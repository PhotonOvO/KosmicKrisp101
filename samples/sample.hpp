#pragma once

#include "framework/context.hpp"

#include <span>
#include <string_view>

namespace kk101 {

struct Sample {
    std::string_view name;
    std::string_view description;
    void (*run)(Context&);
};

[[nodiscard]] std::span<const Sample> samples();
void run_buffer_copy(Context& context);

} // namespace kk101
