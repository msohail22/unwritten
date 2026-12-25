#include "core/progress.hpp"

#include <cassert>

int main() {
    {
        uw::Progress prog{};
        assert(prog.skull_kills == 0);
        assert(!prog.skull_ready());
        assert(!prog.can_skull_heal());
        assert(!prog.trigger_skull_heal());

        prog.add_skull_kill();
        assert(prog.skull_kills == 1);
        assert(prog.skull_gain_t > 0.0f);
        assert(!prog.skull_ready());

        prog.add_skull_kill();
        assert(prog.skull_kills == 2);
        assert(!prog.skull_ready());

        prog.add_skull_kill();
        assert(prog.skull_kills == uw::kSkullMaxKills);
        assert(prog.skull_ready());

        prog.add_skull_kill();
        assert(prog.skull_kills == uw::kSkullMaxKills);
        assert(!prog.can_skull_heal());
        assert(!prog.trigger_skull_heal());
        assert(prog.skull_kills == uw::kSkullMaxKills);
    }

    {
        uw::Progress prog{};
        prog.lives = 3;
        prog.skull_kills = uw::kSkullMaxKills;
        assert(prog.can_skull_heal());
        assert(prog.trigger_skull_heal());
        assert(prog.lives == 4);
        assert(prog.skull_kills == 0);
        assert(prog.seal_repair_idx == 3);
        assert(prog.skull_burst_t == uw::kSkullBurstDuration);
        assert(prog.skull_surge_t == uw::kSkullSurgeDuration);
        assert(prog.seal_repair_t > uw::kSkullRepairDuration);

        prog.tick_skull_fx(1.0f);
        assert(prog.skull_burst_t == 0.0f);
        assert(prog.skull_surge_t == 0.0f);
        assert(prog.seal_repair_t == 0.0f);
        assert(prog.seal_repair_idx == -1);
    }

    {
        uw::Progress prog{};
        prog.lives = 0;
        prog.skull_kills = uw::kSkullMaxKills;
        assert(!prog.can_skull_heal());
        assert(!prog.trigger_skull_heal());
        assert(prog.lives == 0);
    }

    return 0;
}
