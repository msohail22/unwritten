#include "app/app.hpp"

#include "core/config.hpp"
#include "core/hero_death.hpp"
#include "render/camera.hpp"
#include "sys/input.hpp"
#include "ui/menu.hpp"

#include <algorithm>

namespace uw {

void App::handle_menu_nav(int dx, int dy, bool confirm, bool cancel, int tab_delta,
                          bool start_btn) {
    if (menu.screen == Screen::Splash) {
        if (menu.splash_t >= kSplashInputGrace && !menu.splash_exiting &&
            (confirm || cancel || start_btn || dx != 0 || dy != 0)) {
            menu.splash_exiting = true;
            menu.splash_exit_t = 0.0f;
        }
        return;
    }

    if (menu.screen == Screen::Intro) {
        if (cancel || start_btn) {
            menu.intro_exiting = false;
            menu.intro_exit_t = 0.0f;
            menu.floor_card_t = kFloorCardDuration;
            menu.screen = Screen::Playing;
        } else if (!menu.intro_exiting && (confirm || dx != 0 || dy != 0)) {
            const float ready_t = intro_slide_ready_time(menu.intro_slide);
            if (menu.intro_t < ready_t) {
                menu.intro_t = ready_t;
            } else {
                menu.intro_exiting = true;
                menu.intro_exit_t = 0.0f;
            }
        }
        return;
    }

    if (menu.screen == Screen::Title) {
        const int count = title_item_count(slots);
        if (dy > 0) {
            menu.title_sel = (menu.title_sel + 1) % count;
        } else if (dy < 0) {
            menu.title_sel = (menu.title_sel + count - 1) % count;
        } else if (confirm || start_btn) {
            activate_title_item(floor, save_dir, slots, settings, hero, thralls, progress, parser,
                                menu, running);
        }
        return;
    }

    if (menu.screen == Screen::SaveSlots) {
        if (menu.confirm_delete) {
            if (confirm) {
                erase_slot(save_dir, menu.slot_sel, slots);
                if (settings.last_slot == menu.slot_sel) {
                    settings.last_slot = find_continue_slot(slots, -1);
                    save_settings(save_dir, settings);
                }
                menu.title_sel = 0;
                menu.confirm_delete = false;
            } else if (cancel) {
                menu.confirm_delete = false;
            }
            return;
        }
        if (dy > 0) {
            menu.slot_sel = (menu.slot_sel + 1) % kSaveSlotCount;
        } else if (dy < 0) {
            menu.slot_sel = (menu.slot_sel + kSaveSlotCount - 1) % kSaveSlotCount;
        } else if (cancel) {
            menu.screen = Screen::Title;
        } else if (confirm || start_btn) {
            skull_wisps.clear();
            start_or_load_slot(menu.slot_sel, floor, save_dir, slots, settings, hero, thralls,
                               progress, parser, menu);
        }
        return;
    }

    if (menu.screen == Screen::Settings) {
        if (tab_delta != 0) {
            menu.settings_tab =
                (menu.settings_tab + tab_delta + kSettingsTabCount) % kSettingsTabCount;
            menu.settings_sel = 0;
            return;
        }
        const int tab = menu.settings_tab;
        const int rows = settings_row_count(tab);
        if (dy > 0) {
            menu.settings_sel = (menu.settings_sel + 1) % rows;
            return;
        }
        if (dy < 0) {
            menu.settings_sel = (menu.settings_sel + rows - 1) % rows;
            return;
        }
        if (cancel) {
            save_settings(save_dir, settings);
            menu.screen = menu.settings_return;
            return;
        }
        if (dx == 0 && !confirm) {
            return;
        }
        if (menu.settings_sel == rows - 1) {
            if (confirm) {
                save_settings(save_dir, settings);
                menu.screen = menu.settings_return;
            }
            return;
        }
        if (tab == 0) {
            if (menu.settings_sel == 0) {
                settings.key_hints = !settings.key_hints;
            } else if (menu.settings_sel == 1) {
                settings.auto_save = !settings.auto_save;
            }
        } else if (tab == 1) {
            if (menu.settings_sel == 0) {
                const int step = dx < 0 ? -1 : 1;
                const int next = (static_cast<int>(settings.control_mode) + step + 3) % 3;
                settings.control_mode = control_mode_from_int(next);
                sync_control_mode_change();
            } else if (menu.settings_sel == 1 && dx != 0) {
                const int delta = dx < 0 ? -kDeadzoneStepPct : kDeadzoneStepPct;
                settings.controller_deadzone =
                    clamp_deadzone_pct(settings.controller_deadzone + delta);
            } else if (menu.settings_sel == 2) {
                settings.controller_rumble = !settings.controller_rumble;
                if (settings.controller_rumble) {
                    gamepad.rumble(true, 18000, 22000, 90);
                }
            }
        } else if (tab == 2 && dx != 0) {
            const int delta = dx < 0 ? -10 : 10;
            if (menu.settings_sel == 0) {
                settings.master_volume = std::clamp(settings.master_volume + delta, 0, 100);
            } else if (menu.settings_sel == 1) {
                settings.sfx_volume = std::clamp(settings.sfx_volume + delta, 0, 100);
            } else if (menu.settings_sel == 2) {
                settings.music_volume = std::clamp(settings.music_volume + delta, 0, 100);
            }
        } else if (tab == 3) {
            if (menu.settings_sel == 0) {
                settings.fullscreen = !settings.fullscreen;
            } else if (menu.settings_sel == 1) {
                settings.vsync = !settings.vsync;
            }
        }
        apply_settings(window, renderer, audio, settings);
        save_settings(save_dir, settings);
        return;
    }

    if (menu.screen == Screen::Pause) {
        if (dy > 0) {
            menu.pause_sel = (menu.pause_sel + 1) % 5;
        } else if (dy < 0) {
            menu.pause_sel = (menu.pause_sel + 4) % 5;
        } else if (cancel || start_btn) {
            menu.screen = Screen::Playing;
        } else if (confirm) {
            if (menu.pause_sel == 1) {
                bursts.clear();
                skull_wisps.clear();
            }
            activate_pause_item(floor, save_dir, slots, hero, thralls, progress, parser, menu,
                                running);
        }
        return;
    }

    if (menu.screen == Screen::Playing &&
        (progress.finished || (progress.lives <= 0 && hero_death_input_ready(hero)))) {
        if (dx != 0 || dy != 0) {
            menu.gameover_sel = 1 - menu.gameover_sel;
        } else if (cancel) {
            bursts.clear();
            skull_wisps.clear();
            load_slots(save_dir, slots);
            progress = Progress{};
            hero.spawn(floor);
            snap_camera();
            menu.active_slot = -1;
            menu.title_sel = 0;
            menu.screen = Screen::Title;
        } else if (confirm || start_btn) {
            if (menu.gameover_sel == 0) {
                bursts.clear();
                skull_wisps.clear();
                restart_after_death(floor, save_dir, slots, hero, thralls, progress, parser, menu);
                snap_camera();
            } else {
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
    }
}

void App::handle_key(const SDL_Event& event) {
    const SDL_Scancode sc = event.key.scancode;
    if (event.key.repeat) {
        const bool is_vim_move = settings.control_mode == ControlMode::Vim &&
                                 (sc == SDL_SCANCODE_H || sc == SDL_SCANCODE_J ||
                                  sc == SDL_SCANCODE_K || sc == SDL_SCANCODE_L);
        const bool can_repeat = menu.screen == Screen::Playing && !menu.cmd_mode && !hero.dying &&
                                progress.lives > 0 && !progress.finished && is_vim_move &&
                                (!hero.moving || hero.queued_steps == 0);
        if (!can_repeat) {
            return;
        }
    }
    if (sc == SDL_SCANCODE_F11) {
        settings.fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) == 0;
        apply_settings(window, renderer, audio, settings);
        save_settings(save_dir, settings);
        return;
    }

    if (menu.screen == Screen::Splash) {
        handle_menu_nav(0, 0, true, false, 0, false);
        return;
    }
    if (menu.screen == Screen::Intro) {
        handle_menu_nav(0, 0, sc != SDL_SCANCODE_ESCAPE, sc == SDL_SCANCODE_ESCAPE, 0, false);
        return;
    }
    if (menu.screen == Screen::SaveSlots && !menu.confirm_delete &&
        (sc == SDL_SCANCODE_DELETE || sc == SDL_SCANCODE_BACKSPACE) &&
        slots[static_cast<std::size_t>(menu.slot_sel)].occupied) {
        menu.confirm_delete = true;
        return;
    }

    if (menu.screen == Screen::Playing && hero.dying && !hero_death_input_ready(hero)) {
        return;
    }

    const bool in_menu = menu.screen != Screen::Playing || progress.finished ||
                         (progress.lives <= 0 && hero_death_input_ready(hero));
    if (in_menu) {
        const int dx = is_nav_right(sc) ? 1 : (is_nav_left(sc) ? -1 : 0);
        const int dy = is_nav_down(sc) ? 1 : (is_nav_up(sc) ? -1 : 0);
        const bool confirm = is_nav_confirm(sc);
        const bool cancel = sc == SDL_SCANCODE_ESCAPE;
        int tab_delta = 0;
        if (menu.screen == Screen::Settings) {
            if (sc == SDL_SCANCODE_Q) {
                tab_delta = -1;
            } else if (sc == SDL_SCANCODE_E) {
                tab_delta = 1;
            } else if (sc == SDL_SCANCODE_TAB) {
                tab_delta = (event.key.mod & SDL_KMOD_SHIFT) != 0U ? -1 : 1;
            }
        }
        handle_menu_nav(dx, dy, confirm, cancel, tab_delta, false);
        return;
    }

    handle_play_key(event);
}

} // namespace uw
