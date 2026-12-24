#include "app/app.hpp"

#include "core/config.hpp"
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
        const float view_cam_x = std::round(prev_cam_x + (cam_x - prev_cam_x) * alpha);
        const float view_cam_y = std::round(prev_cam_y + (cam_y - prev_cam_y) * alpha);
        const float oy = -view_cam_y;
        lighting.build(floor, hero, view_cam_x, view_cam_y, clock);
        collect_sprites(atlas, floor, hero, thralls, progress, lighting, view_cam_x, oy, clock,
                        sprites);
        draw_floor_pass(renderer, atlas, floor, progress, lighting, view_cam_x, oy, clock);
        draw_decal_pass(renderer, atlas, floor, lighting, view_cam_x, oy);
        draw_overlay_pass(renderer, atlas, floor, hero, view_cam_x, oy, clock);
        draw_sprites(renderer, sprites);
        draw_coin_bursts(renderer, atlas, bursts, view_cam_x, oy);
        draw_lights(renderer, atlas, floor, hero, progress, view_cam_x, oy, clock);
        hero.interp_alpha = 1.0f;
        draw_vignette(renderer);
        draw_status_hud(renderer, atlas, progress);
        draw_ui(renderer, atlas, floor, hero, progress, parser, settings.control_mode,
                menu.cmd_mode, menu.cmd_buf, menu.cmd_msg, menu.cmd_msg_t, menu.cmd_msg_warn,
                clock);
        if (menu.screen == Screen::Playing) {
            draw_floor_card(renderer, atlas, menu.floor_card_t);
            draw_hjkl_guide(renderer, atlas, progress, menu, settings, clock);
            draw_inscription_plaque(renderer, atlas, floor, hero, progress, menu, settings);
            draw_damage_and_gameover(renderer, atlas, progress, menu, mouse_x, mouse_y);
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
