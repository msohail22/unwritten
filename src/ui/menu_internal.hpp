#pragma once

#include "ui/menu.hpp"

namespace uw {

void draw_menu_row(SDL_Renderer* renderer, const Atlas& atlas, float cx, float y, const char* label,
                   bool selected, float clock, float scale = 0.78f);

void draw_volume_bar(SDL_Renderer* renderer, float x, float y, int pct, bool selected);

} // namespace uw
