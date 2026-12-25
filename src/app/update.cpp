#include "app/app.hpp"

#include "core/config.hpp"
#include "core/hero_death.hpp"
#include "render/camera.hpp"
#include "sys/input.hpp"

#include <algorithm>

namespace uw {

void App::snap_camera() {
    hero.snap_prev();
    cam_x = target_cam_x(floor, hero);
    cam_y = target_cam_y(floor, hero);
    prev_cam_x = cam_x;
    prev_cam_y = cam_y;
}

void App::update() {
    const float time_scale =
        settings.control_mode == ControlMode::Vim && parser.has_pending() ? kSlowMoScale : 1.0f;
    while (accumulator >= kFixedStepSeconds) {
        if (menu.screen == Screen::Playing) {
            const float dt = static_cast<float>(kFixedStepSeconds);
            hero.snap_prev();
            prev_cam_x = cam_x;
            prev_cam_y = cam_y;
            const auto poll_held = [&]() -> StickDir {
                if (settings.control_mode == ControlMode::Normal) {
                    return keyboard_normal_dir();
                }
                if (settings.control_mode == ControlMode::Controller) {
                    return gamepad.held_dir(settings.controller_deadzone);
                }
                return StickDir{};
            };
            if (!freeze_combat_preview && progress.lives > 0 && !progress.finished && !hero.dying &&
                !hero.moving && !hero.attacking) {
                const StickDir held = poll_held();
                if (held.dx != 0 || held.dy != 0) {
                    step_hero_direct(held.dx, held.dy);
                }
            }
            const bool on_plate = !hero.dying && floor.at(hero.tile_x, hero.tile_y) == Tile::Plate;
            if (on_plate) {
                progress.gate_timer = kGateGraceSeconds;
                progress.complete(11);
            } else if (progress.gate_timer > 0.0f) {
                progress.gate_timer = std::max(0.0f, progress.gate_timer - dt * time_scale);
            }

            hero.arrived = false;
            if (!freeze_combat_preview) {
                collect_thrall_solids(thralls, solid_enemies);
                hero.update(dt, floor, progress.gate_timer > 0.0f, solid_enemies);
                if (hero.death_respawn_ready) {
                    hero.spawn(floor);
                    hero.invuln_t = kHeroInvulnDuration;
                    hero.respawn_fade_t = kHeroRespawnFadeDur;
                    snap_camera();
                }
                if (hero.dying && hero.death_kind == HeroDeathKind::Combat) {
                    if (hero.death_rumble_stage == 0 && hero.death_t >= kHeroDeathHitstop) {
                        hero.death_rumble_stage = 1;
                        gamepad.rumble(settings.controller_rumble, 60000, 52000, 280);
                    } else if (hero.death_rumble_stage == 1 && hero.death_t >= 1.12f) {
                        hero.death_rumble_stage = 2;
                        gamepad.rumble(settings.controller_rumble, 38000, 12000, 160);
                    }
                }
                if (hero.arrived && !hero.moving && !hero.dying && progress.lives > 0 &&
                    !progress.finished && !hero.attacking) {
                    const StickDir held = poll_held();
                    if (held.dx != 0 || held.dy != 0) {
                        step_hero_direct(held.dx, held.dy);
                    }
                }
                const int prev_lives = progress.lives;
                int prev_enemy_hp = 0;
                for (const Thrall& thrall : thralls) {
                    if (!thrall.removed) {
                        prev_enemy_hp += std::max(0, thrall.hp);
                    }
                }
                bool combat_gameover = false;
                update_thralls(thralls, hero, progress, skull_wisps, floor, audio, dt, time_scale,
                               combat_gameover);
                int cur_enemy_hp = 0;
                for (const Thrall& thrall : thralls) {
                    if (!thrall.removed) {
                        cur_enemy_hp += std::max(0, thrall.hp);
                    }
                }
                if (progress.lives < prev_lives) {
                    const Uint32 rumble_ms = progress.lives <= 0 ? 140U : 220U;
                    gamepad.rumble(settings.controller_rumble, 52000, 40000, rumble_ms);
                } else if (cur_enemy_hp < prev_enemy_hp) {
                    gamepad.rumble(settings.controller_rumble, 16000, 26000, 95);
                }
                if (combat_gameover) {
                    parser.reset();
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

            if (!hero.dying && (hero.arrived || !hero.moving)) {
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
                    progress.seal_crack_t =
                        progress.lives <= 0 ? kSealCrackLethalDuration : kSealCrackDuration;
                    gamepad.rumble(settings.controller_rumble, 50000, 36000, 280);
                    parser.reset();
                    hero.start_death(HeroDeathKind::Pit, progress.lives <= 0);
                    if (progress.lives <= 0) {
                        menu.gameover_sel = 0;
                        menu.cmd_mode = false;
                        menu.cmd_buf.clear();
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
            if (!hero.dying) {
                const float desired_cam_x = target_cam_x(floor, hero);
                const float desired_cam_y = target_cam_y(floor, hero);
                const float blend = std::min(1.0f, dt * 6.5f);
                cam_x += (desired_cam_x - cam_x) * blend;
                cam_y += (desired_cam_y - cam_y) * blend;
            }
        }
        accumulator -= kFixedStepSeconds;
    }
}

} // namespace uw
