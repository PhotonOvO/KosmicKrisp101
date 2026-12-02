#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>

namespace kk101::buffer_copy {

inline constexpr std::size_t element_count = 1024;
inline constexpr std::size_t byte_count = element_count * sizeof(std::uint32_t);

inline auto make_data()
{
    std::array<std::uint32_t, element_count> data{};
    for (std::size_t i = 0; i < data.size(); ++i)
        data[i] = static_cast<std::uint32_t>(i) * 17U + 3U;
    return data;
}

inline void initialize(std::span<std::byte> source, std::span<std::byte> destination)
{
    if (source.size() != byte_count || destination.size() != byte_count)
        throw std::runtime_error("Unexpected buffer copy allocation size");
    const auto data = make_data();
    const auto bytes = std::as_bytes(std::span{data});
    std::memcpy(source.data(), bytes.data(), byte_count);
    for (std::size_t i = 0; i < byte_count; ++i)
        destination[i] = bytes[i] ^ std::byte{0xff};
}

inline void verify(std::span<const std::byte> bytes)
{
    if (bytes.size() != byte_count)
        throw std::runtime_error("Unexpected buffer copy readback size");
    const auto expected = make_data();
    std::array<std::uint32_t, element_count> actual{};
    std::memcpy(actual.data(), bytes.data(), byte_count);
    for (std::size_t i = 0; i < expected.size(); ++i)
        if (actual[i] != expected[i])
            throw std::runtime_error("Readback mismatch at element " + std::to_string(i));
    std::cout << "Copied " << byte_count << " bytes (" << element_count << " uint32 values)\n"
              << "First values: " << actual[0] << ", " << actual[1] << ", " << actual[2] << "\n"
              << "PASS: every element matches\n";
}

} // namespace kk101::buffer_copy
