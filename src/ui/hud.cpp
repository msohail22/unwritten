#include "ui/hud.hpp"

#include "core/hero_death.hpp"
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
             const Progress& progress, const vim::Parser& parser, ControlMode control_mode,
             bool cmd_mode, const std::string& cmd_buf, const std::string& cmd_msg, float cmd_msg_t,
             bool cmd_msg_warn, float clock) {
    const float hud_alpha = hero_death_hud_alpha(hero);
    if (hud_alpha <= 0.01f) {
        return;
    }
    const Uint8 ui_a = static_cast<Uint8>(hud_alpha * 255.0f);
    const SDL_FRect box_dst{(static_cast<float>(kLogicalWidth) - 420.0f) * 0.5f,
                            static_cast<float>(kLogicalHeight) - 68.0f, 420.0f, 60.0f};
    if (control_mode == ControlMode::Vim) {
        SDL_Texture* box = atlas[kSheetSpellBox];
        SDL_SetTextureBlendMode(box, SDL_BLENDMODE_BLEND);
        SDL_SetTextureColorMod(box, 255, 255, 255);
        SDL_SetTextureAlphaMod(box, ui_a);
        SDL_RenderTexture(renderer, box, nullptr, &box_dst);
        SDL_SetTextureAlphaMod(box, 255);

        char pending[32]{};
        parser.format_pending(pending, sizeof(pending));
        char line[64]{};
        if (cmd_mode) {
            const bool blink = static_cast<int>(clock * 2.4f) % 2 == 0;
            SDL_snprintf(line, sizeof(line), ":%s%s", cmd_buf.c_str(), blink ? "|" : " ");
            draw_serif(renderer, atlas, box_dst.x + 36.0f, box_dst.y + 14.0f, line, 0.64f, 246, 214,
                       189, ui_a, 1.5f);
        } else if (cmd_msg_t > 0.0f && !cmd_msg.empty()) {
            const Uint8 r = cmd_msg_warn ? 236 : 246;
            const Uint8 g = cmd_msg_warn ? 142 : 214;
            const Uint8 b = cmd_msg_warn ? 142 : 189;
            draw_serif_centered(renderer, atlas, box_dst.x + box_dst.w * 0.5f, box_dst.y + 15.0f,
                                cmd_msg.c_str(), 0.58f, r, g, b, ui_a, 1.5f);
        } else if (parser.has_pending()) {
            SDL_snprintf(line, sizeof(line), "NORMAL  [ %s ]", pending);
            draw_text(renderer, atlas[kSheetFont],
                      box_dst.x + (box_dst.w - text_width(line)) * 0.5f, box_dst.y + 20.0f, line,
                      140, 210, 235, ui_a);
        } else {
            const char* mode_label = "NORMAL";
            draw_text(renderer, atlas[kSheetFont],
                      box_dst.x + (box_dst.w - text_width(mode_label)) * 0.5f, box_dst.y + 20.0f,
                      mode_label, 246, 214, 189, ui_a);
        }
    } else if (cmd_msg_t > 0.0f && !cmd_msg.empty()) {
        const Uint8 r = cmd_msg_warn ? 236 : 246;
        const Uint8 g = cmd_msg_warn ? 142 : 214;
        const Uint8 b = cmd_msg_warn ? 142 : 189;
        draw_serif_centered(renderer, atlas, box_dst.x + box_dst.w * 0.5f, box_dst.y + 15.0f,
                            cmd_msg.c_str(), 0.58f, r, g, b, ui_a, 1.5f);
    }

    if (progress.gate_timer > 0.0f && !progress.finished) {
        const float bw = 240.0f;
        const float bx = (static_cast<float>(kLogicalWidth) - bw) * 0.5f;
        const float by = box_dst.y - 38.0f;
        const float frac = std::clamp(progress.gate_timer / kGateGraceSeconds, 0.0f, 1.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 10, 14, 20, static_cast<Uint8>(210.0f * hud_alpha));
        const SDL_FRect bg{bx, by, bw, 22.0f};
        SDL_RenderFillRect(renderer, &bg);
        SDL_SetRenderDrawColor(renderer, 236, 198, 128, static_cast<Uint8>(225.0f * hud_alpha));
        const SDL_FRect fill{bx + 2.0f, by + 2.0f, (bw - 4.0f) * frac, 18.0f};
        SDL_RenderFillRect(renderer, &fill);
        SDL_SetRenderDrawColor(renderer, 168, 148, 114, static_cast<Uint8>(215.0f * hud_alpha));
        SDL_RenderRect(renderer, &bg);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        char gtxt[32]{};
        SDL_snprintf(gtxt, sizeof(gtxt), "GATE OPEN  %.1fs", progress.gate_timer);
        draw_serif_centered(renderer, atlas, bx + bw * 0.5f, by - 26.0f, gtxt, 0.44f, 246, 214, 162,
                            static_cast<Uint8>(245.0f * hud_alpha), 2.0f);
    } else if (progress.clear_flash > 0.0f && progress.last_task >= 2 &&
               progress.last_task <= kTaskCount && !progress.finished) {
        const float a = std::clamp(progress.clear_flash / 0.5f, 0.0f, 1.0f) * hud_alpha;
        char ttxt[64]{};
        SDL_snprintf(ttxt, sizeof(ttxt), "MARK %02d  -  %s", progress.last_task,
                     kTaskNames[static_cast<std::size_t>(progress.last_task - 1)]);
        draw_serif_centered(renderer, atlas, static_cast<float>(kLogicalWidth) * 0.5f,
                            box_dst.y - 36.0f, ttxt, 0.46f, 246, 214, 174,
                            static_cast<Uint8>(a * 235.0f), 2.0f);
    }

    if (g_minimap && hud_alpha > 0.05f) {
        SDL_Texture* frame = atlas[kSheetMinimap];
        SDL_SetTextureBlendMode(frame, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(frame, static_cast<Uint8>(215.0f * hud_alpha));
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
                    SDL_SetRenderDrawColor(renderer, 232, 198, 120,
                                           static_cast<Uint8>(230.0f * hud_alpha));
                } else if (kind == Tile::Void) {
                    SDL_SetRenderDrawColor(renderer, 10, 12, 16,
                                           static_cast<Uint8>(220.0f * hud_alpha));
                } else if (kind == Tile::Water) {
                    SDL_SetRenderDrawColor(renderer, 46, 86, 120,
                                           static_cast<Uint8>(200.0f * hud_alpha));
                } else {
                    SDL_SetRenderDrawColor(renderer, 92, 100, 110,
                                           static_cast<Uint8>(160.0f * hud_alpha));
                }
                const SDL_FRect cell{ox + static_cast<float>(x) * cell_sz,
                                     oy + static_cast<float>(y) * cell_sz, std::max(1.2f, cell_sz),
                                     std::max(1.2f, cell_sz)};
                SDL_RenderFillRect(renderer, &cell);
            }
        }
        SDL_SetRenderDrawColor(renderer, 246, 214, 189, ui_a);
        const SDL_FRect me{ox + static_cast<float>(hero.tile_x) * cell_sz - 2.0f,
                           oy + static_cast<float>(hero.tile_y) * cell_sz - 2.0f,
                           std::max(4.0f, cell_sz + 3.0f), std::max(4.0f, cell_sz + 3.0f)};
        SDL_RenderFillRect(renderer, &me);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}

void draw_status_hud(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                     float clock, float hud_alpha) {
    if (hud_alpha <= 0.01f) {
        return;
    }
    const float clamped = std::clamp(hud_alpha, 0.0f, 1.0f);
    const Uint8 ua = static_cast<Uint8>(clamped * 255.0f);
    const Uint8 shadow_a = static_cast<Uint8>(clamped * 215.0f);
    SDL_Texture* sheet = atlas[kSheetHudIronSeals];
    SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(sheet, ua);

    const float last_seal_cx = kHudFirstSealCx + static_cast<float>(kMaxLives - 1) * kHudSealStep;
    const float chain_cx = (kHudFirstSealCx + last_seal_cx) * 0.5f;

    draw_hud_sprite(renderer, sheet, kHudChainConnector, kHudLeftBridgeX, kHudChainCy, 0.64f);
    for (int link = 0; link < kMaxLives - 1; ++link) {
        const float link_cx = kHudFirstSealCx + (static_cast<float>(link) + 0.5f) * kHudSealStep;
        draw_hud_sprite(renderer, sheet, kHudChainConnector, link_cx, kHudChainCy, 0.64f);
    }

    draw_hud_sprite(renderer, sheet, kHudChainCapRight, last_seal_cx + 47.0f, kHudChainCy);

    for (int seal = 0; seal < kMaxLives; ++seal) {
        const float sx = kHudFirstSealCx + static_cast<float>(seal) * kHudSealStep;
        const bool intact = seal < progress.lives;
        const bool cracking =
            !intact && progress.seal_crack_t > 0.0f && seal == progress.seal_crack_idx;
        const bool repairing = intact && progress.seal_repair_t > 0.0f &&
                               progress.seal_repair_t <= kSkullRepairDuration &&
                               seal == progress.seal_repair_idx;
        const HudSprite& sp =
            intact ? kHudSealIntact : (cracking ? kHudSealCracked : kHudSealShattered);
        if (cracking) {
            const float c_norm =
                std::clamp(progress.seal_crack_t / kSealCrackLethalDuration, 0.0f, 1.0f);
            const float jitter = std::sin(progress.seal_crack_t * 95.0f) * 3.5f * c_norm;
            const float pop_scale = 1.0f + 0.14f * c_norm;
            draw_hud_sprite(renderer, sheet, sp, sx + jitter, kHudChainCy, pop_scale);
        } else if (repairing) {
            const float r_norm =
                std::clamp(progress.seal_repair_t / kSkullRepairDuration, 0.0f, 1.0f);
            const float pop_scale = 1.0f + 0.16f * r_norm;
            draw_hud_sprite(renderer, sheet, sp, sx, kHudChainCy, pop_scale);
        } else {
            draw_hud_sprite(renderer, sheet, sp, sx, kHudChainCy);
        }
    }

    draw_hud_sprite(renderer, sheet, kHudFiligreeDivider, chain_cx, kHudFiligreeCy);

    const float filigree_left = chain_cx - kHudFiligreeDivider.core_cx;
    const float coin_cx = filigree_left + 26.0f;
    const HudSprite& coin_sp = progress.coin_glint_t > 0.0f ? kHudCoinGlint : kHudCoinIdle;
    draw_hud_sprite(renderer, sheet, coin_sp, coin_cx, kHudCoinCy);
    SDL_SetTextureAlphaMod(sheet, 255);

    draw_skull_heal_vfx(renderer, atlas, progress, clamped);
    draw_skull_crucible(renderer, atlas, progress, clock, clamped);

    char ctxt[32]{};
    SDL_snprintf(ctxt, sizeof(ctxt), "x %d", progress.coins);
    const float tx = coin_cx + 30.0f;
    const float ty = kHudCoinCy - kGlyphSize * 0.5f;
    draw_text(renderer, atlas[kSheetFont], tx + 2.0f, ty + 2.0f, ctxt, 8, 10, 14, shadow_a);
    draw_text(renderer, atlas[kSheetFont], tx, ty, ctxt, 246, 214, 189, ua);

    const float mark_cx = chain_cx + 22.0f;
    SDL_Texture* ov = atlas[kSheetOverlays];
    SDL_SetTextureBlendMode(ov, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(ov, ua);
    if (progress.clear_flash > 0.0f) {
        SDL_SetTextureColorMod(ov, 255, 244, 200);
    } else {
        SDL_SetTextureColorMod(ov, 240, 214, 168);
    }
    const SDL_FRect mark_dst{std::round(mark_cx - 17.0f), std::round(kHudCoinCy - 14.5f), 34.0f,
                             29.0f};
    blit(renderer, ov, 4, kTileW, kTileH, mark_dst);
    SDL_SetTextureAlphaMod(ov, 255);
    SDL_SetTextureColorMod(ov, 255, 255, 255);

    char mtxt[32]{};
    SDL_snprintf(mtxt, sizeof(mtxt), "%d/%d", progress.cleared(), kTaskCount);
    const float mx = mark_cx + 26.0f;
    draw_text(renderer, atlas[kSheetFont], mx + 2.0f, ty + 2.0f, mtxt, 8, 10, 14, shadow_a);
    draw_text(renderer, atlas[kSheetFont], mx, ty, mtxt, 246, 214, 189, ua);
}

} // namespace uw
