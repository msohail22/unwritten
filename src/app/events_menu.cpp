#include "app/app.hpp"

#include "core/config.hpp"
#include "render/camera.hpp"
#include "sys/input.hpp"
#include "ui/menu.hpp"

#include <algorithm>

namespace uw {

void App::handle_key(const SDL_Event& event) {
    const SDL_Scancode sc = event.key.scancode;
    if (event.key.repeat) {
        const bool is_move = sc == SDL_SCANCODE_H || sc == SDL_SCANCODE_J || sc == SDL_SCANCODE_K ||
                             sc == SDL_SCANCODE_L;
        const bool can_repeat = menu.screen == Screen::Playing && !menu.cmd_mode &&
                                progress.lives > 0 && !progress.finished && is_move &&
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
        if (menu.splash_t >= kSplashInputGrace && !menu.splash_exiting) {
            menu.splash_exiting = true;
            menu.splash_exit_t = 0.0f;
        }
        return;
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
        return;
    }

    if (menu.screen == Screen::Title) {
        const int count = title_item_count(slots);
        if (is_nav_down(sc)) {
            menu.title_sel = (menu.title_sel + 1) % count;
        } else if (is_nav_up(sc)) {
            menu.title_sel = (menu.title_sel + count - 1) % count;
        } else if (is_nav_confirm(sc)) {
            activate_title_item(floor, save_dir, slots, settings, hero, thralls, progress, parser,
                                menu, running);
        }
        return;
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
            return;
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
            start_or_load_slot(menu.slot_sel, floor, save_dir, slots, settings, hero, thralls,
                               progress, parser, menu);
        }
        return;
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
                return;
            }
            apply_settings(window, renderer, audio, settings);
            save_settings(save_dir, settings);
        }
        return;
    }

    if (menu.screen == Screen::Pause) {
        if (is_nav_down(sc)) {
            menu.pause_sel = (menu.pause_sel + 1) % 5;
        } else if (is_nav_up(sc)) {
            menu.pause_sel = (menu.pause_sel + 4) % 5;
        } else if (sc == SDL_SCANCODE_ESCAPE) {
            menu.screen = Screen::Playing;
        } else if (is_nav_confirm(sc)) {
            activate_pause_item(floor, save_dir, slots, hero, thralls, progress, parser, menu,
                                running);
        }
        return;
    }
    handle_play_key(event);
}

} // namespace uw
