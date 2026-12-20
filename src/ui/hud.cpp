#include "ui/hud.hpp"

#include "render/text.hpp"
#include "sys/input.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace uw {

struct HudSprite {
    SDL_FRect src{};
    float core_cx = 0.0f;
    float core_cy = 0.0f;
};

constexpr HudSprite kHudSealIntact{{4.0f, 4.0f, 68.0f, 57.0f}, 33.9f, 29.1f};
constexpr HudSprite kHudSealCracked{{76.0f, 4.0f, 65.0f, 54.0f}, 32.1f, 27.0f};
constexpr HudSprite kHudSealShattered{{145.0f, 4.0f, 59.0f, 57.0f}, 29.5f, 28.6f};
constexpr HudSprite kHudChainCapLeft{{208.0f, 4.0f, 57.0f, 61.0f}, 28.3f, 30.4f};
constexpr HudSprite kHudChainCapRight{{269.0f, 4.0f, 57.0f, 61.0f}, 28.3f, 30.4f};
constexpr HudSprite kHudChainConnector{{4.0f, 69.0f, 59.0f, 21.0f}, 29.3f, 10.5f};
constexpr HudSprite kHudCoinIdle{{67.0f, 69.0f, 43.0f, 44.0f}, 21.8f, 21.7f};
constexpr HudSprite kHudCoinGlint{{114.0f, 69.0f, 56.0f, 57.0f}, 28.2f, 28.5f};
constexpr HudSprite kHudFiligreeDivider{{174.0f, 69.0f, 302.0f, 38.0f}, 150.5f, 18.9f};

void draw_hud_sprite(SDL_Renderer* renderer, SDL_Texture* sheet, const HudSprite& sp, float cx,
                     float cy, float scale = 1.0f) {
    const SDL_FRect dst{std::round(cx - sp.core_cx * scale), std::round(cy - sp.core_cy * scale),
                        std::round(sp.src.w * scale), std::round(sp.src.h * scale)};
    SDL_RenderTexture(renderer, sheet, &sp.src, &dst);
}

void draw_ui(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
             const Progress& progress, const vim::Parser& parser, bool cmd_mode,
             const std::string& cmd_buf, const std::string& cmd_msg, float cmd_msg_t,
             bool cmd_msg_warn, float clock) {
    SDL_Texture* box = atlas[kSheetSpellBox];
    SDL_SetTextureBlendMode(box, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(box, 255, 255, 255);
    const SDL_FRect box_dst{(static_cast<float>(kLogicalWidth) - 420.0f) * 0.5f,
                            static_cast<float>(kLogicalHeight) - 68.0f, 420.0f, 60.0f};
    SDL_RenderTexture(renderer, box, nullptr, &box_dst);

    char pending[32]{};
    parser.format_pending(pending, sizeof(pending));
    char line[64]{};
    if (cmd_mode) {
        const bool blink = static_cast<int>(clock * 2.4f) % 2 == 0;
        SDL_snprintf(line, sizeof(line), ":%s%s", cmd_buf.c_str(), blink ? "|" : " ");
        draw_serif(renderer, atlas, box_dst.x + 36.0f, box_dst.y + 14.0f, line, 0.64f, 246, 214,
                   189, 255, 1.5f);
    } else if (cmd_msg_t > 0.0f && !cmd_msg.empty()) {
        const Uint8 r = cmd_msg_warn ? 236 : 246;
        const Uint8 g = cmd_msg_warn ? 142 : 214;
        const Uint8 b = cmd_msg_warn ? 142 : 189;
        draw_serif_centered(renderer, atlas, box_dst.x + box_dst.w * 0.5f, box_dst.y + 15.0f,
                            cmd_msg.c_str(), 0.58f, r, g, b, 255, 1.5f);
    } else if (parser.has_pending()) {
        SDL_snprintf(line, sizeof(line), "NORMAL  [ %s ]", pending);
        draw_text(renderer, atlas[kSheetFont], box_dst.x + (box_dst.w - text_width(line)) * 0.5f,
                  box_dst.y + 20.0f, line, 140, 210, 235, 255);
    } else {
        const char* mode_label = "NORMAL";
        draw_text(renderer, atlas[kSheetFont],
                  box_dst.x + (box_dst.w - text_width(mode_label)) * 0.5f, box_dst.y + 20.0f,
                  mode_label, 246, 214, 189, 255);
    }

    if (progress.gate_timer > 0.0f && !progress.finished) {
        const float bw = 240.0f;
        const float bx = (static_cast<float>(kLogicalWidth) - bw) * 0.5f;
        const float by = box_dst.y - 38.0f;
        const float frac = std::clamp(progress.gate_timer / kGateGraceSeconds, 0.0f, 1.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 10, 14, 20, 210);
        const SDL_FRect bg{bx, by, bw, 22.0f};
        SDL_RenderFillRect(renderer, &bg);
        SDL_SetRenderDrawColor(renderer, 236, 198, 128, 225);
        const SDL_FRect fill{bx + 2.0f, by + 2.0f, (bw - 4.0f) * frac, 18.0f};
        SDL_RenderFillRect(renderer, &fill);
        SDL_SetRenderDrawColor(renderer, 168, 148, 114, 215);
        SDL_RenderRect(renderer, &bg);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        char gtxt[32]{};
        SDL_snprintf(gtxt, sizeof(gtxt), "GATE OPEN  %.1fs", progress.gate_timer);
        draw_serif_centered(renderer, atlas, bx + bw * 0.5f, by - 26.0f, gtxt, 0.44f, 246, 214, 162,
                            245, 2.0f);
    } else if (progress.clear_flash > 0.0f && progress.last_task >= 2 &&
               progress.last_task <= kTaskCount && !progress.finished) {
        const float a = std::clamp(progress.clear_flash / 0.5f, 0.0f, 1.0f);
        char ttxt[64]{};
        SDL_snprintf(ttxt, sizeof(ttxt), "MARK %02d  -  %s", progress.last_task,
                     kTaskNames[static_cast<std::size_t>(progress.last_task - 1)]);
        draw_serif_centered(renderer, atlas, static_cast<float>(kLogicalWidth) * 0.5f,
                            box_dst.y - 36.0f, ttxt, 0.46f, 246, 214, 174,
                            static_cast<Uint8>(a * 235.0f), 2.0f);
    }

    if (g_minimap) {
        SDL_Texture* frame = atlas[kSheetMinimap];
        SDL_SetTextureBlendMode(frame, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(frame, 215);
        const SDL_FRect map_dst{static_cast<float>(kLogicalWidth) - 336.0f, 16.0f, 320.0f, 200.0f};
        SDL_RenderTexture(renderer, frame, nullptr, &map_dst);
        SDL_SetTextureAlphaMod(frame, 255);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        const float sx =
            std::clamp((map_dst.w - 28.0f) / static_cast<float>(floor.cols), 1.0f, 9.0f);
        const float sy =
            std::clamp((map_dst.h - 28.0f) / static_cast<float>(floor.rows), 1.0f, 9.0f);
        const float cell_sz = std::min(sx, sy);
        const float ox = map_dst.x + (map_dst.w - static_cast<float>(floor.cols) * cell_sz) * 0.5f;
        const float oy = map_dst.y + (map_dst.h - static_cast<float>(floor.rows) * cell_sz) * 0.5f;
        for (int y = 0; y < floor.rows; ++y) {
            for (int x = 0; x < floor.cols; ++x) {
                const Tile kind = floor.at(x, y);
                if (kind == Tile::Wall) {
                    continue;
                }
                const int mark = floor.marker_at(x, y);
                if (mark > 0 && !progress.done[static_cast<std::size_t>(mark - 1)]) {
                    SDL_SetRenderDrawColor(renderer, 232, 198, 120, 230);
                } else if (kind == Tile::Void) {
                    SDL_SetRenderDrawColor(renderer, 10, 12, 16, 220);
                } else if (kind == Tile::Water) {
                    SDL_SetRenderDrawColor(renderer, 46, 86, 120, 200);
                } else {
                    SDL_SetRenderDrawColor(renderer, 92, 100, 110, 160);
                }
                const SDL_FRect cell{ox + static_cast<float>(x) * cell_sz,
                                     oy + static_cast<float>(y) * cell_sz, std::max(1.2f, cell_sz),
                                     std::max(1.2f, cell_sz)};
                SDL_RenderFillRect(renderer, &cell);
            }
        }
        SDL_SetRenderDrawColor(renderer, 246, 214, 189, 255);
        const SDL_FRect me{ox + static_cast<float>(hero.tile_x) * cell_sz - 2.0f,
                           oy + static_cast<float>(hero.tile_y) * cell_sz - 2.0f,
                           std::max(4.0f, cell_sz + 3.0f), std::max(4.0f, cell_sz + 3.0f)};
        SDL_RenderFillRect(renderer, &me);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}

void draw_status_hud(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress) {
    SDL_Texture* sheet = atlas[kSheetHudIronSeals];
    SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND);

    constexpr float kLeftX = 24.0f;
    constexpr float kChainCy = 46.0f;
    constexpr float kSealStep = 80.0f;
    constexpr float kFirstSealCx = kLeftX + 76.0f;
    const float last_seal_cx = kFirstSealCx + static_cast<float>(kMaxLives - 1) * kSealStep;
    const float chain_cx = (kFirstSealCx + last_seal_cx) * 0.5f;

    for (int i = 0; i < kMaxLives - 1; ++i) {
        const float link_cx = kFirstSealCx + (static_cast<float>(i) + 0.5f) * kSealStep;
        draw_hud_sprite(renderer, sheet, kHudChainConnector, link_cx, kChainCy, 0.64f);
    }

    draw_hud_sprite(renderer, sheet, kHudChainCapLeft, kLeftX + kHudChainCapLeft.core_cx, kChainCy);
    draw_hud_sprite(renderer, sheet, kHudChainCapRight, last_seal_cx + 47.0f, kChainCy);

    for (int i = 0; i < kMaxLives; ++i) {
        const float sx = kFirstSealCx + static_cast<float>(i) * kSealStep;
        const bool intact = i < progress.lives;
        const bool cracking =
            !intact && progress.seal_crack_t > 0.0f && i == progress.seal_crack_idx;
        const HudSprite& sp =
            intact ? kHudSealIntact : (cracking ? kHudSealCracked : kHudSealShattered);
        draw_hud_sprite(renderer, sheet, sp, sx, kChainCy);
    }

    constexpr float kFiligreeCy = 93.0f;
    draw_hud_sprite(renderer, sheet, kHudFiligreeDivider, chain_cx, kFiligreeCy);

    const float filigree_left = chain_cx - kHudFiligreeDivider.core_cx;
    const float coin_cx = filigree_left + 26.0f;
    constexpr float kCoinCy = 128.0f;
    const HudSprite& coin_sp = progress.coin_glint_t > 0.0f ? kHudCoinGlint : kHudCoinIdle;
    draw_hud_sprite(renderer, sheet, coin_sp, coin_cx, kCoinCy);

    char ctxt[32]{};
    SDL_snprintf(ctxt, sizeof(ctxt), "x %d", progress.coins);
    const float tx = coin_cx + 30.0f;
    const float ty = kCoinCy - kGlyphSize * 0.5f;
    draw_text(renderer, atlas[kSheetFont], tx + 2.0f, ty + 2.0f, ctxt, 8, 10, 14, 215);
    draw_text(renderer, atlas[kSheetFont], tx, ty, ctxt, 246, 214, 189, 255);

    const float mark_cx = chain_cx + 22.0f;
    SDL_Texture* ov = atlas[kSheetOverlays];
    SDL_SetTextureBlendMode(ov, SDL_BLENDMODE_BLEND);
    if (progress.clear_flash > 0.0f) {
        SDL_SetTextureColorMod(ov, 255, 244, 200);
    } else {
        SDL_SetTextureColorMod(ov, 240, 214, 168);
    }
    const SDL_FRect mark_dst{std::round(mark_cx - 17.0f), std::round(kCoinCy - 14.5f), 34.0f,
                             29.0f};
    blit(renderer, ov, 4, kTileW, kTileH, mark_dst);
    SDL_SetTextureColorMod(ov, 255, 255, 255);

    char mtxt[32]{};
    SDL_snprintf(mtxt, sizeof(mtxt), "%d/%d", progress.cleared(), kTaskCount);
    const float mx = mark_cx + 26.0f;
    draw_text(renderer, atlas[kSheetFont], mx + 2.0f, ty + 2.0f, mtxt, 8, 10, 14, 215);
    draw_text(renderer, atlas[kSheetFont], mx, ty, mtxt, 246, 214, 189, 255);
}

SDL_FRect gameover_continue_rect() {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
    return SDL_FRect{cx - 208.0f, cy + 48.0f, 192.0f, 48.0f};
}

SDL_FRect gameover_menu_rect() {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
    return SDL_FRect{cx + 16.0f, cy + 48.0f, 192.0f, 48.0f};
}

void draw_damage_and_gameover(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                              const MenuState& menu, float mouse_x, float mouse_y) {
    if (progress.damage_flash > 0.0f) {
        const float a = std::clamp(progress.damage_flash / 0.65f, 0.0f, 1.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 152, 42, 48, static_cast<Uint8>(a * 115.0f));
        const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                             static_cast<float>(kLogicalHeight)};
        SDL_RenderFillRect(renderer, &full);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    if (progress.lives <= 0) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 6, 8, 12, 208);
        const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                             static_cast<float>(kLogicalHeight)};
        SDL_RenderFillRect(renderer, &full);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
        const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
        draw_modal_panel(renderer, cx - 300.0f, cy - 122.0f, 600.0f, 250.0f);
        draw_serif_centered(renderer, atlas, cx, cy - 84.0f, "OUT OF LIVES", 0.94f, 224, 118, 122,
                            255, 5.0f);
        draw_rule(renderer, cx, cy - 22.0f, 190.0f, 196, 116, 118, 190);
        draw_serif_centered(renderer, atlas, cx, cy - 2.0f, "The ruins claim another body.", 0.52f,
                            196, 184, 174, 235, 1.5f);

        const SDL_FRect cont = gameover_continue_rect();
        const SDL_FRect home = gameover_menu_rect();
        draw_action_button(renderer, atlas, cont, "CONTINUE",
                           menu.gameover_sel == 0 || point_in_rect(mouse_x, mouse_y, cont), false);
        draw_action_button(renderer, atlas, home, "MAIN MENU",
                           menu.gameover_sel == 1 || point_in_rect(mouse_x, mouse_y, home), true);
    } else if (progress.finished) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 6, 8, 12, 202);
        const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                             static_cast<float>(kLogicalHeight)};
        SDL_RenderFillRect(renderer, &full);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
        const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
        draw_modal_panel(renderer, cx - 320.0f, cy - 134.0f, 640.0f, 268.0f);
        draw_serif_centered(renderer, atlas, cx, cy - 104.0f, "FLOOR 01 CLEARED", 0.48f, 206, 178,
                            142, 235, 5.0f);
        draw_serif_centered(renderer, atlas, cx, cy - 70.0f, "THE WAKING FLOOR", 0.88f, 246, 214,
                            189, 255, 4.0f);
        draw_rule(renderer, cx, cy - 12.0f, 220.0f, 212, 182, 138, 195);
        char stats[96]{};
        SDL_snprintf(stats, sizeof(stats), "Presses %d    |    Coins %d    |    Seals %d/%d",
                     progress.presses, progress.coins, progress.lives, kMaxLives);
        draw_serif_centered(renderer, atlas, cx, cy + 6.0f, stats, 0.48f, 216, 198, 176, 240, 1.5f);

        const SDL_FRect cont = gameover_continue_rect();
        const SDL_FRect home = gameover_menu_rect();
        draw_action_button(renderer, atlas, cont, "REPLAY",
                           menu.gameover_sel == 0 || point_in_rect(mouse_x, mouse_y, cont), false);
        draw_action_button(renderer, atlas, home, "MAIN MENU",
                           menu.gameover_sel == 1 || point_in_rect(mouse_x, mouse_y, home), false);
    }
}

void draw_floor_card(SDL_Renderer* renderer, const Atlas& atlas, float timer) {
    if (timer <= 0.0f) {
        return;
    }
    const float elapsed = kFloorCardDuration - timer;
    float alpha = 1.0f;
    if (elapsed < 0.45f) {
        alpha = elapsed / 0.45f;
    } else if (timer < 0.65f) {
        alpha = timer / 0.65f;
    }
    const Uint8 ua = static_cast<Uint8>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f);
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 6, 9, 14, static_cast<Uint8>(static_cast<float>(ua) * 0.62f));
    const SDL_FRect band{cx - 320.0f, 118.0f, 640.0f, 128.0f};
    SDL_RenderFillRect(renderer, &band);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    draw_serif_centered(renderer, atlas, cx, 134.0f, "FLOOR 01", 0.48f, 206, 178, 142, ua, 6.0f);
    draw_serif_centered(renderer, atlas, cx, 164.0f, "THE WAKING FLOOR", 0.84f, 246, 214, 189, ua,
                        4.0f);
    draw_rule(renderer, cx, 224.0f, 190.0f, 212, 182, 138,
              static_cast<Uint8>(static_cast<float>(ua) * 0.8f));
}

void draw_hjkl_guide(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                     const MenuState& menu, float clock) {
    const bool learned = progress.step_learned();
    if (learned && menu.step_learned_t <= 0.0f) {
        return;
    }
    if (menu.floor_card_t > 0.55f) {
        return;
    }

    float alpha = 1.0f;
    if (menu.floor_card_t > 0.0f) {
        alpha = 1.0f - (menu.floor_card_t / 0.55f);
    }
    if (learned) {
        alpha = std::min(alpha, std::clamp(menu.step_learned_t / 0.8f, 0.0f, 1.0f));
    }
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    if (alpha <= 0.01f) {
        return;
    }

    const float pw = 700.0f;
    const float ph = 128.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = static_cast<float>(kLogicalHeight) - 210.0f;
    const float cx = px + pw * 0.5f;
    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);
    const float warn_pulse =
        menu.wrong_key_flash > 0.0f ? 0.5f + 0.5f * std::sin(clock * 14.0f) : 0.0f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 9, 13, 19, static_cast<Uint8>(228.0f * alpha));
    const SDL_FRect fill{px, py, pw, ph};
    SDL_RenderFillRect(renderer, &fill);

    const Uint8 br = static_cast<Uint8>(156.0f + 90.0f * warn_pulse);
    const Uint8 bg = static_cast<Uint8>(134.0f + 78.0f * warn_pulse);
    const Uint8 bb = static_cast<Uint8>(98.0f + 64.0f * warn_pulse);
    SDL_SetRenderDrawColor(renderer, br, bg, bb, static_cast<Uint8>(215.0f * alpha));
    SDL_RenderRect(renderer, &fill);
    draw_diamond(renderer, px + 6.0f, py + 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + pw - 6.0f, py + 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + 6.0f, py + ph - 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + pw - 6.0f, py + ph - 6.0f, 3.5f, 212, 182, 138, ua);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const char* header = "THE BLACK BRAND  -  STEP   (TRY ALL FOUR KEYS)";
    Uint8 hr = 226;
    Uint8 hg = 202;
    Uint8 hb = 172;
    if (learned) {
        header = "STEP LEARNED  -  THE BASTARD REMEMBERS";
        hr = 246;
        hg = 220;
        hb = 174;
    } else if (menu.wrong_key_flash > 0.0f) {
        header = "DROP THE ARROWS - USE THE BLACK BRAND KEYS BELOW";
        hr = 250;
        hg = 216;
        hb = 160;
    }
    draw_serif_centered(renderer, atlas, cx, py + 14.0f, header, 0.48f, hr, hg, hb, ua, 2.5f);

    static constexpr std::array<SDL_Scancode, 4> kCodes = {SDL_SCANCODE_H, SDL_SCANCODE_J,
                                                           SDL_SCANCODE_K, SDL_SCANCODE_L};
    static constexpr std::array<const char*, 4> kDirs = {"Left", "Down", "Up", "Right"};
    static constexpr std::array<const char*, 4> kArrows = {"<", "v", "^", ">"};

    const float card_w = 148.0f;
    const float card_h = 56.0f;
    const float gap = 14.0f;
    const float start_x = cx - (card_w * 4.0f + gap * 3.0f) * 0.5f;
    const float row_y = py + 54.0f;

    for (int i = 0; i < 4; ++i) {
        const bool done = (progress.step_mask & (1U << static_cast<unsigned>(i))) != 0U;
        const float x = start_x + static_cast<float>(i) * (card_w + gap);
        const SDL_FRect card{x, row_y, card_w, card_h};
        const SDL_FRect cap{x + 10.0f, row_y + 10.0f, 36.0f, 36.0f};

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        if (done) {
            SDL_SetRenderDrawColor(renderer, 54, 45, 32, static_cast<Uint8>(228.0f * alpha));
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 236, 200, 146, static_cast<Uint8>(235.0f * alpha));
            SDL_RenderRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 86, 68, 42, static_cast<Uint8>(240.0f * alpha));
            SDL_RenderFillRect(renderer, &cap);
            SDL_SetRenderDrawColor(renderer, 246, 214, 174, ua);
            SDL_RenderRect(renderer, &cap);
        } else {
            SDL_SetRenderDrawColor(renderer, 17, 23, 31, static_cast<Uint8>(218.0f * alpha));
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 74, 86, 102, static_cast<Uint8>(190.0f * alpha));
            SDL_RenderRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 26, 34, 45, static_cast<Uint8>(235.0f * alpha));
            SDL_RenderFillRect(renderer, &cap);
            SDL_SetRenderDrawColor(renderer, 166, 152, 132, static_cast<Uint8>(205.0f * alpha));
            SDL_RenderRect(renderer, &cap);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const char* kname = SDL_GetKeyName(
            SDL_GetKeyFromScancode(kCodes[static_cast<std::size_t>(i)], SDL_KMOD_NONE, false));
        draw_serif_centered(renderer, atlas, cap.x + cap.w * 0.5f, cap.y + 1.0f, kname, 0.62f,
                            done ? static_cast<Uint8>(252) : static_cast<Uint8>(232),
                            done ? static_cast<Uint8>(224) : static_cast<Uint8>(210),
                            done ? static_cast<Uint8>(182) : static_cast<Uint8>(186), ua, 0.0f);

        char lbl[24]{};
        SDL_snprintf(lbl, sizeof(lbl), "%s %s", kArrows[static_cast<std::size_t>(i)],
                     kDirs[static_cast<std::size_t>(i)]);
        draw_serif(renderer, atlas, x + 56.0f, row_y + 15.0f, lbl, 0.50f,
                   done ? static_cast<Uint8>(246) : static_cast<Uint8>(178),
                   done ? static_cast<Uint8>(214) : static_cast<Uint8>(188),
                   done ? static_cast<Uint8>(176) : static_cast<Uint8>(200), ua, 1.0f);

        if (done) {
            draw_diamond(renderer, x + card_w - 12.0f, row_y + 12.0f, 3.5f, 246, 214, 174, ua);
        }
    }
}

bool near_inscription(const Floor& floor, const Hero& hero) {
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (std::abs(dx) + std::abs(dy) <= 1 &&
                floor.at(hero.tile_x + dx, hero.tile_y + dy) == Tile::Inscription) {
                return true;
            }
        }
    }
    return false;
}

void draw_inscription_plaque(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                             const Hero& hero, const Progress& progress, const MenuState& menu) {
    if (!near_inscription(floor, hero)) {
        return;
    }
    if (!progress.step_learned() || menu.step_learned_t > 0.0f) {
        return;
    }
    const float pw = 680.0f;
    const float ph = 136.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = static_cast<float>(kLogicalHeight) - 216.0f;
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    draw_serif_centered(renderer, atlas, cx, py + 16.0f, "CARVED INSCRIPTION  -  STEP", 0.50f, 206,
                        178, 142, 245, 3.5f);
    draw_rule(renderer, cx, py + 50.0f, 210.0f, 206, 176, 134, 165);

    const char* kh = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_H, SDL_KMOD_NONE, false));
    const char* kj = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_J, SDL_KMOD_NONE, false));
    const char* kk = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_K, SDL_KMOD_NONE, false));
    const char* kl = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_L, SDL_KMOD_NONE, false));
    char keys[128]{};
    SDL_snprintf(keys, sizeof(keys), "%s  Left       %s  Down       %s  Up       %s  Right", kh, kj,
                 kk, kl);
    draw_serif_centered(renderer, atlas, cx, py + 62.0f, keys, 0.56f, 246, 214, 189, 255, 1.5f);
    draw_serif_centered(renderer, atlas, cx, py + 98.0f,
                        "Step one tile. The body moves only by the Black Brand.", 0.44f, 174, 184,
                        196, 225, 1.0f);
}

} // namespace uw
