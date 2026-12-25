#pragma once

#include "core/hero.hpp"
#include "render/atlas.hpp"

#include <SDL3/SDL.h>

namespace uw {

SDL_FColor death_color(float r, float g, float b, float a);

void draw_combat_lightning(SDL_Renderer* renderer, const Hero& hero, float hx, float chest_y,
                           float foot_y);

void draw_hero_death_ground(SDL_Renderer* renderer, const Hero& hero, float cam_x, float oy);

void draw_hero_death_eclipse(SDL_Renderer* renderer, const Hero& hero, float cam_x, float oy);

void draw_hero_death_fx(SDL_Renderer* renderer, const Atlas& atlas, const Hero& hero, float cam_x,
                        float oy);

} // namespace uw
