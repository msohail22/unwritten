cmake_minimum_required(VERSION 3.28)
project(unwritten VERSION 0.1.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BUILD_SHARED_LIBS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

if(MSVC)
    set(UNWRITTEN_WARNINGS /W4 /WX /permissive-)
else()
    set(UNWRITTEN_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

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
FetchContent_Declare(SDL3  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git  GIT_TAG release-3.4.22 GIT_SHALLOW TRUE EXCLUDE_FROM_ALL)
FetchContent_Declare(box2d GIT_REPOSITORY https://github.com/erincatto/box2d.git GIT_TAG v3.2.0         GIT_SHALLOW TRUE EXCLUDE_FROM_ALL)
FetchContent_Declare(tracy GIT_REPOSITORY https://github.com/wolfpld/tracy.git   GIT_TAG v0.15.0        GIT_SHALLOW TRUE EXCLUDE_FROM_ALL)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git   GIT_TAG v1.93.1        GIT_SHALLOW TRUE EXCLUDE_FROM_ALL)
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

add_library(unwritten_core STATIC
    src/vim_parser.cpp
    src/core/floor.cpp
)
target_include_directories(unwritten_core PUBLIC src)
target_compile_options(unwritten_core PRIVATE ${UNWRITTEN_WARNINGS})

add_library(unwritten_game STATIC
    src/toggles.cpp
    src/game/thrall.cpp
    src/render/atlas.cpp
    src/render/camera.cpp
    src/render/death_bolts.cpp
    src/render/death_fx.cpp
    src/render/lighting.cpp
    src/render/terrain.cpp
    src/render/text.cpp
    src/render/world.cpp
    src/render/world_lights.cpp
    src/render/world_passes.cpp
    src/render/world_props.cpp
    src/render/world_walls.cpp
    src/sys/assets.cpp
    src/sys/gamepad.cpp
    src/sys/input.cpp
    src/sys/save.cpp
    src/ui/hud.cpp
    src/ui/hud_overlays.cpp
    src/ui/hud_skull.cpp
    src/ui/debug_scenes.cpp
    src/ui/menu.cpp
    src/ui/menu_flow.cpp
    src/ui/menu_intro.cpp
    src/ui/menu_slots.cpp
    src/ui/panel.cpp
)
target_compile_options(unwritten_game PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(unwritten_game PUBLIC unwritten_core SDL3::SDL3-static imgui)

add_executable(unwritten WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/app/boot.cpp
    src/app/events.cpp
    src/app/events_menu.cpp
    src/app/events_play.cpp
    src/app/render.cpp
    src/app/run.cpp
    src/app/timers.cpp
    src/app/update.cpp
)
target_compile_options(unwritten PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(unwritten PRIVATE unwritten_game box2d Tracy::TracyClient)

add_executable(vim_parser_tests tests/vim_parser_test.cpp)
target_compile_options(vim_parser_tests PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(vim_parser_tests PRIVATE unwritten_core)

add_executable(floor_tests tests/floor_test.cpp)
target_compile_options(floor_tests PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(floor_tests PRIVATE unwritten_core)

add_executable(controls_tests tests/controls_test.cpp)
target_compile_options(controls_tests PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(controls_tests PRIVATE unwritten_core)

add_executable(hero_tests tests/hero_test.cpp)
target_compile_options(hero_tests PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(hero_tests PRIVATE unwritten_core)

add_executable(hero_death_tests tests/hero_death_test.cpp)
target_compile_options(hero_death_tests PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(hero_death_tests PRIVATE unwritten_core)

add_executable(skull_crucible_tests tests/skull_crucible_test.cpp)
target_compile_options(skull_crucible_tests PRIVATE ${UNWRITTEN_WARNINGS})
target_link_libraries(skull_crucible_tests PRIVATE unwritten_core)

foreach(target IN ITEMS vim_parser_tests floor_tests controls_tests hero_tests hero_death_tests skull_crucible_tests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -UNDEBUG)
    endif()
endforeach()

enable_testing()
add_test(NAME vim_parser COMMAND vim_parser_tests)
add_test(NAME floor COMMAND floor_tests)
add_test(NAME controls COMMAND controls_tests)
add_test(NAME hero COMMAND hero_tests)
add_test(NAME hero_death COMMAND hero_death_tests)
add_test(NAME skull_crucible COMMAND skull_crucible_tests)

if(APPLE)
    set_target_properties(unwritten PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "Unwritten"
        MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.msohail22.unwritten"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    )
    set(UNWRITTEN_DATA_DEST "unwritten.app/Contents/Resources")
    install(TARGETS unwritten BUNDLE DESTINATION ".")
else()
    set(UNWRITTEN_DATA_DEST "share/unwritten")
    install(TARGETS unwritten RUNTIME DESTINATION bin)
endif()

install(DIRECTORY assets DESTINATION "${UNWRITTEN_DATA_DEST}"
    PATTERN "raw" EXCLUDE
    PATTERN "unused" EXCLUDE
    PATTERN "README.md" EXCLUDE
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    install(FILES packaging/unwritten.desktop DESTINATION share/applications)
    install(FILES packaging/unwritten.png DESTINATION share/icons/hicolor/256x256/apps)
endif()

set(CPACK_PACKAGE_NAME "unwritten")
set(CPACK_PACKAGE_VENDOR "Mohammed Sohail")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A dark-fantasy game that teaches Vim motions")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/msohail22/unwritten")
set(CPACK_PACKAGE_FILE_NAME "unwritten-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Unwritten")
set(CPACK_STRIP_FILES ON)
set(CPACK_VERBATIM_VARIABLES ON)

set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Mohammed Sohail")
set(CPACK_DEBIAN_PACKAGE_SECTION "games")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)

set(CPACK_RPM_PACKAGE_LICENSE "MIT")
set(CPACK_RPM_PACKAGE_GROUP "Amusements/Games")
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    "/usr/share/applications"
    "/usr/share/icons"
    "/usr/share/icons/hicolor"
    "/usr/share/icons/hicolor/256x256"
    "/usr/share/icons/hicolor/256x256/apps"
)

set(CPACK_NSIS_PACKAGE_NAME "Unwritten")
set(CPACK_NSIS_DISPLAY_NAME "Unwritten")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)

set(CPACK_DMG_VOLUME_NAME "Unwritten")

include(CPack)
