#pragma once

#include "core/controls.hpp"
#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"
#include "render/atlas.hpp"
#include "sys/save.hpp"
#include "ui/screen_state.hpp"
#include "vim_parser.hpp"

#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace uw {

constexpr float kHudSkullX = 16.0f;
constexpr float kHudSkullY = -2.0f;
constexpr float kHudSkullTargetX = kHudSkullX + 44.0f;
constexpr float kHudSkullTargetY = kHudSkullY + 76.0f;
constexpr float kHudSkullBracketX = kHudSkullX + 80.0f;
constexpr float kHudChainCy = 52.0f;
constexpr float kHudLeftBridgeX = 98.0f;
constexpr float kHudSealStep = 80.0f;
constexpr float kHudFirstSealCx = 140.0f;
constexpr float kHudFiligreeCy = 96.0f;
constexpr float kHudCoinCy = 130.0f;

void draw_ui(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
             const Progress& progress, const vim::Parser& parser, ControlMode control_mode,
             bool cmd_mode, const std::string& cmd_buf, const std::string& cmd_msg, float cmd_msg_t,
             bool cmd_msg_warn, float clock);

void draw_status_hud(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                     float clock, float hud_alpha = 1.0f);

void draw_skull_crucible(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                         float clock, float hud_alpha = 1.0f);

void draw_skull_heal_vfx(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                         float hud_alpha = 1.0f);

void draw_skull_wisps(SDL_Renderer* renderer, const Atlas& atlas,
                      const std::vector<SkullWisp>& wisps, float cam_x, float oy,
                      float hud_alpha = 1.0f);

SDL_FRect gameover_continue_rect();

SDL_FRect gameover_menu_rect();

void draw_damage_and_gameover(SDL_Renderer* renderer, const Atlas& atlas, const Hero& hero,
                              const Progress& progress, const MenuState& menu, float mouse_x,
                              float mouse_y);

void draw_floor_card(SDL_Renderer* renderer, const Atlas& atlas, float timer);

void draw_hjkl_guide(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                     const MenuState& menu, const Settings& settings, float clock);

void draw_inscription_plaque(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                             const Hero& hero, const Progress& progress, const MenuState& menu,
                             const Settings& settings);

} // namespace uw
