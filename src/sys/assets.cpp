#include "sys/assets.hpp"

#include <SDL3/SDL.h>

#include <filesystem>

namespace uw {

std::string asset_path(const char* rel) {
    if (std::filesystem::exists(rel)) {
        return rel;
    }
    const char* base = SDL_GetBasePath();
    if (base != nullptr) {
        std::filesystem::path dir(base);
        if (dir.filename().empty()) {
            dir = dir.parent_path();
        }
        const std::filesystem::path up = dir.parent_path();
        for (const std::filesystem::path& root :
             {dir, up, up / "share" / "unwritten", up / "Resources"}) {
            const std::filesystem::path alt = root / rel;
            if (std::filesystem::exists(alt)) {
                return alt.string();
            }
        }
    }
    return rel;
}

bool load_floor(const char* path, Floor& out) {
    std::size_t size = 0;
    const std::string resolved = asset_path(path);
    void* raw = SDL_LoadFile(resolved.c_str(), &size);
    if (raw == nullptr) {
        return false;
    }
    const std::string text(static_cast<const char*>(raw), size);
    SDL_free(raw);
    return parse_floor(text, out);
}

} // namespace uw
