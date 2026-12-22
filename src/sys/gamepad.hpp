#pragma once

#include "core/controls.hpp"

#include <SDL3/SDL.h>

namespace uw {

struct Gamepad {
    SDL_Gamepad* pad = nullptr;
    SDL_JoystickID id = 0;
    StickDir menu_stick_prev{};
    float menu_repeat_t = 0.0f;

    void init();
    void destroy();
    void on_added(SDL_JoystickID which);
    void on_removed(SDL_JoystickID which);

    bool connected() const { return pad != nullptr; }
    const char* name() const;
    StickDir held_dir(int deadzone_pct) const;
    StickDir poll_menu_stick(float dt, int deadzone_pct);
    void rumble(bool enabled, Uint16 low, Uint16 high, Uint32 duration_ms);

  private:
    void open_first_available();
};

} // namespace uw
