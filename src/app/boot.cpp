#include "app/app.hpp"

#include "core/config.hpp"
#include "render/camera.hpp"
#include "sys/assets.hpp"
#include "ui/debug_scenes.hpp"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <cstdio>
#include <string>

namespace uw {

bool App::boot(int argc, char** argv) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    save_dir = pref_dir();
    load_settings(save_dir, settings);
    load_slots(save_dir, slots);

    const SDL_WindowFlags wflags =
        SDL_WINDOW_RESIZABLE | (settings.fullscreen ? SDL_WINDOW_FULLSCREEN : 0U);
    if (!SDL_CreateWindowAndRenderer("Unwritten", kWindowWidth, kWindowHeight, wflags, &window,
                                     &renderer)) {
        std::fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n", SDL_GetError());
        SDL_Quit();
        return false;
    }
    SDL_SetRenderVSync(renderer, settings.vsync ? 1 : 0);
    SDL_SetDefaultTextureScaleMode(renderer, SDL_SCALEMODE_NEAREST);

    world_target = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                     kLogicalWidth, kLogicalHeight);
    if (world_target != nullptr) {
        SDL_SetTextureBlendMode(world_target, SDL_BLENDMODE_NONE);
        SDL_SetTextureScaleMode(world_target, SDL_SCALEMODE_LINEAR);
    }

    if (!load_floor("assets/floors/floor-01.txt", floor)) {
        std::fprintf(stderr, "could not load assets/floors/floor-01.txt: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }

    if (!atlas.load(renderer)) {
        atlas.destroy();
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    {
        const std::string cpath = asset_path("assets/art/common/ui/cursor.png");
        SDL_Surface* csurf = SDL_LoadPNG(cpath.c_str());
        if (csurf != nullptr) {
            custom_cursor = SDL_CreateColorCursor(csurf, 3, 3);
            SDL_DestroySurface(csurf);
            if (custom_cursor != nullptr) {
                SDL_SetCursor(custom_cursor);
            }
        }
    }
    SDL_ShowCursor();

    hero.spawn(floor);
    thralls = spawn_thralls(floor);
    audio.init();
    audio.set_volume(settings.master_volume, settings.sfx_volume);
    gamepad.init();
    apply_screen_arg(argc, argv, menu, settings, progress, hero, thralls, skull_wisps,
                     freeze_combat_preview, shot_path);

    video_driver = SDL_GetCurrentVideoDriver();
    perf_freq = static_cast<double>(SDL_GetPerformanceFrequency());
    prev_counter = SDL_GetPerformanceCounter();
    snap_camera();
    prev_screen = menu.screen;
    return true;
}

void App::shutdown() {
    if (custom_cursor != nullptr) {
        SDL_DestroyCursor(custom_cursor);
    }
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    gamepad.destroy();
    audio.destroy();
    atlas.destroy();
    if (world_target != nullptr) {
        SDL_DestroyTexture(world_target);
        world_target = nullptr;
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

} // namespace uw
