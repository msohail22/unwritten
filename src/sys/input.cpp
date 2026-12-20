#include "sys/input.hpp"

#include "core/config.hpp"

#include <algorithm>

namespace uw {

vim::Key scancode_to_vim_key(SDL_Scancode scancode) {
    switch (scancode) {
    case SDL_SCANCODE_ESCAPE:
        return vim::Key::Escape;
    case SDL_SCANCODE_H:
        return vim::Key::H;
    case SDL_SCANCODE_J:
        return vim::Key::J;
    case SDL_SCANCODE_K:
        return vim::Key::K;
    case SDL_SCANCODE_L:
        return vim::Key::L;
    case SDL_SCANCODE_D:
        return vim::Key::D;
    default:
        return vim::Key::None;
    }
}

bool point_in_rect(float x, float y, const SDL_FRect& r) {
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

bool window_to_logical(SDL_Window* window, float wx, float wy, float& lx, float& ly) {
    int ww = 0;
    int wh = 0;
    if (!SDL_GetWindowSize(window, &ww, &wh) || ww <= 0 || wh <= 0) {
        return false;
    }
    const float fw = static_cast<float>(ww);
    const float fh = static_cast<float>(wh);
    const float lw = static_cast<float>(kLogicalWidth);
    const float lh = static_cast<float>(kLogicalHeight);
    const float scale = std::min(fw / lw, fh / lh);
    const float ox = (fw - lw * scale) * 0.5f;
    const float oy = (fh - lh * scale) * 0.5f;
    lx = (wx - ox) / scale;
    ly = (wy - oy) / scale;
    return true;
}

bool is_nav_down(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_DOWN;
}

bool is_nav_up(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_UP;
}

bool is_nav_left(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_LEFT;
}

bool is_nav_right(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_RIGHT;
}

bool is_nav_confirm(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE;
}

} // namespace uw
