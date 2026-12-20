#pragma once

#include "core/config.hpp"

#include <array>
#include <cstdint>

namespace uw {

struct CoinBurst {
    int x = 0;
    int y = 0;
    float t = 0.0f;
};

struct Progress {
    std::array<bool, kTaskCount> done{};
    int presses = 0;
    int falls = 0;
    int lives = kMaxLives;
    int coins = 0;
    std::uint32_t coin_mask = 0;
    std::uint8_t step_mask = 0;
    float gate_timer = 0.0f;
    float clear_flash = 0.0f;
    float damage_flash = 0.0f;
    float seal_crack_t = 0.0f;
    int seal_crack_idx = -1;
    float coin_glint_t = 0.0f;
    int last_task = 0;
    bool dirty = false;
    bool finished = false;

    bool step_learned() const { return (step_mask & 0x0FU) == 0x0FU; }

    bool coin_present(int coin_id) const {
        return coin_id > 0 && coin_id <= 31 &&
               (coin_mask & (1U << static_cast<unsigned>(coin_id - 1))) == 0U;
    }

    int cleared() const {
        int count = 0;
        for (const bool mark : done) {
            count += mark ? 1 : 0;
        }
        return count;
    }

    bool ready() const {
        for (int task = 0; task < kTaskCount - 1; ++task) {
            if (!done[static_cast<std::size_t>(task)]) {
                return false;
            }
        }
        return true;
    }

    void complete(int task) {
        if (task < 1 || task > kTaskCount || done[static_cast<std::size_t>(task - 1)]) {
            return;
        }
        done[static_cast<std::size_t>(task - 1)] = true;
        last_task = task;
        clear_flash = 1.6f;
    }
};

} // namespace uw
