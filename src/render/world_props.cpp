#include "render/world_internal.hpp"

#include "render/camera.hpp"
#include "render/terrain.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace uw {

void collect_prop_sprites(const Atlas& atlas, const Floor& floor, const Progress& progress,
                          Prop prop, int x, int y, float tile_light, float tile_warmth,
                          const SDL_FRect& cell, float base, int flame, std::vector<Sprite>& out) {
    switch (prop) {
    case Prop::Monolith:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + 96.0f, base - 4.0f, 178.0f, 0.58f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetArch],
                             SDL_FRect{2.0f * 192.0f, 0.0f, 192.0f, 256.0f},
                             SDL_FRect{cell.x, base - 238.0f, 192.0f, 244.0f},
                             std::max(tile_light, 0.62f), tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::Arch: {
        const bool low_wall = floor.at(x, y - 2) != Tile::Wall;
        const float aw = low_wall ? 88.0f : 128.0f;
        const float ah = low_wall ? 94.0f : 150.0f;
        const float ay = low_wall ? cell.y - 78.0f : cell.y - 134.0f;
        push_shadow(out, atlas, static_cast<float>(y) - 0.1f, cell.x + kTileW * 0.5f, cell.y + 8.0f,
                    low_wall ? 104.0f : 140.0f, 0.42f);
        const int acell = progress.ready() ? 2 : 1;
        out.push_back(Sprite{static_cast<float>(y) - 0.05f, atlas[kSheetGlowArch],
                             SDL_FRect{static_cast<float>(acell) * 192.0f, 0.0f, 192.0f, 256.0f},
                             SDL_FRect{cell.x + kTileW * 0.5f - aw * 0.5f, ay, aw, ah},
                             progress.ready() ? 1.15f : std::max(tile_light, 0.88f),
                             progress.ready() ? 0.65f : 0.42f, SDL_FLIP_NONE});
        break;
    }
    case Prop::Pillar:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 84.0f,
                    0.58f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                             SDL_FRect{0.0f, 0.0f, 128.0f, 192.0f},
                             SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, tile_light,
                             tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::BrokenPillar:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 84.0f,
                    0.56f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                             SDL_FRect{128.0f, 0.0f, 128.0f, 192.0f},
                             SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, tile_light,
                             tile_warmth, (x % 2 == 1) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE});
        break;
    case Prop::FallenPillar:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 96.0f,
                    0.48f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                             SDL_FRect{2.0f * 128.0f, 0.0f, 128.0f, 192.0f},
                             SDL_FRect{cell.x - 32.0f, base - 188.0f, 128.0f, 192.0f}, tile_light,
                             tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::ThickPillar:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 82.0f,
                    0.56f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                             SDL_FRect{3.0f * 128.0f, 0.0f, 128.0f, 192.0f},
                             SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, tile_light,
                             tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::Sarcophagus:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + 64.0f, base - 3.0f, 144.0f, 0.52f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                             SDL_FRect{0.0f, 0.0f, 128.0f, 86.0f},
                             SDL_FRect{cell.x, base - 82.0f, 128.0f, 86.0f}, tile_light,
                             tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::OpenSarcophagus:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + 64.0f, base - 3.0f, 144.0f, 0.52f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                             SDL_FRect{128.0f, 0.0f, 128.0f, 86.0f},
                             SDL_FRect{cell.x, base - 82.0f, 128.0f, 86.0f}, tile_light,
                             tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::Headstone:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 56.0f,
                    0.46f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                             SDL_FRect{256.0f, 0.0f, 128.0f, 86.0f},
                             SDL_FRect{cell.x - 32.0f, base - 82.0f, 128.0f, 86.0f}, tile_light,
                             tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::FrontGargoyle:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 76.0f,
                    0.52f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                             SDL_FRect{384.0f, 0.0f, 128.0f, 86.0f},
                             SDL_FRect{cell.x - 32.0f, base - 84.0f, 128.0f, 86.0f}, tile_light,
                             tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::Gargoyle: {
        const bool left_side = x < floor.cols / 2;
        const int gcell =
            left_side ? (tile_hash(x, y, 2) == 0 ? 1 : 3) : (tile_hash(x, y, 2) == 0 ? 0 : 2);
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 78.0f,
                    0.52f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetGargoyle],
                             SDL_FRect{static_cast<float>(gcell) * 86.0f, 0.0f, 86.0f, 128.0f},
                             SDL_FRect{cell.x - 11.0f, base - 112.0f, 86.0f, 118.0f}, tile_light,
                             tile_warmth, SDL_FLIP_NONE});
        break;
    }
    case Prop::Brazier:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 78.0f,
                    0.52f);
        out.push_back(Sprite{static_cast<float>(y), atlas[kSheetBrazier],
                             SDL_FRect{static_cast<float>(flame) * 64.0f, 0.0f, 64.0f, 86.0f},
                             SDL_FRect{cell.x, base - 82.0f, 64.0f, 86.0f}, 1.0f, 0.0f,
                             SDL_FLIP_NONE});
        break;
    case Prop::Rubble:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f, 64.0f,
                    0.35f);
        out.push_back(Sprite{
            static_cast<float>(y), atlas[kSheetProps], SDL_FRect{3.0f * 64.0f, 0.0f, 64.0f, 86.0f},
            SDL_FRect{cell.x, base - 82.0f, 64.0f, 86.0f}, tile_light, tile_warmth, SDL_FLIP_NONE});
        break;
    case Prop::RuinRubble:
        push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 2.0f, 116.0f,
                    0.45f);
        out.push_back(
            Sprite{static_cast<float>(y), atlas[kSheetRuinRubble],
                   SDL_FRect{static_cast<float>(tile_hash(x, y, 3)) * 144.0f, 0.0f, 144.0f, 82.0f},
                   SDL_FRect{cell.x - 40.0f, base - 76.0f, 144.0f, 82.0f}, tile_light, tile_warmth,
                   SDL_FLIP_NONE});
        break;
    default:
        break;
    }
}

} // namespace uw
