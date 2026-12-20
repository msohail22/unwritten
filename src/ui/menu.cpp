#include "ui/menu.hpp"

#include "render/text.hpp"
#include "render/world.hpp"
#include "sys/input.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace uw {

namespace {

void draw_menu_row(SDL_Renderer* renderer, const Atlas& atlas, float cx, float y, const char* label,
                   bool selected, float clock, float scale = 0.78f) {
    if (selected) {
        const float pulse = 0.85f + 0.15f * std::sin(clock * 4.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        constexpr int kSteps = 20;
        const float half_w = 210.0f;
        const float seg = half_w / static_cast<float>(kSteps);
        for (int i = 0; i < kSteps; ++i) {
            const float t = 1.0f - static_cast<float>(i) / static_cast<float>(kSteps);
            const Uint8 a = static_cast<Uint8>(38.0f * pulse * t * t);
            SDL_SetRenderDrawColor(renderer, 214, 178, 132, a);
            const SDL_FRect l{cx - static_cast<float>(i + 1) * seg, y - 4.0f, seg + 1.0f, 44.0f};
            const SDL_FRect r{cx + static_cast<float>(i) * seg, y - 4.0f, seg + 1.0f, 44.0f};
            SDL_RenderFillRect(renderer, &l);
            SDL_RenderFillRect(renderer, &r);
        }
        const float w = serif_width(atlas, label, scale, 3.0f);
        draw_diamond(renderer, cx - w * 0.5f - 24.0f, y + 17.0f, 5.0f, 246, 214, 189,
                     static_cast<Uint8>(235.0f * pulse));
        draw_diamond(renderer, cx + w * 0.5f + 24.0f, y + 17.0f, 5.0f, 246, 214, 189,
                     static_cast<Uint8>(235.0f * pulse));
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        draw_serif_centered(renderer, atlas, cx, y, label, scale, 246, 214, 189, 255, 3.0f);
    } else {
        draw_serif_centered(renderer, atlas, cx, y, label, scale, 152, 164, 178, 225, 3.0f);
    }
}

void draw_volume_bar(SDL_Renderer* renderer, float x, float y, int pct, bool selected) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const int filled = std::clamp(pct / 10, 0, 10);
    for (int i = 0; i < 10; ++i) {
        const SDL_FRect seg{x + static_cast<float>(i) * 18.0f, y + 6.0f, 13.0f, 18.0f};
        if (i < filled) {
            SDL_SetRenderDrawColor(renderer, selected ? 246 : 196, selected ? 214 : 172,
                                   selected ? 189 : 144, 240);
        } else {
            SDL_SetRenderDrawColor(renderer, 42, 50, 62, 190);
        }
        SDL_RenderFillRect(renderer, &seg);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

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
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p == ' ') {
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
    for (int i = 0; i < kSteps; ++i) {
        const float u = static_cast<float>(i + 1) / static_cast<float>(kSteps);
        const float t = fade_down ? (1.0f - u) : u;
        const Uint8 a = static_cast<Uint8>(static_cast<float>(max_alpha) * t * t);
        SDL_SetRenderDrawColor(renderer, 5, 7, 11, a);
        const SDL_FRect band{0.0f, y_start + static_cast<float>(i) * sh, lw, sh + 1.0f};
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
    const char* p = text;
    float cx = x;
    while (*p != '\0') {
        while (*p == ' ') {
            ++p;
        }
        if (*p == '\0') {
            break;
        }
        const char* start = p;
        while (*p != '\0' && *p != ' ') {
            ++p;
        }
        const std::string word(start, static_cast<std::size_t>(p - start));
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

int title_item_count(const std::array<SaveSlot, kSaveSlotCount>& slots) {
    return find_continue_slot(slots, -1) >= 0 ? 4 : 3;
}

const char* title_item_label(const std::array<SaveSlot, kSaveSlotCount>& slots, int index) {
    const bool has_save = find_continue_slot(slots, -1) >= 0;
    if (has_save) {
        static constexpr std::array<const char*, 4> kLabels = {"CONTINUE", "NEW GAME", "SETTINGS",
                                                               "QUIT"};
        return kLabels[static_cast<std::size_t>(std::clamp(index, 0, 3))];
    }
    static constexpr std::array<const char*, 3> kLabels = {"NEW GAME", "SETTINGS", "QUIT"};
    return kLabels[static_cast<std::size_t>(std::clamp(index, 0, 2))];
}

SDL_FRect title_row_rect(int count, int i) {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float start_y = count == 4 ? 302.0f : 326.0f;
    return SDL_FRect{cx - 210.0f, start_y + static_cast<float>(i) * 52.0f - 6.0f, 420.0f, 46.0f};
}

SDL_FRect slot_card_rect(int i) {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + 54.0f, py + 124.0f + static_cast<float>(i) * 112.0f, pw - 108.0f, 94.0f};
}

SDL_FRect slot_erase_rect(int i) {
    const SDL_FRect card = slot_card_rect(i);
    return SDL_FRect{card.x + card.w - 114.0f, card.y + 26.0f, 96.0f, 42.0f};
}

SDL_FRect slot_back_rect() {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + pw * 0.5f - 88.0f, py + ph - 76.0f, 176.0f, 44.0f};
}

SDL_FRect slot_confirm_rect() {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + pw * 0.5f - 186.0f, py + ph - 76.0f, 172.0f, 44.0f};
}

SDL_FRect slot_cancel_rect() {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + pw * 0.5f + 14.0f, py + ph - 76.0f, 172.0f, 44.0f};
}

SDL_FRect settings_row_rect(int i) {
    const float pw = 860.0f;
    const float ph = 568.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float ry = py + 114.0f + static_cast<float>(i) * 50.0f + (i >= 3 ? 10.0f : 0.0f) +
                     (i == 7 ? 14.0f : 0.0f);
    return SDL_FRect{px + 48.0f, ry - 4.0f, pw - 96.0f, 40.0f};
}

SDL_FRect settings_bar_rect(int i) {
    const float pw = 860.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float val_x = px + pw - 295.0f;
    const SDL_FRect row = settings_row_rect(i);
    return SDL_FRect{val_x - 36.0f, row.y, 180.0f, row.h};
}

SDL_FRect pause_row_rect(int i) {
    const float pw = 540.0f;
    const float ph = 442.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    return SDL_FRect{cx - 190.0f, py + 146.0f + static_cast<float>(i) * 50.0f - 4.0f, 380.0f,
                     44.0f};
}

void draw_title_backdrop(SDL_Renderer* renderer, const Atlas& atlas, float clock) {
    SDL_Texture* bg = atlas[kSheetTitleBackdrop];
    const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                         static_cast<float>(kLogicalHeight)};
    SDL_RenderTexture(renderer, bg, nullptr, &full);

    SDL_Texture* lights = atlas[kSheetLights];
    SDL_SetTextureBlendMode(lights, SDL_BLENDMODE_ADD);
    const float flick_l = 0.88f + 0.12f * std::sin(clock * 7.4f + 0.3f);
    const float flick_r = 0.88f + 0.12f * std::sin(clock * 6.9f + 2.1f);
    const float breath = 0.84f + 0.16f * std::sin(clock * 1.9f);

    const SDL_FRect warm_src{0.0f, 0.0f, 256.0f, 256.0f};
    SDL_SetTextureColorMod(lights, 255, 196, 118);

    SDL_SetTextureAlphaMod(lights, static_cast<Uint8>(92.0f * flick_l));
    const float rl = 230.0f * flick_l;
    const SDL_FRect lb{628.0f - rl, 740.0f - rl, rl * 2.0f, rl * 2.0f};
    SDL_RenderTexture(renderer, lights, &warm_src, &lb);

    SDL_SetTextureAlphaMod(lights, static_cast<Uint8>(92.0f * flick_r));
    const float rr = 230.0f * flick_r;
    const SDL_FRect rb{1292.0f - rr, 741.0f - rr, rr * 2.0f, rr * 2.0f};
    SDL_RenderTexture(renderer, lights, &warm_src, &rb);

    SDL_SetTextureColorMod(lights, 246, 214, 168);
    SDL_SetTextureAlphaMod(lights, static_cast<Uint8>(64.0f * breath));
    const float ra = 250.0f * breath;
    const SDL_FRect arch{960.0f - ra, 720.0f - ra, ra * 2.0f, ra * 2.0f};
    SDL_RenderTexture(renderer, lights, &warm_src, &arch);

    SDL_SetTextureAlphaMod(lights, 255);
    SDL_SetTextureColorMod(lights, 255, 255, 255);

    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(motes, 246, 214, 189);
    for (int i = 0; i < 18; ++i) {
        const float fi = static_cast<float>(i);
        const float phase =
            std::fmod(clock * (0.045f + 0.008f * static_cast<float>(i % 4)) + fi * 0.19f, 1.0f);
        const float mx =
            520.0f + std::fmod(fi * 173.0f, 880.0f) + std::sin(clock * 0.9f + fi * 1.7f) * 26.0f;
        const float my = 860.0f - phase * 760.0f;
        const float fade = std::sin(phase * 3.1415926f);
        const float sz = 10.0f + static_cast<float>(i % 3) * 4.0f;
        SDL_SetTextureAlphaMod(motes, static_cast<Uint8>(fade * 115.0f));
        const SDL_FRect msrc{0.0f, 0.0f, 64.0f, 64.0f};
        const SDL_FRect mdst{mx, my, sz, sz};
        SDL_RenderTexture(renderer, motes, &msrc, &mdst);
    }
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);
    draw_vignette(renderer);
}

void draw_splash_screen(SDL_Renderer* renderer, const Atlas& atlas, float splash_t,
                        bool splash_exiting, float splash_exit_t, float clock) {
    SDL_SetRenderDrawColor(renderer, 7, 10, 14, 255);
    SDL_RenderClear(renderer);

    float alpha = std::clamp(splash_t / kSplashFadeIn, 0.0f, 1.0f);
    if (splash_exiting) {
        alpha *= std::clamp(1.0f - splash_exit_t / kSplashFadeOut, 0.0f, 1.0f);
    }
    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);

    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float cy = static_cast<float>(kLogicalHeight) * 0.44f;

    SDL_Texture* lights = atlas[kSheetLights];
    SDL_SetTextureBlendMode(lights, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(lights, 246, 206, 148);
    const float pulse = 0.90f + 0.10f * std::sin(clock * 2.5f);
    SDL_SetTextureAlphaMod(lights, static_cast<Uint8>(static_cast<float>(ua) * 0.34f * pulse));
    const SDL_FRect lsrc{0.0f, 0.0f, 256.0f, 256.0f};
    const SDL_FRect ldst{cx - 260.0f, cy - 260.0f, 520.0f, 520.0f};
    SDL_RenderTexture(renderer, lights, &lsrc, &ldst);
    SDL_SetTextureAlphaMod(lights, 255);
    SDL_SetTextureColorMod(lights, 255, 255, 255);

    SDL_Texture* emblem = atlas[kSheetSplashEmblem];
    SDL_SetTextureBlendMode(emblem, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(emblem, ua);
    const float sz = 310.0f;
    const SDL_FRect edst{cx - sz * 0.5f, cy - sz * 0.5f, sz, sz};
    SDL_RenderTexture(renderer, emblem, nullptr, &edst);
    SDL_SetTextureAlphaMod(emblem, 255);

    draw_rule(renderer, cx, cy + 195.0f, 180.0f, 212, 182, 138,
              static_cast<Uint8>(static_cast<float>(ua) * 0.7f));
    draw_serif_centered(renderer, atlas, cx, cy + 216.0f,
                        "FORGET YOUR ARROWS, IDIOT. LEARN OR ROT.", 0.54f, 224, 202, 174, ua, 4.0f);
    const float prompt_pulse = 0.62f + 0.38f * std::sin(clock * 2.8f);
    draw_serif_centered(renderer, atlas, cx, static_cast<float>(kLogicalHeight) - 72.0f,
                        "Press any key", 0.46f, 178, 186, 196,
                        static_cast<Uint8>(static_cast<float>(ua) * 0.85f * prompt_pulse), 2.0f);
}

void draw_title_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       const std::array<SaveSlot, kSaveSlotCount>& slots, float clock) {
    draw_title_backdrop(renderer, atlas, clock);

    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    SDL_Texture* logo = atlas[kSheetTitleLogo];
    SDL_SetTextureBlendMode(logo, SDL_BLENDMODE_BLEND);
    const float logo_h = 196.0f;
    const float logo_w = logo_h * (729.0f / 240.0f);
    const SDL_FRect logo_dst{cx - logo_w * 0.5f, 64.0f, logo_w, logo_h};
    SDL_RenderTexture(renderer, logo, nullptr, &logo_dst);

    draw_rule(renderer, cx, 274.0f, 210.0f, 206, 176, 134, 170);

    const int count = title_item_count(slots);
    const float start_y = count == 4 ? 302.0f : 326.0f;
    for (int i = 0; i < count; ++i) {
        draw_menu_row(renderer, atlas, cx, start_y + static_cast<float>(i) * 52.0f,
                      title_item_label(slots, i), i == menu.title_sel, clock, 0.74f);
    }

    draw_serif(renderer, atlas, static_cast<float>(kLogicalWidth) - 88.0f,
               static_cast<float>(kLogicalHeight) - 52.0f, "v0.1", 0.42f, 168, 174, 184, 195, 1.0f);
}

void draw_slots_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       const std::array<SaveSlot, kSaveSlotCount>& slots, float mouse_x,
                       float mouse_y, float clock) {
    draw_title_backdrop(renderer, atlas, clock);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 8, 12, 178);
    const SDL_FRect veil{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                         static_cast<float>(kLogicalHeight)};
    SDL_RenderFillRect(renderer, &veil);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    draw_serif_centered(renderer, atlas, cx, py + 34.0f, "SAVED GAMES", 0.86f, 246, 214, 189, 255,
                        5.0f);
    draw_rule(renderer, cx, py + 94.0f, 260.0f, 206, 176, 134, 180);

    for (int i = 0; i < kSaveSlotCount; ++i) {
        const SaveSlot& slot = slots[static_cast<std::size_t>(i)];
        const bool sel = i == menu.slot_sel;
        const SDL_FRect card = slot_card_rect(i);
        const float ry = card.y;

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        if (sel) {
            SDL_SetRenderDrawColor(renderer, 32, 38, 46, 225);
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 224, 192, 146, 220);
            SDL_RenderRect(renderer, &card);
            draw_diamond(renderer, card.x + 22.0f, ry + 47.0f, 5.0f, 246, 214, 189, 240);
        } else {
            SDL_SetRenderDrawColor(renderer, 16, 21, 28, 200);
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 62, 74, 88, 160);
            SDL_RenderRect(renderer, &card);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        char heading[32]{};
        SDL_snprintf(heading, sizeof(heading), "SAVE %d", i + 1);
        draw_serif(renderer, atlas, card.x + 44.0f, ry + 16.0f, heading, 0.66f,
                   sel ? static_cast<Uint8>(246) : static_cast<Uint8>(176),
                   sel ? static_cast<Uint8>(214) : static_cast<Uint8>(184),
                   sel ? static_cast<Uint8>(189) : static_cast<Uint8>(194), 255, 2.5f);

        if (slot.occupied) {
            char sub[64]{};
            SDL_snprintf(sub, sizeof(sub), "Floor %02d  -  The Waking Floor", slot.floor_num);
            draw_serif(renderer, atlas, card.x + 44.0f, ry + 54.0f, sub, 0.48f, 168, 178, 188, 225,
                       1.0f);
            char stats[64]{};
            SDL_snprintf(stats, sizeof(stats), "Tasks %d/%d  |  Coins %d", slot.cleared(),
                         kTaskCount, slot.coins);
            const SDL_FRect erase_btn = slot_erase_rect(i);
            const float sw = serif_width(atlas, stats, 0.44f, 1.0f);
            draw_serif(renderer, atlas, erase_btn.x - sw - 20.0f, ry + 34.0f, stats, 0.44f, 226,
                       198, 162, 235, 1.0f);
            draw_action_button(renderer, atlas, erase_btn, "ERASE",
                               point_in_rect(mouse_x, mouse_y, erase_btn), true);
        } else {
            draw_serif(renderer, atlas, card.x + 44.0f, ry + 54.0f, "Empty  -  Begin Floor 01",
                       0.48f, 118, 128, 140, 210, 1.0f);
        }
    }

    if (menu.confirm_delete) {
        char warn[64]{};
        SDL_snprintf(warn, sizeof(warn), "Erase Save %d?", menu.slot_sel + 1);
        draw_serif_centered(renderer, atlas, cx, py + ph - 114.0f, warn, 0.52f, 228, 152, 152, 255,
                            1.5f);
        const SDL_FRect c_btn = slot_confirm_rect();
        const SDL_FRect x_btn = slot_cancel_rect();
        draw_action_button(renderer, atlas, c_btn, "CONFIRM",
                           point_in_rect(mouse_x, mouse_y, c_btn), true);
        draw_action_button(renderer, atlas, x_btn, "CANCEL", point_in_rect(mouse_x, mouse_y, x_btn),
                           false);
    } else {
        const SDL_FRect back_btn = slot_back_rect();
        draw_action_button(renderer, atlas, back_btn, "BACK",
                           point_in_rect(mouse_x, mouse_y, back_btn), false);
    }
}

void draw_settings_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                          const Settings& settings) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 8, 12, 182);
    const SDL_FRect veil{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                         static_cast<float>(kLogicalHeight)};
    SDL_RenderFillRect(renderer, &veil);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const float pw = 860.0f;
    const float ph = 568.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    draw_serif_centered(renderer, atlas, cx, py + 30.0f, "SETTINGS", 0.86f, 246, 214, 189, 255,
                        5.0f);
    draw_rule(renderer, cx, py + 88.0f, 260.0f, 206, 176, 134, 180);

    static constexpr std::array<const char*, 8> kRows = {
        "Master Volume", "SFX Volume", "Music Volume", "Fullscreen",
        "VSync",         "Key Hints",  "Auto-Save",    "Back"};
    const float left_x = px + 76.0f;
    const float val_x = px + pw - 295.0f;

    for (int i = 0; i < 8; ++i) {
        const bool sel = i == menu.settings_sel;
        const SDL_FRect hl = settings_row_rect(i);
        const float ry = hl.y + 4.0f;
        if (sel) {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 32, 39, 48, 210);
            SDL_RenderFillRect(renderer, &hl);
            draw_diamond(renderer, px + 60.0f, ry + 15.0f, 4.5f, 246, 214, 189, 245);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        }
        const Uint8 lr = sel ? 246 : 168;
        const Uint8 lg = sel ? 214 : 178;
        const Uint8 lb = sel ? 189 : 190;
        draw_serif(renderer, atlas, left_x, ry, kRows[static_cast<std::size_t>(i)], 0.58f, lr, lg,
                   lb, 255, 1.5f);

        if (i == 0 || i == 1 || i == 2) {
            const int pct = i == 0 ? settings.master_volume
                                   : (i == 1 ? settings.sfx_volume : settings.music_volume);
            draw_volume_bar(renderer, val_x - 36.0f, ry, pct, sel);
            char num[16]{};
            SDL_snprintf(num, sizeof(num), "%d%%", pct);
            draw_serif(renderer, atlas, val_x + 160.0f, ry, num, 0.54f, lr, lg, lb, 255, 1.0f);
        } else if (i >= 3 && i <= 6) {
            const bool on = i == 3 ? settings.fullscreen
                                   : (i == 4 ? settings.vsync
                                             : (i == 5 ? settings.key_hints : settings.auto_save));
            draw_serif(renderer, atlas, val_x + 74.0f, ry, on ? "On" : "Off", 0.58f,
                       on ? static_cast<Uint8>(246) : static_cast<Uint8>(136),
                       on ? static_cast<Uint8>(214) : static_cast<Uint8>(144),
                       on ? static_cast<Uint8>(189) : static_cast<Uint8>(156), 255, 1.5f);
        }
    }
}

void draw_pause_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       float clock) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 8, 12, 178);
    const SDL_FRect veil{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                         static_cast<float>(kLogicalHeight)};
    SDL_RenderFillRect(renderer, &veil);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const float pw = 540.0f;
    const float ph = 442.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    draw_serif_centered(renderer, atlas, cx, py + 34.0f, "PAUSED", 0.84f, 246, 214, 189, 255, 5.0f);
    draw_serif_centered(renderer, atlas, cx, py + 86.0f, "Floor 01  -  The Waking Floor", 0.46f,
                        152, 164, 176, 215, 1.5f);
    draw_rule(renderer, cx, py + 122.0f, 180.0f, 206, 176, 134, 175);

    static constexpr std::array<const char*, 5> kItems = {"RESUME", "RESTART FLOOR", "SETTINGS",
                                                          "SAVE & TITLE", "QUIT GAME"};
    for (int i = 0; i < 5; ++i) {
        const SDL_FRect row = pause_row_rect(i);
        draw_menu_row(renderer, atlas, cx, row.y + 4.0f, kItems[static_cast<std::size_t>(i)],
                      i == menu.pause_sel, clock, 0.66f);
    }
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
    for (int i = 0; i < 14; ++i) {
        const float fi = static_cast<float>(i);
        const float phase =
            std::fmod(clock * (0.04f + 0.007f * static_cast<float>(i % 3)) + fi * 0.21f, 1.0f);
        const float mx =
            220.0f + std::fmod(fi * 239.0f, 1480.0f) + std::sin(clock * 0.8f + fi * 1.5f) * 28.0f;
        const float my = 880.0f - phase * 760.0f;
        const float fade = std::sin(phase * 3.1415926f) * alpha;
        const float sz = 9.0f + static_cast<float>(i % 3) * 4.0f;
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
    for (int i = 0; i < kIntroSlideCount; ++i) {
        const float px = cx + (static_cast<float>(i) - 1.5f) * 28.0f;
        if (i == slide) {
            draw_diamond(renderer, px, 1024.0f, 5.0f, 246, 214, 189, ua);
        } else if (i < slide) {
            draw_diamond(renderer, px, 1024.0f, 3.0f, 186, 158, 122,
                         static_cast<Uint8>(alpha * 185.0f));
        } else {
            draw_diamond(renderer, px, 1024.0f, 3.0f, 78, 88, 102,
                         static_cast<Uint8>(alpha * 155.0f));
        }
    }
}

void apply_settings(SDL_Window* window, SDL_Renderer* renderer, Audio& audio,
                    const Settings& settings) {
    SDL_SetWindowFullscreen(window, settings.fullscreen);
    SDL_SetRenderVSync(renderer, settings.vsync ? 1 : 0);
    audio.set_volume(settings.master_volume, settings.sfx_volume);
}

void start_or_load_slot(int idx, const Floor& floor, const std::filesystem::path& save_dir,
                        std::array<SaveSlot, kSaveSlotCount>& slots, Settings& settings, Hero& hero,
                        std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                        MenuState& menu) {
    menu.active_slot = idx;
    settings.last_slot = idx;
    save_settings(save_dir, settings);
    parser = vim::Parser(kAbilityBase);
    progress = Progress{};
    hero.spawn(floor);
    thralls = spawn_thralls(floor);
    menu.wrong_key_flash = 0.0f;
    menu.step_learned_t = 0.0f;

    const SaveSlot& slot = slots[static_cast<std::size_t>(idx)];
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.cmd_msg.clear();
    menu.cmd_msg_t = 0.0f;
    if (slot.occupied) {
        progress.presses = slot.presses;
        progress.falls = slot.falls;
        progress.lives = std::clamp(slot.lives, 1, kMaxLives);
        progress.coins = slot.coins;
        progress.coin_mask = slot.coin_mask;
        progress.step_mask = slot.step_mask;
        progress.finished = slot.finished;
        progress.dirty = false;
        for (int i = 0; i < kTaskCount; ++i) {
            progress.done[static_cast<std::size_t>(i)] =
                (slot.done_mask & (1U << static_cast<unsigned>(i))) != 0U;
        }
        if (floor.inside(slot.hero_x, slot.hero_y) &&
            floor.is_walkable(slot.hero_x, slot.hero_y, false)) {
            hero.tile_x = slot.hero_x;
            hero.tile_y = slot.hero_y;
            hero.from_x = slot.hero_x;
            hero.from_y = slot.hero_y;
        }
        menu.floor_card_t = kFloorCardDuration;
        menu.screen = Screen::Playing;
    } else {
        write_slot(save_dir, idx, hero, progress, slots);
        progress.dirty = false;
        menu.intro_slide = 0;
        menu.intro_t = 0.0f;
        menu.intro_exiting = false;
        menu.intro_exit_t = 0.0f;
        menu.floor_card_t = 0.0f;
        menu.screen = Screen::Intro;
    }
}

void activate_title_item(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Settings& settings,
                         Hero& hero, std::vector<Thrall>& thralls, Progress& progress,
                         vim::Parser& parser, MenuState& menu, bool& running) {
    const std::string_view chosen(title_item_label(slots, menu.title_sel));
    if (chosen == "CONTINUE") {
        const int idx = find_continue_slot(slots, settings.last_slot);
        if (idx >= 0) {
            start_or_load_slot(idx, floor, save_dir, slots, settings, hero, thralls, progress,
                               parser, menu);
        }
    } else if (chosen == "NEW GAME") {
        menu.confirm_delete = false;
        menu.screen = Screen::SaveSlots;
    } else if (chosen == "SETTINGS") {
        menu.settings_sel = 0;
        menu.settings_return = Screen::Title;
        menu.screen = Screen::Settings;
    } else if (chosen == "QUIT") {
        running = false;
    }
}

void restart_after_death(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                         std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                         MenuState& menu) {
    const std::uint8_t learned = progress.step_mask;
    progress = Progress{};
    progress.step_mask = learned;
    parser = vim::Parser(kAbilityBase);
    hero.spawn(floor);
    thralls = spawn_thralls(floor);
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.cmd_msg.clear();
    menu.cmd_msg_t = 0.0f;
    menu.gameover_sel = 0;
    menu.floor_card_t = kFloorCardDuration;
    if (menu.active_slot >= 0) {
        write_slot(save_dir, menu.active_slot, hero, progress, slots);
    }
}

void activate_pause_item(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                         std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                         MenuState& menu, bool& running) {
    if (menu.pause_sel == 0) {
        menu.screen = Screen::Playing;
    } else if (menu.pause_sel == 1) {
        progress = Progress{};
        parser = vim::Parser(kAbilityBase);
        hero.spawn(floor);
        thralls = spawn_thralls(floor);
        if (menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        menu.floor_card_t = kFloorCardDuration;
        menu.screen = Screen::Playing;
    } else if (menu.pause_sel == 2) {
        menu.settings_sel = 0;
        menu.settings_return = Screen::Pause;
        menu.screen = Screen::Settings;
    } else if (menu.pause_sel == 3) {
        if (menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        menu.title_sel = 0;
        menu.screen = Screen::Title;
    } else if (menu.pause_sel == 4) {
        if (menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        running = false;
    }
}

} // namespace uw
