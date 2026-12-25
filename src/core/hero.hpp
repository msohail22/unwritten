#pragma once

#include "core/collision.hpp"
#include "core/config.hpp"
#include "core/floor.hpp"
#include "vim_parser.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>

namespace uw {

enum class HeroDeathKind : std::uint8_t { None, Combat, Pit };

struct Hero {
    int tile_x = 1;
    int tile_y = 1;
    int from_x = 1;
    int from_y = 1;
    float prev_x = 1.0f;
    float prev_y = 1.0f;
    float interp_alpha = 1.0f;
    int facing = kDirS;
    bool moving = false;
    bool sprinting = false;
    float move_t = 0.0f;
    float move_grace_t = 0.0f;
    float anim_time = 0.0f;
    float run_phase = 0.0f;
    int queued_steps = 0;
    int queued_dx = 0;
    int queued_dy = 0;
    bool arrived = false;
    int arrived_x = 1;
    int arrived_y = 1;
    bool stepped = false;
    bool attacking = false;
    float attack_t = 0.0f;
    int attack_id = 0;
    float invuln_t = 0.0f;
    float hurt_flash_t = 0.0f;
    bool dying = false;
    HeroDeathKind death_kind = HeroDeathKind::None;
    bool death_lethal = false;
    float death_t = 0.0f;
    bool death_respawn_ready = false;
    bool death_flip_x = false;
    float death_off_x = 0.0f;
    float death_off_y = 0.0f;
    float death_kb_vx = 0.0f;
    float death_kb_vy = 0.0f;
    float death_hit_dx = 1.0f;
    float death_hit_dy = 0.0f;
    int death_ledge_dx = 0;
    int death_ledge_dy = 0;
    int death_rumble_stage = 0;
    float respawn_fade_t = 0.0f;

    void spawn(const Floor& floor) {
        tile_x = floor.spawn_x;
        tile_y = floor.spawn_y;
        from_x = tile_x;
        from_y = tile_y;
        prev_x = static_cast<float>(tile_x);
        prev_y = static_cast<float>(tile_y);
        interp_alpha = 1.0f;
        moving = false;
        sprinting = false;
        move_t = 0.0f;
        move_grace_t = 0.0f;
        run_phase = 0.0f;
        queued_steps = 0;
        arrived = false;
        stepped = false;
        attacking = false;
        attack_t = 0.0f;
        invuln_t = 0.0f;
        hurt_flash_t = 0.0f;
        dying = false;
        death_kind = HeroDeathKind::None;
        death_lethal = false;
        death_t = 0.0f;
        death_respawn_ready = false;
        death_flip_x = false;
        death_off_x = 0.0f;
        death_off_y = 0.0f;
        death_kb_vx = 0.0f;
        death_kb_vy = 0.0f;
        death_hit_dx = 1.0f;
        death_hit_dy = 0.0f;
        death_ledge_dx = 0;
        death_ledge_dy = 0;
        death_rumble_stage = 0;
        respawn_fade_t = 0.0f;
    }

    void start_death(HeroDeathKind kind, bool lethal, float hit_dx = 1.0f, float hit_dy = 0.0f) {
        const int ledge_dx = tile_x - from_x;
        const int ledge_dy = tile_y - from_y;
        from_x = tile_x;
        from_y = tile_y;
        prev_x = static_cast<float>(tile_x);
        prev_y = static_cast<float>(tile_y);
        moving = false;
        sprinting = false;
        move_t = 0.0f;
        move_grace_t = 0.0f;
        queued_steps = 0;
        arrived = false;
        stepped = false;
        attacking = false;
        attack_t = 0.0f;
        dying = true;
        death_kind = kind;
        death_lethal = lethal;
        death_t = 0.0f;
        death_respawn_ready = false;
        death_off_x = 0.0f;
        death_off_y = 0.0f;
        death_rumble_stage = 0;
        const float len = std::sqrt(hit_dx * hit_dx + hit_dy * hit_dy);
        if (len > 0.01f) {
            death_hit_dx = hit_dx / len;
            death_hit_dy = hit_dy / len;
        } else {
            death_hit_dx = facing == kDirW ? -1.0f : 1.0f;
            death_hit_dy = 0.0f;
        }
        death_flip_x = death_hit_dx < -0.05f;
        if (kind == HeroDeathKind::Combat) {
            death_kb_vx = death_hit_dx * kHeroDeathKbSpeed;
            death_kb_vy = death_hit_dy * kHeroDeathKbSpeed;
        } else {
            death_kb_vx = 0.0f;
            death_kb_vy = 0.0f;
        }
        if (ledge_dx != 0 || ledge_dy != 0) {
            death_ledge_dx = ledge_dx;
            death_ledge_dy = ledge_dy;
        } else {
            death_ledge_dx = facing == kDirE ? 1 : (facing == kDirW ? -1 : 0);
            death_ledge_dy = facing == kDirS ? 1 : (facing == kDirN ? -1 : 0);
        }
    }

    bool death_hitstop() const {
        return dying && death_kind == HeroDeathKind::Combat && death_t < kHeroDeathHitstop;
    }

    void start_attack(int dir) {
        if (dying) {
            return;
        }
        facing = dir;
        if (moving) {
            from_x = tile_x;
            from_y = tile_y;
            moving = false;
            move_t = 0.0f;
        }
        sprinting = false;
        move_grace_t = 0.0f;
        queued_steps = 0;
        attacking = true;
        attack_t = 0.0f;
        ++attack_id;
    }

    int attack_frame() const {
        return std::clamp(static_cast<int>(attack_t / kHeroAttackFrameDur), 0, kHeroFrames - 1);
    }

    bool attack_hitbox_active() const {
        const int frame = attack_frame();
        return attacking && (frame == 1 || frame == 2);
    }

    bool step(int dx, int dy, const Floor& floor, bool gate_open,
              std::span<const SolidPoint> solids = {}) {
        const int nx = tile_x + dx;
        const int ny = tile_y + dy;
        if (!floor.is_walkable(nx, ny, gate_open) ||
            step_blocked_by_solid(tile_x, tile_y, nx, ny, solids)) {
            queued_steps = 0;
            sprinting = false;
            move_grace_t = 0.0f;
            return false;
        }
        from_x = tile_x;
        from_y = tile_y;
        tile_x = nx;
        tile_y = ny;
        moving = true;
        move_t = 0.0f;
        move_grace_t = 0.0f;
        stepped = true;
        return true;
    }

    bool animating_move() const { return moving || move_grace_t > 0.0f; }

    bool is_running(const Floor& floor) const {
        return animating_move() && sprinting && floor.at(tile_x, tile_y) != Tile::Water;
    }

    void execute(const vim::Command& cmd, const Floor& floor, bool gate_open,
                 std::span<const SolidPoint> solids = {}) {
        if (dying) {
            return;
        }
        int dx = 0;
        int dy = 0;
        int dir = facing;
        switch (cmd.motion) {
        case vim::Motion::Left:
            dx = -1;
            dir = kDirW;
            break;
        case vim::Motion::Down:
            dy = 1;
            dir = kDirS;
            break;
        case vim::Motion::Up:
            dy = -1;
            dir = kDirN;
            break;
        case vim::Motion::Right:
            dx = 1;
            dir = kDirE;
            break;
        case vim::Motion::None:
            return;
        }
        if (cmd.op == vim::Operator::Delete) {
            if (!attacking) {
                start_attack(dir);
            }
            return;
        }
        if (attacking) {
            return;
        }
        facing = dir;
        const bool continuing = moving || move_grace_t > 0.0f;
        const bool want_sprint = cmd.count > 1 || continuing;
        if (!continuing || (want_sprint && !sprinting)) {
            run_phase = 0.0f;
        }
        sprinting = want_sprint;
        move_grace_t = 0.0f;
        if (moving && dx == queued_dx && dy == queued_dy) {
            queued_steps += cmd.count;
        } else {
            queued_dx = dx;
            queued_dy = dy;
            queued_steps = cmd.count;
        }
        if (!moving && step(dx, dy, floor, gate_open, solids)) {
            --queued_steps;
        }
    }

    void update(float dt, const Floor& floor, bool gate_open,
                std::span<const SolidPoint> solids = {}) {
        anim_time += dt;
        if (invuln_t > 0.0f) {
            invuln_t = std::max(0.0f, invuln_t - dt);
        }
        if (hurt_flash_t > 0.0f) {
            hurt_flash_t = std::max(0.0f, hurt_flash_t - dt);
        }
        if (respawn_fade_t > 0.0f) {
            respawn_fade_t = std::max(0.0f, respawn_fade_t - dt);
        }
        if (dying) {
            death_t += dt;
            if (death_kind == HeroDeathKind::Combat && death_t >= kHeroDeathHitstop &&
                (std::abs(death_kb_vx) > 0.01f || std::abs(death_kb_vy) > 0.01f)) {
                const float cand_x = static_cast<float>(tile_x) + death_off_x + death_kb_vx * dt;
                const int check_x = static_cast<int>(std::round(cand_x));
                const int cur_y =
                    static_cast<int>(std::round(static_cast<float>(tile_y) + death_off_y));
                if (floor.is_walkable(check_x, cur_y, gate_open) &&
                    floor.at(check_x, cur_y) != Tile::Void) {
                    death_off_x += death_kb_vx * dt;
                } else {
                    death_kb_vx = 0.0f;
                }
                const float cand_y = static_cast<float>(tile_y) + death_off_y + death_kb_vy * dt;
                const int cur_x =
                    static_cast<int>(std::round(static_cast<float>(tile_x) + death_off_x));
                const int check_y = static_cast<int>(std::round(cand_y));
                if (floor.is_walkable(cur_x, check_y, gate_open) &&
                    floor.at(cur_x, check_y) != Tile::Void) {
                    death_off_y += death_kb_vy * dt;
                } else {
                    death_kb_vy = 0.0f;
                }
                const float drag = std::exp(-kHeroDeathKbDrag * dt);
                death_kb_vx *= drag;
                death_kb_vy *= drag;
            }
            if (death_kind == HeroDeathKind::Pit && !death_lethal &&
                death_t >= kHeroDeathPitRespawnDur) {
                death_respawn_ready = true;
            }
            return;
        }
        if (attacking) {
            attack_t += dt;
            if (attack_t >= kHeroAttackFrameDur * static_cast<float>(kHeroFrames)) {
                attacking = false;
                attack_t = 0.0f;
            }
            return;
        }
        if (!moving) {
            if (move_grace_t > 0.0f) {
                move_grace_t = std::max(0.0f, move_grace_t - dt);
                if (move_grace_t == 0.0f) {
                    sprinting = false;
                }
            }
            return;
        }
        const bool in_water = floor.at(tile_x, tile_y) == Tile::Water;
        const bool running = sprinting && !in_water;
        const float step_dur =
            in_water ? kWaterMoveDuration : (running ? kRunMoveDuration : kMoveDuration);
        const float anim_fps = in_water ? kWaterAnimFps : (running ? kRunAnimFps : kWalkAnimFps);
        run_phase += dt * anim_fps;
        move_t += dt / step_dur;
        if (move_t < 1.0f) {
            return;
        }
        const float overflow = move_t - 1.0f;
        move_t = 1.0f;
        moving = false;
        from_x = tile_x;
        from_y = tile_y;
        arrived = true;
        arrived_x = tile_x;
        arrived_y = tile_y;
        if (queued_steps > 0) {
            if (step(queued_dx, queued_dy, floor, gate_open, solids)) {
                --queued_steps;
                move_t = std::min(overflow, 0.99f);
            }
        } else {
            move_grace_t = kMoveGraceDuration;
        }
    }

    float pos_x() const {
        if (dying) {
            return static_cast<float>(tile_x) + death_off_x;
        }
        return moving ? static_cast<float>(from_x) + static_cast<float>(tile_x - from_x) * move_t
                      : static_cast<float>(tile_x);
    }

    float pos_y() const {
        if (dying) {
            return static_cast<float>(tile_y) + death_off_y;
        }
        return moving ? static_cast<float>(from_y) + static_cast<float>(tile_y - from_y) * move_t
                      : static_cast<float>(tile_y);
    }

    void snap_prev() {
        prev_x = pos_x();
        prev_y = pos_y();
    }

    float render_x() const {
        const float cur = pos_x();
        return prev_x + (cur - prev_x) * interp_alpha;
    }

    float render_y() const {
        const float cur = pos_y();
        return prev_y + (cur - prev_y) * interp_alpha;
    }
};

} // namespace uw
