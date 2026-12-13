cmake_minimum_required(VERSION 3.28)

project(unwritten
    VERSION 0.1.0
    DESCRIPTION "A dark-fantasy game that teaches Vim motions through play"
    LANGUAGES C CXX
)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BUILD_SHARED_LIBS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

option(UNWRITTEN_PROFILE "Build with the Tracy profiler switched on" OFF)

include(FetchContent)
set(SDL_SHARED        OFF CACHE BOOL "" FORCE)
set(SDL_STATIC        ON  CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY  OFF CACHE BOOL "" FORCE)
set(SDL_TESTS         OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES      OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL       OFF CACHE BOOL "" FORCE)
set(SDL_WAYLAND       ON  CACHE BOOL "" FORCE)
set(SDL_X11           ON  CACHE BOOL "" FORCE)

FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.4.22
    GIT_SHALLOW    TRUE
)
set(BOX2D_SAMPLES     OFF CACHE BOOL "" FORCE)
set(BOX2D_BENCHMARKS   OFF CACHE BOOL "" FORCE)
set(BOX2D_DOCS        OFF CACHE BOOL "" FORCE)
set(BOX2D_UNIT_TESTS  OFF CACHE BOOL "" FORCE)
set(BOX2D_VALIDATE    OFF CACHE BOOL "" FORCE)

FetchContent_Declare(box2d
    GIT_REPOSITORY https://github.com/erincatto/box2d.git
    GIT_TAG        v3.2.0
    GIT_SHALLOW    TRUE
)
set(TRACY_ENABLE ${UNWRITTEN_PROFILE} CACHE BOOL "" FORCE)
set(TRACY_ON_DEMAND ON CACHE BOOL "" FORCE)

FetchContent_Declare(tracy
    GIT_REPOSITORY https://github.com/wolfpld/tracy.git
    GIT_TAG        v0.15.0
    GIT_SHALLOW    TRUE
)
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.93.1
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(SDL3 box2d tracy)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)
target_include_directories(imgui SYSTEM PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC SDL3::SDL3-static)
add_library(imgui::imgui ALIAS imgui)
add_executable(unwritten
    src/main.cpp
)

target_compile_options(unwritten PRIVATE
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)

target_link_libraries(unwritten PRIVATE
    SDL3::SDL3-static
    box2d
    imgui::imgui
    Tracy::TracyClient
)
