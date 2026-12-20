#pragma once

#include "core/config.hpp"
#include "core/floor.hpp"
#include "vim_parser.hpp"

#include <algorithm>

namespace uw {

struct Hero {
    int tile_x = 1;
    int tile_y = 1;
    int from_x = 1;
    int from_y = 1;
    int facing = kDirS;
    bool moving = false;
    float move_t = 0.0f;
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

    void spawn(const Floor& floor) {
        tile_x = floor.spawn_x;
        tile_y = floor.spawn_y;
        from_x = tile_x;
        from_y = tile_y;
        moving = false;
        move_t = 0.0f;
        run_phase = 0.0f;
        queued_steps = 0;
        arrived = false;
        stepped = false;
        attacking = false;
        attack_t = 0.0f;
        invuln_t = 0.0f;
        hurt_flash_t = 0.0f;
    }

    void start_attack(int dir) {
        facing = dir;
        if (moving) {
            from_x = tile_x;
            from_y = tile_y;
            moving = false;
            move_t = 0.0f;
        }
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

    bool step(int dx, int dy, const Floor& floor, bool gate_open) {
        const int nx = tile_x + dx;
        const int ny = tile_y + dy;
        if (!floor.is_walkable(nx, ny, gate_open)) {
            queued_steps = 0;
            return false;
        }
        from_x = tile_x;
        from_y = tile_y;
        tile_x = nx;
        tile_y = ny;
        moving = true;
        move_t = 0.0f;
        stepped = true;
        return true;
    }

    void execute(const vim::Command& cmd, const Floor& floor, bool gate_open) {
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
        if (moving && dx == queued_dx && dy == queued_dy) {
            queued_steps += cmd.count;
        } else {
            queued_dx = dx;
            queued_dy = dy;
            queued_steps = cmd.count;
        }
        if (!moving && step(dx, dy, floor, gate_open)) {
            --queued_steps;
        }
    }

    void update(float dt, const Floor& floor, bool gate_open) {
        anim_time += dt;
        if (invuln_t > 0.0f) {
            invuln_t = std::max(0.0f, invuln_t - dt);
        }
        if (hurt_flash_t > 0.0f) {
            hurt_flash_t = std::max(0.0f, hurt_flash_t - dt);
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
            return;
        }
        const bool in_water = floor.at(from_x, from_y) == Tile::Water;
        const float step_dur = in_water ? kWaterMoveDuration : kMoveDuration;
        run_phase += dt * (in_water ? kWaterAnimFps : kRunAnimFps);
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
        if (queued_steps > 0 && step(queued_dx, queued_dy, floor, gate_open)) {
            --queued_steps;
            move_t = std::min(overflow, 0.99f);
        }
    }

    float render_x() const {
        return moving ? static_cast<float>(from_x) + static_cast<float>(tile_x - from_x) * move_t
                      : static_cast<float>(tile_x);
    }

    float render_y() const {
        return moving ? static_cast<float>(from_y) + static_cast<float>(tile_y - from_y) * move_t
                      : static_cast<float>(tile_y);
    }
};

} // namespace uw
