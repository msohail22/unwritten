#include "game/thrall.hpp"

#include "core/hero_death.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace uw {

int dir_from_vec(float dx, float dy) {
    if (std::abs(dx) >= std::abs(dy)) {
        return dx >= 0.0f ? kDirE : kDirW;
    }
    return dy >= 0.0f ? kDirS : kDirN;
}

bool thrall_can_stand(const Floor& floor, float wx, float wy, bool gate_open) {
    const int tx = static_cast<int>(std::round(wx));
    const int ty = static_cast<int>(std::round(wy));
    if (!floor.is_walkable(tx, ty, gate_open)) {
        return false;
    }
    const Tile tile = floor.at(tx, ty);
    return tile != Tile::Void && tile != Tile::Water;
}

bool thrall_is_solid(const Thrall& thrall) {
    return !thrall.removed && thrall.state != ThrallState::Dying &&
           thrall.state != ThrallState::Ash;
}

void collect_thrall_solids(const std::vector<Thrall>& thralls, std::vector<SolidPoint>& out) {
    out.clear();
    for (const Thrall& thrall : thralls) {
        if (thrall_is_solid(thrall)) {
            out.push_back(SolidPoint{thrall.x, thrall.y});
        }
    }
}

std::vector<Thrall> spawn_thralls(const Floor& floor) {
    std::vector<Thrall> out;
    out.reserve(floor.thrall_spawns.size());
    for (std::size_t spawn = 0; spawn < floor.thrall_spawns.size(); ++spawn) {
        const SpawnPoint sp = floor.thrall_spawns[spawn];
        Thrall thrall{};
        thrall.x = static_cast<float>(sp.x);
        thrall.y = static_cast<float>(sp.y);
        thrall.home_x = thrall.x;
        thrall.home_y = thrall.y;
        thrall.target_x = thrall.x;
        thrall.target_y = thrall.y;
        thrall.facing = kDirW;
        thrall.patrol_step = static_cast<int>(spawn);
        out.push_back(thrall);
    }
    return out;
}

void move_thrall_step(Thrall& thrall, float dx, float dy, const Floor& floor, bool gate_open,
                      float hero_x, float hero_y, bool block_hero) {
    constexpr float kMinD2 = kThrallHeroMinDist * kThrallHeroMinDist;
    const float cur_dx = thrall.x - hero_x;
    const float cur_dy = thrall.y - hero_y;
    const float cur_d2 = cur_dx * cur_dx + cur_dy * cur_dy;

    const float nx = thrall.x + dx;
    const float ndx = nx - hero_x;
    const float nx_d2 = ndx * ndx + cur_dy * cur_dy;
    if (thrall_can_stand(floor, nx, thrall.y, gate_open) &&
        (!block_hero || nx_d2 >= kMinD2 || nx_d2 > cur_d2)) {
        thrall.x = nx;
    }

    const float post_dx = thrall.x - hero_x;
    const float post_d2 = post_dx * post_dx + cur_dy * cur_dy;
    const float ny = thrall.y + dy;
    const float ndy = ny - hero_y;
    const float ny_d2 = post_dx * post_dx + ndy * ndy;
    if (thrall_can_stand(floor, thrall.x, ny, gate_open) &&
        (!block_hero || ny_d2 >= kMinD2 || ny_d2 > post_d2)) {
        thrall.y = ny;
    }
}

void update_thralls(std::vector<Thrall>& thralls, Hero& hero, Progress& progress,
                    std::vector<SkullWisp>& skull_wisps, const Floor& floor, Audio& audio, float dt,
                    float time_scale, bool& triggered_gameover) {
    const float death_scale = hero_death_enemy_scale(hero);
    if (death_scale <= 0.0001f) {
        return;
    }
    const float hx = hero.render_x();
    const float hy = hero.render_y();
    const bool gate_open = progress.gate_timer > 0.0f;
    const bool hero_alive = progress.lives > 0 && !progress.finished && !hero.dying;
    const float ai_dt = dt * time_scale * death_scale;

    if (hero.attack_hitbox_active()) {
        const float fx = hero.facing == kDirE ? 1.0f : (hero.facing == kDirW ? -1.0f : 0.0f);
        const float fy = hero.facing == kDirS ? 1.0f : (hero.facing == kDirN ? -1.0f : 0.0f);
        for (Thrall& thrall : thralls) {
            if (thrall.removed || thrall.state == ThrallState::Dying ||
                thrall.state == ThrallState::Ash || thrall.last_hero_swing == hero.attack_id) {
                continue;
            }
            const float dx = thrall.x - hx;
            const float dy = thrall.y - hy;
            const float fwd = dx * fx + dy * fy;
            const float side = std::abs(dx * (-fy) + dy * fx);
            if (fwd >= -0.25f && fwd <= kHeroAttackRange && side <= kHeroAttackHalfWidth) {
                thrall.last_hero_swing = hero.attack_id;
                --thrall.hp;
                thrall.hit_flash_t = 0.18f;
                const float len = std::sqrt(dx * dx + dy * dy);
                const float nx = len > 0.01f ? dx / len : fx;
                const float ny = len > 0.01f ? dy / len : fy;
                thrall.kb_vx = nx * 6.5f;
                thrall.kb_vy = ny * 6.5f;
                thrall.kb_t = 0.14f;
                if (thrall.hp <= 0) {
                    thrall.state = ThrallState::Dying;
                    thrall.state_t = 0.0f;
                    skull_wisps.push_back(SkullWisp{thrall.x, thrall.y, 0.0f, false});
                    audio.play_thrall_die();
                } else {
                    if (thrall.state == ThrallState::Attack &&
                        thrall.state_t < kThrallAttackFrameDur * 2.0f) {
                        thrall.state = ThrallState::Chase;
                        thrall.state_t = 0.0f;
                        thrall.attack_cd = 0.35f;
                    }
                    audio.play_thrall_hit();
                }
            }
        }
    }

    static constexpr std::array<std::pair<float, float>, 4> kPatrolOffsets = {
        std::pair<float, float>{-2.2f, 0.0f},
        std::pair<float, float>{2.2f, 0.0f},
        std::pair<float, float>{0.0f, -1.6f},
        std::pair<float, float>{0.0f, 1.6f},
    };

    for (std::size_t index = 0; index < thralls.size(); ++index) {
        Thrall& thrall = thralls[index];
        if (thrall.removed) {
            continue;
        }
        if (thrall.hit_flash_t > 0.0f) {
            thrall.hit_flash_t = std::max(0.0f, thrall.hit_flash_t - dt);
        }
        if (thrall.attack_cd > 0.0f) {
            thrall.attack_cd = std::max(0.0f, thrall.attack_cd - ai_dt);
        }
        if (thrall.kb_t > 0.0f) {
            const float step_t = std::min(dt, thrall.kb_t);
            move_thrall_step(thrall, thrall.kb_vx * step_t, thrall.kb_vy * step_t, floor, gate_open,
                             hx, hy, hero_alive);
            thrall.kb_t = std::max(0.0f, thrall.kb_t - dt);
        }

        if (thrall.state == ThrallState::Dying) {
            thrall.state_t += dt;
            if (thrall.state_t >= kThrallDeathFrameDur * static_cast<float>(kHeroFrames)) {
                thrall.state = ThrallState::Ash;
                thrall.state_t = 0.0f;
            }
            continue;
        }
        if (thrall.state == ThrallState::Ash) {
            thrall.state_t += dt;
            if (thrall.state_t >= kThrallAshHold + kThrallAshFade) {
                thrall.removed = true;
            }
            continue;
        }

        const float dx_h = hx - thrall.x;
        const float dy_h = hy - thrall.y;
        const float dist_h = std::sqrt(dx_h * dx_h + dy_h * dy_h);

        if (hero_alive && dist_h < kThrallHeroMinDist) {
            const float push = kThrallHeroMinDist - dist_h;
            const float ux = dist_h > 0.001f ? -dx_h / dist_h : 1.0f;
            const float uy = dist_h > 0.001f ? -dy_h / dist_h : 0.0f;
            move_thrall_step(thrall, ux * push, uy * push, floor, gate_open, hx, hy, false);
        }

        if (thrall.state == ThrallState::Attack) {
            thrall.state_t += ai_dt;
            if (!thrall.attack_did_hit && thrall.state_t >= kThrallAttackFrameDur * 2.0f) {
                thrall.attack_did_hit = true;
                if (hero_alive && hero.invuln_t <= 0.0f && dist_h <= kThrallHitRange) {
                    progress.lives = std::max(0, progress.lives - 1);
                    progress.seal_crack_idx = progress.lives;
                    progress.seal_crack_t =
                        progress.lives <= 0 ? kSealCrackLethalDuration : kSealCrackDuration;
                    progress.dirty = true;
                    hero.invuln_t = kHeroInvulnDuration;
                    hero.hurt_flash_t = 0.22f;
                    if (progress.lives <= 0) {
                        hero.start_death(HeroDeathKind::Combat, true, dx_h, dy_h);
                        triggered_gameover = true;
                    } else {
                        const int kbx =
                            std::abs(dx_h) >= std::abs(dy_h) ? (dx_h >= 0.0f ? 1 : -1) : 0;
                        const int kby =
                            std::abs(dy_h) > std::abs(dx_h) ? (dy_h >= 0.0f ? 1 : -1) : 0;
                        const int nx = hero.tile_x + kbx;
                        const int ny = hero.tile_y + kby;
                        std::vector<SolidPoint> solids;
                        collect_thrall_solids(thralls, solids);
                        if (floor.is_walkable(nx, ny, gate_open) &&
                            floor.at(nx, ny) != Tile::Void &&
                            !step_blocked_by_solid(hero.tile_x, hero.tile_y, nx, ny, solids)) {
                            hero.from_x = hero.tile_x;
                            hero.from_y = hero.tile_y;
                            hero.tile_x = nx;
                            hero.tile_y = ny;
                            hero.moving = true;
                            hero.move_t = 0.35f;
                            hero.queued_steps = 0;
                        }
                    }
                }
            }
            if (thrall.state_t >= kThrallAttackFrameDur * static_cast<float>(kHeroFrames)) {
                if (hero.dying) {
                    thrall.state_t =
                        kThrallAttackFrameDur * (static_cast<float>(kHeroFrames) - 0.1f);
                } else {
                    thrall.state = ThrallState::Chase;
                    thrall.state_t = 0.0f;
                    thrall.attack_cd = kThrallAttackCooldown;
                }
            }
            continue;
        }

        if (thrall.state == ThrallState::Patrol) {
            if (hero_alive && dist_h <= kThrallAggroRange) {
                thrall.state = ThrallState::Chase;
                thrall.state_t = 0.0f;
                thrall.patrol_moving = false;
                continue;
            }
            if (!thrall.patrol_moving) {
                thrall.state_t += ai_dt;
                if (thrall.state_t >= 0.85f) {
                    thrall.state_t = 0.0f;
                    const auto [ox, oy_off] =
                        kPatrolOffsets[static_cast<std::size_t>(thrall.patrol_step) %
                                       kPatrolOffsets.size()];
                    ++thrall.patrol_step;
                    const float cand_x = thrall.home_x + ox;
                    const float cand_y = thrall.home_y + oy_off;
                    if (thrall_can_stand(floor, cand_x, cand_y, gate_open)) {
                        thrall.target_x = cand_x;
                        thrall.target_y = cand_y;
                        thrall.patrol_moving = true;
                    }
                }
            } else {
                const float pdx = thrall.target_x - thrall.x;
                const float pdy = thrall.target_y - thrall.y;
                const float pdist = std::sqrt(pdx * pdx + pdy * pdy);
                if (pdist <= 0.12f) {
                    thrall.patrol_moving = false;
                    thrall.state_t = 0.0f;
                } else {
                    const float vx = (pdx / pdist) * kThrallPatrolSpeed;
                    const float vy = (pdy / pdist) * kThrallPatrolSpeed;
                    thrall.facing = dir_from_vec(vx, vy);
                    const float prev_x = thrall.x;
                    const float prev_y = thrall.y;
                    move_thrall_step(thrall, vx * ai_dt, vy * ai_dt, floor, gate_open, hx, hy,
                                     hero_alive);
                    thrall.anim_phase += ai_dt * kThrallWalkAnimFps * 0.78f;
                    if (std::abs(thrall.x - prev_x) + std::abs(thrall.y - prev_y) <
                        0.001f * ai_dt) {
                        thrall.patrol_moving = false;
                        thrall.state_t = 0.0f;
                    }
                }
            }
            continue;
        }

        if (!hero_alive || dist_h > kThrallDeaggroRange) {
            if (!hero.dying) {
                thrall.state = ThrallState::Patrol;
                thrall.state_t = 0.0f;
                thrall.patrol_moving = false;
            }
            continue;
        }
        if (dist_h <= kThrallMeleeRange && thrall.attack_cd <= 0.0f) {
            thrall.facing = dir_from_vec(dx_h, dy_h);
            thrall.state = ThrallState::Attack;
            thrall.state_t = 0.0f;
            thrall.attack_did_hit = false;
            continue;
        }
        if (dist_h > kThrallHeroMinDist) {
            float vx = (dx_h / dist_h) * kThrallChaseSpeed;
            float vy = (dy_h / dist_h) * kThrallChaseSpeed;
            for (std::size_t other_index = 0; other_index < thralls.size(); ++other_index) {
                if (other_index == index) {
                    continue;
                }
                const Thrall& other = thralls[other_index];
                if (other.removed || other.state == ThrallState::Dying ||
                    other.state == ThrallState::Ash) {
                    continue;
                }
                const float sdx = thrall.x - other.x;
                const float sdy = thrall.y - other.y;
                const float sd = std::sqrt(sdx * sdx + sdy * sdy);
                if (sd > 0.001f && sd < 1.05f) {
                    const float push = (1.05f - sd) * 2.4f;
                    vx += (sdx / sd) * push;
                    vy += (sdy / sd) * push;
                }
            }
            thrall.facing = dir_from_vec(dx_h, dy_h);
            move_thrall_step(thrall, vx * ai_dt, vy * ai_dt, floor, gate_open, hx, hy, hero_alive);
            thrall.anim_phase += ai_dt * kThrallWalkAnimFps;
        } else {
            thrall.facing = dir_from_vec(dx_h, dy_h);
        }
    }
}

} // namespace uw
