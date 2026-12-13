cmake_minimum_required(VERSION 3.28)

project(unwritten
    VERSION 0.1.0
    DESCRIPTION "A dark-fantasy game that teaches Vim motions through play"
    LANGUAGES CXX
)

# C++20, the real thing. No compiler-specific extensions, so the code stays
# portable to Windows and macOS later.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Write compile_commands.json so clangd and clang-tidy know how each file is
# built. Without it the editor cannot resolve includes.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

add_executable(unwritten
    src/main.cpp
)

target_compile_options(unwritten PRIVATE
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)
