#pragma once

#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/progress.hpp"
#include "vim_parser.hpp"

namespace uw {

void draw_panel(const Floor& floor, const Hero& hero, const Progress& progress,
                const vim::Parser& parser, const char* video_driver, double frame_ms);

} // namespace uw
