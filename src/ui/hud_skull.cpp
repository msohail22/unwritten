#include "ui/hud.hpp"

#include "core/config.hpp"

#include <algorithm>
#include <cmath>

namespace uw {

namespace {

constexpr SDL_FRect kVfxAshMote{4.0f, 20.0f, 54.0f, 73.0f};
constexpr SDL_FRect kVfxAshWisp{62.0f, 32.0f, 124.0f, 49.0f};
constexpr SDL_FRect kVfxChainSurge{190.0f, 33.0f, 136.0f, 46.0f};
constexpr SDL_FRect kVfxSealRepair{330.0f, 4.0f, 103.0f, 105.0f};

constexpr float kPi = 3.14159265f;

float ease_out_cubic(float ratio) {
    const float inv = 1.0f - std::clamp(ratio, 0.0f, 1.0f);
    return 1.0f - inv * inv * inv;
}

} // namespace

void draw_skull_crucible(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                         float clock, float hud_alpha) {
    if (hud_alpha <= 0.01f) {
        return;
    }
    const float clamped = std::clamp(hud_alpha, 0.0f, 1.0f);
    SDL_Texture* sheet = atlas[kSheetHudSkullCrucible];
    SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND);

    int frame = std::clamp(progress.skull_kills, 0, kSkullMaxKills);
    if (progress.skull_burst_t > 0.0f) {
        frame = kSkullFrames - 1;
    }

    float scale = 1.0f;
    if (progress.skull_burst_t > 0.0f) {
        const float burst_norm =
            std::clamp(progress.skull_burst_t / kSkullBurstDuration, 0.0f, 1.0f);
        scale += 0.07f * burst_norm;
    } else if (progress.skull_gain_t > 0.0f) {
        const float gain_norm =
            std::clamp(progress.skull_gain_t / kSkullGainPopDuration, 0.0f, 1.0f);
        scale += 0.06f * gain_norm;
    } else if (progress.skull_ready()) {
        const float pulse = 0.5f + 0.5f * std::sin(clock * 3.2f);
        scale += 0.022f * pulse;
    }

    const SDL_FRect src{static_cast<float>(frame) * kSkullCellW, 0.0f, kSkullCellW, kSkullCellH};
    const float cx = kHudSkullX + kSkullCellW * 0.5f;
    const float cy = kHudSkullY + kSkullCellH * 0.5f;
    const float dw = kSkullCellW * scale;
    const float dh = kSkullCellH * scale;
    const SDL_FRect dst{std::round(cx - dw * 0.5f), std::round(cy - dh * 0.5f), std::round(dw),
                        std::round(dh)};

    SDL_SetTextureColorMod(sheet, 255, 255, 255);
    SDL_SetTextureAlphaMod(sheet, static_cast<Uint8>(clamped * 255.0f));
    SDL_RenderTexture(renderer, sheet, &src, &dst);

    if (progress.skull_burst_t > 0.0f) {
        const float burst_norm =
            std::clamp(progress.skull_burst_t / kSkullBurstDuration, 0.0f, 1.0f);
        SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(sheet, 255, 232, 188);
        SDL_SetTextureAlphaMod(sheet, static_cast<Uint8>(clamped * burst_norm * 165.0f));
        SDL_RenderTexture(renderer, sheet, &src, &dst);
    } else if (progress.skull_ready()) {
        const float pulse = 0.5f + 0.5f * std::sin(clock * 3.2f);
        SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(sheet, 246, 214, 170);
        SDL_SetTextureAlphaMod(sheet, static_cast<Uint8>(clamped * (30.0f + 55.0f * pulse)));
        SDL_RenderTexture(renderer, sheet, &src, &dst);
    }

    SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(sheet, 255, 255, 255);
    SDL_SetTextureAlphaMod(sheet, 255);
}

void draw_skull_heal_vfx(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                         float hud_alpha) {
    if (hud_alpha <= 0.01f) {
        return;
    }
    const float clamped = std::clamp(hud_alpha, 0.0f, 1.0f);
    SDL_Texture* vfx = atlas[kSheetHudSkullVfx];
    SDL_SetTextureBlendMode(vfx, SDL_BLENDMODE_ADD);

    const int target_idx = std::clamp(progress.seal_repair_idx, 0, kMaxLives - 1);
    const float target_seal_x = kHudFirstSealCx + static_cast<float>(target_idx) * kHudSealStep;

    if (progress.skull_surge_t > 0.0f) {
        const float ratio =
            1.0f - std::clamp(progress.skull_surge_t / kSkullSurgeDuration, 0.0f, 1.0f);
        const float start_x = kHudSkullBracketX;
        const float surge_x = start_x + (target_seal_x - start_x) * ease_out_cubic(ratio);
        const float fade = std::sin(ratio * kPi);
        const float scale = 0.85f + 0.25f * fade;
        const float sw = kVfxChainSurge.w * scale;
        const float sh = kVfxChainSurge.h * scale;
        const SDL_FRect dst{std::round(surge_x - sw * 0.5f), std::round(kHudChainCy - sh * 0.5f),
                            std::round(sw), std::round(sh)};
        SDL_SetTextureColorMod(vfx, 255, 232, 186);
        SDL_SetTextureAlphaMod(vfx, static_cast<Uint8>(clamped * fade * 245.0f));
        SDL_RenderTexture(renderer, vfx, &kVfxChainSurge, &dst);
    }

    if (progress.seal_repair_t > 0.0f && progress.seal_repair_t <= kSkullRepairDuration &&
        progress.seal_repair_idx >= 0) {
        const float ratio =
            1.0f - std::clamp(progress.seal_repair_t / kSkullRepairDuration, 0.0f, 1.0f);
        const float alpha_env = ratio < 0.22f ? (ratio / 0.22f) : (1.0f - (ratio - 0.22f) / 0.78f);
        const float scale = 0.64f + 0.52f * ease_out_cubic(ratio);
        const float rw = kVfxSealRepair.w * scale;
        const float rh = kVfxSealRepair.h * scale;
        const SDL_FRect dst{std::round(target_seal_x - rw * 0.5f),
                            std::round(kHudChainCy - rh * 0.5f), std::round(rw), std::round(rh)};
        SDL_SetTextureColorMod(vfx, 255, 236, 198);
        SDL_SetTextureAlphaMod(vfx, static_cast<Uint8>(clamped * alpha_env * 255.0f));
        SDL_RenderTexture(renderer, vfx, &kVfxSealRepair, &dst);
    }

    SDL_SetTextureBlendMode(vfx, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(vfx, 255, 255, 255);
    SDL_SetTextureAlphaMod(vfx, 255);
}

void draw_skull_wisps(SDL_Renderer* renderer, const Atlas& atlas,
                      const std::vector<SkullWisp>& wisps, float cam_x, float oy, float hud_alpha) {
    if (wisps.empty() || hud_alpha <= 0.01f) {
        return;
    }
    const float clamped = std::clamp(hud_alpha, 0.0f, 1.0f);
    SDL_Texture* vfx = atlas[kSheetHudSkullVfx];

    for (const SkullWisp& wisp : wisps) {
        if (wisp.credited) {
            continue;
        }
        const float sx = wisp.start_x * kTileW - cam_x + kTileW * 0.5f;
        const float sy = oy + wisp.start_y * kTileH + kTileH * 0.35f;

        if (wisp.elapsed < kSkullWispMoteDuration) {
            const float ratio = std::clamp(wisp.elapsed / kSkullWispMoteDuration, 0.0f, 1.0f);
            const float scale = 0.55f + 0.55f * ease_out_cubic(ratio);
            const float mw = kVfxAshMote.w * scale;
            const float mh = kVfxAshMote.h * scale;
            const SDL_FRect dst{std::round(sx - mw * 0.5f),
                                std::round(sy - ratio * 22.0f - mh * 0.5f), std::round(mw),
                                std::round(mh)};
            SDL_SetTextureBlendMode(vfx, SDL_BLENDMODE_ADD);
            SDL_SetTextureColorMod(vfx, 255, 234, 196);
            SDL_SetTextureAlphaMod(vfx, static_cast<Uint8>(clamped * (150.0f + 105.0f * ratio)));
            SDL_RenderTexture(renderer, vfx, &kVfxAshMote, &dst);
            continue;
        }

        const float flight_t = wisp.elapsed - kSkullWispMoteDuration;
        const float ratio = std::clamp(flight_t / kSkullWispFlightDuration, 0.0f, 1.0f);
        const float curved = ratio * ratio * (3.0f - 2.0f * ratio);
        const float p0x = sx;
        const float p0y = sy - 22.0f;
        const float p2x = kHudSkullTargetX;
        const float p2y = kHudSkullTargetY;
        const float p1x = (p0x + p2x) * 0.5f + 64.0f;
        const float p1y = std::min(p0y, p2y) - 96.0f;
        const float inv = 1.0f - curved;
        const float px = inv * inv * p0x + 2.0f * inv * curved * p1x + curved * curved * p2x;
        const float py = inv * inv * p0y + 2.0f * inv * curved * p1y + curved * curved * p2y;
        const float vx = 2.0f * inv * (p1x - p0x) + 2.0f * curved * (p2x - p1x);
        const float vy = 2.0f * inv * (p1y - p0y) + 2.0f * curved * (p2y - p1y);
        const double angle = static_cast<double>(std::atan2(vy, vx) * (180.0f / kPi));

        if (ratio < 0.35f) {
            const float fade = 1.0f - ratio / 0.35f;
            const float mw = kVfxAshMote.w * (1.0f + 0.25f * (1.0f - fade));
            const float mh = kVfxAshMote.h * (1.0f + 0.25f * (1.0f - fade));
            const SDL_FRect mote_dst{std::round(p0x - mw * 0.5f), std::round(p0y - mh * 0.5f),
                                     std::round(mw), std::round(mh)};
            SDL_SetTextureBlendMode(vfx, SDL_BLENDMODE_ADD);
            SDL_SetTextureColorMod(vfx, 246, 214, 174);
            SDL_SetTextureAlphaMod(vfx, static_cast<Uint8>(clamped * fade * 190.0f));
            SDL_RenderTexture(renderer, vfx, &kVfxAshMote, &mote_dst);
        }

        const float scale = 0.88f - 0.16f * curved;
        const float ww = kVfxAshWisp.w * scale;
        const float wh = kVfxAshWisp.h * scale;
        const SDL_FRect wisp_dst{std::round(px - ww * 0.5f), std::round(py - wh * 0.5f),
                                 std::round(ww), std::round(wh)};
        SDL_SetTextureBlendMode(vfx, SDL_BLENDMODE_BLEND);
        SDL_SetTextureColorMod(vfx, 255, 255, 255);
        SDL_SetTextureAlphaMod(vfx, static_cast<Uint8>(clamped * 235.0f));
        SDL_RenderTextureRotated(renderer, vfx, &kVfxAshWisp, &wisp_dst, angle, nullptr,
                                 SDL_FLIP_NONE);

        SDL_SetTextureBlendMode(vfx, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(vfx, 255, 236, 198);
        SDL_SetTextureAlphaMod(vfx, static_cast<Uint8>(clamped * 165.0f));
        SDL_RenderTextureRotated(renderer, vfx, &kVfxAshWisp, &wisp_dst, angle, nullptr,
                                 SDL_FLIP_NONE);
    }

    SDL_SetTextureBlendMode(vfx, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(vfx, 255, 255, 255);
    SDL_SetTextureAlphaMod(vfx, 255);
}

} // namespace uw
