#include "render/world_internal.hpp"

#include "render/camera.hpp"
#include "render/terrain.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace uw {

void collect_wall_sprites(const Atlas& atlas, const Floor& floor, int x, int y, float tile_light,
                          float tile_warmth, const SDL_FRect& cell, float base, int flame,
                          int side_flame, std::vector<Sprite>& out) {
    if (y < kTorchRow - 1) {
        const float depth_fade = 0.24f + 0.05f * static_cast<float>(y);
        out.push_back(
            Sprite{static_cast<float>(y) - 0.5f, atlas[kSheetWallTop],
                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f, kTileW, kTileH},
                   cell, tile_light * depth_fade, tile_warmth * 0.4f, SDL_FLIP_NONE, 0.0f});
        return;
    }
    if (y == kTorchRow - 1) {
        const bool north_open = floor.at(x, kTorchRow + 1) != Tile::Wall;
        if (!north_open) {
            out.push_back(Sprite{
                static_cast<float>(y) - 0.5f, atlas[kSheetWallTop],
                SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f, kTileW, kTileH},
                cell, tile_light * 0.44f, tile_warmth * 0.6f, SDL_FLIP_NONE, 0.0f});
        }
        return;
    }
    if (y == floor.rows - 1) {
        if (x % 3 == 0) {
            const int cut = tile_hash(x, y, 4);
            out.push_back(Sprite{static_cast<float>(y) + 0.5f, atlas[kSheetCutaway],
                                 SDL_FRect{static_cast<float>(cut) * 192.0f, 0.0f, 192.0f, 108.0f},
                                 SDL_FRect{cell.x, base - 108.0f, 192.0f, 108.0f},
                                 std::max(tile_light * 0.72f, 0.34f), tile_warmth * 0.5f,
                                 SDL_FLIP_NONE, 0.0f});
        }
        return;
    }

    const bool face = floor.at(x, y + 1) != Tile::Wall;
    const bool north_wall = y == kTorchRow;
    if (x == 0 && y == kTorchRow) {
        out.push_back(
            Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetSideWalls],
                   SDL_FRect{0.0f, 0.0f, kSideWallW, 108.0f},
                   SDL_FRect{cell.x + kTileW - kSideWallW, base - 162.0f, kSideWallW, 162.0f},
                   tile_light * 0.90f, tile_warmth, SDL_FLIP_NONE, 0.0f});
        return;
    }
    if (x == floor.cols - 1 && y == kTorchRow) {
        if (floor.at(x - 1, y + 1) != Tile::Wall) {
            out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetSideWalls],
                                 SDL_FRect{4.0f * kSideWallW, 0.0f, kSideWallW, 108.0f},
                                 SDL_FRect{cell.x, base - 162.0f, kSideWallW, 162.0f},
                                 tile_light * 0.90f, tile_warmth, SDL_FLIP_NONE, 0.0f});
        } else {
            out.push_back(Sprite{
                static_cast<float>(y), atlas[kSheetWallTop],
                SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f, kTileW, kTileH},
                cell, tile_light * 0.44f, tile_warmth * 0.7f, SDL_FLIP_NONE, 0.0f});
        }
        return;
    }
    if (face) {
        if (north_wall && is_broken_north_span(floor, x, y)) {
            if (!is_broken_north_span(floor, x - 1, y)) {
                const int bcell = tile_hash(x, y, 2);
                out.push_back(
                    Sprite{static_cast<float>(y) + 0.02f, atlas[kSheetBrokenTop],
                           SDL_FRect{static_cast<float>(bcell) * 192.0f, 0.0f, 192.0f, 128.0f},
                           SDL_FRect{cell.x, base - 152.0f, 192.0f, 156.0f}, tile_light,
                           tile_warmth, SDL_FLIP_NONE, 0.0f});
            }
        } else if (north_wall) {
            const int v1 = tile_hash(x, y, 3);
            const int v2 = tile_hash(x + 5, y + 1, 3);
            out.push_back(
                Sprite{static_cast<float>(y), atlas[kSheetWallFace],
                       SDL_FRect{static_cast<float>(v1) * kTileW, 0.0f, kTileW, kWallFaceH},
                       SDL_FRect{cell.x, base - kWallFaceH, kTileW, kWallFaceH}, tile_light,
                       tile_warmth, SDL_FLIP_NONE, 0.0f});
            out.push_back(
                Sprite{static_cast<float>(y) + 0.01f, atlas[kSheetWallFace],
                       SDL_FRect{static_cast<float>(v2) * kTileW, 0.0f, kTileW, kWallFaceH},
                       SDL_FRect{cell.x, base - kNorthWallH, kTileW, kWallFaceH},
                       tile_light * 0.92f, tile_warmth, SDL_FLIP_NONE, 0.0f});
            out.push_back(Sprite{
                static_cast<float>(y) + 0.02f, atlas[kSheetWallTop],
                SDL_FRect{static_cast<float>(tile_hash(x, 0, 4)) * kTileW, 0.0f, kTileW, kTileH},
                SDL_FRect{cell.x, base - kNorthWallH - 36.0f, kTileW, 38.0f}, tile_light * 0.56f,
                tile_warmth, SDL_FLIP_NONE, 0.0f});
            out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetWallRim],
                                 SDL_FRect{0.0f, 0.0f, kTileW, 10.0f},
                                 SDL_FRect{cell.x, base - kNorthWallH, kTileW, 10.0f},
                                 std::min(1.0f, tile_light * 0.92f), tile_warmth, SDL_FLIP_NONE,
                                 0.0f});
            out.push_back(Sprite{
                static_cast<float>(y) + 0.04f, atlas[kSheetWallBase],
                SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f, kTileW, 22.0f},
                SDL_FRect{cell.x, base - 16.0f, kTileW, 22.0f}, tile_light, tile_warmth,
                SDL_FLIP_NONE, 0.0f});
        } else if (is_passage_arch_left(floor, x, y)) {
            out.push_back(
                Sprite{static_cast<float>(y) + 0.05f, atlas[kSheetPassageArch],
                       SDL_FRect{0.0f, 0.0f, kPassageArchW, kPassageArchH},
                       SDL_FRect{cell.x, base - kPassageArchH, kPassageArchW, kPassageArchH},
                       std::max(tile_light, 0.72f), tile_warmth, SDL_FLIP_NONE, 0.0f});
        } else if (is_passage_arch_left(floor, x - 1, y)) {
        } else if (!is_pilaster(floor, x, y)) {
            const int variant = tile_hash(x, y, 3);
            out.push_back(
                Sprite{static_cast<float>(y), atlas[kSheetWallFace],
                       SDL_FRect{static_cast<float>(variant) * kTileW, 0.0f, kTileW, kWallFaceH},
                       SDL_FRect{cell.x, base - kWallFaceH, kTileW, kWallFaceH}, tile_light,
                       tile_warmth, SDL_FLIP_NONE, 0.0f});
            out.push_back(Sprite{
                static_cast<float>(y) + 0.02f, atlas[kSheetWallTop],
                SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f, kTileW, kTileH},
                SDL_FRect{cell.x, base - kInnerWallH, kTileW, 24.0f}, tile_light * 0.72f,
                tile_warmth, SDL_FLIP_NONE, 0.0f});
            out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetWallRim],
                                 SDL_FRect{0.0f, 0.0f, kTileW, 10.0f},
                                 SDL_FRect{cell.x, base - kWallFaceH, kTileW, 10.0f},
                                 std::min(1.0f, tile_light * 0.90f), tile_warmth, SDL_FLIP_NONE,
                                 0.0f});
            out.push_back(Sprite{
                static_cast<float>(y) + 0.04f, atlas[kSheetWallBase],
                SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f, kTileW, 22.0f},
                SDL_FRect{cell.x, base - 16.0f, kTileW, 22.0f}, tile_light, tile_warmth,
                SDL_FLIP_NONE, 0.0f});
        }
    } else if (floor.at(x + 1, y) != Tile::Wall && x == 0) {
        const int sv = tile_hash(x, y / 2, 4);
        const float sy = (y % 2 == 0) ? 0.0f : kTileH;
        out.push_back(Sprite{static_cast<float>(y) + 0.04f, atlas[kSheetSideWalls],
                             SDL_FRect{static_cast<float>(sv) * kSideWallW, sy, kSideWallW, kTileH},
                             SDL_FRect{cell.x + kTileW - kSideWallW, cell.y, kSideWallW, kTileH},
                             tile_light * 0.95f, tile_warmth, SDL_FLIP_NONE, 0.0f});
    } else if (floor.at(x - 1, y) != Tile::Wall && x == floor.cols - 1) {
        const int sv = 4 + tile_hash(x, y / 2, 3);
        const float sy = (y % 2 == 0) ? 0.0f : kTileH;
        out.push_back(Sprite{static_cast<float>(y) + 0.04f, atlas[kSheetSideWalls],
                             SDL_FRect{static_cast<float>(sv) * kSideWallW, sy, kSideWallW, kTileH},
                             SDL_FRect{cell.x, cell.y, kSideWallW, kTileH}, tile_light * 0.95f,
                             tile_warmth, SDL_FLIP_NONE, 0.0f});
    } else if (!is_pilaster(floor, x, y)) {
        out.push_back(
            Sprite{static_cast<float>(y), atlas[kSheetWallTop],
                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f, kTileW, kTileH},
                   cell, tile_light * 0.42f, tile_warmth * 0.7f, SDL_FLIP_NONE, 0.0f});
        if (y > kTorchRow && y < floor.rows - 1 && x > 0 && x < floor.cols - 1) {
            const bool open_l = floor.at(x - 1, y) != Tile::Wall;
            const bool open_r = floor.at(x + 1, y) != Tile::Wall;
            const bool open_u = floor.at(x, y - 1) != Tile::Wall;
            const float el = std::max(tile_light * 0.90f, 0.46f);
            if (open_l) {
                out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetInteriorWallEdges],
                                     SDL_FRect{0.0f, 0.0f, kTileW, kTileH}, cell, el, tile_warmth,
                                     SDL_FLIP_NONE, 0.0f});
            }
            if (open_r) {
                out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetInteriorWallEdges],
                                     SDL_FRect{kTileW, 0.0f, kTileW, kTileH}, cell, el, tile_warmth,
                                     SDL_FLIP_NONE, 0.0f});
            }
            if (open_u) {
                out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetInteriorWallEdges],
                                     SDL_FRect{2.0f * kTileW, 0.0f, kTileW, kTileH}, cell, el,
                                     tile_warmth, SDL_FLIP_NONE, 0.0f});
            }
            if (open_l && open_u) {
                out.push_back(Sprite{static_cast<float>(y) + 0.035f, atlas[kSheetInteriorWallEdges],
                                     SDL_FRect{3.0f * kTileW, 0.0f, kTileW, kTileH}, cell,
                                     std::max(tile_light * 0.95f, 0.50f), tile_warmth,
                                     SDL_FLIP_NONE, 0.0f});
            }
            if (open_r && open_u) {
                out.push_back(Sprite{static_cast<float>(y) + 0.035f, atlas[kSheetInteriorWallEdges],
                                     SDL_FRect{4.0f * kTileW, 0.0f, kTileW, kTileH}, cell,
                                     std::max(tile_light * 0.95f, 0.50f), tile_warmth,
                                     SDL_FLIP_NONE, 0.0f});
            }
        }
    }

    if (is_pilaster(floor, x, y)) {
        const int pv = tile_hash(x, y, 3);
        out.push_back(Sprite{static_cast<float>(y) + 0.07f, atlas[kSheetPilasters],
                             SDL_FRect{static_cast<float>(pv) * 64.0f, 0.0f, 64.0f, 156.0f},
                             SDL_FRect{cell.x, base - 162.0f, 64.0f, 168.0f},
                             std::max(tile_light, 0.64f), tile_warmth, SDL_FLIP_NONE, 0.0f});
    }
    if (is_alcove(floor, x, y)) {
        const SDL_FRect adst = north_wall ? SDL_FRect{cell.x + 2.0f, base - 104.0f, 60.0f, 70.0f}
                                          : SDL_FRect{cell.x + 8.0f, base - 56.0f, 48.0f, 50.0f};
        out.push_back(Sprite{static_cast<float>(y) + 0.06f, atlas[kSheetProps],
                             SDL_FRect{2.0f * 64.0f, 0.0f, 64.0f, 86.0f}, adst, tile_light,
                             tile_warmth, SDL_FLIP_NONE, 0.0f});
    }
    if (is_torch(floor, x, y)) {
        const float ty_off = north_wall ? base - 92.0f : base - 58.0f;
        out.push_back(Sprite{static_cast<float>(y) + 0.1f, atlas[kSheetTorch],
                             SDL_FRect{static_cast<float>(flame) * 32.0f, 0.0f, 32.0f, 54.0f},
                             SDL_FRect{cell.x + 16.0f, ty_off, 32.0f, 54.0f}, 1.18f, 0.88f,
                             SDL_FLIP_NONE, 0.0f});
    }
    if (is_side_torch_left(floor, x, y)) {
        out.push_back(Sprite{static_cast<float>(y) + 0.14f, atlas[kSheetSideTorchL],
                             SDL_FRect{static_cast<float>(side_flame) * 48.0f, 0.0f, 48.0f, 82.0f},
                             SDL_FRect{cell.x + kTileW - 24.0f, cell.y - 24.0f, 48.0f, 82.0f},
                             1.15f, 0.85f, SDL_FLIP_NONE, 0.0f});
    }
    if (is_side_torch_right(floor, x, y)) {
        out.push_back(Sprite{static_cast<float>(y) + 0.14f, atlas[kSheetSideTorchR],
                             SDL_FRect{static_cast<float>(side_flame) * 48.0f, 0.0f, 48.0f, 82.0f},
                             SDL_FRect{cell.x - 24.0f, cell.y - 24.0f, 48.0f, 82.0f}, 1.15f, 0.85f,
                             SDL_FLIP_NONE, 0.0f});
    }
}

} // namespace uw
