#include "core/floor.hpp"

#include <cassert>
#include <string_view>

using uw::Floor;
using uw::parse_floor;
using uw::Prop;
using uw::Tile;

int main() {
    {
        Floor f{};
        assert(!parse_floor("", f));
    }

    {
        Floor f{};
        assert(parse_floor("###\n#.#\n###\n", f));
        assert(f.cols == 3);
        assert(f.rows == 3);
        assert(f.at(0, 0) == Tile::Wall);
        assert(f.at(1, 1) == Tile::Ground);
        assert(f.at(-1, 0) == Tile::Wall);
        assert(f.at(99, 99) == Tile::Wall);
        assert(!f.inside(3, 0));
        assert(f.is_walkable(1, 1, false));
        assert(!f.is_walkable(0, 0, false));
    }

    {
        Floor f{};
        assert(parse_floor("#@#\n#~#\n", f));
        assert(f.spawn_x == 1);
        assert(f.spawn_y == 0);
        assert(f.at(1, 0) == Tile::Water);
        assert(f.marker_at(1, 0) == 1);
    }

    {
        Floor f{};
        assert(parse_floor("#G#\n#P#\n", f));
        assert(!f.is_walkable(1, 0, false));
        assert(f.is_walkable(1, 0, true));
        assert(f.prop_at(1, 1) == Prop::Pillar);
        assert(!f.is_walkable(1, 1, true));
    }

    {
        Floor f{};
        assert(parse_floor("..\n..X.\n", f));
        assert(f.cols == 4);
        assert(f.at(2, 0) == Tile::Wall);
        assert(f.thrall_spawns.size() == 1);
        assert(f.thrall_spawns[0].x == 2);
        assert(f.thrall_spawns[0].y == 1);
    }

    {
        Floor f{};
        assert(parse_floor("$$\n", f));
        assert(f.coin_id_at(0, 0) != 0);
        assert(f.coin_id_at(1, 0) != f.coin_id_at(0, 0));
    }

    return 0;
}
