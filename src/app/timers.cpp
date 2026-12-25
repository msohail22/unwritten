#include "app/app.hpp"

#include "core/config.hpp"
#include "core/hero_death.hpp"
#include "render/camera.hpp"

#include <algorithm>

namespace uw {

void App::advance_timers(float dt) {
    const bool modal_ready =
        progress.finished || (progress.lives <= 0 && hero_death_input_ready(hero));
    const bool in_menu = menu.screen != Screen::Playing || modal_ready;
    if (in_menu) {
        const StickDir stick = gamepad.poll_menu_stick(dt, settings.controller_deadzone);
        if (stick.dx != 0 || stick.dy != 0) {
            handle_menu_nav(stick.dx, stick.dy, false, false, 0, false);
        }
    }
    if (menu.screen == Screen::Splash) {
        menu.splash_t += dt;
        if (menu.splash_exiting) {
            menu.splash_exit_t += dt;
            if (menu.splash_exit_t >= kSplashFadeOut) {
                menu.splash_exiting = false;
                menu.splash_exit_t = 0.0f;
                menu.screen = Screen::Title;
            }
        }
    }
    if (menu.screen == Screen::Intro) {
        menu.intro_t += dt;
        if (menu.intro_exiting) {
            menu.intro_exit_t += dt;
            if (menu.intro_exit_t >= kIntroFadeOut) {
                menu.intro_exiting = false;
                menu.intro_exit_t = 0.0f;
                ++menu.intro_slide;
                menu.intro_t = 0.0f;
                if (menu.intro_slide >= kIntroSlideCount) {
                    menu.floor_card_t = kFloorCardDuration;
                    menu.screen = Screen::Playing;
                }
            }
        }
    }
    if (menu.screen == Screen::Playing) {
        if (menu.floor_card_t > 0.0f) {
            menu.floor_card_t = std::max(0.0f, menu.floor_card_t - dt);
        }
        if (menu.wrong_key_flash > 0.0f) {
            menu.wrong_key_flash = std::max(0.0f, menu.wrong_key_flash - dt);
        }
        if (menu.step_learned_t > 0.0f) {
            menu.step_learned_t = std::max(0.0f, menu.step_learned_t - dt);
        }
        if (menu.cmd_msg_t > 0.0f) {
            menu.cmd_msg_t = std::max(0.0f, menu.cmd_msg_t - dt);
        }
        if (progress.seal_crack_t > 0.0f) {
            progress.seal_crack_t = std::max(0.0f, progress.seal_crack_t - dt);
        }
        if (progress.coin_glint_t > 0.0f) {
            progress.coin_glint_t = std::max(0.0f, progress.coin_glint_t - dt);
        }
        if (!freeze_combat_preview) {
            progress.tick_skull_fx(dt);
            const float wisp_total = kSkullWispMoteDuration + kSkullWispFlightDuration;
            for (SkullWisp& wisp : skull_wisps) {
                wisp.elapsed += dt;
                if (!wisp.credited && wisp.elapsed >= wisp_total) {
                    wisp.credited = true;
                    progress.add_skull_kill();
                    gamepad.rumble(settings.controller_rumble, 12000, 22000, 70);
                    if (settings.auto_save && menu.active_slot >= 0 && progress.lives > 0) {
                        write_slot(save_dir, menu.active_slot, hero, progress, slots);
                        progress.dirty = false;
                    }
                }
            }
            skull_wisps.erase(std::remove_if(skull_wisps.begin(), skull_wisps.end(),
                                             [](const SkullWisp& wisp) { return wisp.credited; }),
                              skull_wisps.end());
        }
        for (CoinBurst& b : bursts) {
            b.t += dt;
        }
        bursts.erase(std::remove_if(bursts.begin(), bursts.end(),
                                    [](const CoinBurst& b) { return b.t >= kCoinPickupDuration; }),
                     bursts.end());
    }
}

} // namespace uw
