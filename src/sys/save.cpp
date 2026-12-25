#include "sys/save.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>

namespace uw {

std::filesystem::path pref_dir() {
    char* raw = SDL_GetPrefPath("unwritten", "unwritten");
    if (raw != nullptr) {
        std::filesystem::path dir(raw);
        SDL_free(raw);
        return dir;
    }
    return std::filesystem::current_path();
}

bool write_text_atomic(const std::filesystem::path& target, const std::string& content) {
    std::error_code ec;
    std::filesystem::create_directories(target.parent_path(), ec);
    std::filesystem::path tmp = target;
    tmp += ".tmp";
    if (!SDL_SaveFile(tmp.string().c_str(), content.data(), content.size())) {
        std::filesystem::remove(tmp, ec);
        return false;
    }
    std::filesystem::rename(tmp, target, ec);
    return !ec;
}

bool read_text_file(const std::filesystem::path& target, std::string& out) {
    std::size_t size = 0;
    void* raw = SDL_LoadFile(target.string().c_str(), &size);
    if (raw == nullptr) {
        return false;
    }
    out.assign(static_cast<const char*>(raw), size);
    SDL_free(raw);
    return true;
}

bool parse_kv_int(const std::string& text, std::string_view key, int& out) {
    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t eol = text.find('\n', pos);
        const std::size_t end = eol == std::string::npos ? text.size() : eol;
        const std::string_view line(text.data() + pos, end - pos);
        if (line.size() > key.size() + 1 && line.substr(0, key.size()) == key &&
            line[key.size()] == '=') {
            const std::string val(line.substr(key.size() + 1));
            char* tail = nullptr;
            const long parsed = std::strtol(val.c_str(), &tail, 10);
            if (tail != val.c_str()) {
                out = static_cast<int>(parsed);
                return true;
            }
        }
        pos = end + 1;
    }
    return false;
}

void load_settings(const std::filesystem::path& dir, Settings& settings) {
    std::string text;
    if (!read_text_file(dir / "settings.cfg", text)) {
        return;
    }
    int value = 0;
    if (parse_kv_int(text, "master", value)) {
        settings.master_volume = std::clamp(value, 0, 100);
    }
    if (parse_kv_int(text, "sfx", value)) {
        settings.sfx_volume = std::clamp(value, 0, 100);
    }
    if (parse_kv_int(text, "music", value)) {
        settings.music_volume = std::clamp(value, 0, 100);
    }
    if (parse_kv_int(text, "fullscreen", value)) {
        settings.fullscreen = value != 0;
    }
    if (parse_kv_int(text, "vsync", value)) {
        settings.vsync = value != 0;
    }
    if (parse_kv_int(text, "key_hints", value)) {
        settings.key_hints = value != 0;
    }
    if (parse_kv_int(text, "auto_save", value)) {
        settings.auto_save = value != 0;
    }
    if (parse_kv_int(text, "control_mode", value)) {
        settings.control_mode = control_mode_from_int(value);
    }
    if (parse_kv_int(text, "deadzone", value)) {
        settings.controller_deadzone = clamp_deadzone_pct(value);
    }
    if (parse_kv_int(text, "rumble", value)) {
        settings.controller_rumble = value != 0;
    }
    if (parse_kv_int(text, "last_slot", value)) {
        settings.last_slot = std::clamp(value, -1, kSaveSlotCount - 1);
    }
}

void save_settings(const std::filesystem::path& dir, const Settings& settings) {
    char buf[320]{};
    SDL_snprintf(buf, sizeof(buf),
                 "version=1\nmaster=%d\nsfx=%d\nmusic=%d\nfullscreen=%d\nvsync=%d\nkey_hints=%d\n"
                 "auto_save=%d\ncontrol_mode=%d\ndeadzone=%d\nrumble=%d\nlast_slot=%d\n",
                 settings.master_volume, settings.sfx_volume, settings.music_volume,
                 settings.fullscreen ? 1 : 0, settings.vsync ? 1 : 0, settings.key_hints ? 1 : 0,
                 settings.auto_save ? 1 : 0, static_cast<int>(settings.control_mode),
                 settings.controller_deadzone, settings.controller_rumble ? 1 : 0,
                 settings.last_slot);
    write_text_atomic(dir / "settings.cfg", buf);
}

std::filesystem::path slot_file(const std::filesystem::path& dir, int idx) {
    char name[32]{};
    SDL_snprintf(name, sizeof(name), "slot_%d.sav", idx + 1);
    return dir / name;
}

void load_slots(const std::filesystem::path& dir, std::array<SaveSlot, kSaveSlotCount>& slots) {
    for (int slot_index = 0; slot_index < kSaveSlotCount; ++slot_index) {
        SaveSlot& slot = slots[static_cast<std::size_t>(slot_index)];
        slot = SaveSlot{};
        std::string text;
        if (!read_text_file(slot_file(dir, slot_index), text)) {
            continue;
        }
        int ver = 0;
        if (!parse_kv_int(text, "version", ver) || ver != 1) {
            continue;
        }
        slot.occupied = true;
        parse_kv_int(text, "floor", slot.floor_num);
        parse_kv_int(text, "hero_x", slot.hero_x);
        parse_kv_int(text, "hero_y", slot.hero_y);
        parse_kv_int(text, "presses", slot.presses);
        parse_kv_int(text, "falls", slot.falls);
        if (parse_kv_int(text, "lives", slot.lives)) {
            slot.lives = std::clamp(slot.lives, 1, kMaxLives);
        }
        if (parse_kv_int(text, "skull_kills", slot.skull_kills)) {
            slot.skull_kills = std::clamp(slot.skull_kills, 0, kSkullMaxKills);
        }
        parse_kv_int(text, "coins", slot.coins);
        int mask = 0;
        if (parse_kv_int(text, "done_mask", mask)) {
            slot.done_mask = static_cast<std::uint32_t>(mask);
        }
        int cmask = 0;
        if (parse_kv_int(text, "coin_mask", cmask)) {
            slot.coin_mask = static_cast<std::uint32_t>(cmask);
        }
        int smask = 0;
        if (parse_kv_int(text, "step_mask", smask)) {
            slot.step_mask = static_cast<std::uint8_t>(smask & 0x0F);
        } else if (slot.presses >= 8) {
            slot.step_mask = 0x0FU;
        }
        int fin = 0;
        if (parse_kv_int(text, "finished", fin)) {
            slot.finished = fin != 0;
        }
    }
}

void write_slot(const std::filesystem::path& dir, int idx, const Hero& hero,
                const Progress& progress, std::array<SaveSlot, kSaveSlotCount>& slots) {
    if (idx < 0 || idx >= kSaveSlotCount) {
        return;
    }
    std::uint32_t mask = 0;
    for (int task = 0; task < kTaskCount; ++task) {
        if (progress.done[static_cast<std::size_t>(task)]) {
            mask |= (1U << static_cast<unsigned>(task));
        }
    }
    SaveSlot& slot = slots[static_cast<std::size_t>(idx)];
    slot.occupied = true;
    slot.floor_num = 1;
    slot.hero_x = hero.tile_x;
    slot.hero_y = hero.tile_y;
    slot.presses = progress.presses;
    slot.falls = progress.falls;
    slot.lives = std::clamp(progress.lives, 1, kMaxLives);
    slot.skull_kills = std::clamp(progress.skull_kills, 0, kSkullMaxKills);
    slot.coins = progress.coins;
    slot.done_mask = mask;
    slot.coin_mask = progress.coin_mask;
    slot.step_mask = progress.step_mask;
    slot.finished = progress.finished;

    char buf[352]{};
    SDL_snprintf(buf, sizeof(buf),
                 "version=1\nfloor=%d\nhero_x=%d\nhero_y=%d\npresses=%d\nfalls=%d\nlives=%d\n"
                 "skull_kills=%d\ncoins=%d\ndone_mask=%u\ncoin_mask=%u\nstep_mask=%u\n"
                 "finished=%d\n",
                 slot.floor_num, slot.hero_x, slot.hero_y, slot.presses, slot.falls, slot.lives,
                 slot.skull_kills, slot.coins, slot.done_mask, slot.coin_mask,
                 static_cast<unsigned>(slot.step_mask), slot.finished ? 1 : 0);
    write_text_atomic(slot_file(dir, idx), buf);
}

void erase_slot(const std::filesystem::path& dir, int idx,
                std::array<SaveSlot, kSaveSlotCount>& slots) {
    if (idx < 0 || idx >= kSaveSlotCount) {
        return;
    }
    std::error_code ec;
    std::filesystem::remove(slot_file(dir, idx), ec);
    slots[static_cast<std::size_t>(idx)] = SaveSlot{};
}

int find_continue_slot(const std::array<SaveSlot, kSaveSlotCount>& slots, int preferred) {
    if (preferred >= 0 && preferred < kSaveSlotCount &&
        slots[static_cast<std::size_t>(preferred)].occupied) {
        return preferred;
    }
    for (int slot = 0; slot < kSaveSlotCount; ++slot) {
        if (slots[static_cast<std::size_t>(slot)].occupied) {
            return slot;
        }
    }
    return -1;
}

} // namespace uw
