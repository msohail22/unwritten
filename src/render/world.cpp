#include "render/world_internal.hpp"

#include "core/hero_death.hpp"
#include "render/camera.hpp"
#include "render/terrain.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace uw {

int tile_hash(int x, int y, int buckets) {
    const int hash = (x * 73856093) ^ (y * 19349663);
    return ((hash % buckets) + buckets) % buckets;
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
            const float tile_light = light.at(floor, x, y);
            const float tile_warmth = light.warm_at(floor, x, y);
            const SDL_FRect cell = tile_rect(x, y, cam_x, oy);
            const float base = cell.y + kTileH;

            if (floor.at(x, y) == Tile::Wall) {
                collect_wall_sprites(atlas, floor, x, y, tile_light, tile_warmth, cell, base, flame,
                                     side_flame, out);
                continue;
            }

            if (floor.at(x, y) == Tile::Gate) {
                SDL_Texture* tex = atlas[kSheetPlateGate];
                out.push_back(
                    Sprite{static_cast<float>(y), tex,
                           SDL_FRect{progress.gate_timer > 0.0f ? 3.0f * kTileW : 2.0f * kTileW,
                                     0.0f, kTileW, kTileH},
                           cell, std::max(tile_light, 0.60f), tile_warmth, SDL_FLIP_NONE});
            }

            const Prop prop = floor.prop_at(x, y);
            collect_prop_sprites(atlas, floor, progress, prop, x, y, tile_light, tile_warmth, cell,
                                 base, flame, out);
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
    if (hero.dying && hero.death_kind == HeroDeathKind::Combat) {
        const int frame = hero_death_frame(hero);
        const float elapsed = hero.death_t;
        const float shadow_blend = death_smoothstep(0.82f, 1.48f, elapsed);
        const float shadow_w = 54.0f + shadow_blend * 42.0f;
        const float shadow_s = 0.60f - shadow_blend * 0.14f;
        push_shadow(out, atlas, hero.render_y() + 0.2f, hx, hy - 2.0f, shadow_w, shadow_s);

        float sx = 1.0f;
        float sy = 1.0f;
        float jit_x = 0.0f;
        if (elapsed >= kHeroDeathInvertStart && elapsed < kHeroDeathHitstop) {
            const float step = std::floor(elapsed * 60.0f);
            const float amp = elapsed < kHeroDeathInvertEnd ? 3.0f : 1.5f;
            jit_x = std::fmod(step, 2.0f) < 0.5f ? amp : -amp;
            if (elapsed < kHeroDeathInvertEnd) {
                sx = 0.94f;
                sy = 1.07f;
            }
        } else if (elapsed >= 0.50f && elapsed < 0.68f) {
            const float st = (elapsed - 0.50f) / 0.18f;
            const float sq = std::sin(st * 3.14159f) * (1.0f - st * 0.5f);
            sx = 1.0f + 0.08f * sq;
            sy = 1.0f - 0.09f * sq;
        } else if (elapsed >= 1.12f && elapsed < 1.32f) {
            const float st = (elapsed - 1.12f) / 0.20f;
            const float sq = std::sin(st * 3.14159f) * (1.0f - st * 0.4f);
            sx = 1.0f + 0.09f * sq;
            sy = 1.0f - 0.11f * sq;
        } else if (elapsed >= 1.48f && elapsed < 1.72f) {
            const float sq = std::sin(((elapsed - 1.48f) / 0.24f) * 3.14159f);
            sy = 1.0f - 0.03f * sq;
        }

        const float draw_w = std::round(kHeroDeathCellW * sx);
        const float draw_h = std::round(kHeroDeathCellH * sy);
        const float foot_x =
            (hero.death_flip_x ? (kHeroDeathCellW - kHeroDeathFootX) : kHeroDeathFootX) * sx;
        const float foot_y = kHeroDeathFootY * sy;
        const float death_light = 1.24f - 0.36f * death_smoothstep(0.82f, 1.55f, elapsed);
        const SDL_FlipMode flip = hero.death_flip_x ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        out.push_back(Sprite{
            hero.render_y() + 0.22f, atlas[kSheetHeroDeath],
            SDL_FRect{static_cast<float>(frame) * kHeroDeathCellW, 0.0f, kHeroDeathCellW,
                      kHeroDeathCellH},
            SDL_FRect{std::round(hx + jit_x - foot_x), std::round(hy - foot_y), draw_w, draw_h},
            death_light, 0.12f, flip, 0.0f, 1.0f, false, hero_death_impact_stage(hero),
            atlas.hero_death_mask, 0.0, false, SDL_Rect{}});
    } else if (hero.dying && hero.death_kind == HeroDeathKind::Pit) {
        const float plunge_dur =
            hero.death_lethal ? kHeroDeathPitLethalPlungeDur : kHeroDeathPitPlungeDur;
        const float elapsed = hero.death_t;
        const int frame = hero_death_pit_frame(hero);
        const float slip_prog = std::clamp(elapsed / kHeroDeathPitSlipDur, 0.0f, 1.0f);
        const float prog = std::clamp(
            (elapsed - kHeroDeathPitSlipDur) / (plunge_dur - kHeroDeathPitSlipDur), 0.0f, 1.0f);
        const float fade = 1.0f - death_smoothstep(0.72f, 1.0f, prog);
        if (fade > 0.02f) {
            const float slip_off_x =
                -static_cast<float>(hero.death_ledge_dx) * 0.28f * kTileW * (1.0f - slip_prog);
            const float slip_off_y =
                -static_cast<float>(hero.death_ledge_dy) * 0.28f * kTileH * (1.0f - slip_prog);
            if (elapsed < 0.14f) {
                const float sh_fade = 1.0f - elapsed / 0.14f;
                push_shadow(out, atlas, hero.render_y() + 0.2f, hx + slip_off_x,
                            hy + slip_off_y - 2.0f, 48.0f * sh_fade, 0.48f * sh_fade);
            }
            const float scale = std::max(0.14f, 1.0f - 0.86f * std::pow(prog, 1.45f));
            const float sink_y = (hero.death_lethal ? 104.0f : 92.0f) * prog * prog;
            const double angle =
                elapsed < kHeroDeathPitSlipDur
                    ? static_cast<double>(std::sin(slip_prog * 14.0f) * 9.0f)
                    : static_cast<double>((hero.death_ledge_dx < 0 ? -14.0f : 14.0f) * prog);
            const float draw_w = std::round(kHeroPitCellW * scale);
            const float draw_h = std::round(kHeroPitCellH * scale);
            const float px = hx + slip_off_x;
            const float py = hy + slip_off_y + sink_y;
            const SDL_FRect tile_box = tile_rect(hero.tile_x, hero.tile_y, cam_x, oy);
            const bool south_solid = floor.at(hero.tile_x, hero.tile_y + 1) != Tile::Void;
            const bool left_solid =
                prog > 0.20f && floor.at(hero.tile_x - 1, hero.tile_y) != Tile::Void;
            const bool right_solid =
                prog > 0.20f && floor.at(hero.tile_x + 1, hero.tile_y) != Tile::Void;
            const int clip_l = left_solid ? static_cast<int>(std::round(tile_box.x + 6.0f)) : 0;
            const int clip_r = right_solid
                                   ? static_cast<int>(std::round(tile_box.x + kTileW - 6.0f))
                                   : kLogicalWidth;
            const int clip_b = south_solid
                                   ? static_cast<int>(std::round(tile_box.y + kTileH - 8.0f))
                                   : kLogicalHeight;
            const SDL_Rect clip_rect{clip_l, 0, std::max(1, clip_r - clip_l), std::max(1, clip_b)};
            const float pit_light = std::max(0.08f, 1.20f * (1.0f - prog * 0.92f));
            out.push_back(Sprite{hero.render_y() + 0.2f, atlas[kSheetHeroPitFall],
                                 SDL_FRect{static_cast<float>(frame) * kHeroPitCellW, 0.0f,
                                           kHeroPitCellW, kHeroPitCellH},
                                 SDL_FRect{std::round(px - kHeroPitFootX * scale),
                                           std::round(py - kHeroPitFootY * scale), draw_w, draw_h},
                                 pit_light, 0.05f, SDL_FLIP_NONE, 0.0f, fade, false, 0, nullptr,
                                 angle, south_solid || left_solid || right_solid, clip_rect});
        }
    } else if (hero.attacking) {
        push_shadow(out, atlas, hero.render_y() + 0.2f, hx, hy - 2.0f, 52.0f, 0.62f);
        const int cell_index = hero.facing * kHeroFrames + hero.attack_frame();
        out.push_back(
            Sprite{hero.render_y() + 0.22f, atlas[kSheetHeroAttack],
                   SDL_FRect{static_cast<float>(cell_index) * kHeroAttackCellW, 0.0f,
                             kHeroAttackCellW, kHeroAttackCellH},
                   SDL_FRect{std::round(hx - kHeroAttackFootX), std::round(hy - kHeroAttackFootY),
                             kHeroAttackCellW, kHeroAttackCellH},
                   1.44f, 0.50f, SDL_FLIP_NONE, 0.0f, 1.0f, hero.hurt_flash_t > 0.0f});
    } else {
        push_shadow(out, atlas, hero.render_y() + 0.2f, hx, hy - 2.0f, 52.0f, 0.62f);
        const bool animating = hero.animating_move();
        const bool running = hero.is_running(floor);
        const int frame_count = running ? kHeroRunFrames : kHeroFrames;
        const int frame = animating ? static_cast<int>(hero.run_phase) % frame_count : 0;
        SDL_Texture* sheet =
            animating ? (running ? atlas[kSheetRun] : atlas[kSheetWalk]) : atlas[kSheetIdle];
        const float cell_w = animating ? (running ? kHeroRunCellW : kHeroWalkCellW) : kHeroCellW;
        const int idle_frame = static_cast<int>(hero.anim_time * 2.0f) % 2;
        const int cell_index =
            animating ? hero.facing * frame_count + frame : idle_frame * 4 + hero.facing;
        out.push_back(
            Sprite{hero.render_y() + 0.2f, sheet,
                   SDL_FRect{static_cast<float>(cell_index) * cell_w, 0.0f, cell_w, kHeroCellH},
                   SDL_FRect{std::round(hx - cell_w * 0.5f), std::round(hy - kHeroCellH), cell_w,
                             kHeroCellH},
                   1.38f, 0.45f, SDL_FLIP_NONE, 0.0f, 1.0f, hero.hurt_flash_t > 0.0f});
    }

    for (const Thrall& tex : thralls) {
        if (tex.removed) {
            continue;
        }
        const float tx = tex.x * kTileW - cam_x + kTileW * 0.5f;
        const float ty = oy + tex.y * kTileH + kTileH * kHeroFootAnchor;
        if (tx < -160.0f || tx > static_cast<float>(kLogicalWidth) + 160.0f || ty < -160.0f ||
            ty > static_cast<float>(kLogicalHeight) + 160.0f) {
            continue;
        }
        const int lx = std::clamp(static_cast<int>(std::round(tex.x)), 0, floor.cols - 1);
        const int ly = std::clamp(static_cast<int>(std::round(tex.y)), 0, floor.rows - 1);
        const float tl = std::min(1.42f, light.at(floor, lx, ly) * 1.18f + 0.36f);
        const float tw = light.warm_at(floor, lx, ly);
        if (tex.state == ThrallState::Dying || tex.state == ThrallState::Ash) {
            const int frame =
                tex.state == ThrallState::Dying
                    ? std::clamp(static_cast<int>(tex.state_t / kThrallDeathFrameDur), 0, 3)
                    : 3;
            float alpha = 1.0f;
            if (tex.state == ThrallState::Ash && tex.state_t > kThrallAshHold) {
                alpha =
                    std::clamp(1.0f - (tex.state_t - kThrallAshHold) / kThrallAshFade, 0.0f, 1.0f);
            }
            const float sort_y = tex.state == ThrallState::Ash ? tex.y + 0.04f : tex.y + 0.18f;
            if (tex.state == ThrallState::Dying) {
                push_shadow(out, atlas, sort_y - 0.01f, tx, ty - 2.0f, 54.0f, 0.52f);
            }
            out.push_back(Sprite{sort_y, atlas[kSheetThrallDeath],
                                 SDL_FRect{static_cast<float>(frame) * kThrallCombatCellW, 0.0f,
                                           kThrallCombatCellW, kThrallCombatCellH},
                                 SDL_FRect{std::round(tx - kThrallCombatFootX),
                                           std::round(ty - kThrallCombatFootY), kThrallCombatCellW,
                                           kThrallCombatCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, alpha, tex.hit_flash_t > 0.0f});
        } else if (tex.state == ThrallState::Attack) {
            const int frame = std::clamp(static_cast<int>(tex.state_t / kThrallAttackFrameDur), 0,
                                         kHeroFrames - 1);
            const int cell_index = tex.facing * kHeroFrames + frame;
            push_shadow(out, atlas, tex.y + 0.18f, tx, ty - 2.0f, 52.0f, 0.58f);
            out.push_back(Sprite{tex.y + 0.19f, atlas[kSheetThrallAttack],
                                 SDL_FRect{static_cast<float>(cell_index) * kThrallCombatCellW,
                                           0.0f, kThrallCombatCellW, kThrallCombatCellH},
                                 SDL_FRect{std::round(tx - kThrallCombatFootX),
                                           std::round(ty - kThrallCombatFootY), kThrallCombatCellW,
                                           kThrallCombatCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, 1.0f, tex.hit_flash_t > 0.0f});
        } else {
            const bool moving = tex.state == ThrallState::Chase || tex.patrol_moving;
            const int frame = moving ? static_cast<int>(tex.anim_phase) % kHeroFrames : 0;
            const int cell_index = tex.facing * kHeroFrames + frame;
            push_shadow(out, atlas, tex.y + 0.18f, tx, ty - 2.0f, 48.0f, 0.56f);
            out.push_back(Sprite{tex.y + 0.19f, atlas[kSheetThrallWalk],
                                 SDL_FRect{static_cast<float>(cell_index) * kThrallWalkCellW, 0.0f,
                                           kThrallWalkCellW, kThrallWalkCellH},
                                 SDL_FRect{std::round(tx - kThrallWalkFootX),
                                           std::round(ty - kThrallWalkFootY), kThrallWalkCellW,
                                           kThrallWalkCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, 1.0f, tex.hit_flash_t > 0.0f});
        }
    }
}

void draw_sprites(SDL_Renderer* renderer, std::vector<Sprite>& sprites) {
    std::stable_sort(sprites.begin(), sprites.end(),
                     [](const Sprite& a, const Sprite& b) { return a.sort < b.sort; });
    for (const Sprite& sprite : sprites) {
        if (sprite.has_clip) {
            SDL_SetRenderClipRect(renderer, &sprite.clip);
        }
        SDL_SetTextureBlendMode(sprite.tex, SDL_BLENDMODE_BLEND);
        if (sprite.shadow > 0.0f) {
            SDL_SetTextureColorMod(sprite.tex, 6, 8, 12);
            SDL_SetTextureAlphaMod(sprite.tex, static_cast<Uint8>(255.0f * sprite.shadow));
            SDL_RenderTextureRotated(renderer, sprite.tex, &sprite.src, &sprite.dst, sprite.angle,
                                     nullptr, sprite.flip);
            SDL_SetTextureAlphaMod(sprite.tex, 255);
            if (sprite.has_clip) {
                SDL_SetRenderClipRect(renderer, nullptr);
            }
            continue;
        }
        if (sprite.impact_stage == 1 && sprite.mask_tex != nullptr) {
            SDL_SetTextureBlendMode(sprite.mask_tex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureColorMod(sprite.mask_tex, 252, 248, 236);
            SDL_SetTextureAlphaMod(sprite.mask_tex, 255);
            static constexpr std::array<SDL_FPoint, 4> kRim = {
                SDL_FPoint{-2.0f, 0.0f}, SDL_FPoint{2.0f, 0.0f}, SDL_FPoint{0.0f, -2.0f},
                SDL_FPoint{0.0f, 2.0f}};
            for (const SDL_FPoint off : kRim) {
                const SDL_FRect rim_dst{sprite.dst.x + off.x, sprite.dst.y + off.y, sprite.dst.w,
                                        sprite.dst.h};
                SDL_RenderTextureRotated(renderer, sprite.mask_tex, &sprite.src, &rim_dst,
                                         sprite.angle, nullptr, sprite.flip);
            }
            SDL_SetTextureColorMod(sprite.mask_tex, 8, 10, 14);
            SDL_RenderTextureRotated(renderer, sprite.mask_tex, &sprite.src, &sprite.dst,
                                     sprite.angle, nullptr, sprite.flip);
            SDL_SetTextureColorMod(sprite.mask_tex, 255, 255, 255);
            if (sprite.has_clip) {
                SDL_SetRenderClipRect(renderer, nullptr);
            }
            continue;
        }
        if (sprite.impact_stage == 2 && sprite.mask_tex != nullptr) {
            SDL_SetTextureBlendMode(sprite.mask_tex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureColorMod(sprite.mask_tex, 215, 226, 240);
            SDL_SetTextureAlphaMod(sprite.mask_tex, 155);
            static constexpr std::array<SDL_FPoint, 4> kCorona = {
                SDL_FPoint{-1.0f, 0.0f}, SDL_FPoint{1.0f, 0.0f}, SDL_FPoint{0.0f, -1.0f},
                SDL_FPoint{0.0f, 1.0f}};
            for (const SDL_FPoint off : kCorona) {
                const SDL_FRect cor_dst{sprite.dst.x + off.x, sprite.dst.y + off.y, sprite.dst.w,
                                        sprite.dst.h};
                SDL_RenderTextureRotated(renderer, sprite.mask_tex, &sprite.src, &cor_dst,
                                         sprite.angle, nullptr, sprite.flip);
            }
            SDL_SetTextureAlphaMod(sprite.mask_tex, 255);
            SDL_SetTextureColorMod(sprite.mask_tex, 255, 255, 255);
        }
        if (sprite.flash) {
            SDL_SetTextureColorMod(sprite.tex, 255, 196, 178);
        } else {
            shade(sprite.tex, sprite.light, sprite.warm);
        }
        if (sprite.alpha < 0.999f) {
            SDL_SetTextureAlphaMod(sprite.tex, static_cast<Uint8>(255.0f * sprite.alpha));
            SDL_RenderTextureRotated(renderer, sprite.tex, &sprite.src, &sprite.dst, sprite.angle,
                                     nullptr, sprite.flip);
            SDL_SetTextureAlphaMod(sprite.tex, 255);
        } else {
            SDL_RenderTextureRotated(renderer, sprite.tex, &sprite.src, &sprite.dst, sprite.angle,
                                     nullptr, sprite.flip);
        }
        if (sprite.has_clip) {
            SDL_SetRenderClipRect(renderer, nullptr);
        }
    }
}

} // namespace uw
