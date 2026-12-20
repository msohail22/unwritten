#include "ui/menu_internal.hpp"

#include "render/text.hpp"
#include "render/world.hpp"
#include "sys/input.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace uw {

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

    for (int slot_index = 0; slot_index < kSaveSlotCount; ++slot_index) {
        const SaveSlot& slot = slots[static_cast<std::size_t>(slot_index)];
        const bool sel = slot_index == menu.slot_sel;
        const SDL_FRect card = slot_card_rect(slot_index);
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
        SDL_snprintf(heading, sizeof(heading), "SAVE %d", slot_index + 1);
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
            const SDL_FRect erase_btn = slot_erase_rect(slot_index);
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

    for (int row = 0; row < 8; ++row) {
        const bool sel = row == menu.settings_sel;
        const SDL_FRect hl = settings_row_rect(row);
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
        draw_serif(renderer, atlas, left_x, ry, kRows[static_cast<std::size_t>(row)], 0.58f, lr, lg,
                   lb, 255, 1.5f);

        if (row == 0 || row == 1 || row == 2) {
            const int pct = row == 0 ? settings.master_volume
                                     : (row == 1 ? settings.sfx_volume : settings.music_volume);
            draw_volume_bar(renderer, val_x - 36.0f, ry, pct, sel);
            char num[16]{};
            SDL_snprintf(num, sizeof(num), "%d%%", pct);
            draw_serif(renderer, atlas, val_x + 160.0f, ry, num, 0.54f, lr, lg, lb, 255, 1.0f);
        } else if (row >= 3 && row <= 6) {
            const bool on = row == 3
                                ? settings.fullscreen
                                : (row == 4 ? settings.vsync
                                            : (row == 5 ? settings.key_hints : settings.auto_save));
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
    for (int row_index = 0; row_index < 5; ++row_index) {
        const SDL_FRect row = pause_row_rect(row_index);
        draw_menu_row(renderer, atlas, cx, row.y + 4.0f,
                      kItems[static_cast<std::size_t>(row_index)], row_index == menu.pause_sel,
                      clock, 0.66f);
    }
}

} // namespace uw
