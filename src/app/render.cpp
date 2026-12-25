#include "app/app.hpp"

#include "core/config.hpp"
#include "core/hero_death.hpp"
#include "render/death_fx.hpp"
#include "render/text.hpp"
#include "toggles.hpp"
#include "ui/hud.hpp"
#include "ui/menu.hpp"
#include "ui/panel.hpp"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>
#include <cmath>

namespace uw {

void App::render() {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    if (g_panel && menu.screen == Screen::Playing) {
        draw_panel(floor, hero, progress, parser, video_driver, frame_ms);
    }
    ImGui::Render();

    SDL_SetRenderLogicalPresentation(renderer, kLogicalWidth, kLogicalHeight,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColor(renderer, 7, 10, 14, 255);
    SDL_RenderClear(renderer);

    const bool draw_world =
        menu.screen == Screen::Playing || menu.screen == Screen::Pause ||
        (menu.screen == Screen::Settings && menu.settings_return == Screen::Pause);
    if (draw_world) {
        const float alpha =
            menu.screen == Screen::Playing && !freeze_combat_preview
                ? std::clamp(static_cast<float>(accumulator / kFixedStepSeconds), 0.0f, 1.0f)
                : 1.0f;
        hero.interp_alpha = alpha;
        float shake_x = 0.0f;
        float shake_y = 0.0f;
        hero_death_shake(hero, shake_x, shake_y);
        const float view_cam_x = std::round(prev_cam_x + (cam_x - prev_cam_x) * alpha + shake_x);
        const float view_cam_y = std::round(prev_cam_y + (cam_y - prev_cam_y) * alpha + shake_y);
        const float oy = -view_cam_y;
        const float zoom = hero_death_zoom(hero);
        const bool use_zoom = zoom > 1.0005f && world_target != nullptr;
        if (use_zoom) {
            SDL_SetRenderTarget(renderer, world_target);
            SDL_SetRenderDrawColor(renderer, 7, 10, 14, 255);
            SDL_RenderClear(renderer);
        }
        lighting.build(floor, hero, view_cam_x, view_cam_y, world_clock);
        collect_sprites(atlas, floor, hero, thralls, progress, lighting, view_cam_x, oy,
                        world_clock, sprites);
        draw_floor_pass(renderer, atlas, floor, progress, lighting, view_cam_x, oy, world_clock);
        draw_decal_pass(renderer, atlas, floor, lighting, view_cam_x, oy);
        draw_overlay_pass(renderer, atlas, floor, hero, view_cam_x, oy, world_clock);
        draw_hero_death_ground(renderer, hero, view_cam_x, oy);
        draw_sprites(renderer, sprites);
        draw_coin_bursts(renderer, atlas, bursts, view_cam_x, oy);
        draw_lights(renderer, atlas, floor, hero, progress, view_cam_x, oy, world_clock);
        draw_hero_death_eclipse(renderer, hero, view_cam_x, oy);
        draw_hero_death_fx(renderer, atlas, hero, view_cam_x, oy);
        const float focus_x = hero.render_x() * kTileW - view_cam_x + kTileW * 0.5f;
        const float focus_y = oy + hero.render_y() * kTileH + kTileH * kHeroFootAnchor +
                              (hero.death_kind == HeroDeathKind::Pit ? 10.0f : -32.0f);
        hero.interp_alpha = 1.0f;
        if (use_zoom) {
            SDL_SetRenderTarget(renderer, nullptr);
            const float fw = static_cast<float>(kLogicalWidth);
            const float fh = static_cast<float>(kLogicalHeight);
            const float src_w = fw / zoom;
            const float src_h = fh / zoom;
            const float init_ax = std::clamp(focus_x / fw, 0.10f, 0.90f);
            const float init_ay = std::clamp(focus_y / fh, 0.10f, 0.90f);
            const float target_ax = 0.50f;
            const float target_ay = hero.death_kind == HeroDeathKind::Pit ? 0.46f : 0.56f;
            const float cblend = hero_death_focus_blend(hero);
            const float ax = init_ax + (target_ax - init_ax) * cblend;
            const float ay = init_ay + (target_ay - init_ay) * cblend;
            const float src_x = std::clamp(focus_x - src_w * ax, 0.0f, fw - src_w);
            const float src_y = std::clamp(focus_y - src_h * ay, 0.0f, fh - src_h);
            const SDL_FRect src{src_x, src_y, src_w, src_h};
            const SDL_FRect dst{0.0f, 0.0f, fw, fh};
            SDL_RenderTexture(renderer, world_target, &src, &dst);
        }
        draw_vignette(renderer, hero_death_vignette(hero));
        const float hud_a = hero_death_hud_alpha(hero);
        draw_status_hud(renderer, atlas, progress, clock, hud_a);
        draw_skull_wisps(renderer, atlas, skull_wisps, view_cam_x, oy, hud_a);
        draw_ui(renderer, atlas, floor, hero, progress, parser, settings.control_mode,
                menu.cmd_mode, menu.cmd_buf, menu.cmd_msg, menu.cmd_msg_t, menu.cmd_msg_warn,
                clock);
        if (menu.screen == Screen::Playing) {
            if (hud_a > 0.02f) {
                draw_floor_card(renderer, atlas, menu.floor_card_t);
                draw_hjkl_guide(renderer, atlas, progress, menu, settings, clock);
                draw_inscription_plaque(renderer, atlas, floor, hero, progress, menu, settings);
            }
            draw_damage_and_gameover(renderer, atlas, hero, progress, menu, mouse_x, mouse_y);
        }
    }

    if (menu.screen == Screen::Splash) {
        draw_splash_screen(renderer, atlas, menu.splash_t, menu.splash_exiting, menu.splash_exit_t,
                           clock);
    } else if (menu.screen == Screen::Title) {
        draw_title_screen(renderer, atlas, menu, slots, clock);
    } else if (menu.screen == Screen::SaveSlots) {
        draw_slots_screen(renderer, atlas, menu, slots, mouse_x, mouse_y, clock);
    } else if (menu.screen == Screen::Intro) {
        draw_intro_screen(renderer, atlas, menu, clock);
    } else if (menu.screen == Screen::Settings) {
        if (menu.settings_return != Screen::Pause) {
            draw_title_backdrop(renderer, atlas, clock);
        }
        draw_settings_screen(renderer, atlas, menu, settings, gamepad.name(), gamepad.connected());
    } else if (menu.screen == Screen::Pause) {
        draw_pause_screen(renderer, atlas, menu, clock);
    }

    SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
    if (!shot_path.empty()) {
        SDL_Surface* shot = SDL_RenderReadPixels(renderer, nullptr);
        if (shot != nullptr) {
            SDL_SavePNG(shot, shot_path.c_str());
            SDL_DestroySurface(shot);
        }
        running = false;
    }
    SDL_RenderPresent(renderer);
}

} // namespace uw
