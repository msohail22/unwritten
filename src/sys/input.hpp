#pragma once

#include "vim_parser.hpp"

#include <SDL3/SDL.h>

namespace uw {

vim::Key scancode_to_vim_key(SDL_Scancode scancode);

bool point_in_rect(float x, float y, const SDL_FRect& r);

bool window_to_logical(SDL_Window* window, float wx, float wy, float& lx, float& ly);

bool is_nav_down(SDL_Scancode sc);

bool is_nav_up(SDL_Scancode sc);

bool is_nav_left(SDL_Scancode sc);

bool is_nav_right(SDL_Scancode sc);

bool is_nav_confirm(SDL_Scancode sc);

} // namespace uw
