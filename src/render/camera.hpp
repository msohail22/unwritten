#pragma once

#include "core/floor.hpp"
#include "core/hero.hpp"

#include <SDL3/SDL.h>

namespace uw {

float target_cam_x(const Floor& floor, const Hero& hero);

float target_cam_y(const Floor& floor, const Hero& hero);

SDL_FRect tile_rect(int x, int y, float cam_x, float oy);

} // namespace uw
