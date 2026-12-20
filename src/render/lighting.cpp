#include "render/lighting.hpp"

namespace uw {

float point_light(float dx, float dy, float reach) {
    const float dist = std::sqrt(dx * dx + dy * dy * 1.25f) / reach;
    return std::max(0.0f, 1.0f - dist * dist);
}

float lantern(const Hero& hero, int x, int y) {
    return point_light(static_cast<float>(x) - hero.render_x(),
                       static_cast<float>(y) - hero.render_y(), kLanternTiles);
}

} // namespace uw
