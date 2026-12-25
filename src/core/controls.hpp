#pragma once

#include <cstdint>

namespace uw {

enum class ControlMode : std::uint8_t { Vim = 0, Normal = 1, Controller = 2 };

struct StickDir {
    int dx = 0;
    int dy = 0;
};

constexpr int kMinDeadzonePct = 10;
constexpr int kMaxDeadzonePct = 60;
constexpr int kDefaultDeadzonePct = 25;
constexpr int kDeadzoneStepPct = 5;
constexpr int kAxisMax = 32767;

inline int clamp_deadzone_pct(int deadzone_pct) {
    if (deadzone_pct < kMinDeadzonePct) {
        return kMinDeadzonePct;
    }
    if (deadzone_pct > kMaxDeadzonePct) {
        return kMaxDeadzonePct;
    }
    return deadzone_pct;
}

inline StickDir stick_to_dir(int axis_x, int axis_y, int deadzone_pct) {
    const int clamped = clamp_deadzone_pct(deadzone_pct);
    const int threshold = (kAxisMax * clamped) / 100;
    const int abs_x = axis_x < 0 ? -axis_x : axis_x;
    const int abs_y = axis_y < 0 ? -axis_y : axis_y;
    if (abs_x < threshold && abs_y < threshold) {
        return StickDir{0, 0};
    }
    if (abs_x >= abs_y) {
        return StickDir{axis_x > 0 ? 1 : -1, 0};
    }
    return StickDir{0, axis_y > 0 ? 1 : -1};
}

inline ControlMode control_mode_from_int(int value) {
    if (value == 1) {
        return ControlMode::Normal;
    }
    if (value == 2) {
        return ControlMode::Controller;
    }
    return ControlMode::Vim;
}

inline const char* control_mode_label(ControlMode mode) {
    switch (mode) {
    case ControlMode::Vim:
        return "Vim";
    case ControlMode::Normal:
        return "Normal";
    case ControlMode::Controller:
        return "Controller";
    }
    return "Vim";
}

inline const char* control_mode_summary(ControlMode mode) {
    switch (mode) {
    case ControlMode::Vim:
        return "hjkl Move   |   d+dir / Space Attack   |   :u Heal   |   :w :wq   |   Esc Pause";
    case ControlMode::Normal:
        return "WASD or Arrows Move   |   Space Attack   |   F Heal   |   Esc Pause";
    case ControlMode::Controller:
        return "Stick or D-Pad Move   |   A / X / RB Attack   |   B / LB Heal   |   Start Pause";
    }
    return "";
}

} // namespace uw
