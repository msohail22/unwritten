#include "ui/menu_internal.hpp"

#include "render/text.hpp"
#include "render/world.hpp"
#include "sys/input.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace uw {

void apply_settings(SDL_Window* window, SDL_Renderer* renderer, Audio& audio,
                    const Settings& settings) {
    SDL_SetWindowFullscreen(window, settings.fullscreen);
    SDL_SetRenderVSync(renderer, settings.vsync ? 1 : 0);
    audio.set_volume(settings.master_volume, settings.sfx_volume);
}

void start_or_load_slot(int idx, const Floor& floor, const std::filesystem::path& save_dir,
                        std::array<SaveSlot, kSaveSlotCount>& slots, Settings& settings, Hero& hero,
                        std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                        MenuState& menu) {
    menu.active_slot = idx;
    settings.last_slot = idx;
    save_settings(save_dir, settings);
    parser = vim::Parser(kAbilityBase);
    progress = Progress{};
    hero.spawn(floor);
    thralls = spawn_thralls(floor);
    menu.wrong_key_flash = 0.0f;
    menu.step_learned_t = 0.0f;

    const SaveSlot& slot = slots[static_cast<std::size_t>(idx)];
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.cmd_msg.clear();
    menu.cmd_msg_t = 0.0f;
    if (slot.occupied) {
        progress.presses = slot.presses;
        progress.falls = slot.falls;
        progress.lives = std::clamp(slot.lives, 1, kMaxLives);
        progress.skull_kills = std::clamp(slot.skull_kills, 0, kSkullMaxKills);
        progress.coins = slot.coins;
        progress.coin_mask = slot.coin_mask;
        progress.step_mask = slot.step_mask;
        progress.finished = slot.finished;
        progress.dirty = false;
        for (int task = 0; task < kTaskCount; ++task) {
            progress.done[static_cast<std::size_t>(task)] =
                (slot.done_mask & (1U << static_cast<unsigned>(task))) != 0U;
        }
        if (floor.inside(slot.hero_x, slot.hero_y) &&
            floor.is_walkable(slot.hero_x, slot.hero_y, false)) {
            hero.tile_x = slot.hero_x;
            hero.tile_y = slot.hero_y;
            hero.from_x = slot.hero_x;
            hero.from_y = slot.hero_y;
        }
        menu.floor_card_t = kFloorCardDuration;
        menu.screen = Screen::Playing;
    } else {
        write_slot(save_dir, idx, hero, progress, slots);
        progress.dirty = false;
        menu.intro_slide = 0;
        menu.intro_t = 0.0f;
        menu.intro_exiting = false;
        menu.intro_exit_t = 0.0f;
        menu.floor_card_t = 0.0f;
        menu.screen = Screen::Intro;
    }
}

void activate_title_item(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Settings& settings,
                         Hero& hero, std::vector<Thrall>& thralls, Progress& progress,
                         vim::Parser& parser, MenuState& menu, bool& running) {
    const std::string_view chosen(title_item_label(slots, menu.title_sel));
    if (chosen == "CONTINUE") {
        const int idx = find_continue_slot(slots, settings.last_slot);
        if (idx >= 0) {
            start_or_load_slot(idx, floor, save_dir, slots, settings, hero, thralls, progress,
                               parser, menu);
        }
    } else if (chosen == "NEW GAME") {
        menu.confirm_delete = false;
        menu.screen = Screen::SaveSlots;
    } else if (chosen == "SETTINGS") {
        menu.settings_tab = 0;
        menu.settings_sel = 0;
        menu.settings_return = Screen::Title;
        menu.screen = Screen::Settings;
    } else if (chosen == "QUIT") {
        running = false;
    }
}

void restart_after_death(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                         std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                         MenuState& menu) {
    const std::uint8_t learned = progress.step_mask;
    progress = Progress{};
    progress.step_mask = learned;
    parser = vim::Parser(kAbilityBase);
    hero.spawn(floor);
    thralls = spawn_thralls(floor);
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.cmd_msg.clear();
    menu.cmd_msg_t = 0.0f;
    menu.gameover_sel = 0;
    menu.floor_card_t = kFloorCardDuration;
    if (menu.active_slot >= 0) {
        write_slot(save_dir, menu.active_slot, hero, progress, slots);
    }
}

void activate_pause_item(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                         std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                         MenuState& menu, bool& running) {
    if (menu.pause_sel == 0) {
        menu.screen = Screen::Playing;
    } else if (menu.pause_sel == 1) {
        progress = Progress{};
        parser = vim::Parser(kAbilityBase);
        hero.spawn(floor);
        thralls = spawn_thralls(floor);
        if (menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        menu.floor_card_t = kFloorCardDuration;
        menu.screen = Screen::Playing;
    } else if (menu.pause_sel == 2) {
        menu.settings_tab = 0;
        menu.settings_sel = 0;
        menu.settings_return = Screen::Pause;
        menu.screen = Screen::Settings;
    } else if (menu.pause_sel == 3) {
        if (menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        menu.title_sel = 0;
        menu.screen = Screen::Title;
    } else if (menu.pause_sel == 4) {
        if (menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        running = false;
    }
}

} // namespace uw
