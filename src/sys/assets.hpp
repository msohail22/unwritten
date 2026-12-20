#pragma once

#include "core/floor.hpp"

#include <string>

namespace uw {

std::string asset_path(const char* rel);

bool load_floor(const char* path, Floor& out);

} // namespace uw
