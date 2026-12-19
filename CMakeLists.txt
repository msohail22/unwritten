cmake_minimum_required(VERSION 3.28)
project(unwritten VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BUILD_SHARED_LIBS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

set(UNWRITTEN_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)

option(UNWRITTEN_PROFILE "Build with the Tracy profiler switched on" OFF)
set(TRACY_ENABLE ${UNWRITTEN_PROFILE} CACHE BOOL "" FORCE)

foreach(opt IN ITEMS SDL_SHARED SDL_TEST_LIBRARY SDL_TESTS SDL_EXAMPLES SDL_INSTALL
    BOX2D_SAMPLES BOX2D_BENCHMARKS BOX2D_DOCS BOX2D_UNIT_TESTS BOX2D_VALIDATE)
    set(${opt} OFF CACHE BOOL "" FORCE)
endforeach()
foreach(opt IN ITEMS SDL_STATIC SDL_WAYLAND SDL_X11 TRACY_ON_DEMAND)
    set(${opt} ON CACHE BOOL "" FORCE)
endforeach()

include(FetchContent)
FetchContent_Declare(SDL3  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git  GIT_TAG release-3.4.22 GIT_SHALLOW TRUE)
FetchContent_Declare(box2d GIT_REPOSITORY https://github.com/erincatto/box2d.git GIT_TAG v3.2.0         GIT_SHALLOW TRUE)
FetchContent_Declare(tracy GIT_REPOSITORY https://github.com/wolfpld/tracy.git   GIT_TAG v0.15.0        GIT_SHALLOW TRUE)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git   GIT_TAG v1.93.1        GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(SDL3 box2d tracy imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3-static)

add_library(vim_parser STATIC src/vim_parser.cpp)
target_include_directories(vim_parser PUBLIC src)
target_compile_options(vim_parser PRIVATE ${UNWRITTEN_WARNINGS})

add_executable(unwritten src/main.cpp)
target_compile_options(unwritten PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(unwritten PRIVATE vim_parser SDL3::SDL3-static box2d imgui Tracy::TracyClient)

add_executable(vim_parser_tests tests/vim_parser_test.cpp)
target_compile_options(vim_parser_tests PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(vim_parser_tests PRIVATE vim_parser)

enable_testing()
add_test(NAME vim_parser COMMAND vim_parser_tests)
