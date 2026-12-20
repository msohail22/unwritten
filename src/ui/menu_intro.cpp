#include "ui/menu_internal.hpp"

#include "render/text.hpp"
#include "render/world.hpp"
#include "sys/input.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace uw {

namespace {

struct IntroSlideDef {
    Sheet sheet;
    const char* line1;
    const char* line2;
    int align1;
    int align2;
    float x1;
    float y1;
    float x2;
    float y2;
    float pan_y0;
    float pan_y1;
};

constexpr std::array<IntroSlideDef, kIntroSlideCount> kIntroSlides = {{
    {kSheetIntro01, "The Black Brand kept this rotting kingdom standing.",
     "Until some bastard tore a name out of the Book and let it all go to hell.", 0, 2, 112.0f,
     82.0f, 1808.0f, 902.0f, 0.46f, 0.44f},
    {kSheetIntro02, "The kingdom choked on its own ash.",
     "Up on that damned throne, the Hollow Sovereign still waits.", 0, 2, 112.0f, 112.0f, 1808.0f,
     900.0f, 0.54f, 0.36f},
    {kSheetIntro03, "At the bottom, in dead black water, a nameless bastard wakes.",
     "No tongue. No memory. No past. Only the Black Brand seared raw into his flesh.", 1, 1, 960.0f,
     846.0f, 960.0f, 904.0f, 0.48f, 0.44f},
    {kSheetIntro04, "No rotting soul in these ruins can read the Black Brand anymore.",
     "Only the nameless bastard still sees it - claw upward, and carve back a name.", 1, 2, 960.0f,
     74.0f, 1808.0f, 900.0f, 0.46f, 0.46f},
}};

int count_words(const char* text) {
    int count = 0;
    bool in_word = false;
    for (const char* cursor = text; *cursor != '\0'; ++cursor) {
        if (*cursor == ' ') {
            in_word = false;
        } else if (!in_word) {
            ++count;
            in_word = true;
        }
    }
    return count;
}

void draw_scrim_band(SDL_Renderer* renderer, float y_start, float height, bool fade_down,
                     Uint8 max_alpha) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    constexpr int kSteps = 32;
    const float lw = static_cast<float>(kLogicalWidth);
    const float sh = height / static_cast<float>(kSteps);
    for (int step = 0; step < kSteps; ++step) {
        const float ratio = static_cast<float>(step + 1) / static_cast<float>(kSteps);
        const float fade = fade_down ? (1.0f - ratio) : ratio;
        const Uint8 a = static_cast<Uint8>(static_cast<float>(max_alpha) * fade * fade);
        SDL_SetRenderDrawColor(renderer, 5, 7, 11, a);
        const SDL_FRect band{0.0f, y_start + static_cast<float>(step) * sh, lw, sh + 1.0f};
        SDL_RenderFillRect(renderer, &band);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_word_reveal_line(SDL_Renderer* renderer, const Atlas& atlas, const char* text, int align,
                           float anchor_x, float y, float scale, float tracking, float start_t,
                           float intro_t, float slide_alpha, Uint8 br, Uint8 bg, Uint8 bb,
                           float& out_end_x) {
    const float full_w = serif_width(atlas, text, scale, tracking);
    float x = anchor_x;
    if (align == 1) {
        x = anchor_x - full_w * 0.5f;
    } else if (align == 2) {
        x = anchor_x - full_w;
    }
    const float space_w = serif_width(atlas, " ", scale, tracking) + tracking;

    int word_idx = 0;
    const char* cursor = text;
    float cx = x;
    while (*cursor != '\0') {
        while (*cursor == ' ') {
            ++cursor;
        }
        if (*cursor == '\0') {
            break;
        }
        const char* start = cursor;
        while (*cursor != '\0' && *cursor != ' ') {
            ++cursor;
        }
        const std::string word(start, static_cast<std::size_t>(cursor - start));
        const float ww = serif_width(atlas, word.c_str(), scale, tracking);
        const float appear_t = start_t + static_cast<float>(word_idx) * kIntroWordStep;
        if (intro_t >= appear_t) {
            const float age = intro_t - appear_t;
            const float ease = std::clamp(age / 0.28f, 0.0f, 1.0f);
            const float glow = std::clamp(1.0f - age / 0.52f, 0.0f, 1.0f);
            const Uint8 r = static_cast<Uint8>(static_cast<float>(br) +
                                               (255.0f - static_cast<float>(br)) * glow);
            const Uint8 g = static_cast<Uint8>(static_cast<float>(bg) +
                                               (232.0f - static_cast<float>(bg)) * glow);
            const Uint8 b = static_cast<Uint8>(static_cast<float>(bb) +
                                               (174.0f - static_cast<float>(bb)) * glow);
            const Uint8 a = static_cast<Uint8>(ease * slide_alpha * 255.0f);
            const float rise = (1.0f - ease) * 6.0f;
            draw_serif(renderer, atlas, cx, y + rise, word.c_str(), scale, r, g, b, a, tracking);
        }
        cx += ww + space_w;
        ++word_idx;
    }
    out_end_x = x + full_w;
}

} // namespace

float intro_slide_ready_time(int slide) {
    const IntroSlideDef& def =
        kIntroSlides[static_cast<std::size_t>(std::clamp(slide, 0, kIntroSlideCount - 1))];
    const int w1 = count_words(def.line1);
    const int w2 = count_words(def.line2);
    return kIntroTextDelay + static_cast<float>(w1) * kIntroWordStep + kIntroLinePause +
           static_cast<float>(w2) * kIntroWordStep + 0.18f;
}

void draw_intro_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       float clock) {
    SDL_SetRenderDrawColor(renderer, 5, 7, 11, 255);
    SDL_RenderClear(renderer);

    const int slide = std::clamp(menu.intro_slide, 0, kIntroSlideCount - 1);
    const IntroSlideDef& def = kIntroSlides[static_cast<std::size_t>(slide)];

    float alpha = std::clamp(menu.intro_t / kIntroFadeIn, 0.0f, 1.0f);
    if (menu.intro_exiting) {
        alpha *= std::clamp(1.0f - menu.intro_exit_t / kIntroFadeOut, 0.0f, 1.0f);
    }
    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);

    const float motion_t = std::clamp(menu.intro_t / 12.0f, 0.0f, 1.0f);
    const float zoom = 1.0f + 0.055f * motion_t;
    const float lw = static_cast<float>(kLogicalWidth);
    const float lh = static_cast<float>(kLogicalHeight);
    const float dw = lw * zoom;
    const float dh = lh * zoom;
    const float pan_y = def.pan_y0 + (def.pan_y1 - def.pan_y0) * motion_t;
    const SDL_FRect img_dst{(lw - dw) * 0.5f, (lh - dh) * pan_y, dw, dh};

    SDL_Texture* img = atlas[def.sheet];
    SDL_SetTextureBlendMode(img, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(img, ua);
    SDL_RenderTexture(renderer, img, nullptr, &img_dst);
    SDL_SetTextureAlphaMod(img, 255);

    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(motes, 246, 214, 189);
    for (int mote = 0; mote < 14; ++mote) {
        const float fi = static_cast<float>(mote);
        const float phase =
            std::fmod(clock * (0.04f + 0.007f * static_cast<float>(mote % 3)) + fi * 0.21f, 1.0f);
        const float mx =
            220.0f + std::fmod(fi * 239.0f, 1480.0f) + std::sin(clock * 0.8f + fi * 1.5f) * 28.0f;
        const float my = 880.0f - phase * 760.0f;
        const float fade = std::sin(phase * 3.1415926f) * alpha;
        const float sz = 9.0f + static_cast<float>(mote % 3) * 4.0f;
        SDL_SetTextureAlphaMod(motes, static_cast<Uint8>(fade * 92.0f));
        const SDL_FRect msrc{0.0f, 0.0f, 64.0f, 64.0f};
        const SDL_FRect mdst{mx, my, sz, sz};
        SDL_RenderTexture(renderer, motes, &msrc, &mdst);
    }
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);

    if (def.y1 < 220.0f) {
        draw_scrim_band(renderer, 0.0f, 210.0f, true, 185);
    }
    draw_scrim_band(renderer, 740.0f, 165.0f, false, 236);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 7, 11, 240);
    const SDL_FRect floor_band{0.0f, 905.0f, lw, lh - 905.0f};
    SDL_RenderFillRect(renderer, &floor_band);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    if (def.align1 == 0 && menu.intro_t >= kIntroTextDelay) {
        const float bar_a =
            std::clamp((menu.intro_t - kIntroTextDelay) / 0.35f, 0.0f, 1.0f) * alpha;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 224, 190, 138, static_cast<Uint8>(bar_a * 210.0f));
        const SDL_FRect accent{def.x1 - 22.0f, def.y1 + 6.0f, 3.0f, 32.0f};
        SDL_RenderFillRect(renderer, &accent);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    if (slide == 2) {
        draw_rule(renderer, lw * 0.5f, 818.0f, 220.0f, 206, 176, 134,
                  static_cast<Uint8>(static_cast<float>(ua) * 0.72f));
    }

    const int w1 = count_words(def.line1);
    const float line2_start =
        kIntroTextDelay + static_cast<float>(w1) * kIntroWordStep + kIntroLinePause;
    float end_x1 = 0.0f;
    float end_x2 = 0.0f;
    draw_word_reveal_line(renderer, atlas, def.line1, def.align1, def.x1, def.y1, 0.64f, 1.4f,
                          kIntroTextDelay, menu.intro_t, alpha, 246, 214, 189, end_x1);
    draw_word_reveal_line(renderer, atlas, def.line2, def.align2, def.x2, def.y2, 0.62f, 1.3f,
                          line2_start, menu.intro_t, alpha, 222, 204, 182, end_x2);

    const float ready_t = intro_slide_ready_time(slide);
    if (menu.intro_t >= ready_t && !menu.intro_exiting) {
        const float since = menu.intro_t - ready_t;
        const float fade_in = std::clamp(since / 0.45f, 0.0f, 1.0f);
        const float pulse = 0.55f + 0.45f * std::sin(clock * 3.6f);
        const Uint8 pa = static_cast<Uint8>(fade_in * pulse * alpha * 245.0f);
        const float px = def.align2 == 2 ? end_x2 + 24.0f : (lw * 0.5f);
        const float py = def.align2 == 2 ? def.y2 + 20.0f : def.y2 + 54.0f;
        draw_diamond(renderer, px, py, 5.5f, 246, 214, 172, pa);
    }

    const float cx = lw * 0.5f;
    for (int slide_index = 0; slide_index < kIntroSlideCount; ++slide_index) {
        const float px = cx + (static_cast<float>(slide_index) - 1.5f) * 28.0f;
        if (slide_index == slide) {
            draw_diamond(renderer, px, 1024.0f, 5.0f, 246, 214, 189, ua);
        } else if (slide_index < slide) {
            draw_diamond(renderer, px, 1024.0f, 3.0f, 186, 158, 122,
                         static_cast<Uint8>(alpha * 185.0f));
        } else {
            draw_diamond(renderer, px, 1024.0f, 3.0f, 78, 88, 102,
                         static_cast<Uint8>(alpha * 155.0f));
        }
    }
}

} // namespace uw
