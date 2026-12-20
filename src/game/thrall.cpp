#include "game/thrall.hpp"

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

std::vector<Thrall> spawn_thralls(const Floor& floor) {
    std::vector<Thrall> out;
    out.reserve(floor.thrall_spawns.size());
    for (std::size_t i = 0; i < floor.thrall_spawns.size(); ++i) {
        const SpawnPoint sp = floor.thrall_spawns[i];
        Thrall t{};
        t.x = static_cast<float>(sp.x);
        t.y = static_cast<float>(sp.y);
        t.home_x = t.x;
        t.home_y = t.y;
        t.target_x = t.x;
        t.target_y = t.y;
        t.facing = kDirW;
        t.patrol_step = static_cast<int>(i);
        out.push_back(t);
    }
    return out;
}

void move_thrall_step(Thrall& t, float dx, float dy, const Floor& floor, bool gate_open) {
    const float nx = t.x + dx;
    if (thrall_can_stand(floor, nx, t.y, gate_open)) {
        t.x = nx;
    }
    const float ny = t.y + dy;
    if (thrall_can_stand(floor, t.x, ny, gate_open)) {
        t.y = ny;
    }
}

void update_thralls(std::vector<Thrall>& thralls, Hero& hero, Progress& progress,
                    const Floor& floor, Audio& audio, float dt, float time_scale,
                    bool& triggered_gameover) {
    const float hx = hero.render_x();
    const float hy = hero.render_y();
    const bool gate_open = progress.gate_timer > 0.0f;
    const bool hero_alive = progress.lives > 0 && !progress.finished;
    const float ai_dt = dt * time_scale;

    if (hero.attack_hitbox_active()) {
        const float fx = hero.facing == kDirE ? 1.0f : (hero.facing == kDirW ? -1.0f : 0.0f);
        const float fy = hero.facing == kDirS ? 1.0f : (hero.facing == kDirN ? -1.0f : 0.0f);
        for (Thrall& t : thralls) {
            if (t.removed || t.state == ThrallState::Dying || t.state == ThrallState::Ash ||
                t.last_hero_swing == hero.attack_id) {
                continue;
            }
            const float dx = t.x - hx;
            const float dy = t.y - hy;
            const float fwd = dx * fx + dy * fy;
            const float side = std::abs(dx * (-fy) + dy * fx);
            if (fwd >= -0.25f && fwd <= kHeroAttackRange && side <= kHeroAttackHalfWidth) {
                t.last_hero_swing = hero.attack_id;
                --t.hp;
                t.hit_flash_t = 0.18f;
                const float len = std::sqrt(dx * dx + dy * dy);
                const float nx = len > 0.01f ? dx / len : fx;
                const float ny = len > 0.01f ? dy / len : fy;
                t.kb_vx = nx * 6.5f;
                t.kb_vy = ny * 6.5f;
                t.kb_t = 0.14f;
                if (t.hp <= 0) {
                    t.state = ThrallState::Dying;
                    t.state_t = 0.0f;
                    audio.play_thrall_die();
                } else {
                    if (t.state == ThrallState::Attack &&
                        t.state_t < kThrallAttackFrameDur * 2.0f) {
                        t.state = ThrallState::Chase;
                        t.state_t = 0.0f;
                        t.attack_cd = 0.35f;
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

    for (std::size_t i = 0; i < thralls.size(); ++i) {
        Thrall& t = thralls[i];
        if (t.removed) {
            continue;
        }
        if (t.hit_flash_t > 0.0f) {
            t.hit_flash_t = std::max(0.0f, t.hit_flash_t - dt);
        }
        if (t.attack_cd > 0.0f) {
            t.attack_cd = std::max(0.0f, t.attack_cd - ai_dt);
        }
        if (t.kb_t > 0.0f) {
            const float step_t = std::min(dt, t.kb_t);
            move_thrall_step(t, t.kb_vx * step_t, t.kb_vy * step_t, floor, gate_open);
            t.kb_t = std::max(0.0f, t.kb_t - dt);
        }

        if (t.state == ThrallState::Dying) {
            t.state_t += dt;
            if (t.state_t >= kThrallDeathFrameDur * static_cast<float>(kHeroFrames)) {
                t.state = ThrallState::Ash;
                t.state_t = 0.0f;
            }
            continue;
        }
        if (t.state == ThrallState::Ash) {
            t.state_t += dt;
            if (t.state_t >= kThrallAshHold + kThrallAshFade) {
                t.removed = true;
            }
            continue;
        }

        const float dx_h = hx - t.x;
        const float dy_h = hy - t.y;
        const float dist_h = std::sqrt(dx_h * dx_h + dy_h * dy_h);

        if (t.state == ThrallState::Attack) {
            t.state_t += ai_dt;
            if (!t.attack_did_hit && t.state_t >= kThrallAttackFrameDur * 2.0f) {
                t.attack_did_hit = true;
                if (hero_alive && hero.invuln_t <= 0.0f && dist_h <= kThrallHitRange) {
                    progress.lives = std::max(0, progress.lives - 1);
                    progress.seal_crack_idx = progress.lives;
                    progress.seal_crack_t = kSealCrackDuration;
                    progress.damage_flash = 0.55f;
                    progress.dirty = true;
                    hero.invuln_t = kHeroInvulnDuration;
                    hero.hurt_flash_t = 0.22f;
                    audio.play_pit_fall();
                    if (progress.lives <= 0) {
                        hero.moving = false;
                        hero.queued_steps = 0;
                        hero.attacking = false;
                        triggered_gameover = true;
                    } else {
                        const int kbx =
                            std::abs(dx_h) >= std::abs(dy_h) ? (dx_h >= 0.0f ? 1 : -1) : 0;
                        const int kby =
                            std::abs(dy_h) > std::abs(dx_h) ? (dy_h >= 0.0f ? 1 : -1) : 0;
                        const int nx = hero.tile_x + kbx;
                        const int ny = hero.tile_y + kby;
                        if (floor.is_walkable(nx, ny, gate_open) &&
                            floor.at(nx, ny) != Tile::Void) {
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
            if (t.state_t >= kThrallAttackFrameDur * static_cast<float>(kHeroFrames)) {
                t.state = ThrallState::Chase;
                t.state_t = 0.0f;
                t.attack_cd = kThrallAttackCooldown;
            }
            continue;
        }

        if (t.state == ThrallState::Patrol) {
            if (hero_alive && dist_h <= kThrallAggroRange) {
                t.state = ThrallState::Chase;
                t.state_t = 0.0f;
                t.patrol_moving = false;
                continue;
            }
            if (!t.patrol_moving) {
                t.state_t += ai_dt;
                if (t.state_t >= 0.85f) {
                    t.state_t = 0.0f;
                    const auto [ox, oy_off] =
                        kPatrolOffsets[static_cast<std::size_t>(t.patrol_step) %
                                       kPatrolOffsets.size()];
                    ++t.patrol_step;
                    const float cand_x = t.home_x + ox;
                    const float cand_y = t.home_y + oy_off;
                    if (thrall_can_stand(floor, cand_x, cand_y, gate_open)) {
                        t.target_x = cand_x;
                        t.target_y = cand_y;
                        t.patrol_moving = true;
                    }
                }
            } else {
                const float pdx = t.target_x - t.x;
                const float pdy = t.target_y - t.y;
                const float pdist = std::sqrt(pdx * pdx + pdy * pdy);
                if (pdist <= 0.12f) {
                    t.patrol_moving = false;
                    t.state_t = 0.0f;
                } else {
                    const float vx = (pdx / pdist) * kThrallPatrolSpeed;
                    const float vy = (pdy / pdist) * kThrallPatrolSpeed;
                    t.facing = dir_from_vec(vx, vy);
                    const float prev_x = t.x;
                    const float prev_y = t.y;
                    move_thrall_step(t, vx * ai_dt, vy * ai_dt, floor, gate_open);
                    t.anim_phase += ai_dt * kThrallWalkAnimFps * 0.78f;
                    if (std::abs(t.x - prev_x) + std::abs(t.y - prev_y) < 0.001f * ai_dt) {
                        t.patrol_moving = false;
                        t.state_t = 0.0f;
                    }
                }
            }
            continue;
        }

        if (!hero_alive || dist_h > kThrallDeaggroRange) {
            t.state = ThrallState::Patrol;
            t.state_t = 0.0f;
            t.patrol_moving = false;
            continue;
        }
        if (dist_h <= kThrallMeleeRange && t.attack_cd <= 0.0f) {
            t.facing = dir_from_vec(dx_h, dy_h);
            t.state = ThrallState::Attack;
            t.state_t = 0.0f;
            t.attack_did_hit = false;
            continue;
        }
        if (dist_h > 0.75f) {
            float vx = (dx_h / dist_h) * kThrallChaseSpeed;
            float vy = (dy_h / dist_h) * kThrallChaseSpeed;
            for (std::size_t j = 0; j < thralls.size(); ++j) {
                if (j == i) {
                    continue;
                }
                const Thrall& other = thralls[j];
                if (other.removed || other.state == ThrallState::Dying ||
                    other.state == ThrallState::Ash) {
                    continue;
                }
                const float sdx = t.x - other.x;
                const float sdy = t.y - other.y;
                const float sd = std::sqrt(sdx * sdx + sdy * sdy);
                if (sd > 0.001f && sd < 1.05f) {
                    const float push = (1.05f - sd) * 2.4f;
                    vx += (sdx / sd) * push;
                    vy += (sdy / sd) * push;
                }
            }
            t.facing = dir_from_vec(dx_h, dy_h);
            move_thrall_step(t, vx * ai_dt, vy * ai_dt, floor, gate_open);
            t.anim_phase += ai_dt * kThrallWalkAnimFps;
        } else {
            t.facing = dir_from_vec(dx_h, dy_h);
        }
    }
}

} // namespace uw
