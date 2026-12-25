#include "render/death_fx.hpp"

#include "core/config.hpp"
#include "core/hero_death.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace uw {

SDL_FColor death_color(float r, float g, float b, float a) {
    if (g_greyscale) {
        const float luma = 0.299f * r + 0.587f * g + 0.114f * b;
        return SDL_FColor{luma, luma, luma, a};
    }
    return SDL_FColor{r, g, b, a};
}

namespace {

constexpr float kTwoPi = 6.2831853f;

void draw_ellipse_ring(SDL_Renderer* renderer, float cx, float cy, float rx0, float ry0, float rx1,
                       float ry1, SDL_FColor inner_col, SDL_FColor outer_col, SDL_BlendMode mode,
                       int segs = 32) {
    SDL_SetRenderDrawBlendMode(renderer, mode);
    std::vector<SDL_Vertex> verts;
    std::vector<int> indices;
    verts.reserve(static_cast<std::size_t>(segs) * 2);
    indices.reserve(static_cast<std::size_t>(segs) * 6);
    for (int idx = 0; idx < segs; ++idx) {
        const float ang = static_cast<float>(idx) * kTwoPi / static_cast<float>(segs);
        const float cs = std::cos(ang);
        const float sn = std::sin(ang);
        verts.push_back(SDL_Vertex{SDL_FPoint{cx + cs * rx0, cy + sn * ry0}, inner_col, {}});
        verts.push_back(SDL_Vertex{SDL_FPoint{cx + cs * rx1, cy + sn * ry1}, outer_col, {}});
    }
    for (int idx = 0; idx < segs; ++idx) {
        const int next = (idx + 1) % segs;
        const int i0 = idx * 2;
        const int i1 = i0 + 1;
        const int n0 = next * 2;
        const int n1 = n0 + 1;
        indices.push_back(i0);
        indices.push_back(i1);
        indices.push_back(n0);
        indices.push_back(n0);
        indices.push_back(i1);
        indices.push_back(n1);
    }
    SDL_RenderGeometry(renderer, nullptr, verts.data(), static_cast<int>(verts.size()),
                       indices.data(), static_cast<int>(indices.size()));
}

void draw_diamond_poly(SDL_Renderer* renderer, float cx, float cy, float ang, float half_len,
                       float half_w, SDL_FColor col) {
    const float cs = std::cos(ang);
    const float sn = std::sin(ang);
    const std::array<SDL_Vertex, 4> verts = {
        SDL_Vertex{SDL_FPoint{cx + cs * half_len, cy + sn * half_len}, col, {}},
        SDL_Vertex{SDL_FPoint{cx - sn * half_w, cy + cs * half_w}, col, {}},
        SDL_Vertex{SDL_FPoint{cx - cs * half_len, cy - sn * half_len}, col, {}},
        SDL_Vertex{SDL_FPoint{cx + sn * half_w, cy - cs * half_w}, col, {}},
    };
    static constexpr std::array<int, 6> kIdx = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(renderer, nullptr, verts.data(), 4, kIdx.data(), 6);
}

void draw_line_quad(SDL_Renderer* renderer, float x0, float y0, float x1, float y1, float w0,
                    float w1, SDL_FColor col) {
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.5f) {
        return;
    }
    const float nx = -dy / len;
    const float ny = dx / len;
    const std::array<SDL_Vertex, 4> verts = {
        SDL_Vertex{SDL_FPoint{x0 + nx * w0, y0 + ny * w0}, col, {}},
        SDL_Vertex{SDL_FPoint{x0 - nx * w0, y0 - ny * w0}, col, {}},
        SDL_Vertex{SDL_FPoint{x1 + nx * w1, y1 + ny * w1}, col, {}},
        SDL_Vertex{SDL_FPoint{x1 - nx * w1, y1 - ny * w1}, col, {}},
    };
    static constexpr std::array<int, 6> kIdx = {0, 1, 2, 2, 1, 3};
    SDL_RenderGeometry(renderer, nullptr, verts.data(), 4, kIdx.data(), 6);
}

void draw_smoke_ribbon(SDL_Renderer* renderer, float base_x, float base_y, float drift_x,
                       float rise_h, float base_w, float phase, float alpha, SDL_FColor dark_col,
                       SDL_FColor rim_col) {
    constexpr int kSegs = 10;
    std::array<SDL_FPoint, kSegs> pts{};
    for (int idx = 0; idx < kSegs; ++idx) {
        const float frac = static_cast<float>(idx) / static_cast<float>(kSegs - 1);
        const float sway = std::sin(frac * 5.2f + phase) * (4.0f + frac * 11.0f);
        pts[static_cast<std::size_t>(idx)] =
            SDL_FPoint{base_x + drift_x * frac + sway, base_y - rise_h * frac};
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int idx = 0; idx + 1 < kSegs; ++idx) {
        const float f0 = static_cast<float>(idx) / static_cast<float>(kSegs - 1);
        const float f1 = static_cast<float>(idx + 1) / static_cast<float>(kSegs - 1);
        const float env0 = std::sin(f0 * 3.14159f);
        const float env1 = std::sin(f1 * 3.14159f);
        const float w0 = base_w * (0.35f + 0.65f * env0);
        const float w1 = base_w * (0.35f + 0.65f * env1);
        const float seg_a = alpha * (0.5f * (env0 + env1));
        SDL_FColor dcol = dark_col;
        dcol.a *= seg_a;
        SDL_FColor rcol = rim_col;
        rcol.a *= seg_a;
        const SDL_FPoint p0 = pts[static_cast<std::size_t>(idx)];
        const SDL_FPoint p1 = pts[static_cast<std::size_t>(idx) + 1U];
        draw_line_quad(renderer, p0.x, p0.y, p1.x, p1.y, w0 + 1.4f, w1 + 1.4f, rcol);
        draw_line_quad(renderer, p0.x, p0.y, p1.x, p1.y, w0, w1, dcol);
    }
}

void draw_pit_fx(SDL_Renderer* renderer, const Hero& hero, float hx, float hy) {
    const float elapsed = hero.death_t;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    for (int idx = 0; idx < 10; ++idx) {
        const float pt = elapsed - static_cast<float>(idx % 4) * 0.03f;
        if (pt <= 0.0f || pt > 0.72f) {
            continue;
        }
        const float spread = (static_cast<float>(idx) - 4.5f) * 6.5f;
        const float px = hx + spread + std::sin(static_cast<float>(idx) * 2.1f) * 14.0f * pt;
        const float py = hy - 18.0f + 260.0f * pt * pt;
        const float fade = 1.0f - pt / 0.72f;
        draw_diamond_poly(renderer, px, py, pt * 8.0f + static_cast<float>(idx), 3.2f, 2.2f,
                          death_color(0.42f, 0.46f, 0.54f, fade * 0.85f));
    }

    if (elapsed >= kHeroDeathPitSlipDur && elapsed < 0.82f) {
        const float wt = elapsed - kHeroDeathPitSlipDur;
        for (int idx = 0; idx < 6; ++idx) {
            const float local = std::fmod(wt * 2.6f + static_cast<float>(idx) * 0.19f, 1.0f);
            const float wx = hx + (static_cast<float>(idx) - 2.5f) * 13.0f;
            const float wy = hy + 18.0f - local * 78.0f;
            const float fade = std::sin(local * 3.14159f) * 0.55f;
            draw_line_quad(renderer, wx, wy, wx, wy - 20.0f, 1.2f, 0.2f,
                           death_color(0.72f, 0.80f, 0.90f, fade));
        }
    }

    for (int idx = 0; idx < 5; ++idx) {
        const float local = std::fmod(elapsed * 0.65f + static_cast<float>(idx) * 0.23f, 1.0f);
        const float fade = std::sin(local * 3.14159f) * (hero.death_lethal ? 0.52f : 0.36f);
        const float bx = hx + (static_cast<float>(idx) - 2.0f) * 15.0f;
        draw_smoke_ribbon(renderer, bx, hy + 8.0f - local * 22.0f, (idx % 2 == 0 ? 12.0f : -12.0f),
                          68.0f + local * 38.0f, 4.2f, elapsed * 3.2f + static_cast<float>(idx),
                          fade, death_color(0.14f, 0.18f, 0.26f, 0.65f),
                          death_color(0.68f, 0.76f, 0.86f, 0.72f));
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

} // namespace

void draw_hero_death_ground(SDL_Renderer* renderer, const Hero& hero, float cam_x, float oy) {
    if (!hero.dying || hero.death_kind != HeroDeathKind::Combat ||
        hero.death_t < kHeroDeathHitstop) {
        return;
    }
    const float elapsed = hero.death_t;
    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * kHeroFootAnchor - 4.0f;

    const float scorch_in = death_smoothstep(kHeroDeathHitstop, 0.26f, elapsed);
    const float mod_v = 1.0f - 0.62f * scorch_in;
    const float core_v = 1.0f - 0.82f * scorch_in;
    draw_ellipse_ring(renderer, hx, hy, 0.0f, 0.0f, 44.0f, 27.0f,
                      death_color(core_v, core_v, core_v, 1.0f),
                      death_color(mod_v, mod_v, mod_v, 1.0f), SDL_BLENDMODE_MOD, 24);
    draw_ellipse_ring(renderer, hx, hy, 44.0f, 27.0f, 82.0f, 51.0f,
                      death_color(mod_v, mod_v, mod_v, 1.0f), death_color(1.0f, 1.0f, 1.0f, 1.0f),
                      SDL_BLENDMODE_MOD, 24);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int idx = 0; idx < 7; ++idx) {
        const float ang = static_cast<float>(idx) * 0.897f + 0.24f;
        const float reach = (34.0f + static_cast<float>((idx * 17) % 28)) * scorch_in;
        const float mid_x = hx + std::cos(ang + 0.14f) * reach * 0.55f;
        const float mid_y = hy + std::sin(ang + 0.14f) * reach * 0.55f * 0.62f;
        const float end_x = hx + std::cos(ang) * reach;
        const float end_y = hy + std::sin(ang) * reach * 0.62f;
        const SDL_FColor crack = death_color(0.05f, 0.06f, 0.09f, 0.88f * scorch_in);
        draw_line_quad(renderer, hx, hy, mid_x, mid_y, 2.2f, 1.5f, crack);
        draw_line_quad(renderer, mid_x, mid_y, end_x, end_y, 1.5f, 0.4f, crack);
    }

    const float cool = death_smoothstep(0.50f, 1.45f, elapsed);
    const float brand_a = (1.0f - cool * 0.78f) * scorch_in;
    const SDL_FColor brand_col =
        death_color(0.96f - 0.16f * cool, 0.92f - 0.36f * cool, 0.80f - 0.48f * cool, brand_a);
    draw_ellipse_ring(renderer, hx, hy, 18.0f, 11.0f, 24.0f, 15.0f, brand_col,
                      death_color(brand_col.r, brand_col.g, brand_col.b, 0.0f), SDL_BLENDMODE_ADD,
                      24);

    if (elapsed < 0.52f) {
        const float wp = (elapsed - kHeroDeathHitstop) / 0.36f;
        const float rad = 18.0f + wp * 138.0f;
        const float wave_a = (1.0f - wp) * (1.0f - wp);
        draw_ellipse_ring(
            renderer, hx, hy, std::max(0.0f, rad - 16.0f), std::max(0.0f, (rad - 16.0f) * 0.62f),
            rad, rad * 0.62f, death_color(0.03f, 0.04f, 0.06f, 0.0f),
            death_color(0.03f, 0.04f, 0.06f, 0.82f * wave_a), SDL_BLENDMODE_BLEND, 32);
        draw_ellipse_ring(renderer, hx, hy, rad, rad * 0.62f, rad + 6.0f, (rad + 6.0f) * 0.62f,
                          death_color(0.96f, 0.94f, 0.88f, 0.78f * wave_a),
                          death_color(0.96f, 0.94f, 0.88f, 0.0f), SDL_BLENDMODE_ADD, 32);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_hero_death_eclipse(SDL_Renderer* renderer, const Hero& hero, float cam_x, float oy) {
    const float eclipse = hero_death_eclipse(hero);
    if (eclipse <= 0.01f) {
        return;
    }
    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * kHeroFootAnchor - 36.0f;
    const auto lerp_col = [eclipse](float r, float g, float b) -> SDL_FColor {
        const float mr = 1.0f + (r - 1.0f) * eclipse;
        const float mg = 1.0f + (g - 1.0f) * eclipse;
        const float mb = 1.0f + (b - 1.0f) * eclipse;
        return death_color(mr, mg, mb, 1.0f);
    };
    const SDL_FColor white = death_color(1.0f, 1.0f, 1.0f, 1.0f);
    const SDL_FColor mid = lerp_col(0.34f, 0.37f, 0.44f);
    const SDL_FColor outer = lerp_col(0.14f, 0.16f, 0.21f);
    const SDL_FColor abyss = lerp_col(0.06f, 0.08f, 0.12f);

    draw_ellipse_ring(renderer, hx, hy, 115.0f, 88.0f, 265.0f, 198.0f, white, mid,
                      SDL_BLENDMODE_MOD, 32);
    draw_ellipse_ring(renderer, hx, hy, 265.0f, 198.0f, 520.0f, 400.0f, mid, outer,
                      SDL_BLENDMODE_MOD, 32);
    draw_ellipse_ring(renderer, hx, hy, 520.0f, 400.0f, 2400.0f, 2400.0f, outer, abyss,
                      SDL_BLENDMODE_MOD, 32);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_hero_death_fx(SDL_Renderer* renderer, const Atlas& atlas, const Hero& hero, float cam_x,
                        float oy) {
    if (!hero.dying) {
        return;
    }
    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * kHeroFootAnchor;
    if (hero.death_kind == HeroDeathKind::Pit) {
        draw_pit_fx(renderer, hero, hx, hy);
        return;
    }

    const float elapsed = hero.death_t;
    const float chest_y = hy - 52.0f;

    if (elapsed >= kHeroDeathInvertStart && elapsed < kHeroDeathInvertEnd) {
        SDL_Texture* glow = atlas[kSheetLights];
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(glow, 248, 244, 232);
        SDL_SetTextureAlphaMod(glow, 165);
        const SDL_FRect src{2.0f * 256.0f, 0.0f, 256.0f, 256.0f};
        const SDL_FRect bloom{hx - 150.0f, chest_y - 150.0f, 300.0f, 300.0f};
        SDL_RenderTexture(renderer, glow, &src, &bloom);
        SDL_SetTextureAlphaMod(glow, 255);
        SDL_SetTextureColorMod(glow, 255, 255, 255);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        draw_diamond_poly(renderer, hx, chest_y, 0.0f, 195.0f, 4.5f,
                          death_color(0.98f, 0.96f, 0.90f, 0.92f));
        draw_diamond_poly(renderer, hx, chest_y, 1.5707f, 68.0f, 3.0f,
                          death_color(0.98f, 0.96f, 0.90f, 0.72f));
    }

    draw_combat_lightning(renderer, hero, hx, chest_y, hy);

    if (elapsed >= kHeroDeathHitstop && elapsed < 0.72f) {
        const float pt = elapsed - kHeroDeathHitstop;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        for (int idx = 0; idx < 18; ++idx) {
            const float ang = static_cast<float>(idx) * 2.39996f;
            const float speed = 155.0f + static_cast<float>((idx * 43) % 165);
            const float life =
                std::clamp(pt / (0.34f + static_cast<float>(idx % 4) * 0.06f), 0.0f, 1.0f);
            if (life >= 1.0f) {
                continue;
            }
            const float vx = std::cos(ang) * speed;
            const float vy = std::sin(ang) * speed * 0.76f - 42.0f;
            const float px = hx + vx * pt;
            const float py = chest_y + vy * pt + 210.0f * pt * pt;
            const float v_ang = std::atan2(vy + 420.0f * pt, vx);
            draw_diamond_poly(renderer, px, py, v_ang, 7.5f * (1.0f - life * 0.6f), 1.8f,
                              death_color(0.98f, 0.95f, 0.86f, (1.0f - life) * 0.92f));
        }
    }

    if (elapsed >= 0.50f && elapsed < 1.55f) {
        const float pt = elapsed - 0.50f;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (int idx = 0; idx < 14; ++idx) {
            const float ang = static_cast<float>(idx) * 1.91f - 2.6f;
            const float speed = 92.0f + static_cast<float>((idx * 29) % 108);
            const float life =
                std::clamp(pt / (0.78f + static_cast<float>(idx % 4) * 0.08f), 0.0f, 1.0f);
            if (life >= 1.0f) {
                continue;
            }
            const float vx = std::cos(ang) * speed;
            const float vy = -88.0f - static_cast<float>((idx * 19) % 72);
            const float floor_y = hy - 2.0f + static_cast<float>(idx % 5) * 2.5f;
            const float raw_y = (hy - 38.0f) + vy * pt + 340.0f * pt * pt;
            const float py = raw_y > floor_y ? floor_y - (raw_y - floor_y) * 0.32f : raw_y;
            const float px = hx + vx * pt;
            const float fade = 1.0f - life * life;
            draw_diamond_poly(renderer, px, std::min(py, floor_y),
                              pt * 9.0f + static_cast<float>(idx), 4.8f * (1.0f - life * 0.3f),
                              2.3f, death_color(0.94f, 0.91f, 0.83f, fade * 0.92f));
        }
        for (int idx = 0; idx < 16; ++idx) {
            const float ang = static_cast<float>(idx) * 2.39996f + 0.4f;
            const float speed = 112.0f + static_cast<float>((idx * 37) % 116);
            const float life =
                std::clamp(pt / (0.64f + static_cast<float>(idx % 5) * 0.07f), 0.0f, 1.0f);
            if (life >= 1.0f) {
                continue;
            }
            const float vx = std::cos(ang) * speed;
            const float vy = std::sin(ang) * speed * 0.72f - 54.0f;
            const float px = hx + vx * pt;
            const float py = (hy - 40.0f) + vy * pt + 220.0f * pt * pt;
            const float v_ang = std::atan2(vy + 440.0f * pt, vx);
            const float fade = 1.0f - life * life;
            draw_diamond_poly(renderer, px, py, v_ang, 7.2f * (1.0f - life * 0.35f), 3.1f,
                              death_color(0.86f, 0.84f, 0.78f, fade * 0.58f));
            draw_diamond_poly(renderer, px, py, v_ang, 5.8f * (1.0f - life * 0.35f), 2.3f,
                              death_color(0.03f, 0.04f, 0.06f, fade * 0.94f));
        }
        for (int idx = 0; idx < 5; ++idx) {
            const float wt = pt - static_cast<float>(idx) * 0.06f;
            if (wt <= 0.0f || wt > 0.92f) {
                continue;
            }
            const float life = wt / 0.92f;
            const float dir =
                (idx % 2 == 0 ? 1.0f : -1.0f) * (24.0f + static_cast<float>(idx) * 8.0f);
            const float fade = std::sin(life * 3.14159f) * 0.62f;
            draw_smoke_ribbon(renderer, hx + dir * 0.55f, hy - 28.0f, dir * 1.15f,
                              46.0f + life * 64.0f, 4.4f, wt * 4.5f + static_cast<float>(idx), fade,
                              death_color(0.05f, 0.06f, 0.09f, 0.76f),
                              death_color(0.76f, 0.78f, 0.84f, 0.34f));
        }
    }

    if (elapsed >= 1.32f) {
        const float ct = elapsed - 1.32f;
        const float entry = death_smoothstep(0.0f, 0.30f, ct);
        for (int idx = 0; idx < 3; ++idx) {
            const float local = std::fmod(ct * 0.52f + static_cast<float>(idx) * 0.33f, 1.0f);
            const float fade = std::sin(local * 3.14159f) * 0.44f * entry;
            const float side = (static_cast<float>(idx) - 1.0f) * 14.0f;
            const float hood_x = hx + (hero.death_flip_x ? -16.0f : 16.0f) + side * 0.5f;
            draw_smoke_ribbon(renderer, hood_x, hy - 14.0f - local * 18.0f, side * 0.8f,
                              38.0f + local * 42.0f, 2.8f, ct * 2.4f + static_cast<float>(idx * 2),
                              fade, death_color(0.06f, 0.07f, 0.11f, 0.72f),
                              death_color(0.78f, 0.80f, 0.86f, 0.36f));
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

} // namespace uw
