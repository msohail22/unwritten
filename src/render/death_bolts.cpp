#include "render/death_fx.hpp"

#include "core/config.hpp"
#include "core/hero_death.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace uw {

namespace {

float hash_signed(std::uint32_t seed) {
    seed ^= seed >> 16U;
    seed *= 0x7feb352dU;
    seed ^= seed >> 15U;
    seed *= 0x846ca68bU;
    seed ^= seed >> 16U;
    return (static_cast<float>(seed & 0xffffU) / 32767.5f) - 1.0f;
}

void build_jagged_bolt(SDL_FPoint start, SDL_FPoint end, int subdivisions, float jitter,
                       std::uint32_t seed, std::vector<SDL_FPoint>& out) {
    out.clear();
    out.push_back(start);
    out.push_back(end);
    float disp = jitter;
    for (int level = 0; level < subdivisions; ++level) {
        std::vector<SDL_FPoint> next;
        next.reserve(out.size() * 2 - 1);
        for (std::size_t idx = 0; idx + 1 < out.size(); ++idx) {
            const SDL_FPoint pa = out[idx];
            const SDL_FPoint pb = out[idx + 1];
            next.push_back(pa);
            const float dx = pb.x - pa.x;
            const float dy = pb.y - pa.y;
            const float len = std::sqrt(dx * dx + dy * dy);
            float nx = 0.0f;
            float ny = 0.0f;
            if (len > 0.001f) {
                nx = -dy / len;
                ny = dx / len;
            }
            const std::uint32_t step_seed = seed + static_cast<std::uint32_t>(level) * 97U +
                                            static_cast<std::uint32_t>(idx) * 13U;
            const float off = hash_signed(step_seed) * disp;
            next.push_back(
                SDL_FPoint{(pa.x + pb.x) * 0.5f + nx * off, (pa.y + pb.y) * 0.5f + ny * off});
        }
        next.push_back(out.back());
        out.swap(next);
        disp *= 0.52f;
    }
}

void compute_miters(const std::vector<SDL_FPoint>& pts, std::vector<SDL_FPoint>& normals) {
    const std::size_t count = pts.size();
    normals.resize(count);
    for (std::size_t idx = 0; idx < count; ++idx) {
        float t0x = 0.0f;
        float t0y = 0.0f;
        float t1x = 0.0f;
        float t1y = 0.0f;
        if (idx > 0) {
            const float dx = pts[idx].x - pts[idx - 1].x;
            const float dy = pts[idx].y - pts[idx - 1].y;
            const float len = std::sqrt(dx * dx + dy * dy);
            if (len > 0.001f) {
                t0x = dx / len;
                t0y = dy / len;
            }
        }
        if (idx + 1 < count) {
            const float dx = pts[idx + 1].x - pts[idx].x;
            const float dy = pts[idx + 1].y - pts[idx].y;
            const float len = std::sqrt(dx * dx + dy * dy);
            if (len > 0.001f) {
                t1x = dx / len;
                t1y = dy / len;
            }
        }
        if (idx == 0) {
            normals[idx] = SDL_FPoint{-t1y, t1x};
            continue;
        }
        if (idx + 1 == count) {
            normals[idx] = SDL_FPoint{-t0y, t0x};
            continue;
        }
        const float n0x = -t0y;
        const float n0y = t0x;
        const float n1x = -t1y;
        const float n1y = t1x;
        float mx = n0x + n1x;
        float my = n0y + n1y;
        const float mlen = std::sqrt(mx * mx + my * my);
        if (mlen < 0.05f) {
            normals[idx] = SDL_FPoint{n0x, n0y};
        } else {
            mx /= mlen;
            my /= mlen;
            const float denom = std::max(0.54f, mx * n0x + my * n0y);
            const float scale = std::min(1.85f, 1.0f / denom);
            normals[idx] = SDL_FPoint{mx * scale, my * scale};
        }
    }
}

void draw_ribbon_feather(SDL_Renderer* renderer, const std::vector<SDL_FPoint>& pts,
                         const std::vector<SDL_FPoint>& normals, float start_w, float end_w,
                         float inner_ratio, SDL_FColor center_col, SDL_FColor edge_col,
                         SDL_BlendMode mode) {
    const std::size_t count = pts.size();
    if (count < 2) {
        return;
    }
    SDL_SetRenderDrawBlendMode(renderer, mode);
    std::vector<SDL_Vertex> verts;
    std::vector<int> indices;
    verts.reserve(count * 4);
    indices.reserve((count - 1) * 18);
    for (std::size_t idx = 0; idx < count; ++idx) {
        const float frac = static_cast<float>(idx) / static_cast<float>(count - 1);
        const float outer_w = start_w + (end_w - start_w) * frac;
        const float inner_w = outer_w * inner_ratio;
        const SDL_FPoint pos = pts[idx];
        const SDL_FPoint nrm = normals[idx];
        verts.push_back(
            SDL_Vertex{SDL_FPoint{pos.x - nrm.x * outer_w, pos.y - nrm.y * outer_w}, edge_col, {}});
        verts.push_back(SDL_Vertex{
            SDL_FPoint{pos.x - nrm.x * inner_w, pos.y - nrm.y * inner_w}, center_col, {}});
        verts.push_back(SDL_Vertex{
            SDL_FPoint{pos.x + nrm.x * inner_w, pos.y + nrm.y * inner_w}, center_col, {}});
        verts.push_back(
            SDL_Vertex{SDL_FPoint{pos.x + nrm.x * outer_w, pos.y + nrm.y * outer_w}, edge_col, {}});
    }
    for (std::size_t idx = 0; idx + 1 < count; ++idx) {
        const int base = static_cast<int>(idx * 4);
        const int next = base + 4;
        for (int strip = 0; strip < 3; ++strip) {
            indices.push_back(base + strip);
            indices.push_back(base + strip + 1);
            indices.push_back(next + strip);
            indices.push_back(next + strip);
            indices.push_back(base + strip + 1);
            indices.push_back(next + strip + 1);
        }
    }
    SDL_RenderGeometry(renderer, nullptr, verts.data(), static_cast<int>(verts.size()),
                       indices.data(), static_cast<int>(indices.size()));
}

void draw_mitered_black_bolt(SDL_Renderer* renderer, const std::vector<SDL_FPoint>& pts,
                             float start_w, float end_w, float alpha) {
    if (pts.size() < 2 || alpha <= 0.01f) {
        return;
    }
    std::vector<SDL_FPoint> normals;
    compute_miters(pts, normals);
    draw_ribbon_feather(renderer, pts, normals, start_w * 3.0f, end_w * 2.4f, 0.08f,
                        death_color(0.95f, 0.94f, 0.90f, 0.44f * alpha),
                        death_color(0.95f, 0.94f, 0.90f, 0.0f), SDL_BLENDMODE_ADD);
    draw_ribbon_feather(renderer, pts, normals, start_w * 1.55f, end_w * 1.25f, 0.52f,
                        death_color(0.98f, 0.97f, 0.92f, 0.96f * alpha),
                        death_color(0.98f, 0.97f, 0.92f, 0.0f), SDL_BLENDMODE_BLEND);
    draw_ribbon_feather(renderer, pts, normals, start_w * 0.85f, end_w * 0.45f, 0.88f,
                        death_color(0.03f, 0.03f, 0.05f, 0.98f * alpha),
                        death_color(0.03f, 0.03f, 0.05f, 0.80f * alpha), SDL_BLENDMODE_BLEND);
}

} // namespace

void draw_combat_lightning(SDL_Renderer* renderer, const Hero& hero, float hx, float chest_y,
                           float foot_y) {
    const float elapsed = hero.death_t;
    std::vector<SDL_FPoint> bolt;
    std::vector<SDL_FPoint> normals;

    if (elapsed < kHeroDeathInvertStart) {
        build_jagged_bolt(SDL_FPoint{hx + 16.0f, -24.0f}, SDL_FPoint{hx, chest_y}, 4, 34.0f, 101U,
                          bolt);
        compute_miters(bolt, normals);
        draw_ribbon_feather(renderer, bolt, normals, 2.2f, 0.6f, 0.4f,
                            death_color(0.96f, 0.95f, 0.90f, 0.88f),
                            death_color(0.96f, 0.95f, 0.90f, 0.0f), SDL_BLENDMODE_ADD);
        return;
    }

    if (elapsed < kHeroDeathHitstop || elapsed >= 0.46f) {
        return;
    }

    if (elapsed >= 0.245f && elapsed < 0.265f) {
        return;
    }

    const bool stage1 = elapsed < 0.245f;
    const bool stage3 = elapsed >= 0.265f && elapsed < 0.345f;
    const std::uint32_t seed = stage1 ? 409U : (stage3 ? 977U : 1481U);
    const float base_w = stage1 ? 7.6f : (stage3 ? 6.4f : 3.2f);
    const float bolt_a = stage1 ? 1.0f : (stage3 ? 0.96f : (1.0f - (elapsed - 0.345f) / 0.115f));

    if (stage1 || stage3) {
        const float top_x = hx + (stage1 ? 26.0f : -22.0f);
        build_jagged_bolt(SDL_FPoint{top_x, -28.0f}, SDL_FPoint{hx, chest_y}, 4, 46.0f, seed, bolt);
        draw_mitered_black_bolt(renderer, bolt, base_w, 2.4f, bolt_a);

        const int fork_count = stage1 ? 3 : 2;
        static constexpr std::array<std::size_t, 3> kForkIdx = {5, 9, 12};
        static constexpr std::array<float, 3> kForkDx = {-108.0f, 118.0f, -72.0f};
        static constexpr std::array<float, 3> kForkDy = {142.0f, 134.0f, 96.0f};
        std::vector<SDL_FPoint> fork;
        for (int idx = 0; idx < fork_count; ++idx) {
            const SDL_FPoint origin = bolt[kForkIdx[static_cast<std::size_t>(idx)]];
            const float sign = stage3 ? -1.0f : 1.0f;
            const SDL_FPoint tip{origin.x + kForkDx[static_cast<std::size_t>(idx)] * sign,
                                 origin.y + kForkDy[static_cast<std::size_t>(idx)]};
            build_jagged_bolt(origin, tip, 3, 24.0f, seed + static_cast<std::uint32_t>(idx * 37),
                              fork);
            draw_mitered_black_bolt(renderer, fork, base_w * 0.56f, 0.0f, bolt_a * 0.88f);
        }
    }

    const int arc_count = stage1 ? 4 : (stage3 ? 3 : 4);
    std::vector<SDL_FPoint> arc;
    for (int idx = 0; idx < arc_count; ++idx) {
        const float ang = static_cast<float>(idx) * 1.5707f + (stage3 ? 0.55f : 0.28f);
        const float reach = stage1 ? 74.0f : (stage3 ? 64.0f : 42.0f);
        const SDL_FPoint start{hx, stage1 || stage3 ? foot_y - 10.0f : foot_y - 4.0f};
        const SDL_FPoint end{hx + std::cos(ang) * reach, foot_y + std::sin(ang) * reach * 0.56f};
        build_jagged_bolt(start, end, 2, 14.0f, seed + static_cast<std::uint32_t>(300 + idx * 41),
                          arc);
        draw_mitered_black_bolt(renderer, arc, base_w * 0.44f, 0.0f, bolt_a * 0.86f);
    }
}

} // namespace uw
