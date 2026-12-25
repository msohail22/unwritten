#pragma once

#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"
#include "game/thrall.hpp"
#include "render/atlas.hpp"
#include "render/lighting.hpp"
#include "render/world.hpp"
#include "sys/audio.hpp"
#include "sys/gamepad.hpp"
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
    SDL_Texture* world_target = nullptr;
    SDL_Cursor* custom_cursor = nullptr;
    Floor floor{};
    Atlas atlas{};
    Hero hero{};
    std::vector<Thrall> thralls;
    Audio audio{};
    Gamepad gamepad{};
    Progress progress{};
    vim::Parser parser{kAbilityBase};
    Lighting lighting{};
    std::vector<Sprite> sprites;
    std::vector<CoinBurst> bursts;
    std::vector<SkullWisp> skull_wisps;
    std::vector<SolidPoint> solid_enemies;
    MenuState menu{};
    bool freeze_combat_preview = false;
    const char* video_driver = nullptr;
    double perf_freq = 0.0;
    std::uint64_t prev_counter = 0;
    double accumulator = 0.0;
    double frame_ms = 0.0;
    float clock = 0.0f;
    float world_clock = 0.0f;
    float cam_x = 0.0f;
    float cam_y = 0.0f;
    float prev_cam_x = 0.0f;
    float prev_cam_y = 0.0f;
    Screen prev_screen = Screen::Splash;
    float mouse_x = -100.0f;
    float mouse_y = -100.0f;
    std::string shot_path;
    bool running = true;

    bool boot(int argc, char** argv);
    void run();
    void shutdown();

    void advance_timers(float dt);
    void handle_events();
    bool handle_mouse(const SDL_Event& event);
    bool handle_gamepad_event(const SDL_Event& event);
    void handle_menu_nav(int dx, int dy, bool confirm, bool cancel, int tab_delta, bool start_btn);
    void handle_key(const SDL_Event& event);
    void handle_play_key(const SDL_Event& event);
    void handle_play_gamepad_button(SDL_GamepadButton button);
    void step_hero_direct(int dx, int dy);
    void trigger_hero_attack();
    void trigger_hero_heal();
    void sync_control_mode_change();
    void snap_camera();
    void update();
    void render();
};

} // namespace uw
