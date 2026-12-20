#include "render/atlas.hpp"

#include "toggles.hpp"

#include <algorithm>

namespace uw {

void shade(SDL_Texture* tex, float light, float warm) {
    const float r = std::clamp(light * (0.76f + 0.44f * warm), 0.0f, 1.5f);
    const float g = std::clamp(light * (0.88f + 0.08f * warm), 0.0f, 1.5f);
    const float b = std::clamp(light * (1.12f - 0.42f * warm), 0.0f, 1.5f);
    float rr = r;
    float gg = g;
    float bb = b;
    if (g_greyscale) {
        const float luma = (r * 0.21f + g * 0.72f + b * 0.07f);
        rr = luma;
        gg = luma;
        bb = luma;
    }
    SDL_SetTextureColorMod(tex, static_cast<Uint8>(std::min(255.0f, rr * 255.0f)),
                           static_cast<Uint8>(std::min(255.0f, gg * 255.0f)),
                           static_cast<Uint8>(std::min(255.0f, bb * 255.0f)));
}

void blit(SDL_Renderer* renderer, SDL_Texture* tex, int cell, float cw, float ch,
          const SDL_FRect& dst, SDL_FlipMode flip) {
    const SDL_FRect src{static_cast<float>(cell) * cw, 0.0f, cw, ch};
    SDL_RenderTextureRotated(renderer, tex, &src, &dst, 0.0, nullptr, flip);
}

} // namespace uw
