#include "sys/gamepad.hpp"

namespace uw {

void Gamepad::open_first_available() {
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (ids == nullptr) {
        return;
    }
    for (int index = 0; index < count; ++index) {
        SDL_Gamepad* opened = SDL_OpenGamepad(ids[index]);
        if (opened != nullptr) {
            pad = opened;
            id = ids[index];
            break;
        }
    }
    SDL_free(ids);
}

void Gamepad::init() {
    open_first_available();
}

void Gamepad::destroy() {
    if (pad != nullptr) {
        SDL_CloseGamepad(pad);
        pad = nullptr;
        id = 0;
    }
}

void Gamepad::on_added(SDL_JoystickID which) {
    if (pad != nullptr) {
        return;
    }
    SDL_Gamepad* opened = SDL_OpenGamepad(which);
    if (opened != nullptr) {
        pad = opened;
        id = which;
    }
}

void Gamepad::on_removed(SDL_JoystickID which) {
    if (pad == nullptr || id != which) {
        return;
    }
    SDL_CloseGamepad(pad);
    pad = nullptr;
    id = 0;
    menu_stick_prev = StickDir{};
    menu_repeat_t = 0.0f;
    open_first_available();
}

const char* Gamepad::name() const {
    if (pad == nullptr) {
        return "None Connected";
    }
    const char* label = SDL_GetGamepadName(pad);
    return label != nullptr ? label : "Controller";
}

StickDir Gamepad::held_dir(int deadzone_pct) const {
    if (pad == nullptr) {
        return StickDir{};
    }
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) {
        return StickDir{-1, 0};
    }
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) {
        return StickDir{1, 0};
    }
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP)) {
        return StickDir{0, -1};
    }
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) {
        return StickDir{0, 1};
    }
    const int ax = static_cast<int>(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX));
    const int ay = static_cast<int>(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY));
    return stick_to_dir(ax, ay, deadzone_pct);
}

StickDir Gamepad::poll_menu_stick(float dt, int deadzone_pct) {
    if (pad == nullptr) {
        menu_stick_prev = StickDir{};
        menu_repeat_t = 0.0f;
        return StickDir{};
    }
    const int ax = static_cast<int>(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX));
    const int ay = static_cast<int>(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY));
    const StickDir cur = stick_to_dir(ax, ay, deadzone_pct);
    if (cur.dx == 0 && cur.dy == 0) {
        menu_stick_prev = StickDir{};
        menu_repeat_t = 0.0f;
        return StickDir{};
    }
    if (cur.dx != menu_stick_prev.dx || cur.dy != menu_stick_prev.dy) {
        menu_stick_prev = cur;
        menu_repeat_t = 0.34f;
        return cur;
    }
    menu_repeat_t -= dt;
    if (menu_repeat_t <= 0.0f) {
        menu_repeat_t = 0.14f;
        return cur;
    }
    return StickDir{};
}

void Gamepad::rumble(bool enabled, Uint16 low, Uint16 high, Uint32 duration_ms) {
    if (!enabled || pad == nullptr) {
        return;
    }
    SDL_RumbleGamepad(pad, low, high, duration_ms);
}

} // namespace uw
