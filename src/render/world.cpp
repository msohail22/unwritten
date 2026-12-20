#include "render/world_internal.hpp"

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
                collect_wall_sprites(atlas, floor, x, y, l, w, cell, base, flame, side_flame, out);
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
            collect_prop_sprites(atlas, floor, progress, prop, x, y, l, w, cell, base, flame, out);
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

} // namespace uw
