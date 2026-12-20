#include "core/floor.hpp"

#include "core/config.hpp"

#include <algorithm>
#include <string>

namespace uw {

bool prop_blocks(Prop prop) {
    switch (prop) {
    case Prop::Monolith:
    case Prop::Span:
    case Prop::Pillar:
    case Prop::BrokenPillar:
    case Prop::FallenPillar:
    case Prop::ThickPillar:
    case Prop::Sarcophagus:
    case Prop::OpenSarcophagus:
    case Prop::Headstone:
    case Prop::FrontGargoyle:
    case Prop::Gargoyle:
    case Prop::Brazier:
    case Prop::RuinRubble:
        return true;
    default:
        return false;
    }
}

bool parse_floor(std::string_view text, Floor& out) {
    std::vector<std::string> lines;
    std::string line;
    for (const char ch : text) {
        if (ch == '\n') {
            if (!line.empty()) {
                lines.push_back(line);
            }
            line.clear();
        } else if (ch != '\r') {
            line.push_back(ch);
        }
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    if (lines.empty()) {
        return false;
    }

    out.rows = static_cast<int>(lines.size());
    out.cols = 0;
    for (const std::string& row : lines) {
        out.cols = std::max(out.cols, static_cast<int>(row.size()));
    }
    const std::size_t total =
        static_cast<std::size_t>(out.cols) * static_cast<std::size_t>(out.rows);
    out.tiles.assign(total, Tile::Wall);
    out.props.assign(total, Prop::None);
    out.markers.assign(total, 0);
    out.coin_ids.assign(total, 0);
    out.thrall_spawns.clear();
    int next_coin_id = kTaskCount + 1;

    for (int y = 0; y < out.rows; ++y) {
        const std::string& row = lines[static_cast<std::size_t>(y)];
        for (int x = 0; x < out.cols; ++x) {
            const char ch =
                x < static_cast<int>(row.size()) ? row[static_cast<std::size_t>(x)] : '#';
            Tile tile = Tile::Ground;
            Prop prop = Prop::None;
            switch (ch) {
            case '#':
                tile = Tile::Wall;
                break;
            case '~':
                tile = Tile::Water;
                break;
            case '^':
                tile = Tile::Void;
                break;
            case 's':
                tile = Tile::Plate;
                break;
            case 'G':
                tile = Tile::Gate;
                break;
            case 'E':
                tile = Tile::Exit;
                prop = Prop::Arch;
                out.markers[out.index(x, y)] = kTaskCount;
                break;
            case 'e':
                tile = Tile::Exit;
                break;
            case 'I':
                tile = Tile::Inscription;
                break;
            case '=':
                tile = Tile::Stairs;
                break;
            case '[':
                tile = Tile::StairsWide;
                break;
            case ']':
                tile = Tile::StairsBroken;
                break;
            case '$':
                if (next_coin_id <= 31) {
                    out.coin_ids[out.index(x, y)] = next_coin_id++;
                }
                break;
            case 'M':
                prop = Prop::Monolith;
                break;
            case 'm':
            case 'T':
                prop = Prop::Span;
                break;
            case 'P':
                prop = Prop::Pillar;
                break;
            case 'prop':
                prop = Prop::BrokenPillar;
                break;
            case 'f':
                prop = Prop::FallenPillar;
                break;
            case 'q':
                prop = Prop::ThickPillar;
                break;
            case 'S':
                prop = Prop::Sarcophagus;
                break;
            case 'O':
                prop = Prop::OpenSarcophagus;
                break;
            case 'v':
                prop = Prop::Headstone;
                break;
            case 'H':
                prop = Prop::FrontGargoyle;
                break;
            case 'g':
                prop = Prop::Gargoyle;
                break;
            case 'B':
                prop = Prop::Brazier;
                break;
            case 'r':
                prop = Prop::Rubble;
                break;
            case 'R':
                prop = Prop::RuinRubble;
                break;
            case 'X':
                out.thrall_spawns.push_back(SpawnPoint{x, y});
                break;
            default:
                break;
            }
            const std::size_t mark = kMarks.find(ch);
            if (mark != std::string_view::npos) {
                const int mark_num = static_cast<int>(mark) + 1;
                out.markers[out.index(x, y)] = mark_num;
                if (mark_num == 4 || mark_num == 5 || mark_num == 7 || mark_num == 9) {
                    out.coin_ids[out.index(x, y)] = mark_num;
                }
                if (ch == '@') {
                    out.spawn_x = x;
                    out.spawn_y = y;
                    tile = Tile::Water;
                }
            }
            out.tiles[out.index(x, y)] = tile;
            out.props[out.index(x, y)] = prop;
        }
    }
    return true;
}

} // namespace uw
