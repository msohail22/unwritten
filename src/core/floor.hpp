#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace uw {

enum class Tile : std::uint8_t {
    Wall,
    Ground,
    Water,
    Void,
    Plate,
    Gate,
    Exit,
    Inscription,
    Stairs,
    StairsWide,
    StairsBroken
};

enum class Prop : std::uint8_t {
    None,
    Monolith,
    Span,
    Pillar,
    BrokenPillar,
    FallenPillar,
    ThickPillar,
    Sarcophagus,
    OpenSarcophagus,
    Headstone,
    FrontGargoyle,
    Gargoyle,
    Brazier,
    Rubble,
    RuinRubble,
    Arch
};

bool prop_blocks(Prop prop);

struct SpawnPoint {
    int x = 0;
    int y = 0;
};

struct Floor {
    int cols = 0;
    int rows = 0;
    int spawn_x = 1;
    int spawn_y = 1;
    std::vector<Tile> tiles;
    std::vector<Prop> props;
    std::vector<int> markers;
    std::vector<int> coin_ids;
    std::vector<SpawnPoint> thrall_spawns;

    std::size_t index(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(cols) +
               static_cast<std::size_t>(x);
    }

    bool inside(int x, int y) const { return x >= 0 && x < cols && y >= 0 && y < rows; }

    Tile at(int x, int y) const { return inside(x, y) ? tiles[index(x, y)] : Tile::Wall; }

    Prop prop_at(int x, int y) const { return inside(x, y) ? props[index(x, y)] : Prop::None; }

    int marker_at(int x, int y) const { return inside(x, y) ? markers[index(x, y)] : 0; }

    int coin_id_at(int x, int y) const { return inside(x, y) ? coin_ids[index(x, y)] : 0; }

    bool is_walkable(int x, int y, bool gate_open) const {
        if (prop_blocks(prop_at(x, y))) {
            return false;
        }
        switch (at(x, y)) {
        case Tile::Wall:
            return false;
        case Tile::Gate:
            return gate_open;
        default:
            return true;
        }
    }
};

bool parse_floor(std::string_view text, Floor& out);

} // namespace uw
