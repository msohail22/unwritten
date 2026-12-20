#pragma once

#include "core/hero.hpp"
#include "core/progress.hpp"
#include "game/thrall.hpp"
#include "ui/screen_state.hpp"

#include <vector>

namespace uw {

void apply_screen_arg(int argc, char** argv, MenuState& menu, Progress& progress, Hero& hero,
                      std::vector<Thrall>& thralls, bool& freeze_combat_preview);

} // namespace uw
