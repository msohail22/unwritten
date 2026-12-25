#pragma once

#include "core/config.hpp"
#include "core/controls.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace uw {

constexpr int kSaveSlotCount = 3;

struct Settings {
    int master_volume = 80;
    int sfx_volume = 100;
    int music_volume = 70;
    bool fullscreen = true;
    bool vsync = true;
    bool key_hints = true;
    bool auto_save = false;
    ControlMode control_mode = ControlMode::Vim;
    int controller_deadzone = kDefaultDeadzonePct;
    bool controller_rumble = true;
    int last_slot = -1;
};

struct SaveSlot {
    bool occupied = false;
    int floor_num = 1;
    int hero_x = 1;
    int hero_y = 1;
    int presses = 0;
    int falls = 0;
    int lives = kMaxLives;
    int skull_kills = 0;
    int coins = 0;
    std::uint32_t done_mask = 0;
    std::uint32_t coin_mask = 0;
    std::uint8_t step_mask = 0;
    bool finished = false;

    int cleared() const {
        int count = 0;
        for (int task = 0; task < kTaskCount; ++task) {
            if ((done_mask & (1U << static_cast<unsigned>(task))) != 0U) {
                ++count;
            }
        }
        return count;
    }
};

std::filesystem::path pref_dir();

bool write_text_atomic(const std::filesystem::path& target, const std::string& content);

bool read_text_file(const std::filesystem::path& target, std::string& out);

bool parse_kv_int(const std::string& text, std::string_view key, int& out);

void load_settings(const std::filesystem::path& dir, Settings& settings);

void save_settings(const std::filesystem::path& dir, const Settings& settings);

std::filesystem::path slot_file(const std::filesystem::path& dir, int idx);

void load_slots(const std::filesystem::path& dir, std::array<SaveSlot, kSaveSlotCount>& slots);

void write_slot(const std::filesystem::path& dir, int idx, const Hero& hero,
                const Progress& progress, std::array<SaveSlot, kSaveSlotCount>& slots);

void erase_slot(const std::filesystem::path& dir, int idx,
                std::array<SaveSlot, kSaveSlotCount>& slots);

int find_continue_slot(const std::array<SaveSlot, kSaveSlotCount>& slots, int preferred);

} // namespace uw
