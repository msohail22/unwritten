#include "render/world.hpp"

#include "render/camera.hpp"
#include "render/terrain.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace uw {

int tile_hash(int x, int y, int n) {
    const int h = (x * 73856093) ^ (y * 19349663);
    return ((h % n) + n) % n;
}

void push_shadow(std::vector<Sprite>& out, const Atlas& atlas, float sort, float cx, float base,
                 float width, float strength) {
    out.push_back(Sprite{sort - 0.03f, atlas[kSheetLights], SDL_FRect{0.0f, 0.0f, 256.0f, 256.0f},
                         SDL_FRect{cx - width * 0.5f, base - width * 0.20f, width, width * 0.40f},
                         1.0f, 0.0f, SDL_FLIP_NONE, strength});
    const float cast_w = width * 1.15f;
    out.push_back(
        Sprite{sort - 0.04f, atlas[kSheetLights], SDL_FRect{0.0f, 0.0f, 256.0f, 256.0f},
               SDL_FRect{cx - cast_w * 0.34f, base - cast_w * 0.10f, cast_w, cast_w * 0.32f}, 1.0f,
               0.0f, SDL_FLIP_NONE, strength * 0.52f});
}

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
            const float l =
                cutaway_floor ? light.at(floor, x, y - 1) * 0.68f : light.at(floor, x, y);
            const float w =
                cutaway_floor ? light.warm_at(floor, x, y - 1) * 0.55f : light.warm_at(floor, x, y);

            if (kind == Tile::Void) {
                SDL_Texture* ground = atlas[kSheetFloor];
                shade(ground, l, w);
                blit(renderer, ground, 0, kTileW, kTileH, dst);
                SDL_Texture* t = atlas[kSheetPit];
                const bool void_n = floor.at(x, y - 1) == Tile::Void;
                const bool void_s = floor.at(x, y + 1) == Tile::Void;
                const bool void_w = floor.at(x - 1, y) == Tile::Void;
                const bool void_e = floor.at(x + 1, y) == Tile::Void;
                const int row = !void_n ? 0 : (!void_s ? 2 : 1);
                const int col = !void_w ? 0 : (!void_e ? 2 : 1);
                shade(t, l, w);
                blit(renderer, t, row * 3 + col, kTileW, kTileH, dst);
                continue;
            }

            if (kind == Tile::Water) {
                SDL_Texture* ground = atlas[kSheetFloor];
                shade(ground, l, w);
                blit(renderer, ground, 0, kTileW, kTileH, dst);
                SDL_Texture* t = atlas[kSheetWater];
                const bool water_n = floor.at(x, y - 1) == Tile::Water;
                const bool water_s = floor.at(x, y + 1) == Tile::Water;
                const bool water_w = floor.at(x - 1, y) == Tile::Water;
                const bool water_e = floor.at(x + 1, y) == Tile::Water;
                const int row = !water_n ? 0 : (!water_s ? 2 : 1);
                const int col = !water_w ? 0 : (!water_e ? 2 : 1);
                shade(t, std::max(l * 1.04f, 0.56f), w * 0.22f);
                blit(renderer, t, row * 3 + col, kTileW, kTileH, dst);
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
            shade(ground, l, w);
            const bool near_wall =
                floor.at(x, y - 1) == Tile::Wall || floor.at(x, y + 1) == Tile::Wall ||
                floor.at(x - 1, y) == Tile::Wall || floor.at(x + 1, y) == Tile::Wall;
            const bool near_water =
                floor.at(x - 1, y) == Tile::Water || floor.at(x + 1, y) == Tile::Water;
            const int h = tile_hash(x, y, 20);
            int gcell = 0;
            if ((near_wall || near_water) && h < 5) {
                gcell = 3;
            } else if (h < 7) {
                gcell = 0;
            } else if (h < 11) {
                gcell = 1;
            } else if (h < 15) {
                gcell = 2;
            } else if (h < 17) {
                gcell = 4;
            } else if (h < 19) {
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
                shade(st, l, w);
                SDL_RenderTexture(renderer, st, &ssrc, &dst);
            } else if (kind == Tile::Inscription) {
                SDL_Texture* t = atlas[kSheetInscription];
                const int cell = 2 + (static_cast<int>(time * 2.2f) % 2);
                shade(t, 1.18f, 0.30f);
                blit(renderer, t, cell, kTileW, kTileH, dst);
            } else if (kind == Tile::Plate) {
                SDL_Texture* t = atlas[kSheetPlateGate];
                shade(t, std::max(l, 0.66f), w);
                blit(renderer, t, progress.gate_timer > 0.0f ? 1 : 0, kTileW, kTileH, dst);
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
            const float l = light.at(floor, x, y);
            const float w = light.warm_at(floor, x, y);
            const SDL_FlipMode flip =
                tile_hash(x + 3, y, 2) == 0 ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
            if (pick == 0 || (near_water && pick == 1)) {
                const SDL_FRect dst{static_cast<float>(x) * kTileW - cam_x + 11.0f,
                                    oy + static_cast<float>(y) * kTileH + 14.0f, 42.0f, 32.0f};
                shade(moss, l * 0.90f, w);
                SDL_SetTextureAlphaMod(moss, 200);
                blit(renderer, moss, tile_hash(x + 7, y + 3, 4), 42.0f, 32.0f, dst, flip);
            } else if (pick == 2 && near_wall) {
                const SDL_FRect dst{static_cast<float>(x) * kTileW - cam_x + 8.0f,
                                    oy + static_cast<float>(y) * kTileH + 10.0f, 48.0f, 36.0f};
                shade(rubble, l * 0.88f, w);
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

    SDL_Texture* t = atlas[kSheetOverlays];
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
    const Uint8 ring_a = static_cast<Uint8>(145.0f + 35.0f * std::sin(time * 3.0f));
    if (g_greyscale) {
        SDL_SetTextureColorMod(t, 235, 235, 235);
    } else {
        SDL_SetTextureColorMod(t, 250, 224, 178);
    }
    SDL_SetTextureAlphaMod(t, ring_a);
    const SDL_FRect hero_tile{rx * kTileW - cam_x, oy + ry * kTileH, kTileW, kTileH};
    blit(renderer, t, 4, kTileW, kTileH, hero_tile);
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, 255);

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
            for (int i = 0; i <= kSegs; ++i) {
                const float ang = static_cast<float>(i) * 6.2831853f / static_cast<float>(kSegs);
                pts[static_cast<std::size_t>(i)] =
                    SDL_FPoint{cx + std::cos(ang) * r_x, cy + std::sin(ang) * r_y};
            }
            SDL_RenderLines(renderer, pts.data(), static_cast<int>(pts.size()));
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}

void collect_sprites(const Atlas& atlas, const Floor& floor, const Hero& hero,
                     const std::vector<Thrall>& thralls, const Progress& progress,
                     const Lighting& light, float cam_x, float oy, float time,
                     std::vector<Sprite>& out) {
    out.clear();
    const int flame = static_cast<int>(time * kFlameFps) % kFlameFrames;
    const int side_flame = static_cast<int>(time * 9.0f) % kSideTorchFrames;
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 4);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 4);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 5);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 5);

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const float l = light.at(floor, x, y);
            const float w = light.warm_at(floor, x, y);
            const SDL_FRect cell = tile_rect(x, y, cam_x, oy);
            const float base = cell.y + kTileH;

            if (floor.at(x, y) == Tile::Wall) {
                if (y < kTorchRow - 1) {
                    const float depth_fade = 0.24f + 0.05f * static_cast<float>(y);
                    out.push_back(Sprite{static_cast<float>(y) - 0.5f, atlas[kSheetWallTop],
                                         SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW,
                                                   0.0f, kTileW, kTileH},
                                         cell, l * depth_fade, w * 0.4f, SDL_FLIP_NONE, 0.0f});
                    continue;
                }
                if (y == kTorchRow - 1) {
                    const bool north_open = floor.at(x, kTorchRow + 1) != Tile::Wall;
                    if (!north_open) {
                        out.push_back(
                            Sprite{static_cast<float>(y) - 0.5f, atlas[kSheetWallTop],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, kTileH},
                                   cell, l * 0.44f, w * 0.6f, SDL_FLIP_NONE, 0.0f});
                    }
                    continue;
                }
                if (y == floor.rows - 1) {
                    if (x % 3 == 0) {
                        const int cut = tile_hash(x, y, 4);
                        out.push_back(Sprite{
                            static_cast<float>(y) + 0.5f, atlas[kSheetCutaway],
                            SDL_FRect{static_cast<float>(cut) * 192.0f, 0.0f, 192.0f, 108.0f},
                            SDL_FRect{cell.x, base - 108.0f, 192.0f, 108.0f},
                            std::max(l * 0.72f, 0.34f), w * 0.5f, SDL_FLIP_NONE, 0.0f});
                    }
                    continue;
                }

                const bool face = floor.at(x, y + 1) != Tile::Wall;
                const bool north_wall = y == kTorchRow;
                if (x == 0 && y == kTorchRow) {
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.03f, atlas[kSheetSideWalls],
                        SDL_FRect{0.0f, 0.0f, kSideWallW, 108.0f},
                        SDL_FRect{cell.x + kTileW - kSideWallW, base - 162.0f, kSideWallW, 162.0f},
                        l * 0.90f, w, SDL_FLIP_NONE, 0.0f});
                    continue;
                }
                if (x == floor.cols - 1 && y == kTorchRow) {
                    if (floor.at(x - 1, y + 1) != Tile::Wall) {
                        out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetSideWalls],
                                             SDL_FRect{4.0f * kSideWallW, 0.0f, kSideWallW, 108.0f},
                                             SDL_FRect{cell.x, base - 162.0f, kSideWallW, 162.0f},
                                             l * 0.90f, w, SDL_FLIP_NONE, 0.0f});
                    } else {
                        out.push_back(
                            Sprite{static_cast<float>(y), atlas[kSheetWallTop],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, kTileH},
                                   cell, l * 0.44f, w * 0.7f, SDL_FLIP_NONE, 0.0f});
                    }
                    continue;
                }
                if (face) {
                    if (north_wall && is_broken_north_span(floor, x, y)) {
                        if (!is_broken_north_span(floor, x - 1, y)) {
                            const int bcell = tile_hash(x, y, 2);
                            out.push_back(Sprite{
                                static_cast<float>(y) + 0.02f, atlas[kSheetBrokenTop],
                                SDL_FRect{static_cast<float>(bcell) * 192.0f, 0.0f, 192.0f, 128.0f},
                                SDL_FRect{cell.x, base - 152.0f, 192.0f, 156.0f}, l, w,
                                SDL_FLIP_NONE, 0.0f});
                        }
                    } else if (north_wall) {
                        const int v1 = tile_hash(x, y, 3);
                        const int v2 = tile_hash(x + 5, y + 1, 3);
                        out.push_back(Sprite{
                            static_cast<float>(y), atlas[kSheetWallFace],
                            SDL_FRect{static_cast<float>(v1) * kTileW, 0.0f, kTileW, kWallFaceH},
                            SDL_FRect{cell.x, base - kWallFaceH, kTileW, kWallFaceH}, l, w,
                            SDL_FLIP_NONE, 0.0f});
                        out.push_back(Sprite{
                            static_cast<float>(y) + 0.01f, atlas[kSheetWallFace],
                            SDL_FRect{static_cast<float>(v2) * kTileW, 0.0f, kTileW, kWallFaceH},
                            SDL_FRect{cell.x, base - kNorthWallH, kTileW, kWallFaceH}, l * 0.92f, w,
                            SDL_FLIP_NONE, 0.0f});
                        out.push_back(
                            Sprite{static_cast<float>(y) + 0.02f, atlas[kSheetWallTop],
                                   SDL_FRect{static_cast<float>(tile_hash(x, 0, 4)) * kTileW, 0.0f,
                                             kTileW, kTileH},
                                   SDL_FRect{cell.x, base - kNorthWallH - 36.0f, kTileW, 38.0f},
                                   l * 0.56f, w, SDL_FLIP_NONE, 0.0f});
                        out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetWallRim],
                                             SDL_FRect{0.0f, 0.0f, kTileW, 10.0f},
                                             SDL_FRect{cell.x, base - kNorthWallH, kTileW, 10.0f},
                                             std::min(1.0f, l * 0.92f), w, SDL_FLIP_NONE, 0.0f});
                        out.push_back(
                            Sprite{static_cast<float>(y) + 0.04f, atlas[kSheetWallBase],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, 22.0f},
                                   SDL_FRect{cell.x, base - 16.0f, kTileW, 22.0f}, l, w,
                                   SDL_FLIP_NONE, 0.0f});
                    } else if (is_passage_arch_left(floor, x, y)) {
                        out.push_back(Sprite{
                            static_cast<float>(y) + 0.05f, atlas[kSheetPassageArch],
                            SDL_FRect{0.0f, 0.0f, kPassageArchW, kPassageArchH},
                            SDL_FRect{cell.x, base - kPassageArchH, kPassageArchW, kPassageArchH},
                            std::max(l, 0.72f), w, SDL_FLIP_NONE, 0.0f});
                    } else if (is_passage_arch_left(floor, x - 1, y)) {
                    } else if (!is_pilaster(floor, x, y)) {
                        const int v = tile_hash(x, y, 3);
                        out.push_back(Sprite{
                            static_cast<float>(y), atlas[kSheetWallFace],
                            SDL_FRect{static_cast<float>(v) * kTileW, 0.0f, kTileW, kWallFaceH},
                            SDL_FRect{cell.x, base - kWallFaceH, kTileW, kWallFaceH}, l, w,
                            SDL_FLIP_NONE, 0.0f});
                        out.push_back(
                            Sprite{static_cast<float>(y) + 0.02f, atlas[kSheetWallTop],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, kTileH},
                                   SDL_FRect{cell.x, base - kInnerWallH, kTileW, 24.0f}, l * 0.72f,
                                   w, SDL_FLIP_NONE, 0.0f});
                        out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetWallRim],
                                             SDL_FRect{0.0f, 0.0f, kTileW, 10.0f},
                                             SDL_FRect{cell.x, base - kWallFaceH, kTileW, 10.0f},
                                             std::min(1.0f, l * 0.90f), w, SDL_FLIP_NONE, 0.0f});
                        out.push_back(
                            Sprite{static_cast<float>(y) + 0.04f, atlas[kSheetWallBase],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, 22.0f},
                                   SDL_FRect{cell.x, base - 16.0f, kTileW, 22.0f}, l, w,
                                   SDL_FLIP_NONE, 0.0f});
                    }
                } else if (floor.at(x + 1, y) != Tile::Wall && x == 0) {
                    const int sv = tile_hash(x, y / 2, 4);
                    const float sy = (y % 2 == 0) ? 0.0f : kTileH;
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.04f, atlas[kSheetSideWalls],
                        SDL_FRect{static_cast<float>(sv) * kSideWallW, sy, kSideWallW, kTileH},
                        SDL_FRect{cell.x + kTileW - kSideWallW, cell.y, kSideWallW, kTileH},
                        l * 0.95f, w, SDL_FLIP_NONE, 0.0f});
                } else if (floor.at(x - 1, y) != Tile::Wall && x == floor.cols - 1) {
                    const int sv = 4 + tile_hash(x, y / 2, 3);
                    const float sy = (y % 2 == 0) ? 0.0f : kTileH;
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.04f, atlas[kSheetSideWalls],
                        SDL_FRect{static_cast<float>(sv) * kSideWallW, sy, kSideWallW, kTileH},
                        SDL_FRect{cell.x, cell.y, kSideWallW, kTileH}, l * 0.95f, w, SDL_FLIP_NONE,
                        0.0f});
                } else if (!is_pilaster(floor, x, y)) {
                    out.push_back(Sprite{static_cast<float>(y), atlas[kSheetWallTop],
                                         SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW,
                                                   0.0f, kTileW, kTileH},
                                         cell, l * 0.42f, w * 0.7f, SDL_FLIP_NONE, 0.0f});
                    if (y > kTorchRow && y < floor.rows - 1 && x > 0 && x < floor.cols - 1) {
                        const bool open_l = floor.at(x - 1, y) != Tile::Wall;
                        const bool open_r = floor.at(x + 1, y) != Tile::Wall;
                        const bool open_u = floor.at(x, y - 1) != Tile::Wall;
                        const float el = std::max(l * 0.90f, 0.46f);
                        if (open_l) {
                            out.push_back(Sprite{static_cast<float>(y) + 0.03f,
                                                 atlas[kSheetInteriorWallEdges],
                                                 SDL_FRect{0.0f, 0.0f, kTileW, kTileH}, cell, el, w,
                                                 SDL_FLIP_NONE, 0.0f});
                        }
                        if (open_r) {
                            out.push_back(Sprite{static_cast<float>(y) + 0.03f,
                                                 atlas[kSheetInteriorWallEdges],
                                                 SDL_FRect{kTileW, 0.0f, kTileW, kTileH}, cell, el,
                                                 w, SDL_FLIP_NONE, 0.0f});
                        }
                        if (open_u) {
                            out.push_back(Sprite{static_cast<float>(y) + 0.03f,
                                                 atlas[kSheetInteriorWallEdges],
                                                 SDL_FRect{2.0f * kTileW, 0.0f, kTileW, kTileH},
                                                 cell, el, w, SDL_FLIP_NONE, 0.0f});
                        }
                        if (open_l && open_u) {
                            out.push_back(Sprite{
                                static_cast<float>(y) + 0.035f, atlas[kSheetInteriorWallEdges],
                                SDL_FRect{3.0f * kTileW, 0.0f, kTileW, kTileH}, cell,
                                std::max(l * 0.95f, 0.50f), w, SDL_FLIP_NONE, 0.0f});
                        }
                        if (open_r && open_u) {
                            out.push_back(Sprite{
                                static_cast<float>(y) + 0.035f, atlas[kSheetInteriorWallEdges],
                                SDL_FRect{4.0f * kTileW, 0.0f, kTileW, kTileH}, cell,
                                std::max(l * 0.95f, 0.50f), w, SDL_FLIP_NONE, 0.0f});
                        }
                    }
                }

                if (is_pilaster(floor, x, y)) {
                    const int pv = tile_hash(x, y, 3);
                    out.push_back(
                        Sprite{static_cast<float>(y) + 0.07f, atlas[kSheetPilasters],
                               SDL_FRect{static_cast<float>(pv) * 64.0f, 0.0f, 64.0f, 156.0f},
                               SDL_FRect{cell.x, base - 162.0f, 64.0f, 168.0f}, std::max(l, 0.64f),
                               w, SDL_FLIP_NONE, 0.0f});
                }
                if (is_alcove(floor, x, y)) {
                    const SDL_FRect adst =
                        north_wall ? SDL_FRect{cell.x + 2.0f, base - 104.0f, 60.0f, 70.0f}
                                   : SDL_FRect{cell.x + 8.0f, base - 56.0f, 48.0f, 50.0f};
                    out.push_back(Sprite{static_cast<float>(y) + 0.06f, atlas[kSheetProps],
                                         SDL_FRect{2.0f * 64.0f, 0.0f, 64.0f, 86.0f}, adst, l, w,
                                         SDL_FLIP_NONE, 0.0f});
                }
                if (is_torch(floor, x, y)) {
                    const float ty_off = north_wall ? base - 92.0f : base - 58.0f;
                    out.push_back(
                        Sprite{static_cast<float>(y) + 0.1f, atlas[kSheetTorch],
                               SDL_FRect{static_cast<float>(flame) * 32.0f, 0.0f, 32.0f, 54.0f},
                               SDL_FRect{cell.x + 16.0f, ty_off, 32.0f, 54.0f}, 1.18f, 0.88f,
                               SDL_FLIP_NONE, 0.0f});
                }
                if (is_side_torch_left(floor, x, y)) {
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.14f, atlas[kSheetSideTorchL],
                        SDL_FRect{static_cast<float>(side_flame) * 48.0f, 0.0f, 48.0f, 82.0f},
                        SDL_FRect{cell.x + kTileW - 24.0f, cell.y - 24.0f, 48.0f, 82.0f}, 1.15f,
                        0.85f, SDL_FLIP_NONE, 0.0f});
                }
                if (is_side_torch_right(floor, x, y)) {
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.14f, atlas[kSheetSideTorchR],
                        SDL_FRect{static_cast<float>(side_flame) * 48.0f, 0.0f, 48.0f, 82.0f},
                        SDL_FRect{cell.x - 24.0f, cell.y - 24.0f, 48.0f, 82.0f}, 1.15f, 0.85f,
                        SDL_FLIP_NONE, 0.0f});
                }
                continue;
            }

            if (floor.at(x, y) == Tile::Gate) {
                SDL_Texture* t = atlas[kSheetPlateGate];
                out.push_back(
                    Sprite{static_cast<float>(y), t,
                           SDL_FRect{progress.gate_timer > 0.0f ? 3.0f * kTileW : 2.0f * kTileW,
                                     0.0f, kTileW, kTileH},
                           cell, std::max(l, 0.60f), w, SDL_FLIP_NONE});
            }

            const Prop prop = floor.prop_at(x, y);
            switch (prop) {
            case Prop::Monolith:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + 96.0f, base - 4.0f, 178.0f,
                            0.58f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetArch],
                                     SDL_FRect{2.0f * 192.0f, 0.0f, 192.0f, 256.0f},
                                     SDL_FRect{cell.x, base - 238.0f, 192.0f, 244.0f},
                                     std::max(l, 0.62f), w, SDL_FLIP_NONE});
                break;
            case Prop::Arch: {
                const bool low_wall = floor.at(x, y - 2) != Tile::Wall;
                const float aw = low_wall ? 88.0f : 128.0f;
                const float ah = low_wall ? 94.0f : 150.0f;
                const float ay = low_wall ? cell.y - 78.0f : cell.y - 134.0f;
                push_shadow(out, atlas, static_cast<float>(y) - 0.1f, cell.x + kTileW * 0.5f,
                            cell.y + 8.0f, low_wall ? 104.0f : 140.0f, 0.42f);
                const int acell = progress.ready() ? 2 : 1;
                out.push_back(
                    Sprite{static_cast<float>(y) - 0.05f, atlas[kSheetGlowArch],
                           SDL_FRect{static_cast<float>(acell) * 192.0f, 0.0f, 192.0f, 256.0f},
                           SDL_FRect{cell.x + kTileW * 0.5f - aw * 0.5f, ay, aw, ah},
                           progress.ready() ? 1.15f : std::max(l, 0.88f),
                           progress.ready() ? 0.65f : 0.42f, SDL_FLIP_NONE});
                break;
            }
            case Prop::Pillar:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            84.0f, 0.58f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                                     SDL_FRect{0.0f, 0.0f, 128.0f, 192.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::BrokenPillar:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            84.0f, 0.56f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                                     SDL_FRect{128.0f, 0.0f, 128.0f, 192.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, l, w,
                                     (x % 2 == 1) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE});
                break;
            case Prop::FallenPillar:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            96.0f, 0.48f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                                     SDL_FRect{2.0f * 128.0f, 0.0f, 128.0f, 192.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 188.0f, 128.0f, 192.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::ThickPillar:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            82.0f, 0.56f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                                     SDL_FRect{3.0f * 128.0f, 0.0f, 128.0f, 192.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::Sarcophagus:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + 64.0f, base - 3.0f, 144.0f,
                            0.52f);
                out.push_back(Sprite{
                    static_cast<float>(y), atlas[kSheetSarco], SDL_FRect{0.0f, 0.0f, 128.0f, 86.0f},
                    SDL_FRect{cell.x, base - 82.0f, 128.0f, 86.0f}, l, w, SDL_FLIP_NONE});
                break;
            case Prop::OpenSarcophagus:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + 64.0f, base - 3.0f, 144.0f,
                            0.52f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                                     SDL_FRect{128.0f, 0.0f, 128.0f, 86.0f},
                                     SDL_FRect{cell.x, base - 82.0f, 128.0f, 86.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::Headstone:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            56.0f, 0.46f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                                     SDL_FRect{256.0f, 0.0f, 128.0f, 86.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 82.0f, 128.0f, 86.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::FrontGargoyle:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            76.0f, 0.52f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                                     SDL_FRect{384.0f, 0.0f, 128.0f, 86.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 84.0f, 128.0f, 86.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::Gargoyle: {
                const bool left_side = x < floor.cols / 2;
                const int gcell = left_side ? (tile_hash(x, y, 2) == 0 ? 1 : 3)
                                            : (tile_hash(x, y, 2) == 0 ? 0 : 2);
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            78.0f, 0.52f);
                out.push_back(Sprite{
                    static_cast<float>(y), atlas[kSheetGargoyle],
                    SDL_FRect{static_cast<float>(gcell) * 86.0f, 0.0f, 86.0f, 128.0f},
                    SDL_FRect{cell.x - 11.0f, base - 112.0f, 86.0f, 118.0f}, l, w, SDL_FLIP_NONE});
                break;
            }
            case Prop::Brazier:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            78.0f, 0.52f);
                out.push_back(Sprite{
                    static_cast<float>(y), atlas[kSheetBrazier],
                    SDL_FRect{static_cast<float>(flame) * 64.0f, 0.0f, 64.0f, 86.0f},
                    SDL_FRect{cell.x, base - 82.0f, 64.0f, 86.0f}, 1.0f, 0.0f, SDL_FLIP_NONE});
                break;
            case Prop::Rubble:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            64.0f, 0.35f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetProps],
                                     SDL_FRect{3.0f * 64.0f, 0.0f, 64.0f, 86.0f},
                                     SDL_FRect{cell.x, base - 82.0f, 64.0f, 86.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::RuinRubble:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 2.0f,
                            116.0f, 0.45f);
                out.push_back(Sprite{
                    static_cast<float>(y), atlas[kSheetRuinRubble],
                    SDL_FRect{static_cast<float>(tile_hash(x, y, 3)) * 144.0f, 0.0f, 144.0f, 82.0f},
                    SDL_FRect{cell.x - 40.0f, base - 76.0f, 144.0f, 82.0f}, l, w, SDL_FLIP_NONE});
                break;
            default:
                break;
            }
            const int coin_id = floor.coin_id_at(x, y);
            if (progress.coin_present(coin_id)) {
                const float phase =
                    time * 3.6f + static_cast<float>(x) * 0.8f + static_cast<float>(y) * 0.5f;
                const float bob = std::sin(phase) * 4.0f;
                const int cframe =
                    static_cast<int>(time * 10.0f + static_cast<float>(x + y)) % kCoinSpinFrames;
                push_shadow(out, atlas, static_cast<float>(y) + 0.05f, cell.x + kTileW * 0.5f,
                            base - 10.0f, 34.0f, 0.45f);
                out.push_back(
                    Sprite{static_cast<float>(y) + 0.06f, atlas[kSheetCoinSpin],
                           SDL_FRect{static_cast<float>(cframe) * 48.0f, 0.0f, 48.0f, 48.0f},
                           SDL_FRect{std::round(cell.x + (kTileW - 36.0f) * 0.5f),
                                     std::round(base - 44.0f + bob), 36.0f, 36.0f},
                           1.32f, 0.55f, SDL_FLIP_NONE});
            }
        }
    }

    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * kHeroFootAnchor;
    push_shadow(out, atlas, hero.render_y() + 0.2f, hx, hy - 2.0f, 52.0f, 0.62f);
    if (hero.attacking) {
        const int cell_index = hero.facing * kHeroFrames + hero.attack_frame();
        out.push_back(
            Sprite{hero.render_y() + 0.22f, atlas[kSheetHeroAttack],
                   SDL_FRect{static_cast<float>(cell_index) * kHeroAttackCellW, 0.0f,
                             kHeroAttackCellW, kHeroAttackCellH},
                   SDL_FRect{std::round(hx - kHeroAttackFootX), std::round(hy - kHeroAttackFootY),
                             kHeroAttackCellW, kHeroAttackCellH},
                   1.44f, 0.50f, SDL_FLIP_NONE, 0.0f, 1.0f, hero.hurt_flash_t > 0.0f});
    } else {
        const bool in_water = floor.at(hero.from_x, hero.from_y) == Tile::Water &&
                              floor.at(hero.tile_x, hero.tile_y) == Tile::Water;
        const bool running = hero.moving && !in_water;
        const int frame = hero.moving ? static_cast<int>(hero.run_phase) % kHeroFrames : 0;
        SDL_Texture* sheet =
            hero.moving ? (running ? atlas[kSheetRun] : atlas[kSheetWalk]) : atlas[kSheetIdle];
        const float cell_w = running ? kHeroRunCellW : kHeroCellW;
        const int idle_frame = static_cast<int>(hero.anim_time * 2.0f) % 2;
        const int cell_index =
            hero.moving ? hero.facing * kHeroFrames + frame : idle_frame * 4 + hero.facing;
        out.push_back(
            Sprite{hero.render_y() + 0.2f, sheet,
                   SDL_FRect{static_cast<float>(cell_index) * cell_w, 0.0f, cell_w, kHeroCellH},
                   SDL_FRect{std::round(hx - cell_w * 0.5f), std::round(hy - kHeroCellH), cell_w,
                             kHeroCellH},
                   1.38f, 0.45f, SDL_FLIP_NONE, 0.0f, 1.0f, hero.hurt_flash_t > 0.0f});
    }

    for (const Thrall& t : thralls) {
        if (t.removed) {
            continue;
        }
        const float tx = t.x * kTileW - cam_x + kTileW * 0.5f;
        const float ty = oy + t.y * kTileH + kTileH * kHeroFootAnchor;
        if (tx < -160.0f || tx > static_cast<float>(kLogicalWidth) + 160.0f || ty < -160.0f ||
            ty > static_cast<float>(kLogicalHeight) + 160.0f) {
            continue;
        }
        const int lx = std::clamp(static_cast<int>(std::round(t.x)), 0, floor.cols - 1);
        const int ly = std::clamp(static_cast<int>(std::round(t.y)), 0, floor.rows - 1);
        const float tl = std::min(1.42f, light.at(floor, lx, ly) * 1.18f + 0.36f);
        const float tw = light.warm_at(floor, lx, ly);
        if (t.state == ThrallState::Dying || t.state == ThrallState::Ash) {
            const int frame =
                t.state == ThrallState::Dying
                    ? std::clamp(static_cast<int>(t.state_t / kThrallDeathFrameDur), 0, 3)
                    : 3;
            float alpha = 1.0f;
            if (t.state == ThrallState::Ash && t.state_t > kThrallAshHold) {
                alpha =
                    std::clamp(1.0f - (t.state_t - kThrallAshHold) / kThrallAshFade, 0.0f, 1.0f);
            }
            const float sort_y = t.state == ThrallState::Ash ? t.y + 0.04f : t.y + 0.18f;
            if (t.state == ThrallState::Dying) {
                push_shadow(out, atlas, sort_y - 0.01f, tx, ty - 2.0f, 54.0f, 0.52f);
            }
            out.push_back(Sprite{sort_y, atlas[kSheetThrallDeath],
                                 SDL_FRect{static_cast<float>(frame) * kThrallCombatCellW, 0.0f,
                                           kThrallCombatCellW, kThrallCombatCellH},
                                 SDL_FRect{std::round(tx - kThrallCombatFootX),
                                           std::round(ty - kThrallCombatFootY), kThrallCombatCellW,
                                           kThrallCombatCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, alpha, t.hit_flash_t > 0.0f});
        } else if (t.state == ThrallState::Attack) {
            const int frame =
                std::clamp(static_cast<int>(t.state_t / kThrallAttackFrameDur), 0, kHeroFrames - 1);
            const int cell_index = t.facing * kHeroFrames + frame;
            push_shadow(out, atlas, t.y + 0.18f, tx, ty - 2.0f, 52.0f, 0.58f);
            out.push_back(Sprite{t.y + 0.19f, atlas[kSheetThrallAttack],
                                 SDL_FRect{static_cast<float>(cell_index) * kThrallCombatCellW,
                                           0.0f, kThrallCombatCellW, kThrallCombatCellH},
                                 SDL_FRect{std::round(tx - kThrallCombatFootX),
                                           std::round(ty - kThrallCombatFootY), kThrallCombatCellW,
                                           kThrallCombatCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, 1.0f, t.hit_flash_t > 0.0f});
        } else {
            const bool moving = t.state == ThrallState::Chase || t.patrol_moving;
            const int frame = moving ? static_cast<int>(t.anim_phase) % kHeroFrames : 0;
            const int cell_index = t.facing * kHeroFrames + frame;
            push_shadow(out, atlas, t.y + 0.18f, tx, ty - 2.0f, 48.0f, 0.56f);
            out.push_back(Sprite{t.y + 0.19f, atlas[kSheetThrallWalk],
                                 SDL_FRect{static_cast<float>(cell_index) * kThrallWalkCellW, 0.0f,
                                           kThrallWalkCellW, kThrallWalkCellH},
                                 SDL_FRect{std::round(tx - kThrallWalkFootX),
                                           std::round(ty - kThrallWalkFootY), kThrallWalkCellW,
                                           kThrallWalkCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, 1.0f, t.hit_flash_t > 0.0f});
        }
    }
}

void draw_sprites(SDL_Renderer* renderer, std::vector<Sprite>& sprites) {
    std::stable_sort(sprites.begin(), sprites.end(),
                     [](const Sprite& a, const Sprite& b) { return a.sort < b.sort; });
    for (const Sprite& s : sprites) {
        SDL_SetTextureBlendMode(s.tex, SDL_BLENDMODE_BLEND);
        if (s.shadow > 0.0f) {
            SDL_SetTextureColorMod(s.tex, 6, 8, 12);
            SDL_SetTextureAlphaMod(s.tex, static_cast<Uint8>(255.0f * s.shadow));
            SDL_RenderTextureRotated(renderer, s.tex, &s.src, &s.dst, 0.0, nullptr, s.flip);
            SDL_SetTextureAlphaMod(s.tex, 255);
            continue;
        }
        if (s.flash) {
            SDL_SetTextureColorMod(s.tex, 255, 196, 178);
        } else {
            shade(s.tex, s.light, s.warm);
        }
        if (s.alpha < 0.999f) {
            SDL_SetTextureAlphaMod(s.tex, static_cast<Uint8>(255.0f * s.alpha));
            SDL_RenderTextureRotated(renderer, s.tex, &s.src, &s.dst, 0.0, nullptr, s.flip);
            SDL_SetTextureAlphaMod(s.tex, 255);
        } else {
            SDL_RenderTextureRotated(renderer, s.tex, &s.src, &s.dst, 0.0, nullptr, s.flip);
        }
    }
}

void draw_lights(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
                 const Progress& progress, float cam_x, float oy, float pulse) {
    SDL_Texture* t = atlas[kSheetLights];
    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 5);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 5);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 5);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 5);

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const bool torch = is_torch(floor, x, y);
            const bool side_l = is_side_torch_left(floor, x, y);
            const bool side_r = is_side_torch_right(floor, x, y);
            const bool brazier = floor.prop_at(x, y) == Prop::Brazier;
            const bool inscription = floor.at(x, y) == Tile::Inscription;
            const bool arch = floor.prop_at(x, y) == Prop::Arch;
            const bool sigil = is_task_sigil(floor, progress, x, y);
            if (!torch && !side_l && !side_r && !brazier && !inscription && !arch && !sigil) {
                continue;
            }
            const float cx = static_cast<float>(x) * kTileW - cam_x +
                             (side_l ? kTileW + 6.0f : (side_r ? -6.0f : kTileW * 0.5f));
            const float cy = oy + static_cast<float>(y) * kTileH +
                             (arch ? -48.0f : (torch && y == kTorchRow ? -8.0f : kTileH * 0.4f));
            if (inscription || arch || sigil) {
                const float glow = 0.85f + 0.15f * std::sin(pulse * 2.5f + static_cast<float>(x));
                const float size = arch ? 250.0f : (inscription ? 150.0f : 124.0f);
                if (g_greyscale) {
                    SDL_SetTextureColorMod(t, 225, 225, 225);
                } else {
                    SDL_SetTextureColorMod(t, 250, 206, 148);
                }
                const float base_a = arch ? 52.0f : (inscription ? 48.0f : 34.0f);
                SDL_SetTextureAlphaMod(t, static_cast<Uint8>(base_a * glow));
                const SDL_FRect dst{cx - size * 0.5f, cy - size * 0.5f, size, size};
                const SDL_FRect src{2.0f * 256.0f, 0.0f, 256.0f, 256.0f};
                SDL_RenderTexture(renderer, t, &src, &dst);
                continue;
            }
            const float flicker =
                0.86f + 0.14f * std::sin(pulse * 3.1f + static_cast<float>(x * 7 + y * 3));
            const float size = brazier ? 264.0f : 230.0f;
            if (g_greyscale) {
                SDL_SetTextureColorMod(t, 185, 185, 185);
            } else {
                SDL_SetTextureColorMod(t, 255, 178, 102);
            }
            SDL_SetTextureAlphaMod(t, static_cast<Uint8>((brazier ? 56.0f : 48.0f) * flicker));
            const SDL_FRect dst{cx - size * 0.5f, cy - size * 0.5f, size, size};
            const SDL_FRect src{256.0f, 0.0f, 256.0f, 256.0f};
            SDL_RenderTexture(renderer, t, &src, &dst);

            if (brazier) {
                const float phase = pulse * 0.9f + static_cast<float>(x * 3 + y);
                const float mx = cx - 20.0f + std::sin(phase) * 26.0f;
                const float my = cy - 42.0f - std::fmod(phase * 16.0f, 48.0f);
                SDL_SetTextureColorMod(motes, 246, 214, 189);
                SDL_SetTextureAlphaMod(motes, 96);
                const SDL_FRect msrc{static_cast<float>(tile_hash(x, y, 3)) * 64.0f, 0.0f, 64.0f,
                                     64.0f};
                const SDL_FRect mdst{std::round(mx), std::round(my), 42.0f, 42.0f};
                SDL_RenderTexture(renderer, motes, &msrc, &mdst);
            }
        }
    }

    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * 0.5f;
    if (g_greyscale) {
        SDL_SetTextureColorMod(t, 235, 235, 235);
    } else {
        SDL_SetTextureColorMod(t, 246, 214, 189);
    }
    SDL_SetTextureAlphaMod(t, 54);
    const SDL_FRect src{2.0f * 256.0f, 0.0f, 256.0f, 256.0f};
    const SDL_FRect dst{hx - 128.0f, hy - 128.0f, 256.0f, 256.0f};
    SDL_RenderTexture(renderer, t, &src, &dst);
    if (hero.attack_hitbox_active()) {
        const float fx = hero.facing == kDirE ? 46.0f : (hero.facing == kDirW ? -46.0f : 0.0f);
        const float fy = hero.facing == kDirS ? 32.0f : (hero.facing == kDirN ? -44.0f : -12.0f);
        SDL_SetTextureAlphaMod(t, 76);
        const SDL_FRect adst{hx + fx - 92.0f, hy + fy - 92.0f, 184.0f, 184.0f};
        SDL_RenderTexture(renderer, t, &src, &adst);
    }
    SDL_SetTextureAlphaMod(t, 255);
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);
}

void draw_vignette(SDL_Renderer* renderer) {
    constexpr int kBands = 64;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < kBands; ++i) {
        const float f = static_cast<float>(i) / static_cast<float>(kBands);
        const Uint8 a = static_cast<Uint8>(120.0f * (1.0f - f) * (1.0f - f));
        SDL_SetRenderDrawColor(renderer, 6, 9, 13, a);
        const float fi = static_cast<float>(i);
        const float w = static_cast<float>(kLogicalWidth);
        const float h = static_cast<float>(kLogicalHeight);
        const SDL_FRect top{0.0f, fi, w, 1.0f};
        const SDL_FRect bottom{0.0f, h - fi - 1.0f, w, 1.0f};
        const SDL_FRect left{fi, 0.0f, 1.0f, h};
        const SDL_FRect right{w - fi - 1.0f, 0.0f, 1.0f, h};
        SDL_RenderFillRect(renderer, &top);
        SDL_RenderFillRect(renderer, &bottom);
        SDL_RenderFillRect(renderer, &left);
        SDL_RenderFillRect(renderer, &right);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_coin_bursts(SDL_Renderer* renderer, const Atlas& atlas,
                      const std::vector<CoinBurst>& bursts, float cam_x, float oy) {
    SDL_Texture* fx = atlas[kSheetCoinPickup];
    SDL_SetTextureBlendMode(fx, SDL_BLENDMODE_BLEND);
    for (const CoinBurst& b : bursts) {
        const float frac = std::clamp(b.t / kCoinPickupDuration, 0.0f, 0.999f);
        const int frame = static_cast<int>(frac * static_cast<float>(kCoinPickupFrames));
        const float cx = static_cast<float>(b.x) * kTileW - cam_x + kTileW * 0.5f;
        const float cy = oy + static_cast<float>(b.y) * kTileH + kTileH * 0.42f;
        const SDL_FRect src{static_cast<float>(frame) * 48.0f, 0.0f, 48.0f, 48.0f};
        const SDL_FRect dst{std::round(cx - 30.0f), std::round(cy - 30.0f), 60.0f, 60.0f};
        SDL_RenderTexture(renderer, fx, &src, &dst);
    }
}

} // namespace uw
