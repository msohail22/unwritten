#pragma once

#include "core/config.hpp"
#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/hero_death.hpp"
#include "render/terrain.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace uw {

struct LightPoint {
    float x = 0.0f;
    float y = 0.0f;
    float reach = 1.0f;
    float power = 1.0f;
};

float point_light(float dx, float dy, float reach);

float lantern(const Hero& hero, int x, int y);

struct Lighting {
    std::vector<float> value;
    std::vector<float> warm;
    std::vector<LightPoint> sources;

    void build(const Floor& floor, const Hero& hero, float cam_x, float cam_y, float pulse) {
        const std::size_t count =
            static_cast<std::size_t>(floor.cols) * static_cast<std::size_t>(floor.rows);
        if (value.size() != count) {
            value.assign(count, 0.42f);
            warm.assign(count, 0.0f);
        }
        const int src_min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 12);
        const int src_max_x = std::min(
            floor.cols - 1,
            static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 12);
        const int src_min_y = std::max(0, static_cast<int>(std::floor(cam_y / kTileH)) - 12);
        const int src_max_y = std::min(
            floor.rows - 1,
            static_cast<int>(std::ceil((cam_y + static_cast<float>(kLogicalHeight)) / kTileH)) +
                12);

        const float eclipse = hero_death_eclipse(hero);
        const float torch_dim = 1.0f - 0.72f * eclipse;
        sources.clear();
        for (int ty = src_min_y; ty <= src_max_y; ++ty) {
            for (int tx = src_min_x; tx <= src_max_x; ++tx) {
                const bool torch = is_torch(floor, tx, ty) || is_side_torch_left(floor, tx, ty) ||
                                   is_side_torch_right(floor, tx, ty);
                const bool brazier = floor.prop_at(tx, ty) == Prop::Brazier;
                const bool arch = floor.prop_at(tx, ty) == Prop::Arch;
                const bool insc = floor.at(tx, ty) == Tile::Inscription;
                if (!torch && !brazier && !arch && !insc) {
                    continue;
                }
                const float shudder =
                    eclipse > 0.01f
                        ? 0.78f + 0.22f * std::sin(pulse * 17.0f + static_cast<float>(tx * 5 + ty))
                        : 1.0f;
                const float flicker =
                    (0.90f + 0.10f * std::sin(pulse * 3.1f + static_cast<float>(tx * 7 + ty * 3))) *
                    shudder;
                const float reach =
                    arch ? 5.2f : (insc ? 3.8f : (torch ? kTorchTiles : kTorchTiles * 0.90f));
                const float power = (arch ? 0.78f : (insc ? 0.55f : 1.0f)) * torch_dim;
                sources.push_back(LightPoint{static_cast<float>(tx), static_cast<float>(ty), reach,
                                             flicker * power});
            }
        }
        const float ambient = 0.42f * (1.0f - 0.68f * eclipse);
        const float floor_clamp = 0.40f * (1.0f - 0.72f * eclipse);
        const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 6);
        const int max_x = std::min(
            floor.cols - 1,
            static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 6);
        const int min_y = std::max(0, static_cast<int>(std::floor(cam_y / kTileH)) - 6);
        const int max_y = std::min(
            floor.rows - 1,
            static_cast<int>(std::ceil((cam_y + static_cast<float>(kLogicalHeight)) / kTileH)) + 6);
        for (int y = min_y; y <= max_y; ++y) {
            for (int x = min_x; x <= max_x; ++x) {
                float warmth = 0.0f;
                for (const LightPoint& src : sources) {
                    const float dx = static_cast<float>(x) - src.x;
                    if (std::abs(dx) > src.reach) {
                        continue;
                    }
                    const float dy = static_cast<float>(y) - src.y;
                    if (std::abs(dy) > src.reach) {
                        continue;
                    }
                    warmth += point_light(dx, dy, src.reach) * src.power;
                }
                const float light = std::clamp(
                    ambient + 0.28f * lantern(hero, x, y) + 0.24f * warmth, floor_clamp, 0.88f);
                value[floor.index(x, y)] = light;
                warm[floor.index(x, y)] = std::min(0.88f, warmth * 0.65f);
            }
        }
    }

    float at(const Floor& floor_ref, int x, int y) const {
        return floor_ref.inside(x, y) ? value[floor_ref.index(x, y)] : 0.12f;
    }

    float warm_at(const Floor& floor_ref, int x, int y) const {
        return floor_ref.inside(x, y) ? warm[floor_ref.index(x, y)] : 0.0f;
    }
};

} // namespace uw
