#include "render/text.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string_view>

namespace uw {

float text_width(const char* text) {
    return static_cast<float>(std::strlen(text)) * kGlyphStep;
}

void draw_text(SDL_Renderer* renderer, SDL_Texture* font, float x, float y, const char* text,
               Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    SDL_SetTextureBlendMode(font, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(font, r, g, b);
    SDL_SetTextureAlphaMod(font, a);
    float cx = x;
    for (const char* cursor = text; *cursor != '\0'; ++cursor) {
        const std::size_t idx = kGlyphs.find(*cursor);
        if (idx != std::string_view::npos) {
            const SDL_FRect src{static_cast<float>(idx) * kGlyphSize, 0.0f, kGlyphSize, kGlyphSize};
            const SDL_FRect dst{std::round(cx), std::round(y), kGlyphSize, kGlyphSize};
            SDL_RenderTexture(renderer, font, &src, &dst);
        }
        cx += kGlyphStep;
    }
    SDL_SetTextureAlphaMod(font, 255);
    SDL_SetTextureColorMod(font, 255, 255, 255);
}

float serif_width(const Atlas& atlas, const char* text, float scale, float tracking) {
    float width = 0.0f;
    for (const char* cursor = text; *cursor != '\0'; ++cursor) {
        const unsigned char uc = static_cast<unsigned char>(*cursor);
        const int idx = (uc >= 32 && uc <= 126) ? static_cast<int>(uc - 32) : 0;
        width += atlas.serif_widths[static_cast<std::size_t>(idx)] * scale;
        if (*(cursor + 1) != '\0') {
            width += tracking;
        }
    }
    return width;
}

void draw_serif(SDL_Renderer* renderer, const Atlas& atlas, float x, float y, const char* text,
                float scale, Uint8 r, Uint8 g, Uint8 b, Uint8 a, float tracking) {
    SDL_Texture* font = atlas[kSheetSerifFont];
    SDL_SetTextureBlendMode(font, SDL_BLENDMODE_BLEND);

    auto render_pass = [&](float ox, float oy, Uint8 cr, Uint8 cg, Uint8 cb, Uint8 ca) {
        SDL_SetTextureColorMod(font, cr, cg, cb);
        SDL_SetTextureAlphaMod(font, ca);
        float cx = x + ox;
        for (const char* cursor = text; *cursor != '\0'; ++cursor) {
            const unsigned char uc = static_cast<unsigned char>(*cursor);
            const int idx = (uc >= 32 && uc <= 126) ? static_cast<int>(uc - 32) : 0;
            if (uc > 32 && uc <= 126) {
                const int gx = idx % kSerifCols;
                const int gy = idx / kSerifCols;
                const SDL_FRect src{static_cast<float>(gx) * kSerifCellW,
                                    static_cast<float>(gy) * kSerifCellH, kSerifCellW, kSerifCellH};
                const SDL_FRect dst{cx - 4.0f * scale, y + oy - 8.0f * scale, kSerifCellW * scale,
                                    kSerifCellH * scale};
                SDL_RenderTexture(renderer, font, &src, &dst);
            }
            cx += atlas.serif_widths[static_cast<std::size_t>(idx)] * scale + tracking;
        }
    };

    const Uint8 shadow_a = static_cast<Uint8>(static_cast<int>(a) * 180 / 255);
    render_pass(2.0f, 2.0f, 4, 6, 9, shadow_a);
    render_pass(0.0f, 0.0f, r, g, b, a);
    SDL_SetTextureAlphaMod(font, 255);
    SDL_SetTextureColorMod(font, 255, 255, 255);
}

void draw_serif_centered(SDL_Renderer* renderer, const Atlas& atlas, float cx, float y,
                         const char* text, float scale, Uint8 r, Uint8 g, Uint8 b, Uint8 a,
                         float tracking) {
    const float width = serif_width(atlas, text, scale, tracking);
    draw_serif(renderer, atlas, cx - width * 0.5f, y, text, scale, r, g, b, a, tracking);
}

void draw_diamond(SDL_Renderer* renderer, float cx, float cy, float radius, Uint8 r, Uint8 g,
                  Uint8 b, Uint8 a) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    const int rad = static_cast<int>(radius);
    for (int dy = -rad; dy <= rad; ++dy) {
        const float span = static_cast<float>(rad - std::abs(dy));
        const SDL_FRect strip{cx - span, cy + static_cast<float>(dy), span * 2.0f + 1.0f, 1.0f};
        SDL_RenderFillRect(renderer, &strip);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_rule(SDL_Renderer* renderer, float cx, float y, float half_w, Uint8 r, Uint8 g, Uint8 b,
               Uint8 a) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    constexpr int kSteps = 24;
    const float seg = half_w / static_cast<float>(kSteps);
    for (int step = 0; step < kSteps; ++step) {
        const float fade = 1.0f - static_cast<float>(step) / static_cast<float>(kSteps);
        const Uint8 sa = static_cast<Uint8>(static_cast<float>(a) * fade * fade);
        SDL_SetRenderDrawColor(renderer, r, g, b, sa);
        const SDL_FRect left{cx - static_cast<float>(step + 1) * seg, y, seg + 1.0f, 1.5f};
        const SDL_FRect right{cx + static_cast<float>(step) * seg, y, seg + 1.0f, 1.5f};
        SDL_RenderFillRect(renderer, &left);
        SDL_RenderFillRect(renderer, &right);
    }
    draw_diamond(renderer, cx, y + 0.5f, 4.0f, r, g, b, a);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_modal_panel(SDL_Renderer* renderer, float x, float y, float width, float height,
                      float alpha) {
    const float clamped = std::clamp(alpha, 0.0f, 1.0f);
    const auto scale_a = [clamped](float base) -> Uint8 {
        return static_cast<Uint8>(base * clamped);
    };
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 9, 13, 19, scale_a(236.0f));
    const SDL_FRect fill{x, y, width, height};
    SDL_RenderFillRect(renderer, &fill);

    SDL_SetRenderDrawColor(renderer, 152, 132, 98, scale_a(210.0f));
    SDL_RenderRect(renderer, &fill);

    SDL_SetRenderDrawColor(renderer, 58, 70, 84, scale_a(170.0f));
    const SDL_FRect inner{x + 6.0f, y + 6.0f, width - 12.0f, height - 12.0f};
    SDL_RenderRect(renderer, &inner);

    const Uint8 corner_a = scale_a(220.0f);
    draw_diamond(renderer, x + 6.0f, y + 6.0f, 4.0f, 212, 182, 138, corner_a);
    draw_diamond(renderer, x + width - 6.0f, y + 6.0f, 4.0f, 212, 182, 138, corner_a);
    draw_diamond(renderer, x + 6.0f, y + height - 6.0f, 4.0f, 212, 182, 138, corner_a);
    draw_diamond(renderer, x + width - 6.0f, y + height - 6.0f, 4.0f, 212, 182, 138, corner_a);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_action_button(SDL_Renderer* renderer, const Atlas& atlas, const SDL_FRect& r,
                        const char* label, bool hovered, bool danger, float alpha) {
    const float clamped = std::clamp(alpha, 0.0f, 1.0f);
    const auto scale_a = [clamped](float base) -> Uint8 {
        return static_cast<Uint8>(base * clamped);
    };
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    if (danger) {
        SDL_SetRenderDrawColor(renderer, hovered ? 76 : 44, hovered ? 28 : 19, hovered ? 32 : 24,
                               scale_a(230.0f));
    } else {
        SDL_SetRenderDrawColor(renderer, hovered ? 38 : 20, hovered ? 46 : 26, hovered ? 56 : 34,
                               scale_a(225.0f));
    }
    SDL_RenderFillRect(renderer, &r);
    if (danger) {
        SDL_SetRenderDrawColor(renderer, hovered ? 236 : 176, hovered ? 128 : 96,
                               hovered ? 128 : 98, scale_a(225.0f));
    } else {
        SDL_SetRenderDrawColor(renderer, hovered ? 228 : 112, hovered ? 196 : 106,
                               hovered ? 150 : 96, scale_a(210.0f));
    }
    SDL_RenderRect(renderer, &r);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    const Uint8 tr =
        danger ? static_cast<Uint8>(hovered ? 252 : 224) : static_cast<Uint8>(hovered ? 246 : 186);
    const Uint8 tg =
        danger ? static_cast<Uint8>(hovered ? 166 : 142) : static_cast<Uint8>(hovered ? 214 : 194);
    const Uint8 tb =
        danger ? static_cast<Uint8>(hovered ? 166 : 142) : static_cast<Uint8>(hovered ? 189 : 204);
    draw_serif_centered(renderer, atlas, r.x + r.w * 0.5f, r.y + 8.0f, label, 0.48f, tr, tg, tb,
                        scale_a(255.0f), 1.5f);
}

} // namespace uw
