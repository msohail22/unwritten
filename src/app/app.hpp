#pragma once

#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"
#include "game/thrall.hpp"
#include "render/atlas.hpp"
#include "render/lighting.hpp"
#include "render/world.hpp"
#include "sys/audio.hpp"
#include "sys/save.hpp"
#include "ui/screen_state.hpp"
#include "vim_parser.hpp"

#include <SDL3/SDL.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace uw {

struct App {
    std::filesystem::path save_dir;
    Settings settings{};
    std::array<SaveSlot, kSaveSlotCount> slots{};
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Cursor* custom_cursor = nullptr;
    Floor floor{};
    Atlas atlas{};
    Hero hero{};
    std::vector<Thrall> thralls;
    Audio audio{};
    Progress progress{};
    vim::Parser parser{kAbilityBase};
    Lighting lighting{};
    std::vector<Sprite> sprites;
    std::vector<CoinBurst> bursts;
    MenuState menu{};
    bool freeze_combat_preview = false;
    const char* video_driver = nullptr;
    double perf_freq = 0.0;
    std::uint64_t prev_counter = 0;
    double accumulator = 0.0;
    double frame_ms = 0.0;
    float clock = 0.0f;
    float cam_x = 0.0f;
    float cam_y = 0.0f;
    Screen prev_screen = Screen::Splash;
    float mouse_x = -100.0f;
    float mouse_y = -100.0f;
    bool running = true;

    bool boot(int argc, char** argv);
    void run();
    void shutdown();

    void advance_timers(float dt);
    void handle_events();
    bool handle_mouse(const SDL_Event& event);
    void handle_key(const SDL_Event& event);
    void handle_play_key(const SDL_Event& event);
    void update();
    void render();
};

} // namespace uw
