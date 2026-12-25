#pragma once

#include "core/config.hpp"

#include <span>

namespace uw {

struct SolidPoint {
    float x = 0.0f;
    float y = 0.0f;
};

inline bool tile_blocked_by_solid(int tx, int ty, std::span<const SolidPoint> solids,
                                  float radius = kEnemyBlockRadius) {
    const float fx = static_cast<float>(tx);
    const float fy = static_cast<float>(ty);
    const float r2 = radius * radius;
    for (const SolidPoint& solid : solids) {
        const float dx = solid.x - fx;
        const float dy = solid.y - fy;
        if (dx * dx + dy * dy < r2) {
            return true;
        }
    }
    return false;
}

inline bool step_blocked_by_solid(int from_x, int from_y, int to_x, int to_y,
                                  std::span<const SolidPoint> solids) {
    if (tile_blocked_by_solid(to_x, to_y, solids, kEnemyBlockRadius)) {
        return true;
    }
    const float mid_x = (static_cast<float>(from_x) + static_cast<float>(to_x)) * 0.5f;
    const float mid_y = (static_cast<float>(from_y) + static_cast<float>(to_y)) * 0.5f;
    const float r2 = kEnemyStepMidRadius * kEnemyStepMidRadius;
    for (const SolidPoint& solid : solids) {
        const float dx = solid.x - mid_x;
        const float dy = solid.y - mid_y;
        if (dx * dx + dy * dy < r2) {
            return true;
        }
    }
    return false;
}

} // namespace uw
