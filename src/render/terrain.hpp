#pragma once

#include "core/floor.hpp"
#include "core/progress.hpp"

namespace uw {

bool is_broken_north_span(const Floor& floor, int x, int y);

bool is_pilaster(const Floor& floor, int x, int y);

bool is_torch(const Floor& floor, int x, int y);

bool is_side_torch_left(const Floor& floor, int x, int y);

bool is_side_torch_right(const Floor& floor, int x, int y);

bool is_alcove(const Floor& floor, int x, int y);

bool is_passage_arch_left(const Floor& floor, int x, int y);

bool is_stair_tile(Tile tile);

bool is_task_sigil(const Floor& floor, const Progress& progress, int x, int y);

} // namespace uw
