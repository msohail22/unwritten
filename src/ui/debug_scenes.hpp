#pragma once

#include "core/hero.hpp"
#include "core/progress.hpp"
#include "game/thrall.hpp"
#include "sys/save.hpp"
#include "ui/screen_state.hpp"

#include <string>
#include <vector>

namespace uw {

void apply_screen_arg(int argc, char** argv, MenuState& menu, Settings& settings,
                      Progress& progress, Hero& hero, std::vector<Thrall>& thralls,
                      std::vector<SkullWisp>& skull_wisps, bool& freeze_combat_preview,
                      std::string& shot_path);

} // namespace uw
