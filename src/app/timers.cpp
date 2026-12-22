#include "app/app.hpp"

#include "core/config.hpp"
#include "render/camera.hpp"

#include <algorithm>

namespace uw {

void App::advance_timers(float dt) {
    const bool in_menu = menu.screen != Screen::Playing || progress.lives <= 0 || progress.finished;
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
        if (progress.damage_flash > 0.0f) {
            progress.damage_flash = std::max(0.0f, progress.damage_flash - dt);
        }
        if (progress.seal_crack_t > 0.0f) {
            progress.seal_crack_t = std::max(0.0f, progress.seal_crack_t - dt);
        }
        if (progress.coin_glint_t > 0.0f) {
            progress.coin_glint_t = std::max(0.0f, progress.coin_glint_t - dt);
        }
        for (CoinBurst& b : bursts) {
            b.t += dt;
        }
        bursts.erase(std::remove_if(bursts.begin(), bursts.end(),
                                    [](const CoinBurst& b) { return b.t >= kCoinPickupDuration; }),
                     bursts.end());
        const float desired_cam_x = target_cam_x(floor, hero);
        const float desired_cam_y = target_cam_y(floor, hero);
        if (prev_screen != Screen::Playing) {
            cam_x = desired_cam_x;
            cam_y = desired_cam_y;
        } else {
            const float blend = std::min(1.0f, dt * 6.5f);
            cam_x += (desired_cam_x - cam_x) * blend;
            cam_y += (desired_cam_y - cam_y) * blend;
        }
    }
    prev_screen = menu.screen;
}

} // namespace uw
