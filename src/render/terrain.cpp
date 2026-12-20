#include "render/terrain.hpp"

#include "core/config.hpp"

namespace uw {

bool is_broken_north_span(const Floor& floor, int x, int y) {
    if (y != kTorchRow || floor.at(x, y + 1) == Tile::Wall) {
        return false;
    }
    if ((x >= 1 && x <= 3) || (x >= floor.cols - 4 && x <= floor.cols - 2)) {
        return true;
    }
    const int mod = x % 60;
    return x > 20 && x < floor.cols - 20 && mod >= 54 && mod <= 56 &&
           floor.at(x - (mod - 54), y + 1) != Tile::Wall &&
           floor.at(x - (mod - 54) + 1, y + 1) != Tile::Wall &&
           floor.at(x - (mod - 54) + 2, y + 1) != Tile::Wall;
}

bool is_pilaster(const Floor& floor, int x, int y) {
    if (floor.at(x, y) != Tile::Wall || floor.at(x, y + 1) == Tile::Wall) {
        return false;
    }
    return y == kTorchRow && !is_broken_north_span(floor, x, y) && (x % 12 == 4);
}

bool is_torch(const Floor& floor, int x, int y) {
    if (floor.at(x, y) != Tile::Wall || floor.at(x, y + 1) == Tile::Wall) {
        return false;
    }
    if (floor.prop_at(x, y + 1) == Prop::Arch || floor.prop_at(x - 1, y + 1) == Prop::Arch ||
        floor.prop_at(x + 1, y + 1) == Prop::Arch) {
        return false;
    }
    if (is_broken_north_span(floor, x, y) || is_pilaster(floor, x, y)) {
        return false;
    }
    if (y == kTorchRow) {
        return x % 9 == 7;
    }
    return y > kTorchRow && floor.at(x, y - 1) == Tile::Wall && (x % 11 == 5);
}

bool is_side_torch_left(const Floor& floor, int x, int y) {
    return x == 0 && (y == 7 || (y >= 11 && (y - 3) % 8 == 0)) && floor.at(x, y) == Tile::Wall &&
           floor.at(x + 1, y) != Tile::Wall;
}

bool is_side_torch_right(const Floor& floor, int x, int y) {
    return x == floor.cols - 1 && (y == 9 || (y >= 12 && (y - 4) % 8 == 0)) &&
           floor.at(x, y) == Tile::Wall && floor.at(x - 1, y) != Tile::Wall;
}

bool is_alcove(const Floor& floor, int x, int y) {
    if (floor.at(x, y) != Tile::Wall || floor.at(x, y + 1) == Tile::Wall) {
        return false;
    }
    if (floor.prop_at(x, y + 1) == Prop::Arch || floor.prop_at(x - 1, y + 1) == Prop::Arch ||
        floor.prop_at(x + 1, y + 1) == Prop::Arch) {
        return false;
    }
    if (is_broken_north_span(floor, x, y) || is_pilaster(floor, x, y) || is_torch(floor, x, y)) {
        return false;
    }
    if (y == kTorchRow) {
        return x % 11 == 6;
    }
    return y > kTorchRow && floor.at(x, y - 1) == Tile::Wall && (x % 15 == 9);
}

bool is_passage_arch_left(const Floor& floor, int x, int y) {
    if (y <= kTorchRow || y >= floor.rows - 1 || x <= 0 || x + 2 >= floor.cols) {
        return false;
    }
    return floor.at(x, y) == Tile::Wall && floor.at(x + 1, y) == Tile::Wall &&
           floor.at(x - 1, y) != Tile::Wall && floor.at(x + 2, y) != Tile::Wall &&
           floor.at(x, y + 1) != Tile::Wall && floor.at(x + 1, y + 1) != Tile::Wall;
}

bool is_stair_tile(Tile tile) {
    return tile == Tile::Stairs || tile == Tile::StairsWide || tile == Tile::StairsBroken;
}

bool is_task_sigil(const Floor& floor, const Progress& progress, int x, int y) {
    const int mark = floor.marker_at(x, y);
    if (mark < 2 || mark >= kTaskCount) {
        return false;
    }
    if (progress.done[static_cast<std::size_t>(mark - 1)]) {
        return false;
    }
    const Tile kind = floor.at(x, y);
    return kind != Tile::Inscription && kind != Tile::Plate && kind != Tile::Exit;
}

} // namespace uw
