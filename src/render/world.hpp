#pragma once

#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"
#include "game/thrall.hpp"
#include "render/atlas.hpp"
#include "render/lighting.hpp"

#include <SDL3/SDL.h>

#include <vector>

namespace uw {

struct Sprite {
    float sort = 0.0f;
    SDL_Texture* tex = nullptr;
    SDL_FRect src{};
    SDL_FRect dst{};
    float light = 1.0f;
    float warm = 0.0f;
    SDL_FlipMode flip = SDL_FLIP_NONE;
    float shadow = 0.0f;
    float alpha = 1.0f;
    bool flash = false;
    int impact_stage = 0;
    SDL_Texture* mask_tex = nullptr;
    double angle = 0.0;
    bool has_clip = false;
    SDL_Rect clip{};
};

void draw_floor_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                     const Progress& progress, const Lighting& light, float cam_x, float oy,
                     float time);

void draw_decal_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                     const Lighting& light, float cam_x, float oy);

void draw_overlay_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                       const Hero& hero, float cam_x, float oy, float time);

void collect_sprites(const Atlas& atlas, const Floor& floor, const Hero& hero,
                     const std::vector<Thrall>& thralls, const Progress& progress,
                     const Lighting& light, float cam_x, float oy, float time,
                     std::vector<Sprite>& out);

void draw_sprites(SDL_Renderer* renderer, std::vector<Sprite>& sprites);

void draw_lights(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
                 const Progress& progress, float cam_x, float oy, float pulse);

void draw_vignette(SDL_Renderer* renderer, float death_close = 0.0f);

void draw_coin_bursts(SDL_Renderer* renderer, const Atlas& atlas,
                      const std::vector<CoinBurst>& bursts, float cam_x, float oy);

} // namespace uw
