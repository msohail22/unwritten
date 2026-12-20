#include "core/config.hpp"
#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"
#include "game/thrall.hpp"
#include "render/atlas.hpp"
#include "render/camera.hpp"
#include "render/lighting.hpp"
#include "render/world.hpp"
#include "sys/assets.hpp"
#include "sys/audio.hpp"
#include "sys/input.hpp"
#include "sys/save.hpp"
#include "toggles.hpp"
#include "ui/debug_scenes.hpp"
#include "ui/hud.hpp"
#include "ui/menu.hpp"
#include "ui/panel.hpp"
#include "ui/screen_state.hpp"
#include "vim_parser.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <tracy/Tracy.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

using namespace uw;

int main(int argc, char** argv) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    const std::filesystem::path save_dir = pref_dir();
    Settings settings{};
    load_settings(save_dir, settings);
    std::array<SaveSlot, kSaveSlotCount> slots{};
    load_slots(save_dir, slots);

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    const SDL_WindowFlags wflags =
        SDL_WINDOW_RESIZABLE | (settings.fullscreen ? SDL_WINDOW_FULLSCREEN : 0U);
    if (!SDL_CreateWindowAndRenderer("Unwritten", kWindowWidth, kWindowHeight, wflags, &window,
                                     &renderer)) {
        std::fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(renderer, settings.vsync ? 1 : 0);
    SDL_SetDefaultTextureScaleMode(renderer, SDL_SCALEMODE_NEAREST);

    Floor floor{};
    if (!load_floor("assets/floors/floor-01.txt", floor)) {
        std::fprintf(stderr, "could not load assets/floors/floor-01.txt: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    Atlas atlas{};
    if (!atlas.load(renderer)) {
        atlas.destroy();
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    SDL_Cursor* custom_cursor = nullptr;
    {
        const std::string cpath = asset_path("assets/art/ui/cursor.png");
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

    Hero hero{};
    hero.spawn(floor);
    std::vector<Thrall> thralls = spawn_thralls(floor);
    Audio audio{};
    audio.init();
    audio.set_volume(settings.master_volume, settings.sfx_volume);
    Progress progress{};
    vim::Parser parser(kAbilityBase);
    Lighting lighting{};
    std::vector<Sprite> sprites;
    std::vector<CoinBurst> bursts;
    MenuState menu{};
    bool freeze_combat_preview = false;

    apply_screen_arg(argc, argv, menu, progress, hero, thralls, freeze_combat_preview);

    const char* video_driver = SDL_GetCurrentVideoDriver();
    const double perf_freq = static_cast<double>(SDL_GetPerformanceFrequency());
    std::uint64_t prev_counter = SDL_GetPerformanceCounter();
    double accumulator = 0.0;
    double frame_ms = 0.0;
    float clock = 0.0f;
    float cam_x = target_cam_x(floor, hero);
    float cam_y = target_cam_y(floor, hero);
    Screen prev_screen = menu.screen;
    float mouse_x = -100.0f;
    float mouse_y = -100.0f;
    bool running = true;

    while (running) {
        const std::uint64_t frame_start = SDL_GetPerformanceCounter();
        const double raw_dt = static_cast<double>(frame_start - prev_counter) / perf_freq;
        prev_counter = frame_start;
        frame_ms = raw_dt * 1000.0;
        const float clamped_dt = static_cast<float>(std::min(raw_dt, kMaxFrameDeltaSeconds));
        accumulator += std::min(raw_dt, kMaxFrameDeltaSeconds);
        clock += clamped_dt;

        if (menu.screen == Screen::Splash) {
            menu.splash_t += clamped_dt;
            if (menu.splash_exiting) {
                menu.splash_exit_t += clamped_dt;
                if (menu.splash_exit_t >= kSplashFadeOut) {
                    menu.splash_exiting = false;
                    menu.splash_exit_t = 0.0f;
                    menu.screen = Screen::Title;
                }
            }
        }
        if (menu.screen == Screen::Intro) {
            menu.intro_t += clamped_dt;
            if (menu.intro_exiting) {
                menu.intro_exit_t += clamped_dt;
                if (menu.intro_exit_t >= kIntroFadeOut) {
                    menu.intro_exiting = false;
                    menu.intro_exit_t = 0.0f;
                    ++menu.intro_slide;
                    menu.intro_t = 0.0f;
                    if (menu.intro_slide >= kIntroSlideCount) {
                        menu.floor_card_t = kFloorCardDuration;
                        menu.screen = Screen::Playing;
                    }
                }
            }
        }
        if (menu.screen == Screen::Playing) {
            if (menu.floor_card_t > 0.0f) {
                menu.floor_card_t = std::max(0.0f, menu.floor_card_t - clamped_dt);
            }
            if (menu.wrong_key_flash > 0.0f) {
                menu.wrong_key_flash = std::max(0.0f, menu.wrong_key_flash - clamped_dt);
            }
            if (menu.step_learned_t > 0.0f) {
                menu.step_learned_t = std::max(0.0f, menu.step_learned_t - clamped_dt);
            }
            if (menu.cmd_msg_t > 0.0f) {
                menu.cmd_msg_t = std::max(0.0f, menu.cmd_msg_t - clamped_dt);
            }
            if (progress.damage_flash > 0.0f) {
                progress.damage_flash = std::max(0.0f, progress.damage_flash - clamped_dt);
            }
            if (progress.seal_crack_t > 0.0f) {
                progress.seal_crack_t = std::max(0.0f, progress.seal_crack_t - clamped_dt);
            }
            if (progress.coin_glint_t > 0.0f) {
                progress.coin_glint_t = std::max(0.0f, progress.coin_glint_t - clamped_dt);
            }
            for (CoinBurst& b : bursts) {
                b.t += clamped_dt;
            }
            bursts.erase(
                std::remove_if(bursts.begin(), bursts.end(),
                               [](const CoinBurst& b) { return b.t >= kCoinPickupDuration; }),
                bursts.end());
            const float desired_cam_x = target_cam_x(floor, hero);
            const float desired_cam_y = target_cam_y(floor, hero);
            if (prev_screen != Screen::Playing) {
                cam_x = desired_cam_x;
                cam_y = desired_cam_y;
            } else {
                const float blend = std::min(1.0f, clamped_dt * 6.5f);
                cam_x += (desired_cam_x - cam_x) * blend;
                cam_y += (desired_cam_y - cam_y) * blend;
            }
        }
        prev_screen = menu.screen;

        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) {
                if (settings.auto_save && menu.active_slot >= 0 && progress.lives > 0 &&
                    (menu.screen == Screen::Playing || menu.screen == Screen::Pause)) {
                    write_slot(save_dir, menu.active_slot, hero, progress, slots);
                }
                running = false;
                continue;
            }
            if (event.type == SDL_EVENT_MOUSE_MOTION) {
                if (window_to_logical(window, event.motion.x, event.motion.y, mouse_x, mouse_y)) {
                    if (menu.screen == Screen::Title) {
                        const int count = title_item_count(slots);
                        for (int i = 0; i < count; ++i) {
                            if (point_in_rect(mouse_x, mouse_y, title_row_rect(count, i))) {
                                menu.title_sel = i;
                                break;
                            }
                        }
                    } else if (menu.screen == Screen::SaveSlots && !menu.confirm_delete) {
                        for (int i = 0; i < kSaveSlotCount; ++i) {
                            if (point_in_rect(mouse_x, mouse_y, slot_card_rect(i))) {
                                menu.slot_sel = i;
                                break;
                            }
                        }
                    } else if (menu.screen == Screen::Settings) {
                        for (int i = 0; i < 8; ++i) {
                            if (point_in_rect(mouse_x, mouse_y, settings_row_rect(i))) {
                                menu.settings_sel = i;
                                break;
                            }
                        }
                    } else if (menu.screen == Screen::Pause) {
                        for (int i = 0; i < 5; ++i) {
                            if (point_in_rect(mouse_x, mouse_y, pause_row_rect(i))) {
                                menu.pause_sel = i;
                                break;
                            }
                        }
                    } else if (menu.screen == Screen::Playing &&
                               (progress.lives <= 0 || progress.finished)) {
                        if (point_in_rect(mouse_x, mouse_y, gameover_continue_rect())) {
                            menu.gameover_sel = 0;
                        } else if (point_in_rect(mouse_x, mouse_y, gameover_menu_rect())) {
                            menu.gameover_sel = 1;
                        }
                    }
                }
                continue;
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                window_to_logical(window, event.button.x, event.button.y, mouse_x, mouse_y);
                if (menu.screen == Screen::Splash) {
                    if (menu.splash_t >= kSplashInputGrace && !menu.splash_exiting) {
                        menu.splash_exiting = true;
                        menu.splash_exit_t = 0.0f;
                    }
                } else if (menu.screen == Screen::Intro) {
                    if (!menu.intro_exiting) {
                        const float ready_t = intro_slide_ready_time(menu.intro_slide);
                        if (menu.intro_t < ready_t) {
                            menu.intro_t = ready_t;
                        } else {
                            menu.intro_exiting = true;
                            menu.intro_exit_t = 0.0f;
                        }
                    }
                } else if (menu.screen == Screen::Title) {
                    const int count = title_item_count(slots);
                    for (int i = 0; i < count; ++i) {
                        if (point_in_rect(mouse_x, mouse_y, title_row_rect(count, i))) {
                            menu.title_sel = i;
                            activate_title_item(floor, save_dir, slots, settings, hero, thralls,
                                                progress, parser, menu, running);
                            break;
                        }
                    }
                } else if (menu.screen == Screen::SaveSlots) {
                    if (menu.confirm_delete) {
                        if (point_in_rect(mouse_x, mouse_y, slot_confirm_rect())) {
                            erase_slot(save_dir, menu.slot_sel, slots);
                            if (settings.last_slot == menu.slot_sel) {
                                settings.last_slot = find_continue_slot(slots, -1);
                                save_settings(save_dir, settings);
                            }
                            menu.title_sel = 0;
                            menu.confirm_delete = false;
                        } else if (point_in_rect(mouse_x, mouse_y, slot_cancel_rect())) {
                            menu.confirm_delete = false;
                        }
                    } else if (point_in_rect(mouse_x, mouse_y, slot_back_rect())) {
                        menu.screen = Screen::Title;
                    } else {
                        for (int i = 0; i < kSaveSlotCount; ++i) {
                            if (slots[static_cast<std::size_t>(i)].occupied &&
                                point_in_rect(mouse_x, mouse_y, slot_erase_rect(i))) {
                                menu.slot_sel = i;
                                menu.confirm_delete = true;
                                break;
                            }
                            if (point_in_rect(mouse_x, mouse_y, slot_card_rect(i))) {
                                menu.slot_sel = i;
                                start_or_load_slot(i, floor, save_dir, slots, settings, hero,
                                                   thralls, progress, parser, menu);
                                break;
                            }
                        }
                    }
                } else if (menu.screen == Screen::Settings) {
                    for (int i = 0; i < 8; ++i) {
                        if (!point_in_rect(mouse_x, mouse_y, settings_row_rect(i))) {
                            continue;
                        }
                        menu.settings_sel = i;
                        if (i <= 2) {
                            const SDL_FRect bar = settings_bar_rect(i);
                            int& target =
                                i == 0 ? settings.master_volume
                                       : (i == 1 ? settings.sfx_volume : settings.music_volume);
                            if (mouse_x >= bar.x - 16.0f && mouse_x <= bar.x + bar.w + 12.0f) {
                                const float frac =
                                    std::clamp((mouse_x - bar.x) / bar.w, 0.0f, 1.0f);
                                target = std::clamp(static_cast<int>(std::round(frac * 10.0f)) * 10,
                                                    0, 100);
                            } else {
                                target = (target + 10) % 110;
                            }
                            apply_settings(window, renderer, audio, settings);
                            save_settings(save_dir, settings);
                        } else if (i == 3) {
                            settings.fullscreen = !settings.fullscreen;
                            apply_settings(window, renderer, audio, settings);
                            save_settings(save_dir, settings);
                        } else if (i == 4) {
                            settings.vsync = !settings.vsync;
                            apply_settings(window, renderer, audio, settings);
                            save_settings(save_dir, settings);
                        } else if (i == 5) {
                            settings.key_hints = !settings.key_hints;
                            save_settings(save_dir, settings);
                        } else if (i == 6) {
                            settings.auto_save = !settings.auto_save;
                            save_settings(save_dir, settings);
                        } else if (i == 7) {
                            save_settings(save_dir, settings);
                            menu.screen = menu.settings_return;
                        }
                        break;
                    }
                } else if (menu.screen == Screen::Pause) {
                    for (int i = 0; i < 5; ++i) {
                        if (point_in_rect(mouse_x, mouse_y, pause_row_rect(i))) {
                            menu.pause_sel = i;
                            activate_pause_item(floor, save_dir, slots, hero, thralls, progress,
                                                parser, menu, running);
                            break;
                        }
                    }
                } else if (menu.screen == Screen::Playing &&
                           (progress.lives <= 0 || progress.finished)) {
                    if (point_in_rect(mouse_x, mouse_y, gameover_continue_rect())) {
                        bursts.clear();
                        restart_after_death(floor, save_dir, slots, hero, thralls, progress, parser,
                                            menu);
                        cam_x = target_cam_x(floor, hero);
                        cam_y = target_cam_y(floor, hero);
                    } else if (point_in_rect(mouse_x, mouse_y, gameover_menu_rect())) {
                        load_slots(save_dir, slots);
                        progress = Progress{};
                        hero.spawn(floor);
                        cam_x = target_cam_x(floor, hero);
                        cam_y = target_cam_y(floor, hero);
                        menu.active_slot = -1;
                        menu.title_sel = 0;
                        menu.screen = Screen::Title;
                    }
                }
                continue;
            }
            if (event.type != SDL_EVENT_KEY_DOWN) {
                continue;
            }
            const SDL_Scancode sc = event.key.scancode;
            if (event.key.repeat) {
                const bool is_move = sc == SDL_SCANCODE_H || sc == SDL_SCANCODE_J ||
                                     sc == SDL_SCANCODE_K || sc == SDL_SCANCODE_L;
                const bool can_repeat = menu.screen == Screen::Playing && !menu.cmd_mode &&
                                        progress.lives > 0 && !progress.finished && is_move &&
                                        (!hero.moving || hero.queued_steps == 0);
                if (!can_repeat) {
                    continue;
                }
            }
            if (sc == SDL_SCANCODE_F11) {
                settings.fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) == 0;
                apply_settings(window, renderer, audio, settings);
                save_settings(save_dir, settings);
                continue;
            }

            if (menu.screen == Screen::Splash) {
                if (menu.splash_t >= kSplashInputGrace && !menu.splash_exiting) {
                    menu.splash_exiting = true;
                    menu.splash_exit_t = 0.0f;
                }
                continue;
            }

            if (menu.screen == Screen::Intro) {
                if (sc == SDL_SCANCODE_ESCAPE) {
                    menu.intro_exiting = false;
                    menu.intro_exit_t = 0.0f;
                    menu.floor_card_t = kFloorCardDuration;
                    menu.screen = Screen::Playing;
                } else if (!menu.intro_exiting) {
                    const float ready_t = intro_slide_ready_time(menu.intro_slide);
                    if (menu.intro_t < ready_t) {
                        menu.intro_t = ready_t;
                    } else {
                        menu.intro_exiting = true;
                        menu.intro_exit_t = 0.0f;
                    }
                }
                continue;
            }

            if (menu.screen == Screen::Title) {
                const int count = title_item_count(slots);
                if (is_nav_down(sc)) {
                    menu.title_sel = (menu.title_sel + 1) % count;
                } else if (is_nav_up(sc)) {
                    menu.title_sel = (menu.title_sel + count - 1) % count;
                } else if (is_nav_confirm(sc)) {
                    activate_title_item(floor, save_dir, slots, settings, hero, thralls, progress,
                                        parser, menu, running);
                }
                continue;
            }

            if (menu.screen == Screen::SaveSlots) {
                if (menu.confirm_delete) {
                    if (is_nav_confirm(sc)) {
                        erase_slot(save_dir, menu.slot_sel, slots);
                        if (settings.last_slot == menu.slot_sel) {
                            settings.last_slot = find_continue_slot(slots, -1);
                            save_settings(save_dir, settings);
                        }
                        menu.title_sel = 0;
                        menu.confirm_delete = false;
                    } else if (sc == SDL_SCANCODE_ESCAPE) {
                        menu.confirm_delete = false;
                    }
                    continue;
                }
                if (is_nav_down(sc)) {
                    menu.slot_sel = (menu.slot_sel + 1) % kSaveSlotCount;
                } else if (is_nav_up(sc)) {
                    menu.slot_sel = (menu.slot_sel + kSaveSlotCount - 1) % kSaveSlotCount;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    menu.screen = Screen::Title;
                } else if ((sc == SDL_SCANCODE_DELETE || sc == SDL_SCANCODE_BACKSPACE) &&
                           slots[static_cast<std::size_t>(menu.slot_sel)].occupied) {
                    menu.confirm_delete = true;
                } else if (is_nav_confirm(sc)) {
                    start_or_load_slot(menu.slot_sel, floor, save_dir, slots, settings, hero,
                                       thralls, progress, parser, menu);
                }
                continue;
            }

            if (menu.screen == Screen::Settings) {
                if (is_nav_down(sc)) {
                    menu.settings_sel = (menu.settings_sel + 1) % 8;
                } else if (is_nav_up(sc)) {
                    menu.settings_sel = (menu.settings_sel + 7) % 8;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    save_settings(save_dir, settings);
                    menu.screen = menu.settings_return;
                } else if (is_nav_left(sc) || is_nav_right(sc) || is_nav_confirm(sc)) {
                    const int delta = is_nav_left(sc) ? -10 : 10;
                    if (menu.settings_sel == 0 && (is_nav_left(sc) || is_nav_right(sc))) {
                        settings.master_volume = std::clamp(settings.master_volume + delta, 0, 100);
                    } else if (menu.settings_sel == 1 && (is_nav_left(sc) || is_nav_right(sc))) {
                        settings.sfx_volume = std::clamp(settings.sfx_volume + delta, 0, 100);
                    } else if (menu.settings_sel == 2 && (is_nav_left(sc) || is_nav_right(sc))) {
                        settings.music_volume = std::clamp(settings.music_volume + delta, 0, 100);
                    } else if (menu.settings_sel == 3) {
                        settings.fullscreen = !settings.fullscreen;
                    } else if (menu.settings_sel == 4) {
                        settings.vsync = !settings.vsync;
                    } else if (menu.settings_sel == 5) {
                        settings.key_hints = !settings.key_hints;
                    } else if (menu.settings_sel == 6) {
                        settings.auto_save = !settings.auto_save;
                    } else if (menu.settings_sel == 7 && is_nav_confirm(sc)) {
                        save_settings(save_dir, settings);
                        menu.screen = menu.settings_return;
                        continue;
                    }
                    apply_settings(window, renderer, audio, settings);
                    save_settings(save_dir, settings);
                }
                continue;
            }

            if (menu.screen == Screen::Pause) {
                if (is_nav_down(sc)) {
                    menu.pause_sel = (menu.pause_sel + 1) % 5;
                } else if (is_nav_up(sc)) {
                    menu.pause_sel = (menu.pause_sel + 4) % 5;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    menu.screen = Screen::Playing;
                } else if (is_nav_confirm(sc)) {
                    activate_pause_item(floor, save_dir, slots, hero, thralls, progress, parser,
                                        menu, running);
                }
                continue;
            }

            if (progress.lives <= 0 || progress.finished) {
                if (is_nav_left(sc) || is_nav_right(sc) || is_nav_up(sc) || is_nav_down(sc)) {
                    menu.gameover_sel = 1 - menu.gameover_sel;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    load_slots(save_dir, slots);
                    progress = Progress{};
                    hero.spawn(floor);
                    cam_x = target_cam_x(floor, hero);
                    cam_y = target_cam_y(floor, hero);
                    menu.active_slot = -1;
                    menu.title_sel = 0;
                    menu.screen = Screen::Title;
                } else if (is_nav_confirm(sc)) {
                    if (menu.gameover_sel == 0) {
                        bursts.clear();
                        restart_after_death(floor, save_dir, slots, hero, thralls, progress, parser,
                                            menu);
                        cam_x = target_cam_x(floor, hero);
                        cam_y = target_cam_y(floor, hero);
                    } else {
                        load_slots(save_dir, slots);
                        progress = Progress{};
                        hero.spawn(floor);
                        cam_x = target_cam_x(floor, hero);
                        cam_y = target_cam_y(floor, hero);
                        menu.active_slot = -1;
                        menu.title_sel = 0;
                        menu.screen = Screen::Title;
                    }
                }
                continue;
            }

            if (menu.cmd_mode) {
                if (sc == SDL_SCANCODE_ESCAPE) {
                    menu.cmd_mode = false;
                    menu.cmd_buf.clear();
                } else if (sc == SDL_SCANCODE_BACKSPACE) {
                    if (menu.cmd_buf.empty()) {
                        menu.cmd_mode = false;
                    } else {
                        menu.cmd_buf.pop_back();
                    }
                } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) {
                    const std::string cmd = menu.cmd_buf;
                    menu.cmd_mode = false;
                    menu.cmd_buf.clear();
                    if (cmd == "wq" || cmd == "x") {
                        if (menu.active_slot >= 0) {
                            write_slot(save_dir, menu.active_slot, hero, progress, slots);
                            progress.dirty = false;
                        }
                        menu.active_slot = -1;
                        menu.title_sel = 0;
                        menu.screen = Screen::Title;
                    } else if (cmd == "q!") {
                        load_slots(save_dir, slots);
                        menu.active_slot = -1;
                        menu.title_sel = 0;
                        menu.screen = Screen::Title;
                    } else if (cmd == "w") {
                        if (menu.active_slot >= 0) {
                            write_slot(save_dir, menu.active_slot, hero, progress, slots);
                            progress.dirty = false;
                        }
                        menu.cmd_msg = "SAVED";
                        menu.cmd_msg_warn = false;
                        menu.cmd_msg_t = 1.8f;
                    } else if (cmd == "q") {
                        if (progress.dirty) {
                            menu.cmd_msg = "USE :wq OR :q!";
                            menu.cmd_msg_warn = true;
                            menu.cmd_msg_t = 2.4f;
                        } else {
                            load_slots(save_dir, slots);
                            menu.active_slot = -1;
                            menu.title_sel = 0;
                            menu.screen = Screen::Title;
                        }
                    } else if (!cmd.empty()) {
                        menu.cmd_msg = "UNKNOWN COMMAND";
                        menu.cmd_msg_warn = true;
                        menu.cmd_msg_t = 2.0f;
                    }
                } else {
                    const SDL_Keycode ch =
                        SDL_GetKeyFromScancode(event.key.scancode, event.key.mod, false);
                    if (ch >= 32 && ch <= 126 && menu.cmd_buf.size() < 12) {
                        menu.cmd_buf.push_back(static_cast<char>(ch));
                    }
                }
                continue;
            }

            const SDL_Keycode shifted_key =
                SDL_GetKeyFromScancode(event.key.scancode, event.key.mod, false);
            if (shifted_key == SDLK_COLON) {
                menu.cmd_mode = true;
                menu.cmd_buf.clear();
                menu.cmd_msg_t = 0.0f;
                parser.reset();
                continue;
            }

            if (sc == SDL_SCANCODE_F1) {
                g_greyscale = !g_greyscale;
                continue;
            }
            if (sc == SDL_SCANCODE_F2) {
                g_panel = !g_panel;
                continue;
            }
            if (sc == SDL_SCANCODE_M) {
                g_minimap = !g_minimap;
                continue;
            }
            if (sc == SDL_SCANCODE_F5) {
                hero.spawn(floor);
                thralls = spawn_thralls(floor);
                cam_x = target_cam_x(floor, hero);
                cam_y = target_cam_y(floor, hero);
                continue;
            }
            if (sc == SDL_SCANCODE_SPACE) {
                freeze_combat_preview = false;
                if (!hero.attacking) {
                    ++progress.presses;
                    progress.dirty = true;
                    hero.start_attack(hero.facing);
                    audio.play_chain_whip();
                }
                continue;
            }
            const vim::Key key = scancode_to_vim_key(sc);
            if (key == vim::Key::None) {
                if (!progress.step_learned() &&
                    (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_LEFT ||
                     sc == SDL_SCANCODE_RIGHT || sc == SDL_SCANCODE_W || sc == SDL_SCANCODE_A ||
                     sc == SDL_SCANCODE_S)) {
                    menu.wrong_key_flash = 2.2f;
                    menu.floor_card_t = 0.0f;
                }
                continue;
            }
            freeze_combat_preview = false;
            const vim::FeedResult res = parser.feed(key);
            if (res.command.valid()) {
                ++progress.presses;
                progress.dirty = true;
                progress.complete(1);
                const bool was_learned = progress.step_learned();
                if (res.command.op == vim::Operator::None) {
                    if (res.command.motion == vim::Motion::Left) {
                        progress.step_mask |= 1U << 0U;
                    } else if (res.command.motion == vim::Motion::Down) {
                        progress.step_mask |= 1U << 1U;
                    } else if (res.command.motion == vim::Motion::Up) {
                        progress.step_mask |= 1U << 2U;
                    } else if (res.command.motion == vim::Motion::Right) {
                        progress.step_mask |= 1U << 3U;
                    }
                }
                menu.wrong_key_flash = 0.0f;
                if (!was_learned && progress.step_learned()) {
                    menu.step_learned_t = 2.4f;
                    if (settings.auto_save && menu.active_slot >= 0) {
                        write_slot(save_dir, menu.active_slot, hero, progress, slots);
                        progress.dirty = false;
                    }
                }
                const bool was_attacking = hero.attacking;
                hero.execute(res.command, floor, progress.gate_timer > 0.0f);
                if (!was_attacking && hero.attacking) {
                    audio.play_chain_whip();
                }
                if (hero.stepped) {
                    hero.stepped = false;
                    if (floor.at(hero.tile_x, hero.tile_y) == Tile::Water) {
                        audio.play_water_step();
                    }
                }
            } else if (key == vim::Key::Escape && !res.cancelled_pending) {
                menu.pause_sel = 0;
                menu.screen = Screen::Pause;
            }
        }

        const float time_scale = parser.has_pending() ? kSlowMoScale : 1.0f;
        while (accumulator >= kFixedStepSeconds) {
            if (menu.screen == Screen::Playing) {
                const float dt = static_cast<float>(kFixedStepSeconds);
                const bool on_plate = floor.at(hero.tile_x, hero.tile_y) == Tile::Plate;
                if (on_plate) {
                    progress.gate_timer = kGateGraceSeconds;
                    progress.complete(11);
                } else if (progress.gate_timer > 0.0f) {
                    progress.gate_timer = std::max(0.0f, progress.gate_timer - dt * time_scale);
                }

                hero.arrived = false;
                if (!freeze_combat_preview) {
                    hero.update(dt, floor, progress.gate_timer > 0.0f);
                    bool combat_gameover = false;
                    update_thralls(thralls, hero, progress, floor, audio, dt, time_scale,
                                   combat_gameover);
                    if (combat_gameover) {
                        menu.gameover_sel = 0;
                        menu.cmd_mode = false;
                        menu.cmd_buf.clear();
                    }
                }
                if (hero.stepped) {
                    hero.stepped = false;
                    if (floor.at(hero.tile_x, hero.tile_y) == Tile::Water) {
                        audio.play_water_step();
                    }
                }

                if (hero.arrived || !hero.moving) {
                    const int hx = hero.arrived ? hero.arrived_x : hero.tile_x;
                    const int hy = hero.arrived ? hero.arrived_y : hero.tile_y;
                    const int prev_cleared = progress.cleared();
                    const int prev_coins = progress.coins;
                    const Tile here = floor.at(hx, hy);
                    const int mark = floor.marker_at(hx, hy);
                    const int coin_id = floor.coin_id_at(hx, hy);
                    if (progress.coin_present(coin_id)) {
                        progress.coin_mask |= (1U << static_cast<unsigned>(coin_id - 1));
                        ++progress.coins;
                        progress.coin_glint_t = kCoinGlintDuration;
                        progress.dirty = true;
                        bursts.push_back(CoinBurst{hx, hy, 0.0f});
                        audio.play_coin_pickup();
                    }
                    if (here == Tile::Void) {
                        ++progress.falls;
                        progress.dirty = true;
                        progress.lives = std::max(0, progress.lives - 1);
                        progress.seal_crack_idx = progress.lives;
                        progress.seal_crack_t = kSealCrackDuration;
                        progress.damage_flash = 0.65f;
                        audio.play_pit_fall();
                        if (progress.lives <= 0) {
                            menu.gameover_sel = 0;
                            menu.cmd_mode = false;
                            menu.cmd_buf.clear();
                            hero.moving = false;
                            hero.queued_steps = 0;
                        } else {
                            hero.spawn(floor);
                            cam_x = target_cam_x(floor, hero);
                            cam_y = target_cam_y(floor, hero);
                        }
                    } else if (here == Tile::Exit) {
                        if (progress.ready()) {
                            progress.complete(kTaskCount);
                            progress.finished = true;
                            menu.gameover_sel = 0;
                            menu.cmd_mode = false;
                            menu.cmd_buf.clear();
                            hero.moving = false;
                            hero.queued_steps = 0;
                            if (settings.auto_save && menu.active_slot >= 0) {
                                write_slot(save_dir, menu.active_slot, hero, progress, slots);
                                progress.dirty = false;
                            }
                        } else if (hero.arrived) {
                            char msg[64]{};
                            SDL_snprintf(msg, sizeof(msg), "SEALED - %d MARKS REMAIN",
                                         (kTaskCount - 1) - progress.cleared());
                            menu.cmd_msg = msg;
                            menu.cmd_msg_t = 2.0f;
                            menu.cmd_msg_warn = true;
                        }
                    } else {
                        progress.complete(mark);
                    }
                    if (settings.auto_save && menu.active_slot >= 0 && progress.lives > 0 &&
                        (progress.cleared() != prev_cleared || progress.coins != prev_coins)) {
                        write_slot(save_dir, menu.active_slot, hero, progress, slots);
                        progress.dirty = false;
                    }
                }
                if (progress.clear_flash > 0.0f) {
                    progress.clear_flash = std::max(0.0f, progress.clear_flash - dt);
                }
            }
            accumulator -= kFixedStepSeconds;
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        if (g_panel && menu.screen == Screen::Playing) {
            draw_panel(floor, hero, progress, parser, video_driver, frame_ms);
        }
        ImGui::Render();

        SDL_SetRenderLogicalPresentation(renderer, kLogicalWidth, kLogicalHeight,
                                         SDL_LOGICAL_PRESENTATION_LETTERBOX);
        SDL_SetRenderDrawColor(renderer, 7, 10, 14, 255);
        SDL_RenderClear(renderer);

        const bool draw_world =
            menu.screen == Screen::Playing || menu.screen == Screen::Pause ||
            (menu.screen == Screen::Settings && menu.settings_return == Screen::Pause);
        if (draw_world) {
            const float oy = -cam_y;
            lighting.build(floor, hero, cam_x, cam_y, clock);
            collect_sprites(atlas, floor, hero, thralls, progress, lighting, cam_x, oy, clock,
                            sprites);
            draw_floor_pass(renderer, atlas, floor, progress, lighting, cam_x, oy, clock);
            draw_decal_pass(renderer, atlas, floor, lighting, cam_x, oy);
            draw_overlay_pass(renderer, atlas, floor, hero, cam_x, oy, clock);
            draw_sprites(renderer, sprites);
            draw_coin_bursts(renderer, atlas, bursts, cam_x, oy);
            draw_lights(renderer, atlas, floor, hero, progress, cam_x, oy, clock);
            draw_vignette(renderer);
            draw_status_hud(renderer, atlas, progress);
            draw_ui(renderer, atlas, floor, hero, progress, parser, menu.cmd_mode, menu.cmd_buf,
                    menu.cmd_msg, menu.cmd_msg_t, menu.cmd_msg_warn, clock);
            if (menu.screen == Screen::Playing) {
                draw_floor_card(renderer, atlas, menu.floor_card_t);
                draw_hjkl_guide(renderer, atlas, progress, menu, clock);
                draw_inscription_plaque(renderer, atlas, floor, hero, progress, menu);
                draw_damage_and_gameover(renderer, atlas, progress, menu, mouse_x, mouse_y);
            }
        }

        if (menu.screen == Screen::Splash) {
            draw_splash_screen(renderer, atlas, menu.splash_t, menu.splash_exiting,
                               menu.splash_exit_t, clock);
        } else if (menu.screen == Screen::Title) {
            draw_title_screen(renderer, atlas, menu, slots, clock);
        } else if (menu.screen == Screen::SaveSlots) {
            draw_slots_screen(renderer, atlas, menu, slots, mouse_x, mouse_y, clock);
        } else if (menu.screen == Screen::Intro) {
            draw_intro_screen(renderer, atlas, menu, clock);
        } else if (menu.screen == Screen::Settings) {
            if (menu.settings_return != Screen::Pause) {
                draw_title_backdrop(renderer, atlas, clock);
            }
            draw_settings_screen(renderer, atlas, menu, settings);
        } else if (menu.screen == Screen::Pause) {
            draw_pause_screen(renderer, atlas, menu, clock);
        }

        SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
        FrameMark;
    }

    if (custom_cursor != nullptr) {
        SDL_DestroyCursor(custom_cursor);
    }
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    audio.destroy();
    atlas.destroy();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
