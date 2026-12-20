#pragma once

#include "render/world.hpp"

namespace uw {

int tile_hash(int x, int y, int buckets);

void push_shadow(std::vector<Sprite>& out, const Atlas& atlas, float sort, float cx, float base,
                 float width, float strength);

void collect_wall_sprites(const Atlas& atlas, const Floor& floor, int x, int y, float tile_light,
                          float tile_warmth, const SDL_FRect& cell, float base, int flame,
                          int side_flame, std::vector<Sprite>& out);

void collect_prop_sprites(const Atlas& atlas, const Floor& floor, const Progress& progress,
                          Prop prop, int x, int y, float tile_light, float tile_warmth,
                          const SDL_FRect& cell, float base, int flame, std::vector<Sprite>& out);

} // namespace uw
