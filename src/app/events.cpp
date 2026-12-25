#include "app/app.hpp"

#include "core/hero_death.hpp"
#include "render/camera.hpp"
#include "sys/input.hpp"
#include "ui/hud.hpp"
#include "ui/menu.hpp"

#include <imgui_impl_sdl3.h>

#include <algorithm>
#include <cmath>

namespace uw {

void App::handle_events() {
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);
        if (handle_mouse(event)) {
            continue;
        }
        if (handle_gamepad_event(event)) {
            continue;
        }
        if (event.type != SDL_EVENT_KEY_DOWN) {
            continue;
        }
        handle_key(event);
    }
}

bool App::handle_gamepad_event(const SDL_Event& event) {
    if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
        gamepad.on_added(event.gdevice.which);
        return true;
    }
    if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
        gamepad.on_removed(event.gdevice.which);
        return true;
    }
    if (event.type != SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        return false;
    }
    const auto button = static_cast<SDL_GamepadButton>(event.gbutton.button);
    if (menu.screen == Screen::Playing) {
        if (hero.dying && !hero_death_input_ready(hero)) {
            return true;
        }
        if (progress.lives > 0 && !progress.finished) {
            handle_play_gamepad_button(button);
            return true;
        }
    }
    int dx = 0;
    int dy = 0;
    bool confirm = false;
    bool cancel = false;
    int tab_delta = 0;
    bool start_btn = false;
    switch (button) {
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
        dy = -1;
        break;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        dy = 1;
        break;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
        dx = -1;
        break;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        dx = 1;
        break;
    case SDL_GAMEPAD_BUTTON_SOUTH:
        confirm = true;
        break;
    case SDL_GAMEPAD_BUTTON_EAST:
        cancel = true;
        break;
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
        tab_delta = -1;
        break;
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
        tab_delta = 1;
        break;
    case SDL_GAMEPAD_BUTTON_START:
        start_btn = true;
        break;
    default:
        return true;
    }
    handle_menu_nav(dx, dy, confirm, cancel, tab_delta, start_btn);
    return true;
}

bool App::handle_mouse(const SDL_Event& event) {
    if (event.type == SDL_EVENT_QUIT) {
        if (settings.auto_save && menu.active_slot >= 0 && progress.lives > 0 &&
            (menu.screen == Screen::Playing || menu.screen == Screen::Pause)) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        running = false;
        return true;
    }
    if (event.type == SDL_EVENT_MOUSE_MOTION) {
        if (window_to_logical(window, event.motion.x, event.motion.y, mouse_x, mouse_y)) {
            if (menu.screen == Screen::Title) {
                const int count = title_item_count(slots);
                for (int row = 0; row < count; ++row) {
                    if (point_in_rect(mouse_x, mouse_y, title_row_rect(count, row))) {
                        menu.title_sel = row;
                        break;
                    }
                }
            } else if (menu.screen == Screen::SaveSlots && !menu.confirm_delete) {
                for (int slot = 0; slot < kSaveSlotCount; ++slot) {
                    if (point_in_rect(mouse_x, mouse_y, slot_card_rect(slot))) {
                        menu.slot_sel = slot;
                        break;
                    }
                }
            } else if (menu.screen == Screen::Settings) {
                const int rows = settings_row_count(menu.settings_tab);
                for (int row = 0; row < rows; ++row) {
                    if (point_in_rect(mouse_x, mouse_y,
                                      settings_row_rect(menu.settings_tab, row))) {
                        menu.settings_sel = row;
                        break;
                    }
                }
            } else if (menu.screen == Screen::Pause) {
                for (int row = 0; row < 5; ++row) {
                    if (point_in_rect(mouse_x, mouse_y, pause_row_rect(row))) {
                        menu.pause_sel = row;
                        break;
                    }
                }
            } else if (menu.screen == Screen::Playing &&
                       (progress.finished ||
                        (progress.lives <= 0 && hero_death_input_ready(hero)))) {
                if (point_in_rect(mouse_x, mouse_y, gameover_continue_rect())) {
                    menu.gameover_sel = 0;
                } else if (point_in_rect(mouse_x, mouse_y, gameover_menu_rect())) {
                    menu.gameover_sel = 1;
                }
            }
        }
        return true;
    }
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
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
            for (int row = 0; row < count; ++row) {
                if (point_in_rect(mouse_x, mouse_y, title_row_rect(count, row))) {
                    menu.title_sel = row;
                    activate_title_item(floor, save_dir, slots, settings, hero, thralls, progress,
                                        parser, menu, running);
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
                for (int slot = 0; slot < kSaveSlotCount; ++slot) {
                    if (slots[static_cast<std::size_t>(slot)].occupied &&
                        point_in_rect(mouse_x, mouse_y, slot_erase_rect(slot))) {
                        menu.slot_sel = slot;
                        menu.confirm_delete = true;
                        break;
                    }
                    if (point_in_rect(mouse_x, mouse_y, slot_card_rect(slot))) {
                        menu.slot_sel = slot;
                        skull_wisps.clear();
                        start_or_load_slot(slot, floor, save_dir, slots, settings, hero, thralls,
                                           progress, parser, menu);
                        break;
                    }
                }
            }
        } else if (menu.screen == Screen::Settings) {
            for (int tab = 0; tab < kSettingsTabCount; ++tab) {
                if (point_in_rect(mouse_x, mouse_y, settings_tab_rect(tab))) {
                    menu.settings_tab = tab;
                    menu.settings_sel = 0;
                    return true;
                }
            }
            const int tab = menu.settings_tab;
            const int rows = settings_row_count(tab);
            for (int row = 0; row < rows; ++row) {
                if (!point_in_rect(mouse_x, mouse_y, settings_row_rect(tab, row))) {
                    continue;
                }
                menu.settings_sel = row;
                if (row == rows - 1) {
                    save_settings(save_dir, settings);
                    menu.screen = menu.settings_return;
                    return true;
                }
                if (tab == 0) {
                    if (row == 0) {
                        settings.key_hints = !settings.key_hints;
                    } else if (row == 1) {
                        settings.auto_save = !settings.auto_save;
                    }
                } else if (tab == 1) {
                    if (row == 0) {
                        const int next = (static_cast<int>(settings.control_mode) + 1) % 3;
                        settings.control_mode = control_mode_from_int(next);
                        sync_control_mode_change();
                    } else if (row == 1) {
                        const SDL_FRect bar = settings_bar_rect(tab, row);
                        if (mouse_x >= bar.x - 16.0f && mouse_x <= bar.x + bar.w + 12.0f) {
                            const float frac = std::clamp((mouse_x - bar.x) / bar.w, 0.0f, 1.0f);
                            const int steps = static_cast<int>(std::round(frac * 10.0f));
                            settings.controller_deadzone =
                                clamp_deadzone_pct(kMinDeadzonePct + steps * kDeadzoneStepPct);
                        } else {
                            int next = settings.controller_deadzone + kDeadzoneStepPct;
                            if (next > kMaxDeadzonePct) {
                                next = kMinDeadzonePct;
                            }
                            settings.controller_deadzone = next;
                        }
                    } else if (row == 2) {
                        settings.controller_rumble = !settings.controller_rumble;
                        if (settings.controller_rumble) {
                            gamepad.rumble(true, 18000, 22000, 90);
                        }
                    }
                } else if (tab == 2) {
                    const SDL_FRect bar = settings_bar_rect(tab, row);
                    int& target = row == 0
                                      ? settings.master_volume
                                      : (row == 1 ? settings.sfx_volume : settings.music_volume);
                    if (mouse_x >= bar.x - 16.0f && mouse_x <= bar.x + bar.w + 12.0f) {
                        const float frac = std::clamp((mouse_x - bar.x) / bar.w, 0.0f, 1.0f);
                        target =
                            std::clamp(static_cast<int>(std::round(frac * 10.0f)) * 10, 0, 100);
                    } else {
                        target = (target + 10) % 110;
                    }
                } else if (tab == 3) {
                    if (row == 0) {
                        settings.fullscreen = !settings.fullscreen;
                    } else if (row == 1) {
                        settings.vsync = !settings.vsync;
                    }
                }
                apply_settings(window, renderer, audio, settings);
                save_settings(save_dir, settings);
                break;
            }
        } else if (menu.screen == Screen::Pause) {
            for (int row = 0; row < 5; ++row) {
                if (point_in_rect(mouse_x, mouse_y, pause_row_rect(row))) {
                    menu.pause_sel = row;
                    if (row == 1) {
                        bursts.clear();
                        skull_wisps.clear();
                    }
                    activate_pause_item(floor, save_dir, slots, hero, thralls, progress, parser,
                                        menu, running);
                    break;
                }
            }
        } else if (menu.screen == Screen::Playing &&
                   (progress.finished || (progress.lives <= 0 && hero_death_input_ready(hero)))) {
            if (point_in_rect(mouse_x, mouse_y, gameover_continue_rect())) {
                bursts.clear();
                skull_wisps.clear();
                restart_after_death(floor, save_dir, slots, hero, thralls, progress, parser, menu);
                snap_camera();
            } else if (point_in_rect(mouse_x, mouse_y, gameover_menu_rect())) {
                bursts.clear();
                skull_wisps.clear();
                load_slots(save_dir, slots);
                progress = Progress{};
                hero.spawn(floor);
                snap_camera();
                menu.active_slot = -1;
                menu.title_sel = 0;
                menu.screen = Screen::Title;
            }
        }
        return true;
    }
    return false;
}

} // namespace uw
