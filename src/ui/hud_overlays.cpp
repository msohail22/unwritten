#include "ui/hud.hpp"

#include "core/hero_death.hpp"
#include "render/text.hpp"
#include "sys/input.hpp"
#include "toggles.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace uw {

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

void draw_damage_and_gameover(SDL_Renderer* renderer, const Atlas& atlas, const Hero& hero,
                              const Progress& progress, const MenuState& menu, float mouse_x,
                              float mouse_y) {
    const float pit_black = hero_death_pit_blackout(hero);
    if (pit_black > 0.01f) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 5, 7, 11, static_cast<Uint8>(pit_black * 255.0f));
        const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                             static_cast<float>(kLogicalHeight)};
        SDL_RenderFillRect(renderer, &full);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    if (progress.lives <= 0) {
        const float veil = hero.dying ? hero_death_veil_alpha(hero) : 1.0f;
        if (veil > 0.01f) {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 5, 7, 11, static_cast<Uint8>(veil * 212.0f));
            const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                                 static_cast<float>(kLogicalHeight)};
            SDL_RenderFillRect(renderer, &full);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        }
        const float modal_a = hero.dying ? hero_death_modal_alpha(hero) : 1.0f;
        if (modal_a <= 0.01f) {
            return;
        }
        const float modal_start =
            hero.death_kind == HeroDeathKind::Pit ? kHeroDeathPitModalDelay : kHeroDeathModalDelay;
        const float title_a =
            hero.dying ? death_smoothstep(modal_start + 0.08f, modal_start + 0.48f, hero.death_t)
                       : 1.0f;
        const float btn_a =
            hero.dying ? death_smoothstep(modal_start + 0.20f, modal_start + 0.56f, hero.death_t)
                       : 1.0f;
        const float inv = 1.0f - modal_a;
        const float rise = 10.0f * inv * inv * inv;
        const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
        const float cy = static_cast<float>(kLogicalHeight) * 0.5f + rise;
        draw_modal_panel(renderer, cx - 300.0f, cy - 122.0f, 600.0f, 250.0f, modal_a);
        draw_serif_centered(renderer, atlas, cx, cy - 84.0f, "OUT OF LIVES", 0.94f, 224, 118, 122,
                            static_cast<Uint8>(title_a * 255.0f), 5.0f);
        draw_rule(renderer, cx, cy - 22.0f, 190.0f, 196, 116, 118,
                  static_cast<Uint8>(title_a * 190.0f));
        draw_serif_centered(renderer, atlas, cx, cy - 2.0f, "The ruins claim another body.", 0.52f,
                            196, 184, 174, static_cast<Uint8>(title_a * 235.0f), 1.5f);

        const bool ready = hero_death_input_ready(hero);
        SDL_FRect cont = gameover_continue_rect();
        SDL_FRect home = gameover_menu_rect();
        cont.y += rise;
        home.y += rise;
        draw_action_button(renderer, atlas, cont, "CONTINUE",
                           ready &&
                               (menu.gameover_sel == 0 || point_in_rect(mouse_x, mouse_y, cont)),
                           false, btn_a);
        draw_action_button(renderer, atlas, home, "MAIN MENU",
                           ready &&
                               (menu.gameover_sel == 1 || point_in_rect(mouse_x, mouse_y, home)),
                           true, btn_a);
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
                     const MenuState& menu, const Settings& settings, float clock) {
    if (!settings.key_hints) {
        return;
    }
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

    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);
    if (settings.control_mode != ControlMode::Vim) {
        const float pw = 760.0f;
        const float ph = 78.0f;
        const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
        const float py = static_cast<float>(kLogicalHeight) - 118.0f;
        const float cx = px + pw * 0.5f;

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 9, 13, 19, static_cast<Uint8>(218.0f * alpha));
        const SDL_FRect fill{px, py, pw, ph};
        SDL_RenderFillRect(renderer, &fill);
        SDL_SetRenderDrawColor(renderer, 168, 146, 112, static_cast<Uint8>(205.0f * alpha));
        SDL_RenderRect(renderer, &fill);
        draw_diamond(renderer, px + 6.0f, py + 6.0f, 3.0f, 212, 182, 138, ua);
        draw_diamond(renderer, px + pw - 6.0f, py + 6.0f, 3.0f, 212, 182, 138, ua);
        draw_diamond(renderer, px + 6.0f, py + ph - 6.0f, 3.0f, 212, 182, 138, ua);
        draw_diamond(renderer, px + pw - 6.0f, py + ph - 6.0f, 3.0f, 212, 182, 138, ua);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const char* heading = settings.control_mode == ControlMode::Normal ? "NORMAL CONTROLS"
                                                                           : "CONTROLLER CONTROLS";
        const char* prompt =
            settings.control_mode == ControlMode::Normal
                ? "WASD / ARROWS  Move    |    SPACE  Attack    |    ESC  Pause"
                : "STICK / D-PAD  Move    |    A / X / RB  Attack    |    START  Pause";
        draw_serif_centered(renderer, atlas, cx, py + 10.0f, heading, 0.40f, 206, 178, 142, ua,
                            3.0f);
        draw_serif_centered(renderer, atlas, cx, py + 38.0f, prompt, 0.46f, 246, 214, 189, ua,
                            1.2f);
        return;
    }

    const float pw = 700.0f;
    const float ph = 128.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = static_cast<float>(kLogicalHeight) - 210.0f;
    const float cx = px + pw * 0.5f;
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

    for (int card_index = 0; card_index < 4; ++card_index) {
        const bool done = (progress.step_mask & (1U << static_cast<unsigned>(card_index))) != 0U;
        const float x = start_x + static_cast<float>(card_index) * (card_w + gap);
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

        const char* kname = SDL_GetKeyName(SDL_GetKeyFromScancode(
            kCodes[static_cast<std::size_t>(card_index)], SDL_KMOD_NONE, false));
        draw_serif_centered(renderer, atlas, cap.x + cap.w * 0.5f, cap.y + 1.0f, kname, 0.62f,
                            done ? static_cast<Uint8>(252) : static_cast<Uint8>(232),
                            done ? static_cast<Uint8>(224) : static_cast<Uint8>(210),
                            done ? static_cast<Uint8>(182) : static_cast<Uint8>(186), ua, 0.0f);

        char lbl[24]{};
        SDL_snprintf(lbl, sizeof(lbl), "%s %s", kArrows[static_cast<std::size_t>(card_index)],
                     kDirs[static_cast<std::size_t>(card_index)]);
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
                             const Hero& hero, const Progress& progress, const MenuState& menu,
                             const Settings& settings) {
    if (!settings.key_hints || !near_inscription(floor, hero)) {
        return;
    }
    if (!progress.step_learned() || menu.step_learned_t > 0.0f) {
        return;
    }
    const float pw = 680.0f;
    const float ph = settings.control_mode == ControlMode::Vim ? 136.0f : 112.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = static_cast<float>(kLogicalHeight) - (ph + 80.0f);
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    draw_serif_centered(renderer, atlas, cx, py + 16.0f, "CARVED INSCRIPTION  -  STEP", 0.50f, 206,
                        178, 142, 245, 3.5f);
    draw_rule(renderer, cx, py + 50.0f, 210.0f, 206, 176, 134, 165);

    if (settings.control_mode != ControlMode::Vim) {
        draw_serif_centered(renderer, atlas, cx, py + 66.0f,
                            "An ancient rune of movement, carved in the Black Brand.", 0.46f, 214,
                            198, 176, 235, 1.0f);
        return;
    }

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
