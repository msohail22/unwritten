#pragma once

#include "core/config.hpp"
#include "sys/assets.hpp"

#include <SDL3/SDL.h>

#include <array>
#include <cstdio>
#include <string>

namespace uw {

enum Sheet : int {
    kSheetFloor,
    kSheetEdgeShadow,
    kSheetWallTop,
    kSheetWallFace,
    kSheetWallBase,
    kSheetWallRim,
    kSheetSideWalls,
    kSheetSideTorchL,
    kSheetSideTorchR,
    kSheetBrokenTop,
    kSheetCutaway,
    kSheetRuinRubble,
    kSheetPilasters,
    kSheetGlowArch,
    kSheetGargoyle,
    kSheetWater,
    kSheetPit,
    kSheetStairs,
    kSheetInscription,
    kSheetPlateGate,
    kSheetArch,
    kSheetPillars,
    kSheetSarco,
    kSheetProps,
    kSheetTorch,
    kSheetBrazier,
    kSheetLights,
    kSheetDecals,
    kSheetScatter,
    kSheetMoss,
    kSheetOverlays,
    kSheetWalk,
    kSheetRun,
    kSheetIdle,
    kSheetHeroAttack,
    kSheetThrallWalk,
    kSheetThrallAttack,
    kSheetThrallDeath,
    kSheetPassageArch,
    kSheetInteriorWallEdges,
    kSheetSpellBox,
    kSheetMinimap,
    kSheetFont,
    kSheetTitleBackdrop,
    kSheetTitleLogo,
    kSheetSplashEmblem,
    kSheetSerifFont,
    kSheetIntro01,
    kSheetIntro02,
    kSheetIntro03,
    kSheetIntro04,
    kSheetCoinSpin,
    kSheetCoinPickup,
    kSheetHudIronSeals,
    kSheetCount
};

constexpr std::array<const char*, kSheetCount> kSheetFiles = {
    "assets/art/floor01/54_seamless_floor_flagstones.png",
    "assets/art/floor01/02_floor_edge_shadow.png",
    "assets/art/floor01/03_wall_top.png",
    "assets/art/floor01/04_wall_front_face.png",
    "assets/art/floor01/05_wall_face_base.png",
    "assets/art/floor01/06_wall_lit_rim.png",
    "assets/art/floor01/50_side_walls.png",
    "assets/art/floor01/50_side_torches_left.png",
    "assets/art/floor01/50_side_torches_right.png",
    "assets/art/floor01/51_broken_walls_top.png",
    "assets/art/floor01/51_cutaway_walls.png",
    "assets/art/floor01/51_ruin_rubble.png",
    "assets/art/floor01/52_wall_pilasters.png",
    "assets/art/floor01/53_glowing_rune_exit_arch.png",
    "assets/art/floor01/55_gargoyles_side.png",
    "assets/art/floor01/08_water.png",
    "assets/art/floor01/09_pit.png",
    "assets/art/floor01/25_stairs.png",
    "assets/art/floor01/10_inscription_slab.png",
    "assets/art/floor01/11_12_pressure_plate_and_gate.png",
    "assets/art/floor01/13_14_exit_arch_and_monolith.png",
    "assets/art/floor01/15_16_17_pillars.png",
    "assets/art/floor01/18_19_20_sarcophagus_grave_gargoyle.png",
    "assets/art/floor01/21_22_23_24_torch_brazier_alcove_rubble.png",
    "assets/art/floor01/21_wall_torch_animated.png",
    "assets/art/floor01/22_floor_brazier_animated.png",
    "assets/art/floor01/28_29_30_radial_lights.png",
    "assets/art/floor01/31_32_dust_motes_and_rune_decals.png",
    "assets/art/floor01/24_27_rubble_blocks_moss.png",
    "assets/art/floor01/27_moss_tufts.png",
    "assets/art/floor01/35_36_37_motion_overlays.png",
    "assets/art/floor01/33_nameless_walk_sheet.png",
    "assets/art/floor01/33_nameless_run_sheet.png",
    "assets/art/floor01/34_nameless_idle_sheet.png",
    "assets/art/combat/hero_attack_sheet.png",
    "assets/art/combat/thrall_walk_sheet.png",
    "assets/art/combat/thrall_attack_sheet.png",
    "assets/art/combat/thrall_death_sheet.png",
    "assets/art/floor01/56_passage_arch.png",
    "assets/art/floor01/57_interior_wall_edges.png",
    "assets/art/floor01/38_spell_box_frame.png",
    "assets/art/floor01/39_minimap_frame.png",
    "assets/art/floor01/41_bitmap_font_sheet.png",
    "assets/art/ui/title_backdrop.png",
    "assets/art/ui/title_logo.png",
    "assets/art/ui/splash_emblem.png",
    "assets/art/ui/serif_font.png",
    "assets/art/ui/intro_01.png",
    "assets/art/ui/intro_02.png",
    "assets/art/ui/intro_03.png",
    "assets/art/ui/intro_04.png",
    "assets/art/ui/coin_spin.png",
    "assets/art/ui/coin_pickup.png",
    "assets/art/ui/hud_iron_seals.png"};

constexpr int kSerifGlyphCount = 95;
constexpr int kSerifCols = 16;
constexpr float kSerifCellW = 48.0f;
constexpr float kSerifCellH = 64.0f;
struct Atlas {
    std::array<SDL_Texture*, kSheetCount> tex{};
    std::array<float, kSerifGlyphCount> serif_widths{};

    bool load(SDL_Renderer* renderer) {
        serif_widths.fill(22.0f);
        for (int sheet = 0; sheet < kSheetCount; ++sheet) {
            const std::string resolved = asset_path(kSheetFiles[static_cast<std::size_t>(sheet)]);
            SDL_Surface* surface = SDL_LoadPNG(resolved.c_str());
            if (surface == nullptr) {
                std::fprintf(stderr, "SDL_LoadPNG failed for %sheet: %sheet\n",
                             kSheetFiles[static_cast<std::size_t>(sheet)], SDL_GetError());
                return false;
            }
            tex[static_cast<std::size_t>(sheet)] = SDL_CreateTextureFromSurface(renderer, surface);
            SDL_DestroySurface(surface);
            if (tex[static_cast<std::size_t>(sheet)] == nullptr) {
                return false;
            }
            const SDL_ScaleMode mode =
                sheet >= kSheetTitleBackdrop ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST;
            SDL_SetTextureScaleMode(tex[static_cast<std::size_t>(sheet)], mode);
        }
        std::size_t wsize = 0;
        const std::string wpath = asset_path("assets/art/ui/serif_font_widths.txt");
        void* wraw = SDL_LoadFile(wpath.c_str(), &wsize);
        if (wraw != nullptr) {
            const std::string wtxt(static_cast<const char*>(wraw), wsize);
            SDL_free(wraw);
            std::size_t pos = 0;
            for (int glyph = 0; glyph < kSerifGlyphCount && pos < wtxt.size(); ++glyph) {
                while (pos < wtxt.size() &&
                       (wtxt[pos] == ' ' || wtxt[pos] == '\n' || wtxt[pos] == '\r')) {
                    ++pos;
                }
                if (pos >= wtxt.size()) {
                    break;
                }
                int val = 0;
                while (pos < wtxt.size() && wtxt[pos] >= '0' && wtxt[pos] <= '9') {
                    val = val * 10 + (wtxt[pos] - '0');
                    ++pos;
                }
                if (val > 0) {
                    serif_widths[static_cast<std::size_t>(glyph)] = static_cast<float>(val);
                }
            }
        }
        return true;
    }

    void destroy() {
        for (SDL_Texture* texture : tex) {
            if (texture != nullptr) {
                SDL_DestroyTexture(texture);
            }
        }
    }

    SDL_Texture* operator[](Sheet sheet) const { return tex[static_cast<std::size_t>(sheet)]; }
};

void shade(SDL_Texture* tex, float light, float warm);

void blit(SDL_Renderer* renderer, SDL_Texture* tex, int cell, float cw, float ch,
          const SDL_FRect& dst, SDL_FlipMode flip = SDL_FLIP_NONE);

} // namespace uw
