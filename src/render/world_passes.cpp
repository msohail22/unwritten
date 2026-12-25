#include "render/world_internal.hpp"

#include "render/camera.hpp"
#include "render/terrain.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace uw {

void draw_floor_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                     const Progress& progress, const Lighting& light, float cam_x, float oy,
                     float time) {
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 2);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 2);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 2);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 2);
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const Tile kind = floor.at(x, y);
            const bool cutaway_floor = y == floor.rows - 1 && x > 0 && x < floor.cols - 1;
            if (kind == Tile::Wall && !cutaway_floor) {
                continue;
            }
            const SDL_FRect dst = tile_rect(x, y, cam_x, oy);
            const float tile_light =
                cutaway_floor ? light.at(floor, x, y - 1) * 0.68f : light.at(floor, x, y);
            const float tile_warmth =
                cutaway_floor ? light.warm_at(floor, x, y - 1) * 0.55f : light.warm_at(floor, x, y);

            if (kind == Tile::Void) {
                SDL_Texture* ground = atlas[kSheetFloor];
                shade(ground, tile_light, tile_warmth);
                blit(renderer, ground, 0, kTileW, kTileH, dst);
                SDL_Texture* tex = atlas[kSheetPit];
                const bool void_n = floor.at(x, y - 1) == Tile::Void;
                const bool void_s = floor.at(x, y + 1) == Tile::Void;
                const bool void_w = floor.at(x - 1, y) == Tile::Void;
                const bool void_e = floor.at(x + 1, y) == Tile::Void;
                const int row = !void_n ? 0 : (!void_s ? 2 : 1);
                const int col = !void_w ? 0 : (!void_e ? 2 : 1);
                shade(tex, tile_light, tile_warmth);
                blit(renderer, tex, row * 3 + col, kTileW, kTileH, dst);
                continue;
            }

            if (kind == Tile::Water) {
                SDL_Texture* ground = atlas[kSheetFloor];
                shade(ground, tile_light, tile_warmth);
                blit(renderer, ground, 0, kTileW, kTileH, dst);
                SDL_Texture* tex = atlas[kSheetWater];
                const bool water_n = floor.at(x, y - 1) == Tile::Water;
                const bool water_s = floor.at(x, y + 1) == Tile::Water;
                const bool water_w = floor.at(x - 1, y) == Tile::Water;
                const bool water_e = floor.at(x + 1, y) == Tile::Water;
                const int row = !water_n ? 0 : (!water_s ? 2 : 1);
                const int col = !water_w ? 0 : (!water_e ? 2 : 1);
                shade(tex, std::max(tile_light * 1.04f, 0.56f), tile_warmth * 0.22f);
                blit(renderer, tex, row * 3 + col, kTileW, kTileH, dst);
                const float phase = std::sin(time * 2.1f + static_cast<float>(x) * 1.7f +
                                             static_cast<float>(y) * 1.3f);
                const float drift = std::cos(time * 1.3f + static_cast<float>(y) * 2.0f) * 6.0f;
                const float gx0 = dst.x + (water_w ? 8.0f : 22.0f) + drift;
                const float gy0 = dst.y + (water_n ? 14.0f : 28.0f);
                const float gw = water_e ? 24.0f : 14.0f;
                if (phase > 0.1f) {
                    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                    const Uint8 sa = static_cast<Uint8>((phase - 0.1f) * 48.0f);
                    if (g_greyscale) {
                        SDL_SetRenderDrawColor(renderer, 220, 220, 220, sa);
                    } else {
                        SDL_SetRenderDrawColor(renderer, 165, 232, 245, sa);
                    }
                    const SDL_FRect glint{gx0, gy0, gw, 2.0f};
                    SDL_RenderFillRect(renderer, &glint);
                    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
                }
                continue;
            }

            SDL_Texture* ground = atlas[kSheetFloor];
            shade(ground, tile_light, tile_warmth);
            const bool near_wall =
                floor.at(x, y - 1) == Tile::Wall || floor.at(x, y + 1) == Tile::Wall ||
                floor.at(x - 1, y) == Tile::Wall || floor.at(x + 1, y) == Tile::Wall;
            const bool near_water =
                floor.at(x - 1, y) == Tile::Water || floor.at(x + 1, y) == Tile::Water;
            const int hash = tile_hash(x, y, 20);
            int gcell = 0;
            if ((near_wall || near_water) && hash < 5) {
                gcell = 3;
            } else if (hash < 7) {
                gcell = 0;
            } else if (hash < 11) {
                gcell = 1;
            } else if (hash < 15) {
                gcell = 2;
            } else if (hash < 17) {
                gcell = 4;
            } else if (hash < 19) {
                gcell = 6;
            } else {
                gcell = near_wall ? 6 : 5;
            }
            if ((y == 9 && (x == 13 || x == 14 || x == 15)) || (y == 14 && (x == 13 || x == 15))) {
                gcell = 7;
            }
            blit(renderer, ground, gcell, kTileW, kTileH, dst);

            if (is_stair_tile(kind)) {
                SDL_Texture* st = atlas[kSheetStairs];
                const bool cracked = kind == Tile::StairsBroken || tile_hash(x, y, 5) == 0;
                const SDL_FRect ssrc{cracked ? 384.0f : 128.0f, 12.0f, 128.0f, 108.0f};
                shade(st, tile_light, tile_warmth);
                SDL_RenderTexture(renderer, st, &ssrc, &dst);
            } else if (kind == Tile::Inscription) {
                SDL_Texture* tex = atlas[kSheetInscription];
                const int cell = 2 + (static_cast<int>(time * 2.2f) % 2);
                shade(tex, 1.18f, 0.30f);
                blit(renderer, tex, cell, kTileW, kTileH, dst);
            } else if (kind == Tile::Plate) {
                SDL_Texture* tex = atlas[kSheetPlateGate];
                shade(tex, std::max(tile_light, 0.66f), tile_warmth);
                blit(renderer, tex, progress.gate_timer > 0.0f ? 1 : 0, kTileW, kTileH, dst);
            }
            if (is_task_sigil(floor, progress, x, y)) {
                SDL_Texture* ov = atlas[kSheetOverlays];
                SDL_SetTextureBlendMode(ov, SDL_BLENDMODE_ADD);
                const float pulse = 0.62f + 0.38f * std::sin(time * 2.8f + static_cast<float>(x));
                if (g_greyscale) {
                    SDL_SetTextureColorMod(ov, 225, 225, 225);
                } else {
                    SDL_SetTextureColorMod(ov, 246, 214, 152);
                }
                SDL_SetTextureAlphaMod(ov, static_cast<Uint8>(145.0f * pulse));
                blit(renderer, ov, 4, kTileW, kTileH, dst);
                SDL_SetTextureAlphaMod(ov, 255);
                SDL_SetTextureColorMod(ov, 255, 255, 255);
                SDL_SetTextureBlendMode(ov, SDL_BLENDMODE_BLEND);
            }
        }
    }

    SDL_Texture* edge = atlas[kSheetEdgeShadow];
    SDL_SetTextureBlendMode(edge, SDL_BLENDMODE_BLEND);
    const SDL_FRect edge_src{0.0f, 0.0f, kTileW, 24.0f};
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const Tile here = floor.at(x, y);
            if (here == Tile::Wall) {
                continue;
            }
            const bool stair = is_stair_tile(here);
            const SDL_FRect cell = tile_rect(x, y, cam_x, oy);
            shade(edge, 1.0f, 0.0f);
            if (floor.at(x, y - 1) == Tile::Wall) {
                const SDL_FRect dst{cell.x, cell.y, kTileW, 30.0f};
                SDL_RenderTexture(renderer, edge, &edge_src, &dst);
            }
            if (floor.at(x, y + 1) == Tile::Wall) {
                const SDL_FRect dst{cell.x, cell.y + kTileH - 18.0f, kTileW, 18.0f};
                SDL_RenderTextureRotated(renderer, edge, &edge_src, &dst, 0.0, nullptr,
                                         SDL_FLIP_VERTICAL);
            }
            if (!stair && floor.at(x - 1, y) == Tile::Wall) {
                const SDL_FRect dst{cell.x - 14.0f, cell.y + 14.0f, kTileH, 24.0f};
                SDL_RenderTextureRotated(renderer, edge, &edge_src, &dst, 90.0, nullptr,
                                         SDL_FLIP_NONE);
            }
            if (!stair && floor.at(x + 1, y) == Tile::Wall) {
                const SDL_FRect dst{cell.x + kTileW - 38.0f, cell.y + 14.0f, kTileH, 24.0f};
                SDL_RenderTextureRotated(renderer, edge, &edge_src, &dst, -90.0, nullptr,
                                         SDL_FLIP_NONE);
            }
        }
    }

    SDL_Texture* st = atlas[kSheetStairs];
    SDL_SetTextureBlendMode(st, SDL_BLENDMODE_BLEND);
    const int rail_min_y = std::max(0, min_y - 4);
    for (int y = rail_min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            if (!is_stair_tile(floor.at(x, y)) || is_stair_tile(floor.at(x, y - 1))) {
                continue;
            }
            int span_h = 1;
            while (y + span_h < floor.rows && is_stair_tile(floor.at(x, y + span_h))) {
                ++span_h;
            }
            const bool left_edge = !is_stair_tile(floor.at(x - 1, y));
            const bool right_edge = !is_stair_tile(floor.at(x + 1, y));
            if (!left_edge && !right_edge) {
                continue;
            }
            const SDL_FRect top_cell = tile_rect(x, y, cam_x, oy);
            const float cap = 6.0f + 4.0f * static_cast<float>(span_h - 1);
            const SDL_FRect rail_dst{top_cell.x, top_cell.y - cap, kTileW,
                                     kTileH * static_cast<float>(span_h) + cap};
            const float l_avg = 0.5f * (light.at(floor, x, y) + light.at(floor, x, y + span_h - 1));
            const float w_avg =
                0.5f * (light.warm_at(floor, x, y) + light.warm_at(floor, x, y + span_h - 1));
            shade(st, l_avg, w_avg);
            if (left_edge) {
                const SDL_FRect lsrc{0.0f, 0.0f, 128.0f, 120.0f};
                SDL_RenderTexture(renderer, st, &lsrc, &rail_dst);
            }
            if (right_edge) {
                const SDL_FRect rsrc{256.0f, 0.0f, 128.0f, 120.0f};
                SDL_RenderTexture(renderer, st, &rsrc, &rail_dst);
            }
        }
    }
}

void draw_decal_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                     const Lighting& light, float cam_x, float oy) {
    SDL_Texture* moss = atlas[kSheetMoss];
    SDL_Texture* rubble = atlas[kSheetScatter];
    SDL_SetTextureBlendMode(moss, SDL_BLENDMODE_BLEND);
    SDL_SetTextureBlendMode(rubble, SDL_BLENDMODE_BLEND);
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 2);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 2);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 2);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 2);
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            if (floor.at(x, y) != Tile::Ground || floor.prop_at(x, y) != Prop::None) {
                continue;
            }
            const bool near_wall =
                floor.at(x, y - 1) == Tile::Wall || floor.at(x, y + 1) == Tile::Wall ||
                floor.at(x - 1, y) == Tile::Wall || floor.at(x + 1, y) == Tile::Wall;
            const bool near_water =
                floor.at(x - 1, y) == Tile::Water || floor.at(x + 1, y) == Tile::Water;
            if (!near_wall && !near_water) {
                continue;
            }
            const int pick = tile_hash(x, y, 7);
            const float tile_light = light.at(floor, x, y);
            const float tile_warmth = light.warm_at(floor, x, y);
            const SDL_FlipMode flip =
                tile_hash(x + 3, y, 2) == 0 ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
            if (pick == 0 || (near_water && pick == 1)) {
                const SDL_FRect dst{static_cast<float>(x) * kTileW - cam_x + 11.0f,
                                    oy + static_cast<float>(y) * kTileH + 14.0f, 42.0f, 32.0f};
                shade(moss, tile_light * 0.90f, tile_warmth);
                SDL_SetTextureAlphaMod(moss, 200);
                blit(renderer, moss, tile_hash(x + 7, y + 3, 4), 42.0f, 32.0f, dst, flip);
            } else if (pick == 2 && near_wall) {
                const SDL_FRect dst{static_cast<float>(x) * kTileW - cam_x + 8.0f,
                                    oy + static_cast<float>(y) * kTileH + 10.0f, 48.0f, 36.0f};
                shade(rubble, tile_light * 0.88f, tile_warmth);
                SDL_SetTextureAlphaMod(rubble, 220);
                blit(renderer, rubble, tile_hash(x + 11, y + 5, 3), 48.0f, 36.0f, dst, flip);
            }
        }
    }
    SDL_SetTextureAlphaMod(moss, 255);
    SDL_SetTextureAlphaMod(rubble, 255);
}

void draw_overlay_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                       const Hero& hero, float cam_x, float oy, float time) {
    if (hero.dying) {
        return;
    }
    const float rx = hero.render_x();
    const float ry = hero.render_y();
    const int cx_tile = static_cast<int>(std::lround(rx));
    const int cy_tile = static_cast<int>(std::lround(ry));
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int dy = -3; dy <= 3; ++dy) {
        for (int dx = -4; dx <= 4; ++dx) {
            const int gx = cx_tile + dx;
            const int gy = cy_tile + dy;
            if (!floor.inside(gx, gy) || floor.at(gx, gy) == Tile::Wall) {
                continue;
            }
            const float fdx = static_cast<float>(gx) - rx;
            const float fdy = static_cast<float>(gy) - ry;
            const float dist = std::sqrt(fdx * fdx + fdy * fdy);
            if (dist > 3.2f) {
                continue;
            }
            const Uint8 a = static_cast<Uint8>(std::max(0.0f, (1.0f - dist / 3.4f) * 52.0f));
            if (g_greyscale) {
                SDL_SetRenderDrawColor(renderer, 210, 210, 210, a);
            } else {
                SDL_SetRenderDrawColor(renderer, 128, 214, 240, a);
            }
            const SDL_FRect r = tile_rect(gx, gy, cam_x, oy);
            SDL_RenderRect(renderer, &r);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    SDL_Texture* tex = atlas[kSheetOverlays];
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_ADD);
    const Uint8 ring_a = static_cast<Uint8>(145.0f + 35.0f * std::sin(time * 3.0f));
    if (g_greyscale) {
        SDL_SetTextureColorMod(tex, 235, 235, 235);
    } else {
        SDL_SetTextureColorMod(tex, 250, 224, 178);
    }
    SDL_SetTextureAlphaMod(tex, ring_a);
    const SDL_FRect hero_tile{std::round(rx * kTileW - cam_x), std::round(oy + ry * kTileH), kTileW,
                              kTileH};
    blit(renderer, tex, 4, kTileW, kTileH, hero_tile);
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(tex, 255);

    if (floor.at(cx_tile, cy_tile) == Tile::Water) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        const float cx = hero_tile.x + kTileW * 0.5f;
        const float cy = hero_tile.y + kTileH * kHeroFootAnchor;
        constexpr int kSegs = 24;
        std::array<SDL_FPoint, kSegs + 1> pts{};
        for (int ring = 0; ring < 2; ++ring) {
            const float phase = std::fmod(
                time * (hero.moving ? 1.8f : 0.85f) + static_cast<float>(ring) * 0.5f, 1.0f);
            const float r_x = 9.0f + phase * (hero.moving ? 20.0f : 14.0f);
            const float r_y = r_x * 0.44f;
            const Uint8 a = static_cast<Uint8>((1.0f - phase) * (hero.moving ? 165.0f : 115.0f));
            if (g_greyscale) {
                SDL_SetRenderDrawColor(renderer, 225, 225, 225, a);
            } else {
                SDL_SetRenderDrawColor(renderer, 165, 236, 248, a);
            }
            for (int seg = 0; seg <= kSegs; ++seg) {
                const float ang = static_cast<float>(seg) * 6.2831853f / static_cast<float>(kSegs);
                pts[static_cast<std::size_t>(seg)] =
                    SDL_FPoint{cx + std::cos(ang) * r_x, cy + std::sin(ang) * r_y};
            }
            SDL_RenderLines(renderer, pts.data(), static_cast<int>(pts.size()));
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}

} // namespace uw
