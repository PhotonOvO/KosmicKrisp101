# Apple metal-cpp, macOS 26 release. A local checkout avoids configure-time downloads.
set(METAL_CPP_ROOT "" CACHE PATH "Directory containing metal-cpp Foundation/ and Metal/ headers")
if(NOT METAL_CPP_ROOT)
    include(FetchContent)
    FetchContent_Declare(metal_cpp_headers
        GIT_REPOSITORY https://github.com/apple/metal-cpp.git
        GIT_TAG f567ed836e4cbb85788c42115a2682bbe68097ee
    )
    FetchContent_MakeAvailable(metal_cpp_headers)
    set(METAL_CPP_ROOT "${metal_cpp_headers_SOURCE_DIR}")
endif()
if(NOT EXISTS "${METAL_CPP_ROOT}/Metal/MTL4CommandQueue.hpp")
    message(FATAL_ERROR "METAL_CPP_ROOT must point to metal-cpp with Metal 4 headers (macOS 26+)")
endif()

add_library(metal_cpp INTERFACE)
target_include_directories(metal_cpp SYSTEM INTERFACE "${METAL_CPP_ROOT}")
# metal-cpp's std::function callback wrappers use Clang Blocks even in .cpp files.
target_compile_options(metal_cpp INTERFACE -fblocks)
target_link_libraries(metal_cpp INTERFACE "-framework Foundation" "-framework Metal" "-framework QuartzCore")
