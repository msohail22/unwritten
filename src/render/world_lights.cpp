#include "render/world_internal.hpp"

#include "core/hero_death.hpp"
#include "render/camera.hpp"
#include "render/terrain.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace uw {

void draw_lights(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
                 const Progress& progress, float cam_x, float oy, float pulse) {
    SDL_Texture* tex = atlas[kSheetLights];
    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_ADD);
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
    const float eclipse = hero_death_eclipse(hero);
    const float env_dim = 1.0f - 0.84f * eclipse;
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 5);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 5);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 5);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 5);

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const bool torch = is_torch(floor, x, y);
            const bool side_l = is_side_torch_left(floor, x, y);
            const bool side_r = is_side_torch_right(floor, x, y);
            const bool brazier = floor.prop_at(x, y) == Prop::Brazier;
            const bool inscription = floor.at(x, y) == Tile::Inscription;
            const bool arch = floor.prop_at(x, y) == Prop::Arch;
            const bool sigil = is_task_sigil(floor, progress, x, y);
            if (!torch && !side_l && !side_r && !brazier && !inscription && !arch && !sigil) {
                continue;
            }
            const float cx = static_cast<float>(x) * kTileW - cam_x +
                             (side_l ? kTileW + 6.0f : (side_r ? -6.0f : kTileW * 0.5f));
            const float cy = oy + static_cast<float>(y) * kTileH +
                             (arch ? -48.0f : (torch && y == kTorchRow ? -8.0f : kTileH * 0.4f));
            if (inscription || arch || sigil) {
                const float glow = 0.85f + 0.15f * std::sin(pulse * 2.5f + static_cast<float>(x));
                const float size = arch ? 250.0f : (inscription ? 150.0f : 124.0f);
                if (g_greyscale) {
                    SDL_SetTextureColorMod(tex, 225, 225, 225);
                } else {
                    SDL_SetTextureColorMod(tex, 250, 206, 148);
                }
                const float base_a = arch ? 52.0f : (inscription ? 48.0f : 34.0f);
                SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(base_a * glow * env_dim));
                const SDL_FRect dst{cx - size * 0.5f, cy - size * 0.5f, size, size};
                const SDL_FRect src{2.0f * 256.0f, 0.0f, 256.0f, 256.0f};
                SDL_RenderTexture(renderer, tex, &src, &dst);
                continue;
            }
            const float flicker =
                0.86f + 0.14f * std::sin(pulse * 3.1f + static_cast<float>(x * 7 + y * 3));
            const float size = brazier ? 264.0f : 230.0f;
            if (g_greyscale) {
                SDL_SetTextureColorMod(tex, 185, 185, 185);
            } else {
                SDL_SetTextureColorMod(tex, 255, 178, 102);
            }
            SDL_SetTextureAlphaMod(
                tex, static_cast<Uint8>((brazier ? 56.0f : 48.0f) * flicker * env_dim));
            const SDL_FRect dst{cx - size * 0.5f, cy - size * 0.5f, size, size};
            const SDL_FRect src{256.0f, 0.0f, 256.0f, 256.0f};
            SDL_RenderTexture(renderer, tex, &src, &dst);

            if (brazier && env_dim > 0.12f) {
                const float phase = pulse * 0.9f + static_cast<float>(x * 3 + y);
                const float mx = cx - 20.0f + std::sin(phase) * 26.0f;
                const float my = cy - 42.0f - std::fmod(phase * 16.0f, 48.0f);
                SDL_SetTextureColorMod(motes, 246, 214, 189);
                SDL_SetTextureAlphaMod(motes, static_cast<Uint8>(96.0f * env_dim));
                const SDL_FRect msrc{static_cast<float>(tile_hash(x, y, 3)) * 64.0f, 0.0f, 64.0f,
                                     64.0f};
                const SDL_FRect mdst{std::round(mx), std::round(my), 42.0f, 42.0f};
                SDL_RenderTexture(renderer, motes, &msrc, &mdst);
            }
        }
    }

    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * 0.5f;
    const float lantern_scale = hero_death_lantern_scale(hero);
    if (lantern_scale > 0.01f) {
        if (g_greyscale) {
            SDL_SetTextureColorMod(tex, 235, 235, 235);
        } else {
            SDL_SetTextureColorMod(tex, 246, 214, 189);
        }
        SDL_SetTextureAlphaMod(tex,
                               static_cast<Uint8>(std::clamp(54.0f * lantern_scale, 0.0f, 255.0f)));
        const SDL_FRect src{2.0f * 256.0f, 0.0f, 256.0f, 256.0f};
        const SDL_FRect dst{hx - 128.0f, hy - 128.0f, 256.0f, 256.0f};
        SDL_RenderTexture(renderer, tex, &src, &dst);
        if (hero.attack_hitbox_active()) {
            const float fx = hero.facing == kDirE ? 46.0f : (hero.facing == kDirW ? -46.0f : 0.0f);
            const float fy =
                hero.facing == kDirS ? 32.0f : (hero.facing == kDirN ? -44.0f : -12.0f);
            SDL_SetTextureAlphaMod(tex, 76);
            const SDL_FRect adst{hx + fx - 92.0f, hy + fy - 92.0f, 184.0f, 184.0f};
            SDL_RenderTexture(renderer, tex, &src, &adst);
        }
    }
    SDL_SetTextureAlphaMod(tex, 255);
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);
}

void draw_vignette(SDL_Renderer* renderer, float death_close) {
    const float clamped = std::clamp(death_close, 0.0f, 1.0f);
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
    const float inner_rx = 920.0f - clamped * 500.0f;
    const float inner_ry = 510.0f - clamped * 270.0f;
    const float outer_rx = 1320.0f;
    const float outer_ry = 860.0f;
    const float peak_a = 0.48f + clamped * 0.44f;

    constexpr int kSegs = 32;
    std::vector<SDL_Vertex> verts;
    std::vector<int> indices;
    verts.reserve(static_cast<std::size_t>(kSegs) * 2);
    indices.reserve(static_cast<std::size_t>(kSegs) * 6);
    const SDL_FColor clear{0.024f, 0.035f, 0.051f, 0.0f};
    const SDL_FColor edge{0.024f, 0.035f, 0.051f, peak_a};
    for (int idx = 0; idx < kSegs; ++idx) {
        const float ang = static_cast<float>(idx) * 6.2831853f / static_cast<float>(kSegs);
        const float cs = std::cos(ang);
        const float sn = std::sin(ang);
        verts.push_back(SDL_Vertex{SDL_FPoint{cx + cs * inner_rx, cy + sn * inner_ry}, clear, {}});
        verts.push_back(SDL_Vertex{SDL_FPoint{cx + cs * outer_rx, cy + sn * outer_ry}, edge, {}});
    }
    for (int idx = 0; idx < kSegs; ++idx) {
        const int next = (idx + 1) % kSegs;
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
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderGeometry(renderer, nullptr, verts.data(), static_cast<int>(verts.size()),
                       indices.data(), static_cast<int>(indices.size()));
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_coin_bursts(SDL_Renderer* renderer, const Atlas& atlas,
                      const std::vector<CoinBurst>& bursts, float cam_x, float oy) {
    SDL_Texture* fx = atlas[kSheetCoinPickup];
    SDL_SetTextureBlendMode(fx, SDL_BLENDMODE_BLEND);
    for (const CoinBurst& b : bursts) {
        const float frac = std::clamp(b.t / kCoinPickupDuration, 0.0f, 0.999f);
        const int frame = static_cast<int>(frac * static_cast<float>(kCoinPickupFrames));
        const float cx = static_cast<float>(b.x) * kTileW - cam_x + kTileW * 0.5f;
        const float cy = oy + static_cast<float>(b.y) * kTileH + kTileH * 0.42f;
        const SDL_FRect src{static_cast<float>(frame) * 48.0f, 0.0f, 48.0f, 48.0f};
        const SDL_FRect dst{std::round(cx - 30.0f), std::round(cy - 30.0f), 60.0f, 60.0f};
        SDL_RenderTexture(renderer, fx, &src, &dst);
    }
}

} // namespace uw
