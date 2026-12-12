cmake_minimum_required(VERSION 3.16)
project(ImmersiveSSA VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# macOS: one universal bundle (Apple Silicon + Intel). 11.0 is the floor for
# arm64, and every DAW that matters today is on Ventura or newer anyway.
if(APPLE)
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
    endif()
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures" FORCE)
    endif()
endif()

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
