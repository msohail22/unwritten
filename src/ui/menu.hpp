#pragma once

#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"
#include "game/thrall.hpp"
#include "render/atlas.hpp"
#include "sys/audio.hpp"
#include "sys/save.hpp"
#include "ui/screen_state.hpp"
#include "vim_parser.hpp"

#include <SDL3/SDL.h>

#include <array>
#include <filesystem>
#include <vector>

namespace uw {

float intro_slide_ready_time(int slide);

int title_item_count(const std::array<SaveSlot, kSaveSlotCount>& slots);

const char* title_item_label(const std::array<SaveSlot, kSaveSlotCount>& slots, int index);

SDL_FRect title_row_rect(int count, int row);

SDL_FRect slot_card_rect(int slot);

SDL_FRect slot_erase_rect(int slot);

SDL_FRect slot_back_rect();

SDL_FRect slot_confirm_rect();

SDL_FRect slot_cancel_rect();

int settings_row_count(int tab);

SDL_FRect settings_tab_rect(int tab);

SDL_FRect settings_row_rect(int tab, int row);

SDL_FRect settings_bar_rect(int tab, int row_index);

SDL_FRect pause_row_rect(int row);

void draw_title_backdrop(SDL_Renderer* renderer, const Atlas& atlas, float clock);

void draw_splash_screen(SDL_Renderer* renderer, const Atlas& atlas, float splash_t,
                        bool splash_exiting, float splash_exit_t, float clock);

void draw_title_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       const std::array<SaveSlot, kSaveSlotCount>& slots, float clock);

void draw_slots_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       const std::array<SaveSlot, kSaveSlotCount>& slots, float mouse_x,
                       float mouse_y, float clock);

void draw_settings_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                          const Settings& settings, const char* gamepad_name,
                          bool gamepad_connected);

void draw_pause_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       float clock);

void draw_intro_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       float clock);

void apply_settings(SDL_Window* window, SDL_Renderer* renderer, Audio& audio,
                    const Settings& settings);

void start_or_load_slot(int idx, const Floor& floor, const std::filesystem::path& save_dir,
                        std::array<SaveSlot, kSaveSlotCount>& slots, Settings& settings, Hero& hero,
                        std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                        MenuState& menu);

void activate_title_item(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Settings& settings,
                         Hero& hero, std::vector<Thrall>& thralls, Progress& progress,
                         vim::Parser& parser, MenuState& menu, bool& running);

void restart_after_death(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                         std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                         MenuState& menu);

void activate_pause_item(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                         std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                         MenuState& menu, bool& running);

} // namespace uw
