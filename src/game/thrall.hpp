#pragma once

#include "core/collision.hpp"
#include "core/config.hpp"
#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"
#include "sys/audio.hpp"

#include <cstdint>
#include <vector>

namespace uw {

enum class ThrallState : std::uint8_t { Patrol, Chase, Attack, Dying, Ash };

struct Thrall {
    float x = 0.0f;
    float y = 0.0f;
    float home_x = 0.0f;
    float home_y = 0.0f;
    float target_x = 0.0f;
    float target_y = 0.0f;
    int facing = kDirS;
    int hp = kThrallMaxHp;
    ThrallState state = ThrallState::Patrol;
    float state_t = 0.0f;
    float anim_phase = 0.0f;
    float attack_cd = 0.0f;
    float hit_flash_t = 0.0f;
    float kb_vx = 0.0f;
    float kb_vy = 0.0f;
    float kb_t = 0.0f;
    int last_hero_swing = 0;
    int patrol_step = 0;
    bool attack_did_hit = false;
    bool patrol_moving = false;
    bool removed = false;
};

int dir_from_vec(float dx, float dy);

bool thrall_can_stand(const Floor& floor, float wx, float wy, bool gate_open);

bool thrall_is_solid(const Thrall& thrall);

void collect_thrall_solids(const std::vector<Thrall>& thralls, std::vector<SolidPoint>& out);

std::vector<Thrall> spawn_thralls(const Floor& floor);

void update_thralls(std::vector<Thrall>& thralls, Hero& hero, Progress& progress,
                    std::vector<SkullWisp>& skull_wisps, const Floor& floor, Audio& audio, float dt,
                    float time_scale, bool& triggered_gameover);

} // namespace uw
