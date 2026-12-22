#include "app/app.hpp"

#include "core/config.hpp"
#include "render/camera.hpp"
#include "sys/input.hpp"
#include "toggles.hpp"
#include "ui/hud.hpp"
#include "ui/menu.hpp"

#include <algorithm>

namespace uw {

void App::sync_control_mode_change() {
    parser.reset();
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.wrong_key_flash = 0.0f;
}

void App::trigger_hero_attack() {
    freeze_combat_preview = false;
    if (!hero.attacking) {
        ++progress.presses;
        progress.dirty = true;
        hero.start_attack(hero.facing);
        audio.play_chain_whip();
    }
}

void App::step_hero_direct(int dx, int dy) {
    vim::Motion motion = vim::Motion::None;
    std::uint8_t bit = 0U;
    int dir = hero.facing;
    if (dx < 0) {
        motion = vim::Motion::Left;
        bit = 1U << 0U;
        dir = kDirW;
    } else if (dy > 0) {
        motion = vim::Motion::Down;
        bit = 1U << 1U;
        dir = kDirS;
    } else if (dy < 0) {
        motion = vim::Motion::Up;
        bit = 1U << 2U;
        dir = kDirN;
    } else if (dx > 0) {
        motion = vim::Motion::Right;
        bit = 1U << 3U;
        dir = kDirE;
    } else {
        return;
    }

    const bool gate_open = progress.gate_timer > 0.0f;
    if (!floor.is_walkable(hero.tile_x + dx, hero.tile_y + dy, gate_open)) {
        hero.facing = dir;
        return;
    }

    freeze_combat_preview = false;
    ++progress.presses;
    progress.dirty = true;
    progress.complete(1);
    const bool was_learned = progress.step_learned();
    progress.step_mask |= bit;
    menu.wrong_key_flash = 0.0f;
    if (!was_learned && progress.step_learned()) {
        menu.step_learned_t = 2.4f;
        if (settings.auto_save && menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
            progress.dirty = false;
        }
    }
    const vim::Command cmd{1, vim::Operator::None, motion};
    hero.execute(cmd, floor, gate_open);
    if (hero.stepped) {
        hero.stepped = false;
        if (floor.at(hero.tile_x, hero.tile_y) == Tile::Water) {
            audio.play_water_step();
        }
    }
}

void App::handle_play_gamepad_button(SDL_GamepadButton button) {
    if (button == SDL_GAMEPAD_BUTTON_START) {
        menu.pause_sel = 0;
        menu.screen = Screen::Pause;
        return;
    }
    if (settings.control_mode != ControlMode::Controller) {
        return;
    }
    if (button == SDL_GAMEPAD_BUTTON_SOUTH || button == SDL_GAMEPAD_BUTTON_WEST ||
        button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) {
        trigger_hero_attack();
        return;
    }
    if (hero.moving || hero.attacking) {
        return;
    }
    if (button == SDL_GAMEPAD_BUTTON_DPAD_LEFT) {
        step_hero_direct(-1, 0);
    } else if (button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
        step_hero_direct(1, 0);
    } else if (button == SDL_GAMEPAD_BUTTON_DPAD_UP) {
        step_hero_direct(0, -1);
    } else if (button == SDL_GAMEPAD_BUTTON_DPAD_DOWN) {
        step_hero_direct(0, 1);
    }
}

void App::handle_play_key(const SDL_Event& event) {
    const SDL_Scancode sc = event.key.scancode;

    if (sc == SDL_SCANCODE_F1) {
        g_greyscale = !g_greyscale;
        return;
    }
    if (sc == SDL_SCANCODE_F2) {
        g_panel = !g_panel;
        return;
    }
    if (sc == SDL_SCANCODE_M) {
        g_minimap = !g_minimap;
        return;
    }
    if (sc == SDL_SCANCODE_F5) {
        hero.spawn(floor);
        thralls = spawn_thralls(floor);
        cam_x = target_cam_x(floor, hero);
        cam_y = target_cam_y(floor, hero);
        return;
    }

    if (settings.control_mode == ControlMode::Normal) {
        if (sc == SDL_SCANCODE_ESCAPE) {
            menu.pause_sel = 0;
            menu.screen = Screen::Pause;
            return;
        }
        if (sc == SDL_SCANCODE_SPACE) {
            trigger_hero_attack();
            return;
        }
        const StickDir dir = scancode_to_normal_dir(sc);
        if ((dir.dx != 0 || dir.dy != 0) && !hero.moving && !hero.attacking) {
            step_hero_direct(dir.dx, dir.dy);
        }
        return;
    }

    if (settings.control_mode == ControlMode::Controller) {
        if (sc == SDL_SCANCODE_ESCAPE) {
            menu.pause_sel = 0;
            menu.screen = Screen::Pause;
        }
        return;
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
            const SDL_Keycode ch = SDL_GetKeyFromScancode(event.key.scancode, event.key.mod, false);
            if (ch >= 32 && ch <= 126 && menu.cmd_buf.size() < 12) {
                menu.cmd_buf.push_back(static_cast<char>(ch));
            }
        }
        return;
    }

    const SDL_Keycode shifted_key =
        SDL_GetKeyFromScancode(event.key.scancode, event.key.mod, false);
    if (shifted_key == SDLK_COLON) {
        menu.cmd_mode = true;
        menu.cmd_buf.clear();
        menu.cmd_msg_t = 0.0f;
        parser.reset();
        return;
    }

    if (sc == SDL_SCANCODE_SPACE) {
        trigger_hero_attack();
        return;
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
        return;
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

} // namespace uw
