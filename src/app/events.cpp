#include "app/app.hpp"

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
        if (event.type != SDL_EVENT_KEY_DOWN) {
            continue;
        }
        handle_key(event);
    }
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
                for (int row = 0; row < 8; ++row) {
                    if (point_in_rect(mouse_x, mouse_y, settings_row_rect(row))) {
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
                       (progress.lives <= 0 || progress.finished)) {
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
                        start_or_load_slot(slot, floor, save_dir, slots, settings, hero, thralls,
                                           progress, parser, menu);
                        break;
                    }
                }
            }
        } else if (menu.screen == Screen::Settings) {
            for (int row = 0; row < 8; ++row) {
                if (!point_in_rect(mouse_x, mouse_y, settings_row_rect(row))) {
                    return true;
                }
                menu.settings_sel = row;
                if (row <= 2) {
                    const SDL_FRect bar = settings_bar_rect(row);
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
                    apply_settings(window, renderer, audio, settings);
                    save_settings(save_dir, settings);
                } else if (row == 3) {
                    settings.fullscreen = !settings.fullscreen;
                    apply_settings(window, renderer, audio, settings);
                    save_settings(save_dir, settings);
                } else if (row == 4) {
                    settings.vsync = !settings.vsync;
                    apply_settings(window, renderer, audio, settings);
                    save_settings(save_dir, settings);
                } else if (row == 5) {
                    settings.key_hints = !settings.key_hints;
                    save_settings(save_dir, settings);
                } else if (row == 6) {
                    settings.auto_save = !settings.auto_save;
                    save_settings(save_dir, settings);
                } else if (row == 7) {
                    save_settings(save_dir, settings);
                    menu.screen = menu.settings_return;
                }
                break;
            }
        } else if (menu.screen == Screen::Pause) {
            for (int row = 0; row < 5; ++row) {
                if (point_in_rect(mouse_x, mouse_y, pause_row_rect(row))) {
                    menu.pause_sel = row;
                    activate_pause_item(floor, save_dir, slots, hero, thralls, progress, parser,
                                        menu, running);
                    break;
                }
            }
        } else if (menu.screen == Screen::Playing && (progress.lives <= 0 || progress.finished)) {
            if (point_in_rect(mouse_x, mouse_y, gameover_continue_rect())) {
                bursts.clear();
                restart_after_death(floor, save_dir, slots, hero, thralls, progress, parser, menu);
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
        return true;
    }
    return false;
}

} // namespace uw
