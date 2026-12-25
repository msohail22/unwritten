#include "render/lighting.hpp"

#include "core/hero_death.hpp"

namespace uw {

float point_light(float dx, float dy, float reach) {
    const float dist = std::sqrt(dx * dx + dy * dy * 1.25f) / reach;
    return std::max(0.0f, 1.0f - dist * dist);
}

float lantern(const Hero& hero, int x, int y) {
    const float dx = static_cast<float>(x) - hero.render_x();
    const float dy = static_cast<float>(y) - hero.render_y();
    const float warm_lantern = point_light(dx, dy, kLanternTiles) * hero_death_lantern_scale(hero);
    const float cold_pool = point_light(dx, dy, 4.2f) * hero_death_strike_pool(hero) * 1.25f;
    return std::max(warm_lantern, cold_pool);
}

} // namespace uw
