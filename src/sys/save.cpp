#include "sys/save.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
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
    std::FILE* fp = std::fopen(tmp.string().c_str(), "wb");
    if (fp == nullptr) {
        return false;
    }
    const std::size_t written = std::fwrite(content.data(), 1, content.size(), fp);
    const int closed = std::fclose(fp);
    if (written != content.size() || closed != 0) {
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

void load_settings(const std::filesystem::path& dir, Settings& s) {
    std::string text;
    if (!read_text_file(dir / "settings.cfg", text)) {
        return;
    }
    int v = 0;
    if (parse_kv_int(text, "master", v)) {
        s.master_volume = std::clamp(v, 0, 100);
    }
    if (parse_kv_int(text, "sfx", v)) {
        s.sfx_volume = std::clamp(v, 0, 100);
    }
    if (parse_kv_int(text, "music", v)) {
        s.music_volume = std::clamp(v, 0, 100);
    }
    if (parse_kv_int(text, "fullscreen", v)) {
        s.fullscreen = v != 0;
    }
    if (parse_kv_int(text, "vsync", v)) {
        s.vsync = v != 0;
    }
    if (parse_kv_int(text, "key_hints", v)) {
        s.key_hints = v != 0;
    }
    if (parse_kv_int(text, "auto_save", v)) {
        s.auto_save = v != 0;
    }
    if (parse_kv_int(text, "last_slot", v)) {
        s.last_slot = std::clamp(v, -1, kSaveSlotCount - 1);
    }
}

void save_settings(const std::filesystem::path& dir, const Settings& s) {
    char buf[256]{};
    SDL_snprintf(buf, sizeof(buf),
                 "version=1\nmaster=%d\nsfx=%d\nmusic=%d\nfullscreen=%d\nvsync=%d\nkey_hints=%d\n"
                 "auto_save=%d\nlast_slot=%d\n",
                 s.master_volume, s.sfx_volume, s.music_volume, s.fullscreen ? 1 : 0,
                 s.vsync ? 1 : 0, s.key_hints ? 1 : 0, s.auto_save ? 1 : 0, s.last_slot);
    write_text_atomic(dir / "settings.cfg", buf);
}

std::filesystem::path slot_file(const std::filesystem::path& dir, int idx) {
    char name[32]{};
    SDL_snprintf(name, sizeof(name), "slot_%d.sav", idx + 1);
    return dir / name;
}

void load_slots(const std::filesystem::path& dir, std::array<SaveSlot, kSaveSlotCount>& slots) {
    for (int i = 0; i < kSaveSlotCount; ++i) {
        SaveSlot& slot = slots[static_cast<std::size_t>(i)];
        slot = SaveSlot{};
        std::string text;
        if (!read_text_file(slot_file(dir, i), text)) {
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
    for (int i = 0; i < kTaskCount; ++i) {
        if (progress.done[static_cast<std::size_t>(i)]) {
            mask |= (1U << static_cast<unsigned>(i));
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
    slot.coins = progress.coins;
    slot.done_mask = mask;
    slot.coin_mask = progress.coin_mask;
    slot.step_mask = progress.step_mask;
    slot.finished = progress.finished;

    char buf[320]{};
    SDL_snprintf(buf, sizeof(buf),
                 "version=1\nfloor=%d\nhero_x=%d\nhero_y=%d\npresses=%d\nfalls=%d\nlives=%d\n"
                 "coins=%d\ndone_mask=%u\ncoin_mask=%u\nstep_mask=%u\nfinished=%d\n",
                 slot.floor_num, slot.hero_x, slot.hero_y, slot.presses, slot.falls, slot.lives,
                 slot.coins, slot.done_mask, slot.coin_mask, static_cast<unsigned>(slot.step_mask),
                 slot.finished ? 1 : 0);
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
    for (int i = 0; i < kSaveSlotCount; ++i) {
        if (slots[static_cast<std::size_t>(i)].occupied) {
            return i;
        }
    }
    return -1;
}

} // namespace uw
