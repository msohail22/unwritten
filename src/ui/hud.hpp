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

namespace uw {

void draw_ui(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
             const Progress& progress, const vim::Parser& parser, ControlMode control_mode,
             bool cmd_mode, const std::string& cmd_buf, const std::string& cmd_msg, float cmd_msg_t,
             bool cmd_msg_warn, float clock);

void draw_status_hud(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress);

SDL_FRect gameover_continue_rect();

SDL_FRect gameover_menu_rect();

void draw_damage_and_gameover(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                              const MenuState& menu, float mouse_x, float mouse_y);

void draw_floor_card(SDL_Renderer* renderer, const Atlas& atlas, float timer);

void draw_hjkl_guide(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                     const MenuState& menu, const Settings& settings, float clock);

void draw_inscription_plaque(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                             const Hero& hero, const Progress& progress, const MenuState& menu,
                             const Settings& settings);

} // namespace uw
