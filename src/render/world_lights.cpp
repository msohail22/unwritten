#include "render/world_internal.hpp"

#include "render/camera.hpp"
#include "render/terrain.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace uw {

void draw_lights(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
                 const Progress& progress, float cam_x, float oy, float pulse) {
    SDL_Texture* tex = atlas[kSheetLights];
    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_ADD);
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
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
                SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(base_a * glow));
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
            SDL_SetTextureAlphaMod(tex, static_cast<Uint8>((brazier ? 56.0f : 48.0f) * flicker));
            const SDL_FRect dst{cx - size * 0.5f, cy - size * 0.5f, size, size};
            const SDL_FRect src{256.0f, 0.0f, 256.0f, 256.0f};
            SDL_RenderTexture(renderer, tex, &src, &dst);

            if (brazier) {
                const float phase = pulse * 0.9f + static_cast<float>(x * 3 + y);
                const float mx = cx - 20.0f + std::sin(phase) * 26.0f;
                const float my = cy - 42.0f - std::fmod(phase * 16.0f, 48.0f);
                SDL_SetTextureColorMod(motes, 246, 214, 189);
                SDL_SetTextureAlphaMod(motes, 96);
                const SDL_FRect msrc{static_cast<float>(tile_hash(x, y, 3)) * 64.0f, 0.0f, 64.0f,
                                     64.0f};
                const SDL_FRect mdst{std::round(mx), std::round(my), 42.0f, 42.0f};
                SDL_RenderTexture(renderer, motes, &msrc, &mdst);
            }
        }
    }

    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * 0.5f;
    if (g_greyscale) {
        SDL_SetTextureColorMod(tex, 235, 235, 235);
    } else {
        SDL_SetTextureColorMod(tex, 246, 214, 189);
    }
    SDL_SetTextureAlphaMod(tex, 54);
    const SDL_FRect src{2.0f * 256.0f, 0.0f, 256.0f, 256.0f};
    const SDL_FRect dst{hx - 128.0f, hy - 128.0f, 256.0f, 256.0f};
    SDL_RenderTexture(renderer, tex, &src, &dst);
    if (hero.attack_hitbox_active()) {
        const float fx = hero.facing == kDirE ? 46.0f : (hero.facing == kDirW ? -46.0f : 0.0f);
        const float fy = hero.facing == kDirS ? 32.0f : (hero.facing == kDirN ? -44.0f : -12.0f);
        SDL_SetTextureAlphaMod(tex, 76);
        const SDL_FRect adst{hx + fx - 92.0f, hy + fy - 92.0f, 184.0f, 184.0f};
        SDL_RenderTexture(renderer, tex, &src, &adst);
    }
    SDL_SetTextureAlphaMod(tex, 255);
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);
}

void draw_vignette(SDL_Renderer* renderer) {
    constexpr int kBands = 64;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int band = 0; band < kBands; ++band) {
        const float frac = static_cast<float>(band) / static_cast<float>(kBands);
        const Uint8 a = static_cast<Uint8>(120.0f * (1.0f - frac) * (1.0f - frac));
        SDL_SetRenderDrawColor(renderer, 6, 9, 13, a);
        const float fi = static_cast<float>(band);
        const float width = static_cast<float>(kLogicalWidth);
        const float height = static_cast<float>(kLogicalHeight);
        const SDL_FRect top{0.0f, fi, width, 1.0f};
        const SDL_FRect bottom{0.0f, height - fi - 1.0f, width, 1.0f};
        const SDL_FRect left{fi, 0.0f, 1.0f, height};
        const SDL_FRect right{width - fi - 1.0f, 0.0f, 1.0f, height};
        SDL_RenderFillRect(renderer, &top);
        SDL_RenderFillRect(renderer, &bottom);
        SDL_RenderFillRect(renderer, &left);
        SDL_RenderFillRect(renderer, &right);
    }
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
