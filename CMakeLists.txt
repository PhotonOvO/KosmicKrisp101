cmake_minimum_required(VERSION 3.24)
project(KosmicKrisp101 LANGUAGES CXX)

option(KK101_ENABLE_METAL4 "Build the Metal 4 comparison backend (macOS only)" ${APPLE})
if(KK101_ENABLE_METAL4 AND NOT APPLE)
    message(FATAL_ERROR "Metal 4 requires macOS; disable KK101_ENABLE_METAL4 on this platform")
endif()

find_package(Vulkan REQUIRED)

add_library(sample_framework STATIC
    framework/context.cpp
    framework/buffer.cpp
)
target_include_directories(sample_framework PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(sample_framework PUBLIC Vulkan::Vulkan)
target_compile_features(sample_framework PUBLIC cxx_std_20)
set_target_properties(sample_framework PROPERTIES CXX_EXTENSIONS OFF)

add_executable(kk101
    app/main.cpp
    samples/registry.cpp
    samples/buffer_copy/buffer_copy.cpp
)
target_link_libraries(kk101 PRIVATE sample_framework)
set_target_properties(kk101 PROPERTIES CXX_EXTENSIONS OFF)

set(kk101_targets sample_framework kk101)
if(KK101_ENABLE_METAL4)
    include(cmake/MetalCpp.cmake)
    add_library(metal4_framework STATIC
        framework/metal4/context.cpp
        framework/metal4/implementation.cpp
    )
    target_include_directories(metal4_framework PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(metal4_framework PUBLIC metal_cpp)
    target_compile_features(metal4_framework PUBLIC cxx_std_20)
    set_target_properties(metal4_framework PROPERTIES CXX_EXTENSIONS OFF)
    target_sources(kk101 PRIVATE samples/buffer_copy/buffer_copy_metal4.cpp)
    target_link_libraries(kk101 PRIVATE metal4_framework)
    target_compile_definitions(kk101 PRIVATE KK101_HAS_METAL4=1)
    list(APPEND kk101_targets metal4_framework)
endif()

foreach(target IN LISTS kk101_targets)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
