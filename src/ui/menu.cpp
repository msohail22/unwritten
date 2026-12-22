#include "ui/menu_internal.hpp"

#include "render/text.hpp"
#include "render/world.hpp"
#include "sys/input.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace uw {

void draw_menu_row(SDL_Renderer* renderer, const Atlas& atlas, float cx, float y, const char* label,
                   bool selected, float clock, float scale) {
    if (selected) {
        const float pulse = 0.85f + 0.15f * std::sin(clock * 4.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        constexpr int kSteps = 20;
        const float half_w = 210.0f;
        const float seg = half_w / static_cast<float>(kSteps);
        for (int step = 0; step < kSteps; ++step) {
            const float fade = 1.0f - static_cast<float>(step) / static_cast<float>(kSteps);
            const Uint8 a = static_cast<Uint8>(38.0f * pulse * fade * fade);
            SDL_SetRenderDrawColor(renderer, 214, 178, 132, a);
            const SDL_FRect band{cx - static_cast<float>(step + 1) * seg, y - 4.0f, seg + 1.0f,
                                 44.0f};
            const SDL_FRect r{cx + static_cast<float>(step) * seg, y - 4.0f, seg + 1.0f, 44.0f};
            SDL_RenderFillRect(renderer, &band);
            SDL_RenderFillRect(renderer, &r);
        }
        const float width = serif_width(atlas, label, scale, 3.0f);
        draw_diamond(renderer, cx - width * 0.5f - 24.0f, y + 17.0f, 5.0f, 246, 214, 189,
                     static_cast<Uint8>(235.0f * pulse));
        draw_diamond(renderer, cx + width * 0.5f + 24.0f, y + 17.0f, 5.0f, 246, 214, 189,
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
    for (int cell = 0; cell < 10; ++cell) {
        const SDL_FRect seg{x + static_cast<float>(cell) * 18.0f, y + 6.0f, 13.0f, 18.0f};
        if (cell < filled) {
            SDL_SetRenderDrawColor(renderer, selected ? 246 : 196, selected ? 214 : 172,
                                   selected ? 189 : 144, 240);
        } else {
            SDL_SetRenderDrawColor(renderer, 42, 50, 62, 190);
        }
        SDL_RenderFillRect(renderer, &seg);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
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

SDL_FRect title_row_rect(int count, int row) {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float start_y = count == 4 ? 302.0f : 326.0f;
    return SDL_FRect{cx - 210.0f, start_y + static_cast<float>(row) * 52.0f - 6.0f, 420.0f, 46.0f};
}

SDL_FRect slot_card_rect(int slot) {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + 54.0f, py + 124.0f + static_cast<float>(slot) * 112.0f, pw - 108.0f,
                     94.0f};
}

SDL_FRect slot_erase_rect(int slot) {
    const SDL_FRect card = slot_card_rect(slot);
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

int settings_row_count(int tab) {
    if (tab == 1 || tab == 2) {
        return 4;
    }
    return 3;
}

SDL_FRect settings_tab_rect(int tab) {
    const float pw = 920.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float margin = 54.0f;
    const float gap = 12.0f;
    const float tab_w = (pw - margin * 2.0f - gap * static_cast<float>(kSettingsTabCount - 1)) /
                        static_cast<float>(kSettingsTabCount);
    return SDL_FRect{px + margin + static_cast<float>(tab) * (tab_w + gap), py + 100.0f, tab_w,
                     44.0f};
}

SDL_FRect settings_row_rect(int tab, int row) {
    const float pw = 920.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const int last_row = settings_row_count(tab) - 1;
    const float ry =
        row == last_row ? (py + ph - 106.0f) : (py + 178.0f + static_cast<float>(row) * 58.0f);
    return SDL_FRect{px + 54.0f, ry - 4.0f, pw - 108.0f, 44.0f};
}

SDL_FRect settings_bar_rect(int tab, int row_index) {
    const float pw = 920.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float val_x = px + pw - 310.0f;
    const SDL_FRect row = settings_row_rect(tab, row_index);
    return SDL_FRect{val_x - 36.0f, row.y, 180.0f, row.h};
}

SDL_FRect pause_row_rect(int row) {
    const float pw = 540.0f;
    const float ph = 442.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    return SDL_FRect{cx - 190.0f, py + 146.0f + static_cast<float>(row) * 50.0f - 4.0f, 380.0f,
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
    for (int mote = 0; mote < 18; ++mote) {
        const float fi = static_cast<float>(mote);
        const float phase =
            std::fmod(clock * (0.045f + 0.008f * static_cast<float>(mote % 4)) + fi * 0.19f, 1.0f);
        const float mx =
            520.0f + std::fmod(fi * 173.0f, 880.0f) + std::sin(clock * 0.9f + fi * 1.7f) * 26.0f;
        const float my = 860.0f - phase * 760.0f;
        const float fade = std::sin(phase * 3.1415926f);
        const float sz = 10.0f + static_cast<float>(mote % 3) * 4.0f;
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
    for (int row = 0; row < count; ++row) {
        draw_menu_row(renderer, atlas, cx, start_y + static_cast<float>(row) * 52.0f,
                      title_item_label(slots, row), row == menu.title_sel, clock, 0.74f);
    }

    draw_serif(renderer, atlas, static_cast<float>(kLogicalWidth) - 88.0f,
               static_cast<float>(kLogicalHeight) - 52.0f, "v0.1", 0.42f, 168, 174, 184, 195, 1.0f);
}

} // namespace uw
