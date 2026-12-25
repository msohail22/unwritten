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
    kSheetHeroDeath,
    kSheetHeroPitFall,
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
    kSheetHudSkullCrucible,
    kSheetHudSkullVfx,
    kSheetCount
};

constexpr std::array<const char*, kSheetCount> kSheetFiles = {
    "assets/art/floor01/tiles/floor_flagstones.png",
    "assets/art/floor01/tiles/floor_edge_shadow.png",
    "assets/art/floor01/tiles/wall_top.png",
    "assets/art/floor01/tiles/wall_front_face.png",
    "assets/art/floor01/tiles/wall_face_base.png",
    "assets/art/floor01/tiles/wall_lit_rim.png",
    "assets/art/floor01/tiles/side_walls.png",
    "assets/art/floor01/props/side_torches_left.png",
    "assets/art/floor01/props/side_torches_right.png",
    "assets/art/floor01/tiles/broken_walls_top.png",
    "assets/art/floor01/tiles/cutaway_walls.png",
    "assets/art/floor01/props/ruin_rubble.png",
    "assets/art/floor01/props/wall_pilasters.png",
    "assets/art/floor01/props/glowing_rune_exit_arch.png",
    "assets/art/floor01/props/gargoyles_side.png",
    "assets/art/floor01/tiles/water.png",
    "assets/art/floor01/tiles/pit.png",
    "assets/art/floor01/tiles/stairs.png",
    "assets/art/floor01/props/inscription_slab.png",
    "assets/art/floor01/props/pressure_plate_and_gate.png",
    "assets/art/floor01/props/exit_arch_and_monolith.png",
    "assets/art/floor01/props/pillars.png",
    "assets/art/floor01/props/sarcophagus_grave_gargoyle.png",
    "assets/art/floor01/props/wall_alcove_props.png",
    "assets/art/floor01/props/wall_torch.png",
    "assets/art/floor01/props/floor_brazier.png",
    "assets/art/common/fx/radial_lights.png",
    "assets/art/common/fx/dust_motes_and_runes.png",
    "assets/art/floor01/props/rubble_scatter.png",
    "assets/art/floor01/props/moss_tufts.png",
    "assets/art/common/fx/motion_overlays.png",
    "assets/art/common/hero/hero_walk.png",
    "assets/art/common/hero/hero_run.png",
    "assets/art/common/hero/hero_idle.png",
    "assets/art/common/hero/hero_attack.png",
    "assets/art/common/hero/hero_death.png",
    "assets/art/common/hero/hero_pit_fall.png",
    "assets/art/common/enemies/thrall_walk.png",
    "assets/art/common/enemies/thrall_attack.png",
    "assets/art/common/enemies/thrall_death.png",
    "assets/art/floor01/props/passage_arch.png",
    "assets/art/floor01/tiles/interior_wall_edges.png",
    "assets/art/common/ui/spell_box_frame.png",
    "assets/art/common/ui/minimap_frame.png",
    "assets/art/common/ui/bitmap_font.png",
    "assets/art/common/ui/title_backdrop.png",
    "assets/art/common/ui/title_logo.png",
    "assets/art/common/ui/splash_emblem.png",
    "assets/art/common/ui/serif_font.png",
    "assets/art/common/ui/intro_01.png",
    "assets/art/common/ui/intro_02.png",
    "assets/art/common/ui/intro_03.png",
    "assets/art/common/ui/intro_04.png",
    "assets/art/common/fx/coin_spin.png",
    "assets/art/common/fx/coin_pickup.png",
    "assets/art/common/ui/hud_iron_seals.png",
    "assets/art/common/ui/hud_skull_crucible.png",
    "assets/art/common/ui/hud_skull_vfx.png"};

constexpr int kSerifGlyphCount = 95;
constexpr int kSerifCols = 16;
constexpr float kSerifCellW = 48.0f;
constexpr float kSerifCellH = 64.0f;
struct Atlas {
    std::array<SDL_Texture*, kSheetCount> tex{};
    SDL_Texture* hero_death_mask = nullptr;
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
            if (sheet == kSheetHeroDeath) {
                SDL_Surface* mask = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
                if (mask != nullptr) {
                    auto* pixels = static_cast<Uint8*>(mask->pixels);
                    for (int row = 0; row < mask->h; ++row) {
                        Uint8* line = pixels + static_cast<std::ptrdiff_t>(row) *
                                                   static_cast<std::ptrdiff_t>(mask->pitch);
                        for (int col = 0; col < mask->w; ++col) {
                            if (line[col * 4 + 3] > 0) {
                                line[col * 4 + 0] = 255;
                                line[col * 4 + 1] = 255;
                                line[col * 4 + 2] = 255;
                            }
                        }
                    }
                    hero_death_mask = SDL_CreateTextureFromSurface(renderer, mask);
                    if (hero_death_mask != nullptr) {
                        SDL_SetTextureScaleMode(hero_death_mask, SDL_SCALEMODE_NEAREST);
                    }
                    SDL_DestroySurface(mask);
                }
            }
            SDL_DestroySurface(surface);
            if (tex[static_cast<std::size_t>(sheet)] == nullptr) {
                return false;
            }
            const SDL_ScaleMode mode = (sheet >= kSheetTitleBackdrop || sheet == kSheetLights)
                                           ? SDL_SCALEMODE_LINEAR
                                           : SDL_SCALEMODE_NEAREST;
            SDL_SetTextureScaleMode(tex[static_cast<std::size_t>(sheet)], mode);
        }
        std::size_t wsize = 0;
        const std::string wpath = asset_path("assets/art/common/ui/serif_font_widths.txt");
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
        if (hero_death_mask != nullptr) {
            SDL_DestroyTexture(hero_death_mask);
            hero_death_mask = nullptr;
        }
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
