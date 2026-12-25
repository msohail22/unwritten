#include "ui/debug_scenes.hpp"

#include "core/config.hpp"
#include "ui/menu.hpp"

#include <cstring>
#include <string_view>

namespace uw {

void apply_screen_arg(int argc, char** argv, MenuState& menu, Settings& settings,
                      Progress& progress, Hero& hero, std::vector<Thrall>& thralls,
                      bool& freeze_combat_preview, std::string& shot_path) {
    for (int arg_index = 1; arg_index + 1 < argc; ++arg_index) {
        if (std::strcmp(argv[arg_index], "--shot") == 0) {
            shot_path = argv[arg_index + 1];
            continue;
        }
        if (std::strcmp(argv[arg_index], "--screen") == 0) {
            const std::string_view arg(argv[arg_index + 1]);
            if (arg == "splash") {
                menu.screen = Screen::Splash;
                menu.splash_t = 0.5f;
            } else if (arg == "title") {
                menu.screen = Screen::Title;
            } else if (arg == "slots") {
                menu.screen = Screen::SaveSlots;
            } else if (arg == "intro1") {
                menu.screen = Screen::Intro;
                menu.intro_slide = 0;
                menu.intro_t = intro_slide_ready_time(0) + 0.6f;
            } else if (arg == "intro2") {
                menu.screen = Screen::Intro;
                menu.intro_slide = 1;
                menu.intro_t = intro_slide_ready_time(1) + 0.6f;
            } else if (arg == "intro3") {
                menu.screen = Screen::Intro;
                menu.intro_slide = 2;
                menu.intro_t = intro_slide_ready_time(2) + 0.6f;
            } else if (arg == "intro4") {
                menu.screen = Screen::Intro;
                menu.intro_slide = 3;
                menu.intro_t = intro_slide_ready_time(3) + 0.6f;
            } else if (arg == "settings") {
                menu.screen = Screen::Settings;
                menu.settings_tab = 0;
            } else if (arg == "settings_controls") {
                menu.screen = Screen::Settings;
                menu.settings_tab = 1;
            } else if (arg == "settings_audio") {
                menu.screen = Screen::Settings;
                menu.settings_tab = 2;
            } else if (arg == "settings_video") {
                menu.screen = Screen::Settings;
                menu.settings_tab = 3;
            } else if (arg == "normal_play") {
                settings.control_mode = ControlMode::Normal;
                settings.key_hints = true;
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x05U;
            } else if (arg == "controller_play") {
                settings.control_mode = ControlMode::Controller;
                settings.key_hints = true;
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x05U;
            } else if (arg == "pause") {
                menu.screen = Screen::Pause;
            } else if (arg == "play") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 1.6f;
            } else if (arg == "teach") {
                settings.control_mode = ControlMode::Vim;
                settings.key_hints = true;
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x05U;
            } else if (arg == "plaque") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 8;
                hero.tile_y = 6;
                hero.from_x = 8;
                hero.from_y = 6;
            } else if (arg == "cmd") {
                settings.control_mode = ControlMode::Vim;
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.lives = 4;
                progress.coins = 3;
                progress.coin_mask = 0x0EU;
                menu.cmd_mode = true;
                menu.cmd_buf = "wq";
            } else if (arg == "damaged") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.lives = 3;
                progress.coins = 3;
                progress.coin_mask = 0x0EU;
                progress.seal_crack_idx = 3;
                progress.seal_crack_t = 2.0f;
                progress.coin_glint_t = 2.0f;
            } else if (arg == "screen1") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 5;
                hero.tile_y = 11;
                hero.from_x = 5;
                hero.from_y = 11;
            } else if (arg == "screen1b") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 29;
                hero.tile_y = 11;
                hero.from_x = 29;
                hero.from_y = 11;
            } else if (arg == "catacombs") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 32;
                hero.tile_y = 30;
                hero.from_x = 32;
                hero.from_y = 30;
            } else if (arg == "screen2") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 89;
                hero.tile_y = 14;
                hero.from_x = 89;
                hero.from_y = 14;
            } else if (arg == "screen3") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 141;
                hero.tile_y = 13;
                hero.from_x = 141;
                hero.from_y = 13;
            } else if (arg == "screen4") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.gate_timer = 2.4f;
                hero.tile_x = 215;
                hero.tile_y = 30;
                hero.from_x = 215;
                hero.from_y = 30;
            } else if (arg == "bridge") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 58;
                hero.tile_y = 10;
                hero.from_x = 58;
                hero.from_y = 10;
                hero.facing = kDirN;
            } else if (arg == "run") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 57;
                hero.tile_y = 11;
                hero.from_x = 56;
                hero.from_y = 11;
                hero.facing = kDirE;
                hero.moving = true;
                hero.sprinting = true;
                hero.move_t = 0.45f;
                hero.run_phase = 1.5f;
                hero.queued_steps = 30;
                hero.queued_dx = 1;
                hero.queued_dy = 0;
            } else if (arg == "stairs") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 194;
                hero.tile_y = 40;
                hero.from_x = 194;
                hero.from_y = 40;
            } else if (arg == "sanctum") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 209;
                hero.tile_y = 47;
                hero.from_x = 209;
                hero.from_y = 47;
            } else if (arg == "cleared") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.done.fill(true);
                progress.presses = 420;
                progress.coins = 7;
                progress.lives = 4;
                progress.finished = true;
                hero.tile_x = 209;
                hero.tile_y = 43;
                hero.from_x = 209;
                hero.from_y = 43;
            } else if (arg == "gameover") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.lives = 0;
            } else if (arg == "combat") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.lives = 4;
                progress.coins = 2;
                progress.seal_crack_idx = 4;
                progress.seal_crack_t = 2.0f;
                hero.tile_x = 33;
                hero.tile_y = 11;
                hero.from_x = 33;
                hero.from_y = 11;
                hero.facing = kDirE;
                hero.attacking = true;
                hero.attack_t = kHeroAttackFrameDur * 2.25f;
                hero.attack_id = 1;
                thralls.clear();
                Thrall t0{};
                t0.x = 34.8f;
                t0.y = 11.0f;
                t0.home_x = 35.0f;
                t0.home_y = 11.0f;
                t0.facing = kDirW;
                t0.hp = 1;
                t0.state = ThrallState::Attack;
                t0.state_t = kThrallAttackFrameDur * 2.15f;
                t0.hit_flash_t = 0.14f;
                t0.last_hero_swing = 1;
                t0.attack_did_hit = true;
                thralls.push_back(t0);
                Thrall t1{};
                t1.x = 37.8f;
                t1.y = 12.6f;
                t1.home_x = 38.0f;
                t1.home_y = 12.6f;
                t1.facing = kDirW;
                t1.state = ThrallState::Chase;
                t1.anim_phase = 1.4f;
                thralls.push_back(t1);
                Thrall t2{};
                t2.x = 36.2f;
                t2.y = 9.4f;
                t2.home_x = 36.2f;
                t2.home_y = 9.4f;
                t2.facing = kDirS;
                t2.hp = 0;
                t2.state = ThrallState::Dying;
                t2.state_t = kThrallDeathFrameDur * 2.15f;
                thralls.push_back(t2);
                freeze_combat_preview = true;
            }
        }
    }
}

} // namespace uw
