cmake_minimum_required(VERSION 3.16)
project(ImmersiveSSA VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable warnings
if(MSVC)
    add_compile_options(/W4 /WX- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# DSP Core library (header-only + compiled sources, zero external dependencies)
add_subdirectory(dsp)

# Tests
enable_testing()
add_subdirectory(tests)

# JUCE Plugin (Phase 2)
add_subdirectory(plugin)
