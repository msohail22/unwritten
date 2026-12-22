#include "core/controls.hpp"

#include <cassert>
#include <string_view>

int main() {
    assert(uw::clamp_deadzone_pct(0) == uw::kMinDeadzonePct);
    assert(uw::clamp_deadzone_pct(25) == 25);
    assert(uw::clamp_deadzone_pct(90) == uw::kMaxDeadzonePct);

    {
        const uw::StickDir dir = uw::stick_to_dir(0, 0, 25);
        assert(dir.dx == 0 && dir.dy == 0);
    }
    {
        const uw::StickDir dir = uw::stick_to_dir(5000, -4000, 25);
        assert(dir.dx == 0 && dir.dy == 0);
    }
    {
        const uw::StickDir dir = uw::stick_to_dir(15000, 4000, 25);
        assert(dir.dx == 1 && dir.dy == 0);
    }
    {
        const uw::StickDir dir = uw::stick_to_dir(-15000, 14000, 25);
        assert(dir.dx == -1 && dir.dy == 0);
    }
    {
        const uw::StickDir dir = uw::stick_to_dir(4000, 20000, 25);
        assert(dir.dx == 0 && dir.dy == 1);
    }
    {
        const uw::StickDir dir = uw::stick_to_dir(-4000, -20000, 25);
        assert(dir.dx == 0 && dir.dy == -1);
    }
    {
        const uw::StickDir low = uw::stick_to_dir(10000, 0, 20);
        const uw::StickDir high = uw::stick_to_dir(10000, 0, 50);
        assert(low.dx == 1 && low.dy == 0);
        assert(high.dx == 0 && high.dy == 0);
    }

    assert(uw::control_mode_from_int(0) == uw::ControlMode::Vim);
    assert(uw::control_mode_from_int(1) == uw::ControlMode::Normal);
    assert(uw::control_mode_from_int(2) == uw::ControlMode::Controller);
    assert(uw::control_mode_from_int(99) == uw::ControlMode::Vim);
    assert(uw::control_mode_from_int(-1) == uw::ControlMode::Vim);

    assert(std::string_view(uw::control_mode_label(uw::ControlMode::Vim)) == "Vim");
    assert(std::string_view(uw::control_mode_label(uw::ControlMode::Normal)) == "Normal");
    assert(std::string_view(uw::control_mode_label(uw::ControlMode::Controller)) == "Controller");
    return 0;
}
