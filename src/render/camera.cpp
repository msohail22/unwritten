#include "render/camera.hpp"

#include "core/config.hpp"

#include <algorithm>

namespace uw {

float target_cam_x(const Floor& floor, const Hero& hero) {
    const float max_x =
        std::max(0.0f, static_cast<float>(floor.cols) * kTileW - static_cast<float>(kLogicalWidth));
    const float desired =
        hero.render_x() * kTileW + kTileW * 0.5f - static_cast<float>(kLogicalWidth) * 0.46f;
    return std::clamp(desired, 0.0f, max_x);
}

float target_cam_y(const Floor& floor, const Hero& hero) {
    const float max_y = std::max(0.0f, static_cast<float>(floor.rows) * kTileH -
                                           static_cast<float>(kLogicalHeight));
    const float desired =
        hero.render_y() * kTileH + kTileH * 0.5f - static_cast<float>(kLogicalHeight) * 0.64f;
    return std::clamp(desired, 0.0f, max_y);
}

SDL_FRect tile_rect(int x, int y, float cam_x, float oy) {
    return SDL_FRect{static_cast<float>(x) * kTileW - cam_x, oy + static_cast<float>(y) * kTileH,
                     kTileW, kTileH};
}

} // namespace uw
