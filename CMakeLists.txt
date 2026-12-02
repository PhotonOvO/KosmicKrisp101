cmake_minimum_required(VERSION 3.24)
project(KosmicKrisp101 LANGUAGES CXX)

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

foreach(target sample_framework kk101)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
