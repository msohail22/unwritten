#include "core/floor.hpp"

#include <cassert>
#include <string_view>

using uw::Floor;
using uw::parse_floor;
using uw::Prop;
using uw::Tile;

int main() {
    {
        Floor floor_grid{};
        assert(!parse_floor("", floor_grid));
    }

    {
        Floor floor_grid{};
        assert(parse_floor("###\n#.#\n###\n", floor_grid));
        assert(floor_grid.cols == 3);
        assert(floor_grid.rows == 3);
        assert(floor_grid.at(0, 0) == Tile::Wall);
        assert(floor_grid.at(1, 1) == Tile::Ground);
        assert(floor_grid.at(-1, 0) == Tile::Wall);
        assert(floor_grid.at(99, 99) == Tile::Wall);
        assert(!floor_grid.inside(3, 0));
        assert(floor_grid.is_walkable(1, 1, false));
        assert(!floor_grid.is_walkable(0, 0, false));
    }

    {
        Floor floor_grid{};
        assert(parse_floor("#@#\n#~#\n", floor_grid));
        assert(floor_grid.spawn_x == 1);
        assert(floor_grid.spawn_y == 0);
        assert(floor_grid.at(1, 0) == Tile::Water);
        assert(floor_grid.marker_at(1, 0) == 1);
    }

    {
        Floor floor_grid{};
        assert(parse_floor("#G#\n#P#\n", floor_grid));
        assert(!floor_grid.is_walkable(1, 0, false));
        assert(floor_grid.is_walkable(1, 0, true));
        assert(floor_grid.prop_at(1, 1) == Prop::Pillar);
        assert(!floor_grid.is_walkable(1, 1, true));
    }

    {
        Floor floor_grid{};
        assert(parse_floor("..\n..X.\n", floor_grid));
        assert(floor_grid.cols == 4);
        assert(floor_grid.at(2, 0) == Tile::Wall);
        assert(floor_grid.thrall_spawns.size() == 1);
        assert(floor_grid.thrall_spawns[0].x == 2);
        assert(floor_grid.thrall_spawns[0].y == 1);
    }

    {
        Floor floor_grid{};
        assert(parse_floor("$$\n", floor_grid));
        assert(floor_grid.coin_id_at(0, 0) != 0);
        assert(floor_grid.coin_id_at(1, 0) != floor_grid.coin_id_at(0, 0));
    }

    return 0;
}
