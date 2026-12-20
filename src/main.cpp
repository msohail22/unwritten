#include "vim_parser.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <tracy/Tracy.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr int kWindowWidth = 1920;
constexpr int kWindowHeight = 1080;
constexpr int kLogicalWidth = 1920;
constexpr int kLogicalHeight = 1080;
constexpr double kFixedStepSeconds = 1.0 / 60.0;
constexpr double kMaxFrameDeltaSeconds = 0.25;

constexpr float kTileW = 64.0f;
constexpr float kTileH = 54.0f;
constexpr float kWallFaceH = 58.0f;
constexpr float kNorthWallH = 114.0f;
constexpr float kInnerWallH = 66.0f;
constexpr float kSideWallW = 52.0f;
constexpr float kHeroCellW = 64.0f;
constexpr float kHeroRunCellW = 96.0f;
constexpr float kHeroCellH = 96.0f;
constexpr float kHeroAttackCellW = 160.0f;
constexpr float kHeroAttackCellH = 144.0f;
constexpr float kHeroAttackFootX = 80.0f;
constexpr float kHeroAttackFootY = 122.0f;
constexpr float kHeroAttackFrameDur = 0.085f;
constexpr float kHeroAttackRange = 2.25f;
constexpr float kHeroAttackHalfWidth = 0.95f;
constexpr float kHeroInvulnDuration = 0.90f;
constexpr float kThrallWalkCellW = 96.0f;
constexpr float kThrallWalkCellH = 108.0f;
constexpr float kThrallWalkFootX = 48.0f;
constexpr float kThrallWalkFootY = 102.0f;
constexpr float kThrallCombatCellW = 128.0f;
constexpr float kThrallCombatCellH = 128.0f;
constexpr float kThrallCombatFootX = 64.0f;
constexpr float kThrallCombatFootY = 116.0f;
constexpr int kThrallMaxHp = 2;
constexpr float kThrallAggroRange = 7.0f;
constexpr float kThrallDeaggroRange = 11.0f;
constexpr float kThrallMeleeRange = 1.35f;
constexpr float kThrallHitRange = 1.75f;
constexpr float kThrallPatrolSpeed = 1.55f;
constexpr float kThrallChaseSpeed = 2.55f;
constexpr float kThrallWalkAnimFps = 7.5f;
constexpr float kThrallAttackFrameDur = 0.12f;
constexpr float kThrallAttackCooldown = 0.75f;
constexpr float kThrallDeathFrameDur = 0.12f;
constexpr float kThrallAshHold = 4.0f;
constexpr float kThrallAshFade = 1.0f;
constexpr int kFloorCount = 2;
constexpr int kChainPrice = 8;
constexpr int kDealerSlideCount = 5;

struct FloorMeta {
    const char* path;
    const char* code;
    const char* title;
    const char* title_mixed;
};

constexpr std::array<FloorMeta, kFloorCount> kFloors = {{
    {"assets/floors/floor-01.txt", "FLOOR 01", "THE WAKING FLOOR", "The Waking Floor"},
    {"assets/floors/floor-02.txt", "FLOOR 02", "THE ASHEN GALLERY", "The Ashen Gallery"},
}};

const FloorMeta& floor_meta(int floor_num) {
    const int idx = std::clamp(floor_num - 1, 0, kFloorCount - 1);
    return kFloors[static_cast<std::size_t>(idx)];
}

std::uint32_t abilities_for(bool has_chain) {
    return has_chain ? (vim::kAbilityMove | vim::kAbilityDelete) : vim::kAbilityMove;
}
constexpr float kHeroFootAnchor = 0.72f;
constexpr float kRunAnimFps = 10.5f;
constexpr float kWaterAnimFps = 7.0f;
constexpr float kPassageArchW = 128.0f;
constexpr float kPassageArchH = 90.0f;
constexpr float kGlyphSize = 20.0f;
constexpr float kGlyphStep = 17.0f;
constexpr int kHeroFrames = 4;
constexpr float kMoveDuration = 0.16f;
constexpr float kWaterMoveDuration = 0.22f;
constexpr float kFlameFps = 12.0f;
constexpr int kFlameFrames = 8;
constexpr int kSideTorchFrames = 4;
constexpr float kSlowMoScale = 0.2f;
constexpr float kGateGraceSeconds = 3.2f;
constexpr float kLanternTiles = 8.5f;
constexpr float kTorchTiles = 6.2f;
constexpr int kTorchRow = 5;

constexpr int kDirS = 0;
constexpr int kDirE = 1;
constexpr int kDirN = 2;
constexpr int kDirW = 3;

constexpr int kTaskCount = 13;
constexpr int kMaxLives = 5;
constexpr float kSealCrackDuration = 0.15f;
constexpr int kCoinSpinFrames = 8;
constexpr int kCoinPickupFrames = 5;
constexpr float kCoinPickupDuration = 0.40f;
constexpr std::string_view kMarks = "@23456789abcd";

constexpr std::string_view kGlyphs =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?.,:;-_+=/\\[]()";

constexpr std::array<const char*, kTaskCount> kTaskNames = {
    "Wake",       "Leave the water",    "Read the plaque", "The alcove",
    "The pocket", "The middle chamber", "The lamp behind", "The ledge",
    "The climb",  "The long corridor",  "The plate",       "The run",
    "The exit"};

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

bool prop_blocks(Prop p) {
    switch (p) {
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

std::string asset_path(const char* rel) {
    if (std::filesystem::exists(rel)) {
        return rel;
    }
    const char* base = SDL_GetBasePath();
    if (base != nullptr) {
        std::filesystem::path dir(base);
        if (dir.filename().empty()) {
            dir = dir.parent_path();
        }
        for (const std::filesystem::path& root : {dir, dir.parent_path()}) {
            const std::filesystem::path alt = root / rel;
            if (std::filesystem::exists(alt)) {
                return alt.string();
            }
        }
    }
    return rel;
}

bool load_floor(const char* path, Floor& out) {
    std::size_t size = 0;
    const std::string resolved = asset_path(path);
    void* raw = SDL_LoadFile(resolved.c_str(), &size);
    if (raw == nullptr) {
        return false;
    }
    const std::string text(static_cast<const char*>(raw), size);
    SDL_free(raw);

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
            case 'p':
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
                    const std::size_t ux = static_cast<std::size_t>(x);
                    const bool in_water = (x > 0 && row[ux - 1U] == '~') ||
                                          (ux + 1U < row.size() && row[ux + 1U] == '~');
                    tile = in_water ? Tile::Water : Tile::Ground;
                }
            }
            out.tiles[out.index(x, y)] = tile;
            out.props[out.index(x, y)] = prop;
        }
    }
    return true;
}

vim::Key scancode_to_vim_key(SDL_Scancode scancode) {
    switch (scancode) {
    case SDL_SCANCODE_ESCAPE:
        return vim::Key::Escape;
    case SDL_SCANCODE_H:
        return vim::Key::H;
    case SDL_SCANCODE_J:
        return vim::Key::J;
    case SDL_SCANCODE_K:
        return vim::Key::K;
    case SDL_SCANCODE_L:
        return vim::Key::L;
    case SDL_SCANCODE_D:
        return vim::Key::D;
    default:
        return vim::Key::None;
    }
}

struct CoinBurst {
    int x = 0;
    int y = 0;
    float t = 0.0f;
};

struct Progress {
    std::array<bool, kTaskCount> done{};
    int floor_num = 1;
    int floor_start_coins = 0;
    int presses = 0;
    int falls = 0;
    int lives = kMaxLives;
    int coins = 0;
    std::uint32_t coin_mask = 0;
    std::uint8_t step_mask = 0;
    float gate_timer = 0.0f;
    float clear_flash = 0.0f;
    float damage_flash = 0.0f;
    float seal_crack_t = 0.0f;
    int seal_crack_idx = -1;
    float coin_glint_t = 0.0f;
    int last_task = 0;
    bool has_chain = false;
    bool sever_learned = false;
    bool dirty = false;
    bool finished = false;

    bool step_learned() const { return (step_mask & 0x0FU) == 0x0FU; }

    bool coin_present(int coin_id) const {
        return coin_id > 0 && coin_id <= 31 &&
               (coin_mask & (1U << static_cast<unsigned>(coin_id - 1))) == 0U;
    }

    int cleared() const {
        int n = 0;
        for (const bool d : done) {
            n += d ? 1 : 0;
        }
        return n;
    }

    bool ready() const {
        for (int i = 0; i < kTaskCount - 1; ++i) {
            if (!done[static_cast<std::size_t>(i)]) {
                return false;
            }
        }
        return true;
    }

    void complete(int task) {
        if (task < 1 || task > kTaskCount || done[static_cast<std::size_t>(task - 1)]) {
            return;
        }
        done[static_cast<std::size_t>(task - 1)] = true;
        last_task = task;
        clear_flash = 1.6f;
    }
};

struct Hero {
    int tile_x = 1;
    int tile_y = 1;
    int from_x = 1;
    int from_y = 1;
    int facing = kDirS;
    bool moving = false;
    float move_t = 0.0f;
    float anim_time = 0.0f;
    float run_phase = 0.0f;
    int queued_steps = 0;
    int queued_dx = 0;
    int queued_dy = 0;
    bool arrived = false;
    int arrived_x = 1;
    int arrived_y = 1;
    bool stepped = false;
    bool attacking = false;
    float attack_t = 0.0f;
    int attack_id = 0;
    float invuln_t = 0.0f;
    float hurt_flash_t = 0.0f;

    void spawn(const Floor& floor) {
        tile_x = floor.spawn_x;
        tile_y = floor.spawn_y;
        from_x = tile_x;
        from_y = tile_y;
        moving = false;
        move_t = 0.0f;
        run_phase = 0.0f;
        queued_steps = 0;
        arrived = false;
        stepped = false;
        attacking = false;
        attack_t = 0.0f;
        invuln_t = 0.0f;
        hurt_flash_t = 0.0f;
    }

    void start_attack(int dir) {
        facing = dir;
        if (moving) {
            from_x = tile_x;
            from_y = tile_y;
            moving = false;
            move_t = 0.0f;
        }
        queued_steps = 0;
        attacking = true;
        attack_t = 0.0f;
        ++attack_id;
    }

    int attack_frame() const {
        return std::clamp(static_cast<int>(attack_t / kHeroAttackFrameDur), 0, kHeroFrames - 1);
    }

    bool attack_hitbox_active() const {
        const int f = attack_frame();
        return attacking && (f == 1 || f == 2);
    }

    bool step(int dx, int dy, const Floor& floor, bool gate_open) {
        const int nx = tile_x + dx;
        const int ny = tile_y + dy;
        if (!floor.is_walkable(nx, ny, gate_open)) {
            queued_steps = 0;
            return false;
        }
        from_x = tile_x;
        from_y = tile_y;
        tile_x = nx;
        tile_y = ny;
        moving = true;
        move_t = 0.0f;
        stepped = true;
        return true;
    }

    void execute(const vim::Command& cmd, const Floor& floor, bool gate_open) {
        int dx = 0;
        int dy = 0;
        int dir = facing;
        switch (cmd.motion) {
        case vim::Motion::Left:
            dx = -1;
            dir = kDirW;
            break;
        case vim::Motion::Down:
            dy = 1;
            dir = kDirS;
            break;
        case vim::Motion::Up:
            dy = -1;
            dir = kDirN;
            break;
        case vim::Motion::Right:
            dx = 1;
            dir = kDirE;
            break;
        case vim::Motion::None:
            return;
        }
        if (cmd.op == vim::Operator::Delete) {
            if (!attacking) {
                start_attack(dir);
            }
            return;
        }
        if (attacking) {
            return;
        }
        facing = dir;
        if (moving && dx == queued_dx && dy == queued_dy) {
            queued_steps += cmd.count;
        } else {
            queued_dx = dx;
            queued_dy = dy;
            queued_steps = cmd.count;
        }
        if (!moving && step(dx, dy, floor, gate_open)) {
            --queued_steps;
        }
    }

    void update(float dt, const Floor& floor, bool gate_open) {
        anim_time += dt;
        if (invuln_t > 0.0f) {
            invuln_t = std::max(0.0f, invuln_t - dt);
        }
        if (hurt_flash_t > 0.0f) {
            hurt_flash_t = std::max(0.0f, hurt_flash_t - dt);
        }
        if (attacking) {
            attack_t += dt;
            if (attack_t >= kHeroAttackFrameDur * static_cast<float>(kHeroFrames)) {
                attacking = false;
                attack_t = 0.0f;
            }
            return;
        }
        if (!moving) {
            return;
        }
        const bool in_water = floor.at(from_x, from_y) == Tile::Water;
        const float step_dur = in_water ? kWaterMoveDuration : kMoveDuration;
        run_phase += dt * (in_water ? kWaterAnimFps : kRunAnimFps);
        move_t += dt / step_dur;
        if (move_t < 1.0f) {
            return;
        }
        const float overflow = move_t - 1.0f;
        move_t = 1.0f;
        moving = false;
        from_x = tile_x;
        from_y = tile_y;
        arrived = true;
        arrived_x = tile_x;
        arrived_y = tile_y;
        if (queued_steps > 0 && step(queued_dx, queued_dy, floor, gate_open)) {
            --queued_steps;
            move_t = std::min(overflow, 0.99f);
        }
    }

    float render_x() const {
        return moving ? static_cast<float>(from_x) + static_cast<float>(tile_x - from_x) * move_t
                      : static_cast<float>(tile_x);
    }

    float render_y() const {
        return moving ? static_cast<float>(from_y) + static_cast<float>(tile_y - from_y) * move_t
                      : static_cast<float>(tile_y);
    }
};

enum Sheet : int {
    kSheetFloor,
    kSheetEdgeShadow,
    kSheetWallTop,
    kSheetWallFace,
    kSheetWallBase,
    kSheetWallRim,
    kSheetSideWalls,
    kSheetSideTorchL,
    kSheetSideTorchR,
    kSheetBrokenTop,
    kSheetCutaway,
    kSheetRuinRubble,
    kSheetPilasters,
    kSheetGlowArch,
    kSheetGargoyle,
    kSheetWater,
    kSheetPit,
    kSheetStairs,
    kSheetInscription,
    kSheetPlateGate,
    kSheetArch,
    kSheetPillars,
    kSheetSarco,
    kSheetProps,
    kSheetTorch,
    kSheetBrazier,
    kSheetLights,
    kSheetDecals,
    kSheetScatter,
    kSheetMoss,
    kSheetOverlays,
    kSheetWalk,
    kSheetRun,
    kSheetIdle,
    kSheetHeroAttack,
    kSheetThrallWalk,
    kSheetThrallAttack,
    kSheetThrallDeath,
    kSheetPassageArch,
    kSheetInteriorWallEdges,
    kSheetSpellBox,
    kSheetMinimap,
    kSheetFont,
    kSheetTitleBackdrop,
    kSheetTitleLogo,
    kSheetSplashEmblem,
    kSheetSerifFont,
    kSheetIntro01,
    kSheetIntro02,
    kSheetIntro03,
    kSheetIntro04,
    kSheetDealer01,
    kSheetCoinSpin,
    kSheetCoinPickup,
    kSheetHudIronSeals,
    kSheetCount
};

constexpr std::array<const char*, kSheetCount> kSheetFiles = {
    "assets/art/floor01/54_seamless_floor_flagstones.png",
    "assets/art/floor01/02_floor_edge_shadow.png",
    "assets/art/floor01/03_wall_top.png",
    "assets/art/floor01/04_wall_front_face.png",
    "assets/art/floor01/05_wall_face_base.png",
    "assets/art/floor01/06_wall_lit_rim.png",
    "assets/art/floor01/50_side_walls.png",
    "assets/art/floor01/50_side_torches_left.png",
    "assets/art/floor01/50_side_torches_right.png",
    "assets/art/floor01/51_broken_walls_top.png",
    "assets/art/floor01/51_cutaway_walls.png",
    "assets/art/floor01/51_ruin_rubble.png",
    "assets/art/floor01/52_wall_pilasters.png",
    "assets/art/floor01/53_glowing_rune_exit_arch.png",
    "assets/art/floor01/55_gargoyles_side.png",
    "assets/art/floor01/08_water.png",
    "assets/art/floor01/09_pit.png",
    "assets/art/floor01/25_stairs.png",
    "assets/art/floor01/10_inscription_slab.png",
    "assets/art/floor01/11_12_pressure_plate_and_gate.png",
    "assets/art/floor01/13_14_exit_arch_and_monolith.png",
    "assets/art/floor01/15_16_17_pillars.png",
    "assets/art/floor01/18_19_20_sarcophagus_grave_gargoyle.png",
    "assets/art/floor01/21_22_23_24_torch_brazier_alcove_rubble.png",
    "assets/art/floor01/21_wall_torch_animated.png",
    "assets/art/floor01/22_floor_brazier_animated.png",
    "assets/art/floor01/28_29_30_radial_lights.png",
    "assets/art/floor01/31_32_dust_motes_and_rune_decals.png",
    "assets/art/floor01/24_27_rubble_blocks_moss.png",
    "assets/art/floor01/27_moss_tufts.png",
    "assets/art/floor01/35_36_37_motion_overlays.png",
    "assets/art/floor01/33_nameless_walk_sheet.png",
    "assets/art/floor01/33_nameless_run_sheet.png",
    "assets/art/floor01/34_nameless_idle_sheet.png",
    "assets/art/combat/hero_attack_sheet.png",
    "assets/art/combat/thrall_walk_sheet.png",
    "assets/art/combat/thrall_attack_sheet.png",
    "assets/art/combat/thrall_death_sheet.png",
    "assets/art/floor01/56_passage_arch.png",
    "assets/art/floor01/57_interior_wall_edges.png",
    "assets/art/floor01/38_spell_box_frame.png",
    "assets/art/floor01/39_minimap_frame.png",
    "assets/art/floor01/41_bitmap_font_sheet.png",
    "assets/art/ui/title_backdrop.png",
    "assets/art/ui/title_logo.png",
    "assets/art/ui/splash_emblem.png",
    "assets/art/ui/serif_font.png",
    "assets/art/ui/intro_01.png",
    "assets/art/ui/intro_02.png",
    "assets/art/ui/intro_03.png",
    "assets/art/ui/intro_04.png",
    "assets/art/ui/dealer_01.png",
    "assets/art/ui/coin_spin.png",
    "assets/art/ui/coin_pickup.png",
    "assets/art/ui/hud_iron_seals.png"};

constexpr int kSerifGlyphCount = 95;
constexpr int kSerifCols = 16;
constexpr float kSerifCellW = 48.0f;
constexpr float kSerifCellH = 64.0f;

struct Atlas {
    std::array<SDL_Texture*, kSheetCount> tex{};
    std::array<float, kSerifGlyphCount> serif_widths{};

    bool load(SDL_Renderer* renderer) {
        serif_widths.fill(22.0f);
        for (int i = 0; i < kSheetCount; ++i) {
            const std::string resolved = asset_path(kSheetFiles[static_cast<std::size_t>(i)]);
            SDL_Surface* surface = SDL_LoadPNG(resolved.c_str());
            if (surface == nullptr) {
                std::fprintf(stderr, "SDL_LoadPNG failed for %s: %s\n",
                             kSheetFiles[static_cast<std::size_t>(i)], SDL_GetError());
                return false;
            }
            tex[static_cast<std::size_t>(i)] = SDL_CreateTextureFromSurface(renderer, surface);
            SDL_DestroySurface(surface);
            if (tex[static_cast<std::size_t>(i)] == nullptr) {
                return false;
            }
            const SDL_ScaleMode mode =
                i >= kSheetTitleBackdrop ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST;
            SDL_SetTextureScaleMode(tex[static_cast<std::size_t>(i)], mode);
        }
        std::size_t wsize = 0;
        const std::string wpath = asset_path("assets/art/ui/serif_font_widths.txt");
        void* wraw = SDL_LoadFile(wpath.c_str(), &wsize);
        if (wraw != nullptr) {
            const std::string wtxt(static_cast<const char*>(wraw), wsize);
            SDL_free(wraw);
            std::size_t pos = 0;
            for (int i = 0; i < kSerifGlyphCount && pos < wtxt.size(); ++i) {
                while (pos < wtxt.size() &&
                       (wtxt[pos] == ' ' || wtxt[pos] == '\n' || wtxt[pos] == '\r')) {
                    ++pos;
                }
                if (pos >= wtxt.size()) {
                    break;
                }
                int val = 0;
                while (pos < wtxt.size() && wtxt[pos] >= '0' && wtxt[pos] <= '9') {
                    val = val * 10 + (wtxt[pos] - '0');
                    ++pos;
                }
                if (val > 0) {
                    serif_widths[static_cast<std::size_t>(i)] = static_cast<float>(val);
                }
            }
        }
        return true;
    }

    void destroy() {
        for (SDL_Texture* t : tex) {
            if (t != nullptr) {
                SDL_DestroyTexture(t);
            }
        }
    }

    SDL_Texture* operator[](Sheet s) const { return tex[static_cast<std::size_t>(s)]; }
};

bool g_greyscale = false;
bool g_panel = false;
bool g_minimap = false;

void shade(SDL_Texture* t, float light, float warm) {
    const float r = std::clamp(light * (0.76f + 0.44f * warm), 0.0f, 1.5f);
    const float g = std::clamp(light * (0.88f + 0.08f * warm), 0.0f, 1.5f);
    const float b = std::clamp(light * (1.12f - 0.42f * warm), 0.0f, 1.5f);
    float rr = r;
    float gg = g;
    float bb = b;
    if (g_greyscale) {
        const float v = (r * 0.21f + g * 0.72f + b * 0.07f);
        rr = v;
        gg = v;
        bb = v;
    }
    SDL_SetTextureColorMod(t, static_cast<Uint8>(std::min(255.0f, rr * 255.0f)),
                           static_cast<Uint8>(std::min(255.0f, gg * 255.0f)),
                           static_cast<Uint8>(std::min(255.0f, bb * 255.0f)));
}

void blit(SDL_Renderer* renderer, SDL_Texture* t, int cell, float cw, float ch,
          const SDL_FRect& dst, SDL_FlipMode flip = SDL_FLIP_NONE) {
    const SDL_FRect src{static_cast<float>(cell) * cw, 0.0f, cw, ch};
    SDL_RenderTextureRotated(renderer, t, &src, &dst, 0.0, nullptr, flip);
}

int tile_hash(int x, int y, int n) {
    const int h = (x * 73856093) ^ (y * 19349663);
    return ((h % n) + n) % n;
}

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

float point_light(float dx, float dy, float reach) {
    const float d = std::sqrt(dx * dx + dy * dy * 1.25f) / reach;
    return std::max(0.0f, 1.0f - d * d);
}

struct LightPoint {
    float x = 0.0f;
    float y = 0.0f;
    float reach = 1.0f;
    float power = 1.0f;
};

float lantern(const Hero& hero, int x, int y) {
    return point_light(static_cast<float>(x) - hero.render_x(),
                       static_cast<float>(y) - hero.render_y(), kLanternTiles);
}

enum class ThrallState : std::uint8_t { Patrol, Chase, Attack, Dying, Ash };

struct Thrall {
    float x = 0.0f;
    float y = 0.0f;
    float home_x = 0.0f;
    float home_y = 0.0f;
    float target_x = 0.0f;
    float target_y = 0.0f;
    int facing = kDirS;
    int hp = kThrallMaxHp;
    ThrallState state = ThrallState::Patrol;
    float state_t = 0.0f;
    float anim_phase = 0.0f;
    float attack_cd = 0.0f;
    float hit_flash_t = 0.0f;
    float kb_vx = 0.0f;
    float kb_vy = 0.0f;
    float kb_t = 0.0f;
    int last_hero_swing = 0;
    int patrol_step = 0;
    bool attack_did_hit = false;
    bool patrol_moving = false;
    bool removed = false;
};

int dir_from_vec(float dx, float dy) {
    if (std::abs(dx) >= std::abs(dy)) {
        return dx >= 0.0f ? kDirE : kDirW;
    }
    return dy >= 0.0f ? kDirS : kDirN;
}

bool thrall_can_stand(const Floor& floor, float wx, float wy, bool gate_open) {
    const int tx = static_cast<int>(std::round(wx));
    const int ty = static_cast<int>(std::round(wy));
    if (!floor.is_walkable(tx, ty, gate_open)) {
        return false;
    }
    const Tile tile = floor.at(tx, ty);
    return tile != Tile::Void && tile != Tile::Water;
}

std::vector<Thrall> spawn_thralls(const Floor& floor) {
    std::vector<Thrall> out;
    out.reserve(floor.thrall_spawns.size());
    for (std::size_t i = 0; i < floor.thrall_spawns.size(); ++i) {
        const SpawnPoint sp = floor.thrall_spawns[i];
        Thrall t{};
        t.x = static_cast<float>(sp.x);
        t.y = static_cast<float>(sp.y);
        t.home_x = t.x;
        t.home_y = t.y;
        t.target_x = t.x;
        t.target_y = t.y;
        t.facing = kDirW;
        t.patrol_step = static_cast<int>(i);
        out.push_back(t);
    }
    return out;
}

struct Sprite {
    float sort = 0.0f;
    SDL_Texture* tex = nullptr;
    SDL_FRect src{};
    SDL_FRect dst{};
    float light = 1.0f;
    float warm = 0.0f;
    SDL_FlipMode flip = SDL_FLIP_NONE;
    float shadow = 0.0f;
    float alpha = 1.0f;
    bool flash = false;
};

struct Lighting {
    std::vector<float> value;
    std::vector<float> warm;
    std::vector<LightPoint> sources;

    void build(const Floor& floor, const Hero& hero, float cam_x, float cam_y, float pulse) {
        const std::size_t n =
            static_cast<std::size_t>(floor.cols) * static_cast<std::size_t>(floor.rows);
        if (value.size() != n) {
            value.assign(n, 0.42f);
            warm.assign(n, 0.0f);
        }
        const int src_min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 12);
        const int src_max_x = std::min(
            floor.cols - 1,
            static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 12);
        const int src_min_y = std::max(0, static_cast<int>(std::floor(cam_y / kTileH)) - 12);
        const int src_max_y = std::min(
            floor.rows - 1,
            static_cast<int>(std::ceil((cam_y + static_cast<float>(kLogicalHeight)) / kTileH)) +
                12);

        sources.clear();
        for (int ty = src_min_y; ty <= src_max_y; ++ty) {
            for (int tx = src_min_x; tx <= src_max_x; ++tx) {
                const bool torch = is_torch(floor, tx, ty) || is_side_torch_left(floor, tx, ty) ||
                                   is_side_torch_right(floor, tx, ty);
                const bool brazier = floor.prop_at(tx, ty) == Prop::Brazier;
                const bool arch = floor.prop_at(tx, ty) == Prop::Arch;
                const bool insc = floor.at(tx, ty) == Tile::Inscription;
                if (!torch && !brazier && !arch && !insc) {
                    continue;
                }
                const float flicker =
                    0.90f + 0.10f * std::sin(pulse * 3.1f + static_cast<float>(tx * 7 + ty * 3));
                const float reach =
                    arch ? 5.2f : (insc ? 3.8f : (torch ? kTorchTiles : kTorchTiles * 0.90f));
                const float power = arch ? 0.78f : (insc ? 0.55f : 1.0f);
                sources.push_back(LightPoint{static_cast<float>(tx), static_cast<float>(ty), reach,
                                             flicker * power});
            }
        }
        const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 6);
        const int max_x = std::min(
            floor.cols - 1,
            static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 6);
        const int min_y = std::max(0, static_cast<int>(std::floor(cam_y / kTileH)) - 6);
        const int max_y = std::min(
            floor.rows - 1,
            static_cast<int>(std::ceil((cam_y + static_cast<float>(kLogicalHeight)) / kTileH)) + 6);
        for (int y = min_y; y <= max_y; ++y) {
            for (int x = min_x; x <= max_x; ++x) {
                float w = 0.0f;
                for (const LightPoint& src : sources) {
                    const float dx = static_cast<float>(x) - src.x;
                    if (std::abs(dx) > src.reach) {
                        continue;
                    }
                    const float dy = static_cast<float>(y) - src.y;
                    if (std::abs(dy) > src.reach) {
                        continue;
                    }
                    w += point_light(dx, dy, src.reach) * src.power;
                }
                const float l =
                    std::clamp(0.42f + 0.22f * lantern(hero, x, y) + 0.24f * w, 0.40f, 0.88f);
                value[floor.index(x, y)] = l;
                warm[floor.index(x, y)] = std::min(0.88f, w * 0.65f);
            }
        }
    }

    float at(const Floor& f, int x, int y) const {
        return f.inside(x, y) ? value[f.index(x, y)] : 0.12f;
    }

    float warm_at(const Floor& f, int x, int y) const {
        return f.inside(x, y) ? warm[f.index(x, y)] : 0.0f;
    }
};

float target_cam_x(const Floor& floor, const Hero& hero) {
    const float max_x =
        std::max(0.0f, static_cast<float>(floor.cols) * kTileW - static_cast<float>(kLogicalWidth));
    const float desired =
        hero.render_x() * kTileW + kTileW * 0.5f - static_cast<float>(kLogicalWidth) * 0.46f;
    return std::clamp(desired, 0.0f, max_x);
}

float target_cam_y(const Floor& floor, const Hero& hero) {
    const float max_y = std::max(0.0f, static_cast<float>(floor.rows) * kTileH -
                                           static_cast<float>(kLogicalHeight));
    const float desired =
        hero.render_y() * kTileH + kTileH * 0.5f - static_cast<float>(kLogicalHeight) * 0.64f;
    return std::clamp(desired, 0.0f, max_y);
}

SDL_FRect tile_rect(int x, int y, float cam_x, float oy) {
    return SDL_FRect{static_cast<float>(x) * kTileW - cam_x, oy + static_cast<float>(y) * kTileH,
                     kTileW, kTileH};
}

bool is_stair_tile(Tile t) {
    return t == Tile::Stairs || t == Tile::StairsWide || t == Tile::StairsBroken;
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

void draw_floor_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                     const Progress& progress, const Lighting& light, float cam_x, float oy,
                     float time) {
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 2);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 2);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 2);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 2);
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const Tile kind = floor.at(x, y);
            const bool cutaway_floor = y == floor.rows - 1 && x > 0 && x < floor.cols - 1;
            if (kind == Tile::Wall && !cutaway_floor) {
                continue;
            }
            const SDL_FRect dst = tile_rect(x, y, cam_x, oy);
            const float l =
                cutaway_floor ? light.at(floor, x, y - 1) * 0.68f : light.at(floor, x, y);
            const float w =
                cutaway_floor ? light.warm_at(floor, x, y - 1) * 0.55f : light.warm_at(floor, x, y);

            if (kind == Tile::Void) {
                SDL_Texture* ground = atlas[kSheetFloor];
                shade(ground, l, w);
                blit(renderer, ground, 0, kTileW, kTileH, dst);
                SDL_Texture* t = atlas[kSheetPit];
                const bool void_n = floor.at(x, y - 1) == Tile::Void;
                const bool void_s = floor.at(x, y + 1) == Tile::Void;
                const bool void_w = floor.at(x - 1, y) == Tile::Void;
                const bool void_e = floor.at(x + 1, y) == Tile::Void;
                const int row = !void_n ? 0 : (!void_s ? 2 : 1);
                const int col = !void_w ? 0 : (!void_e ? 2 : 1);
                shade(t, l, w);
                blit(renderer, t, row * 3 + col, kTileW, kTileH, dst);
                continue;
            }

            if (kind == Tile::Water) {
                SDL_Texture* ground = atlas[kSheetFloor];
                shade(ground, l, w);
                blit(renderer, ground, 0, kTileW, kTileH, dst);
                SDL_Texture* t = atlas[kSheetWater];
                const bool water_n = floor.at(x, y - 1) == Tile::Water;
                const bool water_s = floor.at(x, y + 1) == Tile::Water;
                const bool water_w = floor.at(x - 1, y) == Tile::Water;
                const bool water_e = floor.at(x + 1, y) == Tile::Water;
                const int row = !water_n ? 0 : (!water_s ? 2 : 1);
                const int col = !water_w ? 0 : (!water_e ? 2 : 1);
                shade(t, std::max(l * 1.04f, 0.56f), w * 0.22f);
                blit(renderer, t, row * 3 + col, kTileW, kTileH, dst);
                const float phase = std::sin(time * 2.1f + static_cast<float>(x) * 1.7f +
                                             static_cast<float>(y) * 1.3f);
                const float drift = std::cos(time * 1.3f + static_cast<float>(y) * 2.0f) * 6.0f;
                const float gx0 = dst.x + (water_w ? 8.0f : 22.0f) + drift;
                const float gy0 = dst.y + (water_n ? 14.0f : 28.0f);
                const float gw = water_e ? 24.0f : 14.0f;
                if (phase > 0.1f) {
                    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                    const Uint8 sa = static_cast<Uint8>((phase - 0.1f) * 48.0f);
                    if (g_greyscale) {
                        SDL_SetRenderDrawColor(renderer, 220, 220, 220, sa);
                    } else {
                        SDL_SetRenderDrawColor(renderer, 165, 232, 245, sa);
                    }
                    const SDL_FRect glint{gx0, gy0, gw, 2.0f};
                    SDL_RenderFillRect(renderer, &glint);
                    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
                }
                continue;
            }

            SDL_Texture* ground = atlas[kSheetFloor];
            shade(ground, l, w);
            const bool near_wall =
                floor.at(x, y - 1) == Tile::Wall || floor.at(x, y + 1) == Tile::Wall ||
                floor.at(x - 1, y) == Tile::Wall || floor.at(x + 1, y) == Tile::Wall;
            const bool near_water =
                floor.at(x - 1, y) == Tile::Water || floor.at(x + 1, y) == Tile::Water;
            const int h = tile_hash(x, y, 20);
            int gcell = 0;
            if ((near_wall || near_water) && h < 5) {
                gcell = 3;
            } else if (h < 7) {
                gcell = 0;
            } else if (h < 11) {
                gcell = 1;
            } else if (h < 15) {
                gcell = 2;
            } else if (h < 17) {
                gcell = 4;
            } else if (h < 19) {
                gcell = 6;
            } else {
                gcell = near_wall ? 6 : 5;
            }
            if ((y == 9 && (x == 13 || x == 14 || x == 15)) || (y == 14 && (x == 13 || x == 15))) {
                gcell = 7;
            }
            blit(renderer, ground, gcell, kTileW, kTileH, dst);

            if (is_stair_tile(kind)) {
                SDL_Texture* st = atlas[kSheetStairs];
                const bool cracked = kind == Tile::StairsBroken || tile_hash(x, y, 5) == 0;
                const SDL_FRect ssrc{cracked ? 384.0f : 128.0f, 12.0f, 128.0f, 108.0f};
                shade(st, l, w);
                SDL_RenderTexture(renderer, st, &ssrc, &dst);
            } else if (kind == Tile::Inscription) {
                SDL_Texture* t = atlas[kSheetInscription];
                const int cell = 2 + (static_cast<int>(time * 2.2f) % 2);
                shade(t, 1.18f, 0.30f);
                blit(renderer, t, cell, kTileW, kTileH, dst);
            } else if (kind == Tile::Plate) {
                SDL_Texture* t = atlas[kSheetPlateGate];
                shade(t, std::max(l, 0.66f), w);
                blit(renderer, t, progress.gate_timer > 0.0f ? 1 : 0, kTileW, kTileH, dst);
            }
            if (is_task_sigil(floor, progress, x, y)) {
                SDL_Texture* ov = atlas[kSheetOverlays];
                SDL_SetTextureBlendMode(ov, SDL_BLENDMODE_ADD);
                const float pulse = 0.62f + 0.38f * std::sin(time * 2.8f + static_cast<float>(x));
                if (g_greyscale) {
                    SDL_SetTextureColorMod(ov, 225, 225, 225);
                } else {
                    SDL_SetTextureColorMod(ov, 246, 214, 152);
                }
                SDL_SetTextureAlphaMod(ov, static_cast<Uint8>(145.0f * pulse));
                blit(renderer, ov, 4, kTileW, kTileH, dst);
                SDL_SetTextureAlphaMod(ov, 255);
                SDL_SetTextureColorMod(ov, 255, 255, 255);
                SDL_SetTextureBlendMode(ov, SDL_BLENDMODE_BLEND);
            }
        }
    }

    SDL_Texture* edge = atlas[kSheetEdgeShadow];
    SDL_SetTextureBlendMode(edge, SDL_BLENDMODE_BLEND);
    const SDL_FRect edge_src{0.0f, 0.0f, kTileW, 24.0f};
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const Tile here = floor.at(x, y);
            if (here == Tile::Wall) {
                continue;
            }
            const bool stair = is_stair_tile(here);
            const SDL_FRect cell = tile_rect(x, y, cam_x, oy);
            shade(edge, 1.0f, 0.0f);
            if (floor.at(x, y - 1) == Tile::Wall) {
                const SDL_FRect dst{cell.x, cell.y, kTileW, 30.0f};
                SDL_RenderTexture(renderer, edge, &edge_src, &dst);
            }
            if (floor.at(x, y + 1) == Tile::Wall) {
                const SDL_FRect dst{cell.x, cell.y + kTileH - 18.0f, kTileW, 18.0f};
                SDL_RenderTextureRotated(renderer, edge, &edge_src, &dst, 0.0, nullptr,
                                         SDL_FLIP_VERTICAL);
            }
            if (!stair && floor.at(x - 1, y) == Tile::Wall) {
                const SDL_FRect dst{cell.x - 14.0f, cell.y + 14.0f, kTileH, 24.0f};
                SDL_RenderTextureRotated(renderer, edge, &edge_src, &dst, 90.0, nullptr,
                                         SDL_FLIP_NONE);
            }
            if (!stair && floor.at(x + 1, y) == Tile::Wall) {
                const SDL_FRect dst{cell.x + kTileW - 38.0f, cell.y + 14.0f, kTileH, 24.0f};
                SDL_RenderTextureRotated(renderer, edge, &edge_src, &dst, -90.0, nullptr,
                                         SDL_FLIP_NONE);
            }
        }
    }

    SDL_Texture* st = atlas[kSheetStairs];
    SDL_SetTextureBlendMode(st, SDL_BLENDMODE_BLEND);
    const int rail_min_y = std::max(0, min_y - 4);
    for (int y = rail_min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            if (!is_stair_tile(floor.at(x, y)) || is_stair_tile(floor.at(x, y - 1))) {
                continue;
            }
            int span_h = 1;
            while (y + span_h < floor.rows && is_stair_tile(floor.at(x, y + span_h))) {
                ++span_h;
            }
            const bool left_edge = !is_stair_tile(floor.at(x - 1, y));
            const bool right_edge = !is_stair_tile(floor.at(x + 1, y));
            if (!left_edge && !right_edge) {
                continue;
            }
            const SDL_FRect top_cell = tile_rect(x, y, cam_x, oy);
            const float cap = 6.0f + 4.0f * static_cast<float>(span_h - 1);
            const SDL_FRect rail_dst{top_cell.x, top_cell.y - cap, kTileW,
                                     kTileH * static_cast<float>(span_h) + cap};
            const float l_avg = 0.5f * (light.at(floor, x, y) + light.at(floor, x, y + span_h - 1));
            const float w_avg =
                0.5f * (light.warm_at(floor, x, y) + light.warm_at(floor, x, y + span_h - 1));
            shade(st, l_avg, w_avg);
            if (left_edge) {
                const SDL_FRect lsrc{0.0f, 0.0f, 128.0f, 120.0f};
                SDL_RenderTexture(renderer, st, &lsrc, &rail_dst);
            }
            if (right_edge) {
                const SDL_FRect rsrc{256.0f, 0.0f, 128.0f, 120.0f};
                SDL_RenderTexture(renderer, st, &rsrc, &rail_dst);
            }
        }
    }
}

void draw_decal_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                     const Lighting& light, float cam_x, float oy) {
    SDL_Texture* moss = atlas[kSheetMoss];
    SDL_Texture* rubble = atlas[kSheetScatter];
    SDL_SetTextureBlendMode(moss, SDL_BLENDMODE_BLEND);
    SDL_SetTextureBlendMode(rubble, SDL_BLENDMODE_BLEND);
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 2);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 2);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 2);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 2);
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            if (floor.at(x, y) != Tile::Ground || floor.prop_at(x, y) != Prop::None) {
                continue;
            }
            const bool near_wall =
                floor.at(x, y - 1) == Tile::Wall || floor.at(x, y + 1) == Tile::Wall ||
                floor.at(x - 1, y) == Tile::Wall || floor.at(x + 1, y) == Tile::Wall;
            const bool near_water =
                floor.at(x - 1, y) == Tile::Water || floor.at(x + 1, y) == Tile::Water;
            if (!near_wall && !near_water) {
                continue;
            }
            const int pick = tile_hash(x, y, 7);
            const float l = light.at(floor, x, y);
            const float w = light.warm_at(floor, x, y);
            const SDL_FlipMode flip =
                tile_hash(x + 3, y, 2) == 0 ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
            if (pick == 0 || (near_water && pick == 1)) {
                const SDL_FRect dst{static_cast<float>(x) * kTileW - cam_x + 11.0f,
                                    oy + static_cast<float>(y) * kTileH + 14.0f, 42.0f, 32.0f};
                shade(moss, l * 0.90f, w);
                SDL_SetTextureAlphaMod(moss, 200);
                blit(renderer, moss, tile_hash(x + 7, y + 3, 4), 42.0f, 32.0f, dst, flip);
            } else if (pick == 2 && near_wall) {
                const SDL_FRect dst{static_cast<float>(x) * kTileW - cam_x + 8.0f,
                                    oy + static_cast<float>(y) * kTileH + 10.0f, 48.0f, 36.0f};
                shade(rubble, l * 0.88f, w);
                SDL_SetTextureAlphaMod(rubble, 220);
                blit(renderer, rubble, tile_hash(x + 11, y + 5, 3), 48.0f, 36.0f, dst, flip);
            }
        }
    }
    SDL_SetTextureAlphaMod(moss, 255);
    SDL_SetTextureAlphaMod(rubble, 255);
}

void draw_overlay_pass(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                       const Hero& hero, float cam_x, float oy, float time) {
    const float rx = hero.render_x();
    const float ry = hero.render_y();
    const int cx_tile = static_cast<int>(std::lround(rx));
    const int cy_tile = static_cast<int>(std::lround(ry));
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int dy = -3; dy <= 3; ++dy) {
        for (int dx = -4; dx <= 4; ++dx) {
            const int gx = cx_tile + dx;
            const int gy = cy_tile + dy;
            if (!floor.inside(gx, gy) || floor.at(gx, gy) == Tile::Wall) {
                continue;
            }
            const float fdx = static_cast<float>(gx) - rx;
            const float fdy = static_cast<float>(gy) - ry;
            const float dist = std::sqrt(fdx * fdx + fdy * fdy);
            if (dist > 3.2f) {
                continue;
            }
            const Uint8 a = static_cast<Uint8>(std::max(0.0f, (1.0f - dist / 3.4f) * 52.0f));
            if (g_greyscale) {
                SDL_SetRenderDrawColor(renderer, 210, 210, 210, a);
            } else {
                SDL_SetRenderDrawColor(renderer, 128, 214, 240, a);
            }
            const SDL_FRect r = tile_rect(gx, gy, cam_x, oy);
            SDL_RenderRect(renderer, &r);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    SDL_Texture* t = atlas[kSheetOverlays];
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
    const Uint8 ring_a = static_cast<Uint8>(145.0f + 35.0f * std::sin(time * 3.0f));
    if (g_greyscale) {
        SDL_SetTextureColorMod(t, 235, 235, 235);
    } else {
        SDL_SetTextureColorMod(t, 250, 224, 178);
    }
    SDL_SetTextureAlphaMod(t, ring_a);
    const SDL_FRect hero_tile{rx * kTileW - cam_x, oy + ry * kTileH, kTileW, kTileH};
    blit(renderer, t, 4, kTileW, kTileH, hero_tile);
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, 255);

    if (floor.at(cx_tile, cy_tile) == Tile::Water) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        const float cx = hero_tile.x + kTileW * 0.5f;
        const float cy = hero_tile.y + kTileH * kHeroFootAnchor;
        constexpr int kSegs = 24;
        std::array<SDL_FPoint, kSegs + 1> pts{};
        for (int ring = 0; ring < 2; ++ring) {
            const float phase = std::fmod(
                time * (hero.moving ? 1.8f : 0.85f) + static_cast<float>(ring) * 0.5f, 1.0f);
            const float r_x = 9.0f + phase * (hero.moving ? 20.0f : 14.0f);
            const float r_y = r_x * 0.44f;
            const Uint8 a = static_cast<Uint8>((1.0f - phase) * (hero.moving ? 165.0f : 115.0f));
            if (g_greyscale) {
                SDL_SetRenderDrawColor(renderer, 225, 225, 225, a);
            } else {
                SDL_SetRenderDrawColor(renderer, 165, 236, 248, a);
            }
            for (int i = 0; i <= kSegs; ++i) {
                const float ang = static_cast<float>(i) * 6.2831853f / static_cast<float>(kSegs);
                pts[static_cast<std::size_t>(i)] =
                    SDL_FPoint{cx + std::cos(ang) * r_x, cy + std::sin(ang) * r_y};
            }
            SDL_RenderLines(renderer, pts.data(), static_cast<int>(pts.size()));
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}

void push_shadow(std::vector<Sprite>& out, const Atlas& atlas, float sort, float cx, float base,
                 float width, float strength) {
    out.push_back(Sprite{sort - 0.03f, atlas[kSheetLights], SDL_FRect{0.0f, 0.0f, 256.0f, 256.0f},
                         SDL_FRect{cx - width * 0.5f, base - width * 0.20f, width, width * 0.40f},
                         1.0f, 0.0f, SDL_FLIP_NONE, strength});
    const float cast_w = width * 1.15f;
    out.push_back(
        Sprite{sort - 0.04f, atlas[kSheetLights], SDL_FRect{0.0f, 0.0f, 256.0f, 256.0f},
               SDL_FRect{cx - cast_w * 0.34f, base - cast_w * 0.10f, cast_w, cast_w * 0.32f}, 1.0f,
               0.0f, SDL_FLIP_NONE, strength * 0.52f});
}

bool is_passage_arch_left(const Floor& floor, int x, int y) {
    if (y <= kTorchRow || y >= floor.rows - 1 || x <= 0 || x + 2 >= floor.cols) {
        return false;
    }
    return floor.at(x, y) == Tile::Wall && floor.at(x + 1, y) == Tile::Wall &&
           floor.at(x - 1, y) != Tile::Wall && floor.at(x + 2, y) != Tile::Wall &&
           floor.at(x, y + 1) != Tile::Wall && floor.at(x + 1, y + 1) != Tile::Wall;
}

void collect_sprites(const Atlas& atlas, const Floor& floor, const Hero& hero,
                     const std::vector<Thrall>& thralls, const Progress& progress,
                     const Lighting& light, float cam_x, float oy, float time,
                     std::vector<Sprite>& out) {
    out.clear();
    const int flame = static_cast<int>(time * kFlameFps) % kFlameFrames;
    const int side_flame = static_cast<int>(time * 9.0f) % kSideTorchFrames;
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 4);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 4);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 5);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 5);

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const float l = light.at(floor, x, y);
            const float w = light.warm_at(floor, x, y);
            const SDL_FRect cell = tile_rect(x, y, cam_x, oy);
            const float base = cell.y + kTileH;

            if (floor.at(x, y) == Tile::Wall) {
                if (y < kTorchRow - 1) {
                    const float depth_fade = 0.24f + 0.05f * static_cast<float>(y);
                    out.push_back(Sprite{static_cast<float>(y) - 0.5f, atlas[kSheetWallTop],
                                         SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW,
                                                   0.0f, kTileW, kTileH},
                                         cell, l * depth_fade, w * 0.4f, SDL_FLIP_NONE, 0.0f});
                    continue;
                }
                if (y == kTorchRow - 1) {
                    const bool north_open = floor.at(x, kTorchRow + 1) != Tile::Wall;
                    if (!north_open) {
                        out.push_back(
                            Sprite{static_cast<float>(y) - 0.5f, atlas[kSheetWallTop],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, kTileH},
                                   cell, l * 0.44f, w * 0.6f, SDL_FLIP_NONE, 0.0f});
                    }
                    continue;
                }
                if (y == floor.rows - 1) {
                    if (x % 3 == 0) {
                        const int cut = tile_hash(x, y, 4);
                        out.push_back(Sprite{
                            static_cast<float>(y) + 0.5f, atlas[kSheetCutaway],
                            SDL_FRect{static_cast<float>(cut) * 192.0f, 0.0f, 192.0f, 108.0f},
                            SDL_FRect{cell.x, base - 108.0f, 192.0f, 108.0f},
                            std::max(l * 0.72f, 0.34f), w * 0.5f, SDL_FLIP_NONE, 0.0f});
                    }
                    continue;
                }

                const bool face = floor.at(x, y + 1) != Tile::Wall;
                const bool north_wall = y == kTorchRow;
                if (x == 0 && y == kTorchRow) {
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.03f, atlas[kSheetSideWalls],
                        SDL_FRect{0.0f, 0.0f, kSideWallW, 108.0f},
                        SDL_FRect{cell.x + kTileW - kSideWallW, base - 162.0f, kSideWallW, 162.0f},
                        l * 0.90f, w, SDL_FLIP_NONE, 0.0f});
                    continue;
                }
                if (x == floor.cols - 1 && y == kTorchRow) {
                    if (floor.at(x - 1, y + 1) != Tile::Wall) {
                        out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetSideWalls],
                                             SDL_FRect{4.0f * kSideWallW, 0.0f, kSideWallW, 108.0f},
                                             SDL_FRect{cell.x, base - 162.0f, kSideWallW, 162.0f},
                                             l * 0.90f, w, SDL_FLIP_NONE, 0.0f});
                    } else {
                        out.push_back(
                            Sprite{static_cast<float>(y), atlas[kSheetWallTop],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, kTileH},
                                   cell, l * 0.44f, w * 0.7f, SDL_FLIP_NONE, 0.0f});
                    }
                    continue;
                }
                if (face) {
                    if (north_wall && is_broken_north_span(floor, x, y)) {
                        if (!is_broken_north_span(floor, x - 1, y)) {
                            const int bcell = tile_hash(x, y, 2);
                            out.push_back(Sprite{
                                static_cast<float>(y) + 0.02f, atlas[kSheetBrokenTop],
                                SDL_FRect{static_cast<float>(bcell) * 192.0f, 0.0f, 192.0f, 128.0f},
                                SDL_FRect{cell.x, base - 152.0f, 192.0f, 156.0f}, l, w,
                                SDL_FLIP_NONE, 0.0f});
                        }
                    } else if (north_wall) {
                        const int v1 = tile_hash(x, y, 3);
                        const int v2 = tile_hash(x + 5, y + 1, 3);
                        out.push_back(Sprite{
                            static_cast<float>(y), atlas[kSheetWallFace],
                            SDL_FRect{static_cast<float>(v1) * kTileW, 0.0f, kTileW, kWallFaceH},
                            SDL_FRect{cell.x, base - kWallFaceH, kTileW, kWallFaceH}, l, w,
                            SDL_FLIP_NONE, 0.0f});
                        out.push_back(Sprite{
                            static_cast<float>(y) + 0.01f, atlas[kSheetWallFace],
                            SDL_FRect{static_cast<float>(v2) * kTileW, 0.0f, kTileW, kWallFaceH},
                            SDL_FRect{cell.x, base - kNorthWallH, kTileW, kWallFaceH}, l * 0.92f, w,
                            SDL_FLIP_NONE, 0.0f});
                        out.push_back(
                            Sprite{static_cast<float>(y) + 0.02f, atlas[kSheetWallTop],
                                   SDL_FRect{static_cast<float>(tile_hash(x, 0, 4)) * kTileW, 0.0f,
                                             kTileW, kTileH},
                                   SDL_FRect{cell.x, base - kNorthWallH - 36.0f, kTileW, 38.0f},
                                   l * 0.56f, w, SDL_FLIP_NONE, 0.0f});
                        out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetWallRim],
                                             SDL_FRect{0.0f, 0.0f, kTileW, 10.0f},
                                             SDL_FRect{cell.x, base - kNorthWallH, kTileW, 10.0f},
                                             std::min(1.0f, l * 0.92f), w, SDL_FLIP_NONE, 0.0f});
                        out.push_back(
                            Sprite{static_cast<float>(y) + 0.04f, atlas[kSheetWallBase],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, 22.0f},
                                   SDL_FRect{cell.x, base - 16.0f, kTileW, 22.0f}, l, w,
                                   SDL_FLIP_NONE, 0.0f});
                    } else if (is_passage_arch_left(floor, x, y)) {
                        out.push_back(Sprite{
                            static_cast<float>(y) + 0.05f, atlas[kSheetPassageArch],
                            SDL_FRect{0.0f, 0.0f, kPassageArchW, kPassageArchH},
                            SDL_FRect{cell.x, base - kPassageArchH, kPassageArchW, kPassageArchH},
                            std::max(l, 0.72f), w, SDL_FLIP_NONE, 0.0f});
                    } else if (is_passage_arch_left(floor, x - 1, y)) {
                    } else if (!is_pilaster(floor, x, y)) {
                        const int v = tile_hash(x, y, 3);
                        out.push_back(Sprite{
                            static_cast<float>(y), atlas[kSheetWallFace],
                            SDL_FRect{static_cast<float>(v) * kTileW, 0.0f, kTileW, kWallFaceH},
                            SDL_FRect{cell.x, base - kWallFaceH, kTileW, kWallFaceH}, l, w,
                            SDL_FLIP_NONE, 0.0f});
                        out.push_back(
                            Sprite{static_cast<float>(y) + 0.02f, atlas[kSheetWallTop],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, kTileH},
                                   SDL_FRect{cell.x, base - kInnerWallH, kTileW, 24.0f}, l * 0.72f,
                                   w, SDL_FLIP_NONE, 0.0f});
                        out.push_back(Sprite{static_cast<float>(y) + 0.03f, atlas[kSheetWallRim],
                                             SDL_FRect{0.0f, 0.0f, kTileW, 10.0f},
                                             SDL_FRect{cell.x, base - kWallFaceH, kTileW, 10.0f},
                                             std::min(1.0f, l * 0.90f), w, SDL_FLIP_NONE, 0.0f});
                        out.push_back(
                            Sprite{static_cast<float>(y) + 0.04f, atlas[kSheetWallBase],
                                   SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW, 0.0f,
                                             kTileW, 22.0f},
                                   SDL_FRect{cell.x, base - 16.0f, kTileW, 22.0f}, l, w,
                                   SDL_FLIP_NONE, 0.0f});
                    }
                } else if (floor.at(x + 1, y) != Tile::Wall && x == 0) {
                    const int sv = tile_hash(x, y / 2, 4);
                    const float sy = (y % 2 == 0) ? 0.0f : kTileH;
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.04f, atlas[kSheetSideWalls],
                        SDL_FRect{static_cast<float>(sv) * kSideWallW, sy, kSideWallW, kTileH},
                        SDL_FRect{cell.x + kTileW - kSideWallW, cell.y, kSideWallW, kTileH},
                        l * 0.95f, w, SDL_FLIP_NONE, 0.0f});
                } else if (floor.at(x - 1, y) != Tile::Wall && x == floor.cols - 1) {
                    const int sv = 4 + tile_hash(x, y / 2, 3);
                    const float sy = (y % 2 == 0) ? 0.0f : kTileH;
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.04f, atlas[kSheetSideWalls],
                        SDL_FRect{static_cast<float>(sv) * kSideWallW, sy, kSideWallW, kTileH},
                        SDL_FRect{cell.x, cell.y, kSideWallW, kTileH}, l * 0.95f, w, SDL_FLIP_NONE,
                        0.0f});
                } else if (!is_pilaster(floor, x, y)) {
                    out.push_back(Sprite{static_cast<float>(y), atlas[kSheetWallTop],
                                         SDL_FRect{static_cast<float>(tile_hash(x, y, 4)) * kTileW,
                                                   0.0f, kTileW, kTileH},
                                         cell, l * 0.42f, w * 0.7f, SDL_FLIP_NONE, 0.0f});
                    if (y > kTorchRow && y < floor.rows - 1 && x > 0 && x < floor.cols - 1) {
                        const bool open_l = floor.at(x - 1, y) != Tile::Wall;
                        const bool open_r = floor.at(x + 1, y) != Tile::Wall;
                        const bool open_u = floor.at(x, y - 1) != Tile::Wall;
                        const float el = std::max(l * 0.90f, 0.46f);
                        if (open_l) {
                            out.push_back(Sprite{static_cast<float>(y) + 0.03f,
                                                 atlas[kSheetInteriorWallEdges],
                                                 SDL_FRect{0.0f, 0.0f, kTileW, kTileH}, cell, el, w,
                                                 SDL_FLIP_NONE, 0.0f});
                        }
                        if (open_r) {
                            out.push_back(Sprite{static_cast<float>(y) + 0.03f,
                                                 atlas[kSheetInteriorWallEdges],
                                                 SDL_FRect{kTileW, 0.0f, kTileW, kTileH}, cell, el,
                                                 w, SDL_FLIP_NONE, 0.0f});
                        }
                        if (open_u) {
                            out.push_back(Sprite{static_cast<float>(y) + 0.03f,
                                                 atlas[kSheetInteriorWallEdges],
                                                 SDL_FRect{2.0f * kTileW, 0.0f, kTileW, kTileH},
                                                 cell, el, w, SDL_FLIP_NONE, 0.0f});
                        }
                        if (open_l && open_u) {
                            out.push_back(Sprite{
                                static_cast<float>(y) + 0.035f, atlas[kSheetInteriorWallEdges],
                                SDL_FRect{3.0f * kTileW, 0.0f, kTileW, kTileH}, cell,
                                std::max(l * 0.95f, 0.50f), w, SDL_FLIP_NONE, 0.0f});
                        }
                        if (open_r && open_u) {
                            out.push_back(Sprite{
                                static_cast<float>(y) + 0.035f, atlas[kSheetInteriorWallEdges],
                                SDL_FRect{4.0f * kTileW, 0.0f, kTileW, kTileH}, cell,
                                std::max(l * 0.95f, 0.50f), w, SDL_FLIP_NONE, 0.0f});
                        }
                    }
                }

                if (is_pilaster(floor, x, y)) {
                    const int pv = tile_hash(x, y, 3);
                    out.push_back(
                        Sprite{static_cast<float>(y) + 0.07f, atlas[kSheetPilasters],
                               SDL_FRect{static_cast<float>(pv) * 64.0f, 0.0f, 64.0f, 156.0f},
                               SDL_FRect{cell.x, base - 162.0f, 64.0f, 168.0f}, std::max(l, 0.64f),
                               w, SDL_FLIP_NONE, 0.0f});
                }
                if (is_alcove(floor, x, y)) {
                    const SDL_FRect adst =
                        north_wall ? SDL_FRect{cell.x + 2.0f, base - 104.0f, 60.0f, 70.0f}
                                   : SDL_FRect{cell.x + 8.0f, base - 56.0f, 48.0f, 50.0f};
                    out.push_back(Sprite{static_cast<float>(y) + 0.06f, atlas[kSheetProps],
                                         SDL_FRect{2.0f * 64.0f, 0.0f, 64.0f, 86.0f}, adst, l, w,
                                         SDL_FLIP_NONE, 0.0f});
                }
                if (is_torch(floor, x, y)) {
                    const float ty_off = north_wall ? base - 92.0f : base - 58.0f;
                    out.push_back(
                        Sprite{static_cast<float>(y) + 0.1f, atlas[kSheetTorch],
                               SDL_FRect{static_cast<float>(flame) * 32.0f, 0.0f, 32.0f, 54.0f},
                               SDL_FRect{cell.x + 16.0f, ty_off, 32.0f, 54.0f}, 1.18f, 0.88f,
                               SDL_FLIP_NONE, 0.0f});
                }
                if (is_side_torch_left(floor, x, y)) {
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.14f, atlas[kSheetSideTorchL],
                        SDL_FRect{static_cast<float>(side_flame) * 48.0f, 0.0f, 48.0f, 82.0f},
                        SDL_FRect{cell.x + kTileW - 24.0f, cell.y - 24.0f, 48.0f, 82.0f}, 1.15f,
                        0.85f, SDL_FLIP_NONE, 0.0f});
                }
                if (is_side_torch_right(floor, x, y)) {
                    out.push_back(Sprite{
                        static_cast<float>(y) + 0.14f, atlas[kSheetSideTorchR],
                        SDL_FRect{static_cast<float>(side_flame) * 48.0f, 0.0f, 48.0f, 82.0f},
                        SDL_FRect{cell.x - 24.0f, cell.y - 24.0f, 48.0f, 82.0f}, 1.15f, 0.85f,
                        SDL_FLIP_NONE, 0.0f});
                }
                continue;
            }

            if (floor.at(x, y) == Tile::Gate) {
                SDL_Texture* t = atlas[kSheetPlateGate];
                out.push_back(
                    Sprite{static_cast<float>(y), t,
                           SDL_FRect{progress.gate_timer > 0.0f ? 3.0f * kTileW : 2.0f * kTileW,
                                     0.0f, kTileW, kTileH},
                           cell, std::max(l, 0.60f), w, SDL_FLIP_NONE});
            }

            const Prop prop = floor.prop_at(x, y);
            switch (prop) {
            case Prop::Monolith:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + 96.0f, base - 4.0f, 178.0f,
                            0.58f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetArch],
                                     SDL_FRect{2.0f * 192.0f, 0.0f, 192.0f, 256.0f},
                                     SDL_FRect{cell.x, base - 238.0f, 192.0f, 244.0f},
                                     std::max(l, 0.62f), w, SDL_FLIP_NONE});
                break;
            case Prop::Arch: {
                const bool low_wall = floor.at(x, y - 2) != Tile::Wall;
                const float aw = low_wall ? 88.0f : 128.0f;
                const float ah = low_wall ? 94.0f : 150.0f;
                const float ay = low_wall ? cell.y - 78.0f : cell.y - 134.0f;
                push_shadow(out, atlas, static_cast<float>(y) - 0.1f, cell.x + kTileW * 0.5f,
                            cell.y + 8.0f, low_wall ? 104.0f : 140.0f, 0.42f);
                const int acell = progress.ready() ? 2 : 1;
                out.push_back(
                    Sprite{static_cast<float>(y) - 0.05f, atlas[kSheetGlowArch],
                           SDL_FRect{static_cast<float>(acell) * 192.0f, 0.0f, 192.0f, 256.0f},
                           SDL_FRect{cell.x + kTileW * 0.5f - aw * 0.5f, ay, aw, ah},
                           progress.ready() ? 1.15f : std::max(l, 0.88f),
                           progress.ready() ? 0.65f : 0.42f, SDL_FLIP_NONE});
                break;
            }
            case Prop::Pillar:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            84.0f, 0.58f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                                     SDL_FRect{0.0f, 0.0f, 128.0f, 192.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::BrokenPillar:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            84.0f, 0.56f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                                     SDL_FRect{128.0f, 0.0f, 128.0f, 192.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, l, w,
                                     (x % 2 == 1) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE});
                break;
            case Prop::FallenPillar:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            96.0f, 0.48f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                                     SDL_FRect{2.0f * 128.0f, 0.0f, 128.0f, 192.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 188.0f, 128.0f, 192.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::ThickPillar:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            82.0f, 0.56f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetPillars],
                                     SDL_FRect{3.0f * 128.0f, 0.0f, 128.0f, 192.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 186.0f, 128.0f, 192.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::Sarcophagus:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + 64.0f, base - 3.0f, 144.0f,
                            0.52f);
                out.push_back(Sprite{
                    static_cast<float>(y), atlas[kSheetSarco], SDL_FRect{0.0f, 0.0f, 128.0f, 86.0f},
                    SDL_FRect{cell.x, base - 82.0f, 128.0f, 86.0f}, l, w, SDL_FLIP_NONE});
                break;
            case Prop::OpenSarcophagus:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + 64.0f, base - 3.0f, 144.0f,
                            0.52f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                                     SDL_FRect{128.0f, 0.0f, 128.0f, 86.0f},
                                     SDL_FRect{cell.x, base - 82.0f, 128.0f, 86.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::Headstone:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            56.0f, 0.46f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                                     SDL_FRect{256.0f, 0.0f, 128.0f, 86.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 82.0f, 128.0f, 86.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::FrontGargoyle:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            76.0f, 0.52f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetSarco],
                                     SDL_FRect{384.0f, 0.0f, 128.0f, 86.0f},
                                     SDL_FRect{cell.x - 32.0f, base - 84.0f, 128.0f, 86.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::Gargoyle: {
                const bool left_side = x < floor.cols / 2;
                const int gcell = left_side ? (tile_hash(x, y, 2) == 0 ? 1 : 3)
                                            : (tile_hash(x, y, 2) == 0 ? 0 : 2);
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            78.0f, 0.52f);
                out.push_back(Sprite{
                    static_cast<float>(y), atlas[kSheetGargoyle],
                    SDL_FRect{static_cast<float>(gcell) * 86.0f, 0.0f, 86.0f, 128.0f},
                    SDL_FRect{cell.x - 11.0f, base - 112.0f, 86.0f, 118.0f}, l, w, SDL_FLIP_NONE});
                break;
            }
            case Prop::Brazier:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            78.0f, 0.52f);
                out.push_back(Sprite{
                    static_cast<float>(y), atlas[kSheetBrazier],
                    SDL_FRect{static_cast<float>(flame) * 64.0f, 0.0f, 64.0f, 86.0f},
                    SDL_FRect{cell.x, base - 82.0f, 64.0f, 86.0f}, 1.0f, 0.0f, SDL_FLIP_NONE});
                break;
            case Prop::Rubble:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 3.0f,
                            64.0f, 0.35f);
                out.push_back(Sprite{static_cast<float>(y), atlas[kSheetProps],
                                     SDL_FRect{3.0f * 64.0f, 0.0f, 64.0f, 86.0f},
                                     SDL_FRect{cell.x, base - 82.0f, 64.0f, 86.0f}, l, w,
                                     SDL_FLIP_NONE});
                break;
            case Prop::RuinRubble:
                push_shadow(out, atlas, static_cast<float>(y), cell.x + kTileW * 0.5f, base - 2.0f,
                            116.0f, 0.45f);
                out.push_back(Sprite{
                    static_cast<float>(y), atlas[kSheetRuinRubble],
                    SDL_FRect{static_cast<float>(tile_hash(x, y, 3)) * 144.0f, 0.0f, 144.0f, 82.0f},
                    SDL_FRect{cell.x - 40.0f, base - 76.0f, 144.0f, 82.0f}, l, w, SDL_FLIP_NONE});
                break;
            default:
                break;
            }
            const int coin_id = floor.coin_id_at(x, y);
            if (progress.coin_present(coin_id)) {
                const float phase =
                    time * 3.6f + static_cast<float>(x) * 0.8f + static_cast<float>(y) * 0.5f;
                const float bob = std::sin(phase) * 4.0f;
                const int cframe =
                    static_cast<int>(time * 10.0f + static_cast<float>(x + y)) % kCoinSpinFrames;
                push_shadow(out, atlas, static_cast<float>(y) + 0.05f, cell.x + kTileW * 0.5f,
                            base - 10.0f, 34.0f, 0.45f);
                out.push_back(
                    Sprite{static_cast<float>(y) + 0.06f, atlas[kSheetCoinSpin],
                           SDL_FRect{static_cast<float>(cframe) * 48.0f, 0.0f, 48.0f, 48.0f},
                           SDL_FRect{std::round(cell.x + (kTileW - 36.0f) * 0.5f),
                                     std::round(base - 44.0f + bob), 36.0f, 36.0f},
                           1.32f, 0.55f, SDL_FLIP_NONE});
            }
        }
    }

    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * kHeroFootAnchor;
    push_shadow(out, atlas, hero.render_y() + 0.2f, hx, hy - 2.0f, 52.0f, 0.62f);
    if (hero.attacking) {
        const int cell_index = hero.facing * kHeroFrames + hero.attack_frame();
        out.push_back(
            Sprite{hero.render_y() + 0.22f, atlas[kSheetHeroAttack],
                   SDL_FRect{static_cast<float>(cell_index) * kHeroAttackCellW, 0.0f,
                             kHeroAttackCellW, kHeroAttackCellH},
                   SDL_FRect{std::round(hx - kHeroAttackFootX), std::round(hy - kHeroAttackFootY),
                             kHeroAttackCellW, kHeroAttackCellH},
                   1.44f, 0.50f, SDL_FLIP_NONE, 0.0f, 1.0f, hero.hurt_flash_t > 0.0f});
    } else {
        const bool in_water = floor.at(hero.from_x, hero.from_y) == Tile::Water &&
                              floor.at(hero.tile_x, hero.tile_y) == Tile::Water;
        const bool running = hero.moving && !in_water;
        const int frame = hero.moving ? static_cast<int>(hero.run_phase) % kHeroFrames : 0;
        SDL_Texture* sheet =
            hero.moving ? (running ? atlas[kSheetRun] : atlas[kSheetWalk]) : atlas[kSheetIdle];
        const float cell_w = running ? kHeroRunCellW : kHeroCellW;
        const int idle_frame = static_cast<int>(hero.anim_time * 2.0f) % 2;
        const int cell_index =
            hero.moving ? hero.facing * kHeroFrames + frame : idle_frame * 4 + hero.facing;
        out.push_back(
            Sprite{hero.render_y() + 0.2f, sheet,
                   SDL_FRect{static_cast<float>(cell_index) * cell_w, 0.0f, cell_w, kHeroCellH},
                   SDL_FRect{std::round(hx - cell_w * 0.5f), std::round(hy - kHeroCellH), cell_w,
                             kHeroCellH},
                   1.38f, 0.45f, SDL_FLIP_NONE, 0.0f, 1.0f, hero.hurt_flash_t > 0.0f});
    }

    for (const Thrall& t : thralls) {
        if (t.removed) {
            continue;
        }
        const float tx = t.x * kTileW - cam_x + kTileW * 0.5f;
        const float ty = oy + t.y * kTileH + kTileH * kHeroFootAnchor;
        if (tx < -160.0f || tx > static_cast<float>(kLogicalWidth) + 160.0f || ty < -160.0f ||
            ty > static_cast<float>(kLogicalHeight) + 160.0f) {
            continue;
        }
        const int lx = std::clamp(static_cast<int>(std::round(t.x)), 0, floor.cols - 1);
        const int ly = std::clamp(static_cast<int>(std::round(t.y)), 0, floor.rows - 1);
        const float tl = std::min(1.42f, light.at(floor, lx, ly) * 1.18f + 0.36f);
        const float tw = light.warm_at(floor, lx, ly);
        if (t.state == ThrallState::Dying || t.state == ThrallState::Ash) {
            const int frame =
                t.state == ThrallState::Dying
                    ? std::clamp(static_cast<int>(t.state_t / kThrallDeathFrameDur), 0, 3)
                    : 3;
            float alpha = 1.0f;
            if (t.state == ThrallState::Ash && t.state_t > kThrallAshHold) {
                alpha =
                    std::clamp(1.0f - (t.state_t - kThrallAshHold) / kThrallAshFade, 0.0f, 1.0f);
            }
            const float sort_y = t.state == ThrallState::Ash ? t.y + 0.04f : t.y + 0.18f;
            if (t.state == ThrallState::Dying) {
                push_shadow(out, atlas, sort_y - 0.01f, tx, ty - 2.0f, 54.0f, 0.52f);
            }
            out.push_back(Sprite{sort_y, atlas[kSheetThrallDeath],
                                 SDL_FRect{static_cast<float>(frame) * kThrallCombatCellW, 0.0f,
                                           kThrallCombatCellW, kThrallCombatCellH},
                                 SDL_FRect{std::round(tx - kThrallCombatFootX),
                                           std::round(ty - kThrallCombatFootY), kThrallCombatCellW,
                                           kThrallCombatCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, alpha, t.hit_flash_t > 0.0f});
        } else if (t.state == ThrallState::Attack) {
            const int frame =
                std::clamp(static_cast<int>(t.state_t / kThrallAttackFrameDur), 0, kHeroFrames - 1);
            const int cell_index = t.facing * kHeroFrames + frame;
            push_shadow(out, atlas, t.y + 0.18f, tx, ty - 2.0f, 52.0f, 0.58f);
            out.push_back(Sprite{t.y + 0.19f, atlas[kSheetThrallAttack],
                                 SDL_FRect{static_cast<float>(cell_index) * kThrallCombatCellW,
                                           0.0f, kThrallCombatCellW, kThrallCombatCellH},
                                 SDL_FRect{std::round(tx - kThrallCombatFootX),
                                           std::round(ty - kThrallCombatFootY), kThrallCombatCellW,
                                           kThrallCombatCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, 1.0f, t.hit_flash_t > 0.0f});
        } else {
            const bool moving = t.state == ThrallState::Chase || t.patrol_moving;
            const int frame = moving ? static_cast<int>(t.anim_phase) % kHeroFrames : 0;
            const int cell_index = t.facing * kHeroFrames + frame;
            push_shadow(out, atlas, t.y + 0.18f, tx, ty - 2.0f, 48.0f, 0.56f);
            out.push_back(Sprite{t.y + 0.19f, atlas[kSheetThrallWalk],
                                 SDL_FRect{static_cast<float>(cell_index) * kThrallWalkCellW, 0.0f,
                                           kThrallWalkCellW, kThrallWalkCellH},
                                 SDL_FRect{std::round(tx - kThrallWalkFootX),
                                           std::round(ty - kThrallWalkFootY), kThrallWalkCellW,
                                           kThrallWalkCellH},
                                 tl, tw, SDL_FLIP_NONE, 0.0f, 1.0f, t.hit_flash_t > 0.0f});
        }
    }
}

void draw_sprites(SDL_Renderer* renderer, std::vector<Sprite>& sprites) {
    std::stable_sort(sprites.begin(), sprites.end(),
                     [](const Sprite& a, const Sprite& b) { return a.sort < b.sort; });
    for (const Sprite& s : sprites) {
        SDL_SetTextureBlendMode(s.tex, SDL_BLENDMODE_BLEND);
        if (s.shadow > 0.0f) {
            SDL_SetTextureColorMod(s.tex, 6, 8, 12);
            SDL_SetTextureAlphaMod(s.tex, static_cast<Uint8>(255.0f * s.shadow));
            SDL_RenderTextureRotated(renderer, s.tex, &s.src, &s.dst, 0.0, nullptr, s.flip);
            SDL_SetTextureAlphaMod(s.tex, 255);
            continue;
        }
        if (s.flash) {
            SDL_SetTextureColorMod(s.tex, 255, 196, 178);
        } else {
            shade(s.tex, s.light, s.warm);
        }
        if (s.alpha < 0.999f) {
            SDL_SetTextureAlphaMod(s.tex, static_cast<Uint8>(255.0f * s.alpha));
            SDL_RenderTextureRotated(renderer, s.tex, &s.src, &s.dst, 0.0, nullptr, s.flip);
            SDL_SetTextureAlphaMod(s.tex, 255);
        } else {
            SDL_RenderTextureRotated(renderer, s.tex, &s.src, &s.dst, 0.0, nullptr, s.flip);
        }
    }
}

void draw_lights(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
                 const Progress& progress, float cam_x, float oy, float pulse) {
    SDL_Texture* t = atlas[kSheetLights];
    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
    const int min_x = std::max(0, static_cast<int>(std::floor(cam_x / kTileW)) - 5);
    const int max_x = std::min(
        floor.cols - 1,
        static_cast<int>(std::ceil((cam_x + static_cast<float>(kLogicalWidth)) / kTileW)) + 5);
    const int min_y = std::max(0, static_cast<int>(std::floor(-oy / kTileH)) - 5);
    const int max_y = std::min(
        floor.rows - 1,
        static_cast<int>(std::ceil((-oy + static_cast<float>(kLogicalHeight)) / kTileH)) + 5);

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const bool torch = is_torch(floor, x, y);
            const bool side_l = is_side_torch_left(floor, x, y);
            const bool side_r = is_side_torch_right(floor, x, y);
            const bool brazier = floor.prop_at(x, y) == Prop::Brazier;
            const bool inscription = floor.at(x, y) == Tile::Inscription;
            const bool arch = floor.prop_at(x, y) == Prop::Arch;
            const bool sigil = is_task_sigil(floor, progress, x, y);
            if (!torch && !side_l && !side_r && !brazier && !inscription && !arch && !sigil) {
                continue;
            }
            const float cx = static_cast<float>(x) * kTileW - cam_x +
                             (side_l ? kTileW + 6.0f : (side_r ? -6.0f : kTileW * 0.5f));
            const float cy = oy + static_cast<float>(y) * kTileH +
                             (arch ? -48.0f : (torch && y == kTorchRow ? -8.0f : kTileH * 0.4f));
            if (inscription || arch || sigil) {
                const float glow = 0.85f + 0.15f * std::sin(pulse * 2.5f + static_cast<float>(x));
                const float size = arch ? 250.0f : (inscription ? 150.0f : 124.0f);
                if (g_greyscale) {
                    SDL_SetTextureColorMod(t, 225, 225, 225);
                } else {
                    SDL_SetTextureColorMod(t, 250, 206, 148);
                }
                const float base_a = arch ? 52.0f : (inscription ? 48.0f : 34.0f);
                SDL_SetTextureAlphaMod(t, static_cast<Uint8>(base_a * glow));
                const SDL_FRect dst{cx - size * 0.5f, cy - size * 0.5f, size, size};
                const SDL_FRect src{2.0f * 256.0f, 0.0f, 256.0f, 256.0f};
                SDL_RenderTexture(renderer, t, &src, &dst);
                continue;
            }
            const float flicker =
                0.86f + 0.14f * std::sin(pulse * 3.1f + static_cast<float>(x * 7 + y * 3));
            const float size = brazier ? 264.0f : 230.0f;
            if (g_greyscale) {
                SDL_SetTextureColorMod(t, 185, 185, 185);
            } else {
                SDL_SetTextureColorMod(t, 255, 178, 102);
            }
            SDL_SetTextureAlphaMod(t, static_cast<Uint8>((brazier ? 56.0f : 48.0f) * flicker));
            const SDL_FRect dst{cx - size * 0.5f, cy - size * 0.5f, size, size};
            const SDL_FRect src{256.0f, 0.0f, 256.0f, 256.0f};
            SDL_RenderTexture(renderer, t, &src, &dst);

            if (brazier) {
                const float phase = pulse * 0.9f + static_cast<float>(x * 3 + y);
                const float mx = cx - 20.0f + std::sin(phase) * 26.0f;
                const float my = cy - 42.0f - std::fmod(phase * 16.0f, 48.0f);
                SDL_SetTextureColorMod(motes, 246, 214, 189);
                SDL_SetTextureAlphaMod(motes, 96);
                const SDL_FRect msrc{static_cast<float>(tile_hash(x, y, 3)) * 64.0f, 0.0f, 64.0f,
                                     64.0f};
                const SDL_FRect mdst{std::round(mx), std::round(my), 42.0f, 42.0f};
                SDL_RenderTexture(renderer, motes, &msrc, &mdst);
            }
        }
    }

    const float hx = hero.render_x() * kTileW - cam_x + kTileW * 0.5f;
    const float hy = oy + hero.render_y() * kTileH + kTileH * 0.5f;
    if (g_greyscale) {
        SDL_SetTextureColorMod(t, 235, 235, 235);
    } else {
        SDL_SetTextureColorMod(t, 246, 214, 189);
    }
    SDL_SetTextureAlphaMod(t, 54);
    const SDL_FRect src{2.0f * 256.0f, 0.0f, 256.0f, 256.0f};
    const SDL_FRect dst{hx - 128.0f, hy - 128.0f, 256.0f, 256.0f};
    SDL_RenderTexture(renderer, t, &src, &dst);
    if (hero.attack_hitbox_active()) {
        const float fx = hero.facing == kDirE ? 46.0f : (hero.facing == kDirW ? -46.0f : 0.0f);
        const float fy = hero.facing == kDirS ? 32.0f : (hero.facing == kDirN ? -44.0f : -12.0f);
        SDL_SetTextureAlphaMod(t, 76);
        const SDL_FRect adst{hx + fx - 92.0f, hy + fy - 92.0f, 184.0f, 184.0f};
        SDL_RenderTexture(renderer, t, &src, &adst);
    }
    SDL_SetTextureAlphaMod(t, 255);
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);
}

void draw_vignette(SDL_Renderer* renderer) {
    constexpr int kBands = 64;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < kBands; ++i) {
        const float f = static_cast<float>(i) / static_cast<float>(kBands);
        const Uint8 a = static_cast<Uint8>(120.0f * (1.0f - f) * (1.0f - f));
        SDL_SetRenderDrawColor(renderer, 6, 9, 13, a);
        const float fi = static_cast<float>(i);
        const float w = static_cast<float>(kLogicalWidth);
        const float h = static_cast<float>(kLogicalHeight);
        const SDL_FRect top{0.0f, fi, w, 1.0f};
        const SDL_FRect bottom{0.0f, h - fi - 1.0f, w, 1.0f};
        const SDL_FRect left{fi, 0.0f, 1.0f, h};
        const SDL_FRect right{w - fi - 1.0f, 0.0f, 1.0f, h};
        SDL_RenderFillRect(renderer, &top);
        SDL_RenderFillRect(renderer, &bottom);
        SDL_RenderFillRect(renderer, &left);
        SDL_RenderFillRect(renderer, &right);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

float text_width(const char* text) {
    return static_cast<float>(std::strlen(text)) * kGlyphStep;
}

void draw_text(SDL_Renderer* renderer, SDL_Texture* font, float x, float y, const char* text,
               Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    SDL_SetTextureBlendMode(font, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(font, r, g, b);
    SDL_SetTextureAlphaMod(font, a);
    float cx = x;
    for (const char* p = text; *p != '\0'; ++p) {
        const std::size_t idx = kGlyphs.find(*p);
        if (idx != std::string_view::npos) {
            const SDL_FRect src{static_cast<float>(idx) * kGlyphSize, 0.0f, kGlyphSize, kGlyphSize};
            const SDL_FRect dst{std::round(cx), std::round(y), kGlyphSize, kGlyphSize};
            SDL_RenderTexture(renderer, font, &src, &dst);
        }
        cx += kGlyphStep;
    }
    SDL_SetTextureAlphaMod(font, 255);
    SDL_SetTextureColorMod(font, 255, 255, 255);
}

void draw_coin_bursts(SDL_Renderer* renderer, const Atlas& atlas,
                      const std::vector<CoinBurst>& bursts, float cam_x, float oy) {
    SDL_Texture* fx = atlas[kSheetCoinPickup];
    SDL_SetTextureBlendMode(fx, SDL_BLENDMODE_BLEND);
    for (const CoinBurst& b : bursts) {
        const float frac = std::clamp(b.t / kCoinPickupDuration, 0.0f, 0.999f);
        const int frame = static_cast<int>(frac * static_cast<float>(kCoinPickupFrames));
        const float cx = static_cast<float>(b.x) * kTileW - cam_x + kTileW * 0.5f;
        const float cy = oy + static_cast<float>(b.y) * kTileH + kTileH * 0.42f;
        const SDL_FRect src{static_cast<float>(frame) * 48.0f, 0.0f, 48.0f, 48.0f};
        const SDL_FRect dst{std::round(cx - 30.0f), std::round(cy - 30.0f), 60.0f, 60.0f};
        SDL_RenderTexture(renderer, fx, &src, &dst);
    }
}

void draw_serif(SDL_Renderer* renderer, const Atlas& atlas, float x, float y, const char* text,
                float scale, Uint8 r, Uint8 g, Uint8 b, Uint8 a, float tracking = 0.0f);
void draw_serif_centered(SDL_Renderer* renderer, const Atlas& atlas, float cx, float y,
                         const char* text, float scale, Uint8 r, Uint8 g, Uint8 b, Uint8 a,
                         float tracking = 0.0f);

void draw_ui(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor, const Hero& hero,
             const Progress& progress, const vim::Parser& parser, bool cmd_mode,
             const std::string& cmd_buf, const std::string& cmd_msg, float cmd_msg_t,
             bool cmd_msg_warn, float clock) {
    SDL_Texture* box = atlas[kSheetSpellBox];
    SDL_SetTextureBlendMode(box, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(box, 255, 255, 255);
    const SDL_FRect box_dst{(static_cast<float>(kLogicalWidth) - 420.0f) * 0.5f,
                            static_cast<float>(kLogicalHeight) - 68.0f, 420.0f, 60.0f};
    SDL_RenderTexture(renderer, box, nullptr, &box_dst);

    char pending[32]{};
    parser.format_pending(pending, sizeof(pending));
    char line[64]{};
    if (cmd_mode) {
        const bool blink = static_cast<int>(clock * 2.4f) % 2 == 0;
        SDL_snprintf(line, sizeof(line), ":%s%s", cmd_buf.c_str(), blink ? "|" : " ");
        draw_serif(renderer, atlas, box_dst.x + 36.0f, box_dst.y + 14.0f, line, 0.64f, 246, 214,
                   189, 255, 1.5f);
    } else if (cmd_msg_t > 0.0f && !cmd_msg.empty()) {
        const Uint8 r = cmd_msg_warn ? 236 : 246;
        const Uint8 g = cmd_msg_warn ? 142 : 214;
        const Uint8 b = cmd_msg_warn ? 142 : 189;
        draw_serif_centered(renderer, atlas, box_dst.x + box_dst.w * 0.5f, box_dst.y + 15.0f,
                            cmd_msg.c_str(), 0.58f, r, g, b, 255, 1.5f);
    } else if (parser.has_pending()) {
        SDL_snprintf(line, sizeof(line), "NORMAL  [ %s ]", pending);
        draw_text(renderer, atlas[kSheetFont], box_dst.x + (box_dst.w - text_width(line)) * 0.5f,
                  box_dst.y + 20.0f, line, 140, 210, 235, 255);
    } else {
        const char* mode_label = "NORMAL";
        draw_text(renderer, atlas[kSheetFont],
                  box_dst.x + (box_dst.w - text_width(mode_label)) * 0.5f, box_dst.y + 20.0f,
                  mode_label, 246, 214, 189, 255);
    }

    if (progress.gate_timer > 0.0f && !progress.finished) {
        const float bw = 240.0f;
        const float bx = (static_cast<float>(kLogicalWidth) - bw) * 0.5f;
        const float by = box_dst.y - 38.0f;
        const float frac = std::clamp(progress.gate_timer / kGateGraceSeconds, 0.0f, 1.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 10, 14, 20, 210);
        const SDL_FRect bg{bx, by, bw, 22.0f};
        SDL_RenderFillRect(renderer, &bg);
        SDL_SetRenderDrawColor(renderer, 236, 198, 128, 225);
        const SDL_FRect fill{bx + 2.0f, by + 2.0f, (bw - 4.0f) * frac, 18.0f};
        SDL_RenderFillRect(renderer, &fill);
        SDL_SetRenderDrawColor(renderer, 168, 148, 114, 215);
        SDL_RenderRect(renderer, &bg);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        char gtxt[32]{};
        SDL_snprintf(gtxt, sizeof(gtxt), "GATE OPEN  %.1fs", progress.gate_timer);
        draw_serif_centered(renderer, atlas, bx + bw * 0.5f, by - 26.0f, gtxt, 0.44f, 246, 214, 162,
                            245, 2.0f);
    } else if (progress.clear_flash > 0.0f && progress.last_task >= 2 &&
               progress.last_task <= kTaskCount && !progress.finished) {
        const float a = std::clamp(progress.clear_flash / 0.5f, 0.0f, 1.0f);
        char ttxt[64]{};
        SDL_snprintf(ttxt, sizeof(ttxt), "MARK %02d  -  %s", progress.last_task,
                     kTaskNames[static_cast<std::size_t>(progress.last_task - 1)]);
        draw_serif_centered(renderer, atlas, static_cast<float>(kLogicalWidth) * 0.5f,
                            box_dst.y - 36.0f, ttxt, 0.46f, 246, 214, 174,
                            static_cast<Uint8>(a * 235.0f), 2.0f);
    }

    if (g_minimap) {
        SDL_Texture* frame = atlas[kSheetMinimap];
        SDL_SetTextureBlendMode(frame, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(frame, 215);
        const SDL_FRect map_dst{static_cast<float>(kLogicalWidth) - 336.0f, 16.0f, 320.0f, 200.0f};
        SDL_RenderTexture(renderer, frame, nullptr, &map_dst);
        SDL_SetTextureAlphaMod(frame, 255);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        const float sx =
            std::clamp((map_dst.w - 28.0f) / static_cast<float>(floor.cols), 1.0f, 9.0f);
        const float sy =
            std::clamp((map_dst.h - 28.0f) / static_cast<float>(floor.rows), 1.0f, 9.0f);
        const float cell_sz = std::min(sx, sy);
        const float ox = map_dst.x + (map_dst.w - static_cast<float>(floor.cols) * cell_sz) * 0.5f;
        const float oy = map_dst.y + (map_dst.h - static_cast<float>(floor.rows) * cell_sz) * 0.5f;
        for (int y = 0; y < floor.rows; ++y) {
            for (int x = 0; x < floor.cols; ++x) {
                const Tile kind = floor.at(x, y);
                if (kind == Tile::Wall) {
                    continue;
                }
                const int mark = floor.marker_at(x, y);
                if (mark > 0 && !progress.done[static_cast<std::size_t>(mark - 1)]) {
                    SDL_SetRenderDrawColor(renderer, 232, 198, 120, 230);
                } else if (kind == Tile::Void) {
                    SDL_SetRenderDrawColor(renderer, 10, 12, 16, 220);
                } else if (kind == Tile::Water) {
                    SDL_SetRenderDrawColor(renderer, 46, 86, 120, 200);
                } else {
                    SDL_SetRenderDrawColor(renderer, 92, 100, 110, 160);
                }
                const SDL_FRect cell{ox + static_cast<float>(x) * cell_sz,
                                     oy + static_cast<float>(y) * cell_sz, std::max(1.2f, cell_sz),
                                     std::max(1.2f, cell_sz)};
                SDL_RenderFillRect(renderer, &cell);
            }
        }
        SDL_SetRenderDrawColor(renderer, 246, 214, 189, 255);
        const SDL_FRect me{ox + static_cast<float>(hero.tile_x) * cell_sz - 2.0f,
                           oy + static_cast<float>(hero.tile_y) * cell_sz - 2.0f,
                           std::max(4.0f, cell_sz + 3.0f), std::max(4.0f, cell_sz + 3.0f)};
        SDL_RenderFillRect(renderer, &me);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}

void draw_panel(const Floor& floor, const Hero& hero, const Progress& progress,
                const vim::Parser& parser, const char* video_driver, double frame_ms) {
    ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(400.0f, 0.0f), ImGuiCond_FirstUseEver);
    const FloorMeta& meta = floor_meta(progress.floor_num);
    char heading[64]{};
    SDL_snprintf(heading, sizeof(heading), "%s - %s", meta.code, meta.title_mixed);
    if (ImGui::Begin(heading)) {
        ImGui::Text("%s  |  %.1f fps", video_driver ? video_driver : "unknown",
                    frame_ms > 0.0 ? 1000.0 / frame_ms : 0.0);
        ImGui::Separator();
        ImGui::Text("Tasks %d / %d      Presses %d      Falls %d", progress.cleared(), kTaskCount,
                    progress.presses, progress.falls);
        ImGui::Text("Tile (%d, %d)   F1 grey  F2 hide  M map  F5 respawn  F11 window", hero.tile_x,
                    hero.tile_y);

        char pending[32]{};
        parser.format_pending(pending, sizeof(pending));
        ImGui::Text("pending: %s", parser.has_pending() ? pending : "-");
        if (progress.gate_timer > 0.0f) {
            ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "GATE OPEN  %.1fs",
                               static_cast<double>(progress.gate_timer));
        }
        if (floor.at(hero.tile_x, hero.tile_y) == Tile::Inscription) {
            ImGui::TextColored(ImVec4(0.96f, 0.84f, 0.74f, 1.0f),
                               "h j k l - STEP.  Left. Down. Up. Right.");
        }
        ImGui::Separator();
        for (int i = 0; i < kTaskCount; ++i) {
            const bool done = progress.done[static_cast<std::size_t>(i)];
            ImGui::TextColored(
                done ? ImVec4(0.45f, 0.55f, 0.45f, 1.0f) : ImVec4(0.85f, 0.85f, 0.85f, 1.0f),
                "%s %2d %c  %s", done ? "x" : " ", i + 1, kMarks[static_cast<std::size_t>(i)],
                kTaskNames[static_cast<std::size_t>(i)]);
        }
    }
    ImGui::End();
}

constexpr std::array<const char*, 4> kWaterStepPaths = {
    "assets/audio/water_step_01.wav",
    "assets/audio/water_step_02.wav",
    "assets/audio/water_step_03.wav",
    "assets/audio/water_step_04.wav",
};
constexpr const char* kCoinPickupPath = "assets/audio/coin_pickup.wav";
constexpr const char* kPitFallPath = "assets/audio/pit_fall.wav";
constexpr const char* kChainWhipPath = "assets/audio/chain_whip.wav";
constexpr const char* kThrallHitPath = "assets/audio/thrall_hit.wav";
constexpr const char* kThrallDiePath = "assets/audio/thrall_die.wav";

struct SoundClip {
    SDL_AudioSpec spec{};
    Uint8* data = nullptr;
    Uint32 len = 0;
};

struct Audio {
    SDL_AudioDeviceID device = 0;
    std::array<SoundClip, kWaterStepPaths.size()> water_steps{};
    SoundClip coin_clip{};
    SoundClip pit_clip{};
    SoundClip chain_clip{};
    SoundClip thrall_hit_clip{};
    SoundClip thrall_die_clip{};
    std::array<SDL_AudioStream*, 8> voices{};
    std::size_t next_clip = 0;
    std::size_t next_voice = 0;
    float sfx_gain = 0.85f;

    void set_volume(int master_pct, int sfx_pct) {
        const float m = std::clamp(static_cast<float>(master_pct) / 100.0f, 0.0f, 1.0f);
        const float s = std::clamp(static_cast<float>(sfx_pct) / 100.0f, 0.0f, 1.0f);
        sfx_gain = m * s * 0.85f;
    }

    static bool load_clip(const char* rel, SoundClip& out) {
        const std::string resolved = asset_path(rel);
        if (SDL_LoadWAV(resolved.c_str(), &out.spec, &out.data, &out.len)) {
            return true;
        }
        std::fprintf(stderr, "SDL_LoadWAV failed for %s: %s\n", resolved.c_str(), SDL_GetError());
        return false;
    }

    bool init() {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            return false;
        }
        device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
        if (device == 0) {
            return false;
        }
        bool loaded_any = false;
        for (std::size_t i = 0; i < kWaterStepPaths.size(); ++i) {
            if (load_clip(kWaterStepPaths[i], water_steps[i])) {
                loaded_any = true;
            }
        }
        loaded_any = load_clip(kCoinPickupPath, coin_clip) || loaded_any;
        loaded_any = load_clip(kPitFallPath, pit_clip) || loaded_any;
        loaded_any = load_clip(kChainWhipPath, chain_clip) || loaded_any;
        loaded_any = load_clip(kThrallHitPath, thrall_hit_clip) || loaded_any;
        loaded_any = load_clip(kThrallDiePath, thrall_die_clip) || loaded_any;
        if (!loaded_any) {
            destroy();
            return false;
        }
        const SDL_AudioSpec& spec =
            water_steps[0].data != nullptr ? water_steps[0].spec : coin_clip.spec;
        for (SDL_AudioStream*& v : voices) {
            v = SDL_CreateAudioStream(&spec, nullptr);
            if (v != nullptr) {
                SDL_BindAudioStream(device, v);
            }
        }
        return true;
    }

    void play_clip(const SoundClip& clip, float pitch, float gain_scale) {
        if (device == 0 || sfx_gain <= 0.001f || clip.data == nullptr) {
            return;
        }
        SDL_AudioStream* voice = voices[next_voice % voices.size()];
        ++next_voice;
        if (voice == nullptr) {
            return;
        }
        SDL_ClearAudioStream(voice);
        SDL_SetAudioStreamFormat(voice, &clip.spec, nullptr);
        SDL_SetAudioStreamFrequencyRatio(voice, pitch);
        SDL_SetAudioStreamGain(voice, sfx_gain * gain_scale);
        SDL_PutAudioStreamData(voice, clip.data, static_cast<int>(clip.len));
    }

    void play_water_step() {
        const SoundClip& clip = water_steps[next_clip % water_steps.size()];
        ++next_clip;
        static constexpr std::array<float, 4> kPitches = {0.94f, 1.00f, 0.97f, 1.03f};
        play_clip(clip, kPitches[next_clip % kPitches.size()], 1.0f);
    }

    void play_coin_pickup() {
        static constexpr std::array<float, 4> kPitches = {0.98f, 1.02f, 1.00f, 1.04f};
        play_clip(coin_clip, kPitches[next_voice % kPitches.size()], 0.95f);
    }

    void play_pit_fall() { play_clip(pit_clip, 1.0f, 1.05f); }

    void play_chain_whip() {
        static constexpr std::array<float, 4> kPitches = {0.95f, 1.02f, 0.98f, 1.05f};
        play_clip(chain_clip, kPitches[next_voice % kPitches.size()], 0.95f);
    }

    void play_thrall_hit() {
        static constexpr std::array<float, 4> kPitches = {0.94f, 1.03f, 0.98f, 1.06f};
        play_clip(thrall_hit_clip, kPitches[next_voice % kPitches.size()], 1.0f);
    }

    void play_thrall_die() { play_clip(thrall_die_clip, 0.98f, 1.0f); }

    static void free_clip(SoundClip& clip) {
        if (clip.data != nullptr) {
            SDL_free(clip.data);
            clip.data = nullptr;
            clip.len = 0;
        }
    }

    void destroy() {
        for (SDL_AudioStream*& v : voices) {
            if (v != nullptr) {
                SDL_DestroyAudioStream(v);
                v = nullptr;
            }
        }
        for (SoundClip& clip : water_steps) {
            free_clip(clip);
        }
        free_clip(coin_clip);
        free_clip(pit_clip);
        free_clip(chain_clip);
        free_clip(thrall_hit_clip);
        free_clip(thrall_die_clip);
        if (device != 0) {
            SDL_CloseAudioDevice(device);
            device = 0;
        }
    }
};

void move_thrall_step(Thrall& t, float dx, float dy, const Floor& floor, bool gate_open) {
    const float nx = t.x + dx;
    if (thrall_can_stand(floor, nx, t.y, gate_open)) {
        t.x = nx;
    }
    const float ny = t.y + dy;
    if (thrall_can_stand(floor, t.x, ny, gate_open)) {
        t.y = ny;
    }
}

void update_thralls(std::vector<Thrall>& thralls, Hero& hero, Progress& progress,
                    const Floor& floor, Audio& audio, float dt, float time_scale,
                    bool& triggered_gameover) {
    const float hx = hero.render_x();
    const float hy = hero.render_y();
    const bool gate_open = progress.gate_timer > 0.0f;
    const bool hero_alive = progress.lives > 0 && !progress.finished;
    const float ai_dt = dt * time_scale;

    if (hero.attack_hitbox_active()) {
        const float fx = hero.facing == kDirE ? 1.0f : (hero.facing == kDirW ? -1.0f : 0.0f);
        const float fy = hero.facing == kDirS ? 1.0f : (hero.facing == kDirN ? -1.0f : 0.0f);
        for (Thrall& t : thralls) {
            if (t.removed || t.state == ThrallState::Dying || t.state == ThrallState::Ash ||
                t.last_hero_swing == hero.attack_id) {
                continue;
            }
            const float dx = t.x - hx;
            const float dy = t.y - hy;
            const float fwd = dx * fx + dy * fy;
            const float side = std::abs(dx * (-fy) + dy * fx);
            if (fwd >= -0.25f && fwd <= kHeroAttackRange && side <= kHeroAttackHalfWidth) {
                t.last_hero_swing = hero.attack_id;
                --t.hp;
                t.hit_flash_t = 0.18f;
                const float len = std::sqrt(dx * dx + dy * dy);
                const float nx = len > 0.01f ? dx / len : fx;
                const float ny = len > 0.01f ? dy / len : fy;
                t.kb_vx = nx * 6.5f;
                t.kb_vy = ny * 6.5f;
                t.kb_t = 0.14f;
                if (t.hp <= 0) {
                    t.state = ThrallState::Dying;
                    t.state_t = 0.0f;
                    audio.play_thrall_die();
                } else {
                    if (t.state == ThrallState::Attack &&
                        t.state_t < kThrallAttackFrameDur * 2.0f) {
                        t.state = ThrallState::Chase;
                        t.state_t = 0.0f;
                        t.attack_cd = 0.35f;
                    }
                    audio.play_thrall_hit();
                }
            }
        }
    }

    static constexpr std::array<std::pair<float, float>, 4> kPatrolOffsets = {
        std::pair<float, float>{-2.2f, 0.0f},
        std::pair<float, float>{2.2f, 0.0f},
        std::pair<float, float>{0.0f, -1.6f},
        std::pair<float, float>{0.0f, 1.6f},
    };

    for (std::size_t i = 0; i < thralls.size(); ++i) {
        Thrall& t = thralls[i];
        if (t.removed) {
            continue;
        }
        if (t.hit_flash_t > 0.0f) {
            t.hit_flash_t = std::max(0.0f, t.hit_flash_t - dt);
        }
        if (t.attack_cd > 0.0f) {
            t.attack_cd = std::max(0.0f, t.attack_cd - ai_dt);
        }
        if (t.kb_t > 0.0f) {
            const float step_t = std::min(dt, t.kb_t);
            move_thrall_step(t, t.kb_vx * step_t, t.kb_vy * step_t, floor, gate_open);
            t.kb_t = std::max(0.0f, t.kb_t - dt);
        }

        if (t.state == ThrallState::Dying) {
            t.state_t += dt;
            if (t.state_t >= kThrallDeathFrameDur * static_cast<float>(kHeroFrames)) {
                t.state = ThrallState::Ash;
                t.state_t = 0.0f;
            }
            continue;
        }
        if (t.state == ThrallState::Ash) {
            t.state_t += dt;
            if (t.state_t >= kThrallAshHold + kThrallAshFade) {
                t.removed = true;
            }
            continue;
        }

        const float dx_h = hx - t.x;
        const float dy_h = hy - t.y;
        const float dist_h = std::sqrt(dx_h * dx_h + dy_h * dy_h);

        if (t.state == ThrallState::Attack) {
            t.state_t += ai_dt;
            if (!t.attack_did_hit && t.state_t >= kThrallAttackFrameDur * 2.0f) {
                t.attack_did_hit = true;
                if (hero_alive && hero.invuln_t <= 0.0f && dist_h <= kThrallHitRange) {
                    progress.lives = std::max(0, progress.lives - 1);
                    progress.seal_crack_idx = progress.lives;
                    progress.seal_crack_t = kSealCrackDuration;
                    progress.damage_flash = 0.55f;
                    progress.dirty = true;
                    hero.invuln_t = kHeroInvulnDuration;
                    hero.hurt_flash_t = 0.22f;
                    audio.play_pit_fall();
                    if (progress.lives <= 0) {
                        hero.moving = false;
                        hero.queued_steps = 0;
                        hero.attacking = false;
                        triggered_gameover = true;
                    } else {
                        const int kbx =
                            std::abs(dx_h) >= std::abs(dy_h) ? (dx_h >= 0.0f ? 1 : -1) : 0;
                        const int kby =
                            std::abs(dy_h) > std::abs(dx_h) ? (dy_h >= 0.0f ? 1 : -1) : 0;
                        const int nx = hero.tile_x + kbx;
                        const int ny = hero.tile_y + kby;
                        if (floor.is_walkable(nx, ny, gate_open) &&
                            floor.at(nx, ny) != Tile::Void) {
                            hero.from_x = hero.tile_x;
                            hero.from_y = hero.tile_y;
                            hero.tile_x = nx;
                            hero.tile_y = ny;
                            hero.moving = true;
                            hero.move_t = 0.35f;
                            hero.queued_steps = 0;
                        }
                    }
                }
            }
            if (t.state_t >= kThrallAttackFrameDur * static_cast<float>(kHeroFrames)) {
                t.state = ThrallState::Chase;
                t.state_t = 0.0f;
                t.attack_cd = kThrallAttackCooldown;
            }
            continue;
        }

        if (t.state == ThrallState::Patrol) {
            if (hero_alive && dist_h <= kThrallAggroRange) {
                t.state = ThrallState::Chase;
                t.state_t = 0.0f;
                t.patrol_moving = false;
                continue;
            }
            if (!t.patrol_moving) {
                t.state_t += ai_dt;
                if (t.state_t >= 0.85f) {
                    t.state_t = 0.0f;
                    const auto [ox, oy_off] =
                        kPatrolOffsets[static_cast<std::size_t>(t.patrol_step) %
                                       kPatrolOffsets.size()];
                    ++t.patrol_step;
                    const float cand_x = t.home_x + ox;
                    const float cand_y = t.home_y + oy_off;
                    if (thrall_can_stand(floor, cand_x, cand_y, gate_open)) {
                        t.target_x = cand_x;
                        t.target_y = cand_y;
                        t.patrol_moving = true;
                    }
                }
            } else {
                const float pdx = t.target_x - t.x;
                const float pdy = t.target_y - t.y;
                const float pdist = std::sqrt(pdx * pdx + pdy * pdy);
                if (pdist <= 0.12f) {
                    t.patrol_moving = false;
                    t.state_t = 0.0f;
                } else {
                    const float vx = (pdx / pdist) * kThrallPatrolSpeed;
                    const float vy = (pdy / pdist) * kThrallPatrolSpeed;
                    t.facing = dir_from_vec(vx, vy);
                    const float prev_x = t.x;
                    const float prev_y = t.y;
                    move_thrall_step(t, vx * ai_dt, vy * ai_dt, floor, gate_open);
                    t.anim_phase += ai_dt * kThrallWalkAnimFps * 0.78f;
                    if (std::abs(t.x - prev_x) + std::abs(t.y - prev_y) < 0.001f * ai_dt) {
                        t.patrol_moving = false;
                        t.state_t = 0.0f;
                    }
                }
            }
            continue;
        }

        if (!hero_alive || dist_h > kThrallDeaggroRange) {
            t.state = ThrallState::Patrol;
            t.state_t = 0.0f;
            t.patrol_moving = false;
            continue;
        }
        if (dist_h <= kThrallMeleeRange && t.attack_cd <= 0.0f) {
            t.facing = dir_from_vec(dx_h, dy_h);
            t.state = ThrallState::Attack;
            t.state_t = 0.0f;
            t.attack_did_hit = false;
            continue;
        }
        if (dist_h > 0.75f) {
            float vx = (dx_h / dist_h) * kThrallChaseSpeed;
            float vy = (dy_h / dist_h) * kThrallChaseSpeed;
            for (std::size_t j = 0; j < thralls.size(); ++j) {
                if (j == i) {
                    continue;
                }
                const Thrall& other = thralls[j];
                if (other.removed || other.state == ThrallState::Dying ||
                    other.state == ThrallState::Ash) {
                    continue;
                }
                const float sdx = t.x - other.x;
                const float sdy = t.y - other.y;
                const float sd = std::sqrt(sdx * sdx + sdy * sdy);
                if (sd > 0.001f && sd < 1.05f) {
                    const float push = (1.05f - sd) * 2.4f;
                    vx += (sdx / sd) * push;
                    vy += (sdy / sd) * push;
                }
            }
            t.facing = dir_from_vec(dx_h, dy_h);
            move_thrall_step(t, vx * ai_dt, vy * ai_dt, floor, gate_open);
            t.anim_phase += ai_dt * kThrallWalkAnimFps;
        } else {
            t.facing = dir_from_vec(dx_h, dy_h);
        }
    }
}

constexpr int kSaveSlotCount = 3;
constexpr int kIntroSlideCount = 4;
constexpr float kSplashFadeIn = 0.80f;
constexpr float kSplashFadeOut = 0.42f;
constexpr float kSplashInputGrace = 0.35f;
constexpr float kIntroFadeIn = 0.78f;
constexpr float kIntroFadeOut = 0.48f;
constexpr float kIntroTextDelay = 0.55f;
constexpr float kIntroWordStep = 0.21f;
constexpr float kIntroLinePause = 0.42f;
constexpr float kFloorCardDuration = 2.4f;

enum class Screen : std::uint8_t {
    Splash,
    Title,
    SaveSlots,
    Intro,
    Dealer,
    Settings,
    Playing,
    Pause
};

struct Settings {
    int master_volume = 80;
    int sfx_volume = 100;
    int music_volume = 70;
    bool fullscreen = true;
    bool vsync = true;
    bool key_hints = true;
    bool auto_save = false;
    int last_slot = -1;
};

struct SaveSlot {
    bool occupied = false;
    int floor_num = 1;
    int floor_start_coins = 0;
    int hero_x = 1;
    int hero_y = 1;
    int presses = 0;
    int falls = 0;
    int lives = kMaxLives;
    int coins = 0;
    std::uint32_t done_mask = 0;
    std::uint32_t coin_mask = 0;
    std::uint8_t step_mask = 0;
    bool has_chain = false;
    bool sever_learned = false;
    bool finished = false;

    int cleared() const {
        int n = 0;
        for (int i = 0; i < kTaskCount; ++i) {
            if ((done_mask & (1U << static_cast<unsigned>(i))) != 0U) {
                ++n;
            }
        }
        return n;
    }
};

std::filesystem::path pref_dir() {
    char* raw = SDL_GetPrefPath("unwritten", "unwritten");
    if (raw != nullptr) {
        std::filesystem::path dir(raw);
        SDL_free(raw);
        return dir;
    }
    return std::filesystem::current_path();
}

bool write_text_atomic(const std::filesystem::path& target, const std::string& content) {
    std::error_code ec;
    std::filesystem::create_directories(target.parent_path(), ec);
    std::filesystem::path tmp = target;
    tmp += ".tmp";
    std::FILE* fp = std::fopen(tmp.string().c_str(), "wb");
    if (fp == nullptr) {
        return false;
    }
    const std::size_t written = std::fwrite(content.data(), 1, content.size(), fp);
    const int closed = std::fclose(fp);
    if (written != content.size() || closed != 0) {
        std::filesystem::remove(tmp, ec);
        return false;
    }
    std::filesystem::rename(tmp, target, ec);
    return !ec;
}

bool read_text_file(const std::filesystem::path& target, std::string& out) {
    std::size_t size = 0;
    void* raw = SDL_LoadFile(target.string().c_str(), &size);
    if (raw == nullptr) {
        return false;
    }
    out.assign(static_cast<const char*>(raw), size);
    SDL_free(raw);
    return true;
}

bool parse_kv_int(const std::string& text, std::string_view key, int& out) {
    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t eol = text.find('\n', pos);
        const std::size_t end = eol == std::string::npos ? text.size() : eol;
        const std::string_view line(text.data() + pos, end - pos);
        if (line.size() > key.size() + 1 && line.substr(0, key.size()) == key &&
            line[key.size()] == '=') {
            const std::string val(line.substr(key.size() + 1));
            char* tail = nullptr;
            const long parsed = std::strtol(val.c_str(), &tail, 10);
            if (tail != val.c_str()) {
                out = static_cast<int>(parsed);
                return true;
            }
        }
        pos = end + 1;
    }
    return false;
}

void load_settings(const std::filesystem::path& dir, Settings& s) {
    std::string text;
    if (!read_text_file(dir / "settings.cfg", text)) {
        return;
    }
    int v = 0;
    if (parse_kv_int(text, "master", v)) {
        s.master_volume = std::clamp(v, 0, 100);
    }
    if (parse_kv_int(text, "sfx", v)) {
        s.sfx_volume = std::clamp(v, 0, 100);
    }
    if (parse_kv_int(text, "music", v)) {
        s.music_volume = std::clamp(v, 0, 100);
    }
    if (parse_kv_int(text, "fullscreen", v)) {
        s.fullscreen = v != 0;
    }
    if (parse_kv_int(text, "vsync", v)) {
        s.vsync = v != 0;
    }
    if (parse_kv_int(text, "key_hints", v)) {
        s.key_hints = v != 0;
    }
    if (parse_kv_int(text, "auto_save", v)) {
        s.auto_save = v != 0;
    }
    if (parse_kv_int(text, "last_slot", v)) {
        s.last_slot = std::clamp(v, -1, kSaveSlotCount - 1);
    }
}

void save_settings(const std::filesystem::path& dir, const Settings& s) {
    char buf[256]{};
    SDL_snprintf(buf, sizeof(buf),
                 "version=1\nmaster=%d\nsfx=%d\nmusic=%d\nfullscreen=%d\nvsync=%d\nkey_hints=%d\n"
                 "auto_save=%d\nlast_slot=%d\n",
                 s.master_volume, s.sfx_volume, s.music_volume, s.fullscreen ? 1 : 0,
                 s.vsync ? 1 : 0, s.key_hints ? 1 : 0, s.auto_save ? 1 : 0, s.last_slot);
    write_text_atomic(dir / "settings.cfg", buf);
}

std::filesystem::path slot_file(const std::filesystem::path& dir, int idx) {
    char name[32]{};
    SDL_snprintf(name, sizeof(name), "slot_%d.sav", idx + 1);
    return dir / name;
}

void load_slots(const std::filesystem::path& dir, std::array<SaveSlot, kSaveSlotCount>& slots) {
    for (int i = 0; i < kSaveSlotCount; ++i) {
        SaveSlot& slot = slots[static_cast<std::size_t>(i)];
        slot = SaveSlot{};
        std::string text;
        if (!read_text_file(slot_file(dir, i), text)) {
            continue;
        }
        int ver = 0;
        if (!parse_kv_int(text, "version", ver) || ver != 1) {
            continue;
        }
        slot.occupied = true;
        parse_kv_int(text, "floor", slot.floor_num);
        slot.floor_num = std::clamp(slot.floor_num, 1, kFloorCount);
        parse_kv_int(text, "floor_start_coins", slot.floor_start_coins);
        parse_kv_int(text, "hero_x", slot.hero_x);
        parse_kv_int(text, "hero_y", slot.hero_y);
        parse_kv_int(text, "presses", slot.presses);
        parse_kv_int(text, "falls", slot.falls);
        if (parse_kv_int(text, "lives", slot.lives)) {
            slot.lives = std::clamp(slot.lives, 1, kMaxLives);
        }
        parse_kv_int(text, "coins", slot.coins);
        int mask = 0;
        if (parse_kv_int(text, "done_mask", mask)) {
            slot.done_mask = static_cast<std::uint32_t>(mask);
        }
        int cmask = 0;
        if (parse_kv_int(text, "coin_mask", cmask)) {
            slot.coin_mask = static_cast<std::uint32_t>(cmask);
        }
        int smask = 0;
        if (parse_kv_int(text, "step_mask", smask)) {
            slot.step_mask = static_cast<std::uint8_t>(smask & 0x0F);
        } else if (slot.presses >= 8) {
            slot.step_mask = 0x0FU;
        }
        int chain = 0;
        if (parse_kv_int(text, "has_chain", chain)) {
            slot.has_chain = chain != 0;
        } else {
            slot.has_chain = slot.floor_num >= 2;
        }
        int sev = 0;
        if (parse_kv_int(text, "sever_learned", sev)) {
            slot.sever_learned = sev != 0;
        }
        int fin = 0;
        if (parse_kv_int(text, "finished", fin)) {
            slot.finished = fin != 0;
        }
    }
}

void write_slot(const std::filesystem::path& dir, int idx, const Hero& hero,
                const Progress& progress, std::array<SaveSlot, kSaveSlotCount>& slots) {
    if (idx < 0 || idx >= kSaveSlotCount) {
        return;
    }
    std::uint32_t mask = 0;
    for (int i = 0; i < kTaskCount; ++i) {
        if (progress.done[static_cast<std::size_t>(i)]) {
            mask |= (1U << static_cast<unsigned>(i));
        }
    }
    SaveSlot& slot = slots[static_cast<std::size_t>(idx)];
    slot.occupied = true;
    slot.floor_num = std::clamp(progress.floor_num, 1, kFloorCount);
    slot.floor_start_coins = progress.floor_start_coins;
    slot.hero_x = hero.tile_x;
    slot.hero_y = hero.tile_y;
    slot.presses = progress.presses;
    slot.falls = progress.falls;
    slot.lives = std::clamp(progress.lives, 1, kMaxLives);
    slot.coins = progress.coins;
    slot.done_mask = mask;
    slot.coin_mask = progress.coin_mask;
    slot.step_mask = progress.step_mask;
    slot.has_chain = progress.has_chain;
    slot.sever_learned = progress.sever_learned;
    slot.finished = progress.finished;

    char buf[416]{};
    SDL_snprintf(
        buf, sizeof(buf),
        "version=1\nfloor=%d\nfloor_start_coins=%d\nhero_x=%d\nhero_y=%d\npresses=%d\nfalls=%d\n"
        "lives=%d\ncoins=%d\ndone_mask=%u\ncoin_mask=%u\nstep_mask=%u\nhas_chain=%d\n"
        "sever_learned=%d\nfinished=%d\n",
        slot.floor_num, slot.floor_start_coins, slot.hero_x, slot.hero_y, slot.presses, slot.falls,
        slot.lives, slot.coins, slot.done_mask, slot.coin_mask,
        static_cast<unsigned>(slot.step_mask), slot.has_chain ? 1 : 0, slot.sever_learned ? 1 : 0,
        slot.finished ? 1 : 0);
    write_text_atomic(slot_file(dir, idx), buf);
}

void erase_slot(const std::filesystem::path& dir, int idx,
                std::array<SaveSlot, kSaveSlotCount>& slots) {
    if (idx < 0 || idx >= kSaveSlotCount) {
        return;
    }
    std::error_code ec;
    std::filesystem::remove(slot_file(dir, idx), ec);
    slots[static_cast<std::size_t>(idx)] = SaveSlot{};
}

int find_continue_slot(const std::array<SaveSlot, kSaveSlotCount>& slots, int preferred) {
    if (preferred >= 0 && preferred < kSaveSlotCount &&
        slots[static_cast<std::size_t>(preferred)].occupied) {
        return preferred;
    }
    for (int i = 0; i < kSaveSlotCount; ++i) {
        if (slots[static_cast<std::size_t>(i)].occupied) {
            return i;
        }
    }
    return -1;
}

float serif_width(const Atlas& atlas, const char* text, float scale, float tracking = 0.0f) {
    float w = 0.0f;
    for (const char* p = text; *p != '\0'; ++p) {
        const unsigned char uc = static_cast<unsigned char>(*p);
        const int idx = (uc >= 32 && uc <= 126) ? static_cast<int>(uc - 32) : 0;
        w += atlas.serif_widths[static_cast<std::size_t>(idx)] * scale;
        if (*(p + 1) != '\0') {
            w += tracking;
        }
    }
    return w;
}

void draw_serif(SDL_Renderer* renderer, const Atlas& atlas, float x, float y, const char* text,
                float scale, Uint8 r, Uint8 g, Uint8 b, Uint8 a, float tracking) {
    SDL_Texture* font = atlas[kSheetSerifFont];
    SDL_SetTextureBlendMode(font, SDL_BLENDMODE_BLEND);

    auto render_pass = [&](float ox, float oy, Uint8 cr, Uint8 cg, Uint8 cb, Uint8 ca) {
        SDL_SetTextureColorMod(font, cr, cg, cb);
        SDL_SetTextureAlphaMod(font, ca);
        float cx = x + ox;
        for (const char* p = text; *p != '\0'; ++p) {
            const unsigned char uc = static_cast<unsigned char>(*p);
            const int idx = (uc >= 32 && uc <= 126) ? static_cast<int>(uc - 32) : 0;
            if (uc > 32 && uc <= 126) {
                const int gx = idx % kSerifCols;
                const int gy = idx / kSerifCols;
                const SDL_FRect src{static_cast<float>(gx) * kSerifCellW,
                                    static_cast<float>(gy) * kSerifCellH, kSerifCellW, kSerifCellH};
                const SDL_FRect dst{cx - 4.0f * scale, y + oy - 8.0f * scale, kSerifCellW * scale,
                                    kSerifCellH * scale};
                SDL_RenderTexture(renderer, font, &src, &dst);
            }
            cx += atlas.serif_widths[static_cast<std::size_t>(idx)] * scale + tracking;
        }
    };

    const Uint8 shadow_a = static_cast<Uint8>(static_cast<int>(a) * 180 / 255);
    render_pass(2.0f, 2.0f, 4, 6, 9, shadow_a);
    render_pass(0.0f, 0.0f, r, g, b, a);
    SDL_SetTextureAlphaMod(font, 255);
    SDL_SetTextureColorMod(font, 255, 255, 255);
}

void draw_serif_centered(SDL_Renderer* renderer, const Atlas& atlas, float cx, float y,
                         const char* text, float scale, Uint8 r, Uint8 g, Uint8 b, Uint8 a,
                         float tracking) {
    const float w = serif_width(atlas, text, scale, tracking);
    draw_serif(renderer, atlas, cx - w * 0.5f, y, text, scale, r, g, b, a, tracking);
}

void draw_diamond(SDL_Renderer* renderer, float cx, float cy, float radius, Uint8 r, Uint8 g,
                  Uint8 b, Uint8 a) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    const int rad = static_cast<int>(radius);
    for (int dy = -rad; dy <= rad; ++dy) {
        const float span = static_cast<float>(rad - std::abs(dy));
        const SDL_FRect strip{cx - span, cy + static_cast<float>(dy), span * 2.0f + 1.0f, 1.0f};
        SDL_RenderFillRect(renderer, &strip);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_rule(SDL_Renderer* renderer, float cx, float y, float half_w, Uint8 r, Uint8 g, Uint8 b,
               Uint8 a) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    constexpr int kSteps = 24;
    const float seg = half_w / static_cast<float>(kSteps);
    for (int i = 0; i < kSteps; ++i) {
        const float t = 1.0f - static_cast<float>(i) / static_cast<float>(kSteps);
        const Uint8 sa = static_cast<Uint8>(static_cast<float>(a) * t * t);
        SDL_SetRenderDrawColor(renderer, r, g, b, sa);
        const SDL_FRect left{cx - static_cast<float>(i + 1) * seg, y, seg + 1.0f, 1.5f};
        const SDL_FRect right{cx + static_cast<float>(i) * seg, y, seg + 1.0f, 1.5f};
        SDL_RenderFillRect(renderer, &left);
        SDL_RenderFillRect(renderer, &right);
    }
    draw_diamond(renderer, cx, y + 0.5f, 4.0f, r, g, b, a);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_modal_panel(SDL_Renderer* renderer, float x, float y, float w, float h) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 9, 13, 19, 236);
    const SDL_FRect fill{x, y, w, h};
    SDL_RenderFillRect(renderer, &fill);

    SDL_SetRenderDrawColor(renderer, 152, 132, 98, 210);
    SDL_RenderRect(renderer, &fill);

    SDL_SetRenderDrawColor(renderer, 58, 70, 84, 170);
    const SDL_FRect inner{x + 6.0f, y + 6.0f, w - 12.0f, h - 12.0f};
    SDL_RenderRect(renderer, &inner);

    draw_diamond(renderer, x + 6.0f, y + 6.0f, 4.0f, 212, 182, 138, 220);
    draw_diamond(renderer, x + w - 6.0f, y + 6.0f, 4.0f, 212, 182, 138, 220);
    draw_diamond(renderer, x + 6.0f, y + h - 6.0f, 4.0f, 212, 182, 138, 220);
    draw_diamond(renderer, x + w - 6.0f, y + h - 6.0f, 4.0f, 212, 182, 138, 220);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_title_backdrop(SDL_Renderer* renderer, const Atlas& atlas, float clock) {
    SDL_Texture* bg = atlas[kSheetTitleBackdrop];
    const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                         static_cast<float>(kLogicalHeight)};
    SDL_RenderTexture(renderer, bg, nullptr, &full);

    SDL_Texture* lights = atlas[kSheetLights];
    SDL_SetTextureBlendMode(lights, SDL_BLENDMODE_ADD);
    const float flick_l = 0.88f + 0.12f * std::sin(clock * 7.4f + 0.3f);
    const float flick_r = 0.88f + 0.12f * std::sin(clock * 6.9f + 2.1f);
    const float breath = 0.84f + 0.16f * std::sin(clock * 1.9f);

    const SDL_FRect warm_src{0.0f, 0.0f, 256.0f, 256.0f};
    SDL_SetTextureColorMod(lights, 255, 196, 118);

    SDL_SetTextureAlphaMod(lights, static_cast<Uint8>(92.0f * flick_l));
    const float rl = 230.0f * flick_l;
    const SDL_FRect lb{628.0f - rl, 740.0f - rl, rl * 2.0f, rl * 2.0f};
    SDL_RenderTexture(renderer, lights, &warm_src, &lb);

    SDL_SetTextureAlphaMod(lights, static_cast<Uint8>(92.0f * flick_r));
    const float rr = 230.0f * flick_r;
    const SDL_FRect rb{1292.0f - rr, 741.0f - rr, rr * 2.0f, rr * 2.0f};
    SDL_RenderTexture(renderer, lights, &warm_src, &rb);

    SDL_SetTextureColorMod(lights, 246, 214, 168);
    SDL_SetTextureAlphaMod(lights, static_cast<Uint8>(64.0f * breath));
    const float ra = 250.0f * breath;
    const SDL_FRect arch{960.0f - ra, 720.0f - ra, ra * 2.0f, ra * 2.0f};
    SDL_RenderTexture(renderer, lights, &warm_src, &arch);

    SDL_SetTextureAlphaMod(lights, 255);
    SDL_SetTextureColorMod(lights, 255, 255, 255);

    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(motes, 246, 214, 189);
    for (int i = 0; i < 18; ++i) {
        const float fi = static_cast<float>(i);
        const float phase =
            std::fmod(clock * (0.045f + 0.008f * static_cast<float>(i % 4)) + fi * 0.19f, 1.0f);
        const float mx =
            520.0f + std::fmod(fi * 173.0f, 880.0f) + std::sin(clock * 0.9f + fi * 1.7f) * 26.0f;
        const float my = 860.0f - phase * 760.0f;
        const float fade = std::sin(phase * 3.1415926f);
        const float sz = 10.0f + static_cast<float>(i % 3) * 4.0f;
        SDL_SetTextureAlphaMod(motes, static_cast<Uint8>(fade * 115.0f));
        const SDL_FRect msrc{0.0f, 0.0f, 64.0f, 64.0f};
        const SDL_FRect mdst{mx, my, sz, sz};
        SDL_RenderTexture(renderer, motes, &msrc, &mdst);
    }
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);
    draw_vignette(renderer);
}

void draw_menu_row(SDL_Renderer* renderer, const Atlas& atlas, float cx, float y, const char* label,
                   bool selected, float clock, float scale = 0.78f) {
    if (selected) {
        const float pulse = 0.85f + 0.15f * std::sin(clock * 4.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        constexpr int kSteps = 20;
        const float half_w = 210.0f;
        const float seg = half_w / static_cast<float>(kSteps);
        for (int i = 0; i < kSteps; ++i) {
            const float t = 1.0f - static_cast<float>(i) / static_cast<float>(kSteps);
            const Uint8 a = static_cast<Uint8>(38.0f * pulse * t * t);
            SDL_SetRenderDrawColor(renderer, 214, 178, 132, a);
            const SDL_FRect l{cx - static_cast<float>(i + 1) * seg, y - 4.0f, seg + 1.0f, 44.0f};
            const SDL_FRect r{cx + static_cast<float>(i) * seg, y - 4.0f, seg + 1.0f, 44.0f};
            SDL_RenderFillRect(renderer, &l);
            SDL_RenderFillRect(renderer, &r);
        }
        const float w = serif_width(atlas, label, scale, 3.0f);
        draw_diamond(renderer, cx - w * 0.5f - 24.0f, y + 17.0f, 5.0f, 246, 214, 189,
                     static_cast<Uint8>(235.0f * pulse));
        draw_diamond(renderer, cx + w * 0.5f + 24.0f, y + 17.0f, 5.0f, 246, 214, 189,
                     static_cast<Uint8>(235.0f * pulse));
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        draw_serif_centered(renderer, atlas, cx, y, label, scale, 246, 214, 189, 255, 3.0f);
    } else {
        draw_serif_centered(renderer, atlas, cx, y, label, scale, 152, 164, 178, 225, 3.0f);
    }
}

void draw_splash_screen(SDL_Renderer* renderer, const Atlas& atlas, float splash_t,
                        bool splash_exiting, float splash_exit_t, float clock) {
    SDL_SetRenderDrawColor(renderer, 7, 10, 14, 255);
    SDL_RenderClear(renderer);

    float alpha = std::clamp(splash_t / kSplashFadeIn, 0.0f, 1.0f);
    if (splash_exiting) {
        alpha *= std::clamp(1.0f - splash_exit_t / kSplashFadeOut, 0.0f, 1.0f);
    }
    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);

    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float cy = static_cast<float>(kLogicalHeight) * 0.44f;

    SDL_Texture* lights = atlas[kSheetLights];
    SDL_SetTextureBlendMode(lights, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(lights, 246, 206, 148);
    const float pulse = 0.90f + 0.10f * std::sin(clock * 2.5f);
    SDL_SetTextureAlphaMod(lights, static_cast<Uint8>(static_cast<float>(ua) * 0.34f * pulse));
    const SDL_FRect lsrc{0.0f, 0.0f, 256.0f, 256.0f};
    const SDL_FRect ldst{cx - 260.0f, cy - 260.0f, 520.0f, 520.0f};
    SDL_RenderTexture(renderer, lights, &lsrc, &ldst);
    SDL_SetTextureAlphaMod(lights, 255);
    SDL_SetTextureColorMod(lights, 255, 255, 255);

    SDL_Texture* emblem = atlas[kSheetSplashEmblem];
    SDL_SetTextureBlendMode(emblem, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(emblem, ua);
    const float sz = 310.0f;
    const SDL_FRect edst{cx - sz * 0.5f, cy - sz * 0.5f, sz, sz};
    SDL_RenderTexture(renderer, emblem, nullptr, &edst);
    SDL_SetTextureAlphaMod(emblem, 255);

    draw_rule(renderer, cx, cy + 195.0f, 180.0f, 212, 182, 138,
              static_cast<Uint8>(static_cast<float>(ua) * 0.7f));
    draw_serif_centered(renderer, atlas, cx, cy + 216.0f,
                        "FORGET YOUR ARROWS, IDIOT. LEARN OR ROT.", 0.54f, 224, 202, 174, ua, 4.0f);
    const float prompt_pulse = 0.62f + 0.38f * std::sin(clock * 2.8f);
    draw_serif_centered(renderer, atlas, cx, static_cast<float>(kLogicalHeight) - 72.0f,
                        "Press any key", 0.46f, 178, 186, 196,
                        static_cast<Uint8>(static_cast<float>(ua) * 0.85f * prompt_pulse), 2.0f);
}

struct MenuState {
    Screen screen = Screen::Splash;
    Screen settings_return = Screen::Title;
    float splash_t = 0.0f;
    float splash_exit_t = 0.0f;
    float intro_t = 0.0f;
    float intro_exit_t = 0.0f;
    float dealer_t = 0.0f;
    float dealer_exit_t = 0.0f;
    float floor_card_t = 0.0f;
    float wrong_key_flash = 0.0f;
    float step_learned_t = 0.0f;
    float sever_learned_t = 0.0f;
    float cmd_msg_t = 0.0f;
    int intro_slide = 0;
    int dealer_slide = 0;
    int dealer_sel = 0;
    int title_sel = 0;
    int slot_sel = 0;
    int settings_sel = 0;
    int pause_sel = 0;
    int gameover_sel = 0;
    int active_slot = -1;
    bool splash_exiting = false;
    bool intro_exiting = false;
    bool dealer_exiting = false;
    bool confirm_delete = false;
    bool cmd_mode = false;
    bool cmd_msg_warn = false;
    std::string cmd_buf;
    std::string cmd_msg;
};

bool point_in_rect(float x, float y, const SDL_FRect& r) {
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

bool window_to_logical(SDL_Window* window, float wx, float wy, float& lx, float& ly) {
    int ww = 0;
    int wh = 0;
    if (!SDL_GetWindowSize(window, &ww, &wh) || ww <= 0 || wh <= 0) {
        return false;
    }
    const float fw = static_cast<float>(ww);
    const float fh = static_cast<float>(wh);
    const float lw = static_cast<float>(kLogicalWidth);
    const float lh = static_cast<float>(kLogicalHeight);
    const float scale = std::min(fw / lw, fh / lh);
    const float ox = (fw - lw * scale) * 0.5f;
    const float oy = (fh - lh * scale) * 0.5f;
    lx = (wx - ox) / scale;
    ly = (wy - oy) / scale;
    return true;
}

int title_item_count(const std::array<SaveSlot, kSaveSlotCount>& slots) {
    return find_continue_slot(slots, -1) >= 0 ? 4 : 3;
}

const char* title_item_label(const std::array<SaveSlot, kSaveSlotCount>& slots, int index) {
    const bool has_save = find_continue_slot(slots, -1) >= 0;
    if (has_save) {
        static constexpr std::array<const char*, 4> kLabels = {"CONTINUE", "NEW GAME", "SETTINGS",
                                                               "QUIT"};
        return kLabels[static_cast<std::size_t>(std::clamp(index, 0, 3))];
    }
    static constexpr std::array<const char*, 3> kLabels = {"NEW GAME", "SETTINGS", "QUIT"};
    return kLabels[static_cast<std::size_t>(std::clamp(index, 0, 2))];
}

SDL_FRect title_row_rect(int count, int i) {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float start_y = count == 4 ? 302.0f : 326.0f;
    return SDL_FRect{cx - 210.0f, start_y + static_cast<float>(i) * 52.0f - 6.0f, 420.0f, 46.0f};
}

SDL_FRect slot_card_rect(int i) {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + 54.0f, py + 124.0f + static_cast<float>(i) * 112.0f, pw - 108.0f, 94.0f};
}

SDL_FRect slot_erase_rect(int i) {
    const SDL_FRect card = slot_card_rect(i);
    return SDL_FRect{card.x + card.w - 114.0f, card.y + 26.0f, 96.0f, 42.0f};
}

SDL_FRect slot_back_rect() {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + pw * 0.5f - 88.0f, py + ph - 76.0f, 176.0f, 44.0f};
}

SDL_FRect slot_confirm_rect() {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + pw * 0.5f - 186.0f, py + ph - 76.0f, 172.0f, 44.0f};
}

SDL_FRect slot_cancel_rect() {
    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    return SDL_FRect{px + pw * 0.5f + 14.0f, py + ph - 76.0f, 172.0f, 44.0f};
}

SDL_FRect settings_row_rect(int i) {
    const float pw = 860.0f;
    const float ph = 568.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float ry = py + 114.0f + static_cast<float>(i) * 50.0f + (i >= 3 ? 10.0f : 0.0f) +
                     (i == 7 ? 14.0f : 0.0f);
    return SDL_FRect{px + 48.0f, ry - 4.0f, pw - 96.0f, 40.0f};
}

SDL_FRect settings_bar_rect(int i) {
    const float pw = 860.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float val_x = px + pw - 295.0f;
    const SDL_FRect row = settings_row_rect(i);
    return SDL_FRect{val_x - 36.0f, row.y, 180.0f, row.h};
}

SDL_FRect pause_row_rect(int i) {
    const float pw = 540.0f;
    const float ph = 442.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    return SDL_FRect{cx - 190.0f, py + 146.0f + static_cast<float>(i) * 50.0f - 4.0f, 380.0f,
                     44.0f};
}

void draw_action_button(SDL_Renderer* renderer, const Atlas& atlas, const SDL_FRect& r,
                        const char* label, bool hovered, bool danger) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    if (danger) {
        SDL_SetRenderDrawColor(renderer, hovered ? 76 : 44, hovered ? 28 : 19, hovered ? 32 : 24,
                               230);
    } else {
        SDL_SetRenderDrawColor(renderer, hovered ? 38 : 20, hovered ? 46 : 26, hovered ? 56 : 34,
                               225);
    }
    SDL_RenderFillRect(renderer, &r);
    if (danger) {
        SDL_SetRenderDrawColor(renderer, hovered ? 236 : 176, hovered ? 128 : 96,
                               hovered ? 128 : 98, 225);
    } else {
        SDL_SetRenderDrawColor(renderer, hovered ? 228 : 112, hovered ? 196 : 106,
                               hovered ? 150 : 96, 210);
    }
    SDL_RenderRect(renderer, &r);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    const Uint8 tr =
        danger ? static_cast<Uint8>(hovered ? 252 : 224) : static_cast<Uint8>(hovered ? 246 : 186);
    const Uint8 tg =
        danger ? static_cast<Uint8>(hovered ? 166 : 142) : static_cast<Uint8>(hovered ? 214 : 194);
    const Uint8 tb =
        danger ? static_cast<Uint8>(hovered ? 166 : 142) : static_cast<Uint8>(hovered ? 189 : 204);
    draw_serif_centered(renderer, atlas, r.x + r.w * 0.5f, r.y + 8.0f, label, 0.48f, tr, tg, tb,
                        255, 1.5f);
}

void draw_title_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       const std::array<SaveSlot, kSaveSlotCount>& slots, float clock) {
    draw_title_backdrop(renderer, atlas, clock);

    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    SDL_Texture* logo = atlas[kSheetTitleLogo];
    SDL_SetTextureBlendMode(logo, SDL_BLENDMODE_BLEND);
    const float logo_h = 196.0f;
    const float logo_w = logo_h * (729.0f / 240.0f);
    const SDL_FRect logo_dst{cx - logo_w * 0.5f, 64.0f, logo_w, logo_h};
    SDL_RenderTexture(renderer, logo, nullptr, &logo_dst);

    draw_rule(renderer, cx, 274.0f, 210.0f, 206, 176, 134, 170);

    const int count = title_item_count(slots);
    const float start_y = count == 4 ? 302.0f : 326.0f;
    for (int i = 0; i < count; ++i) {
        draw_menu_row(renderer, atlas, cx, start_y + static_cast<float>(i) * 52.0f,
                      title_item_label(slots, i), i == menu.title_sel, clock, 0.74f);
    }

    draw_serif(renderer, atlas, static_cast<float>(kLogicalWidth) - 88.0f,
               static_cast<float>(kLogicalHeight) - 52.0f, "v0.1", 0.42f, 168, 174, 184, 195, 1.0f);
}

void draw_slots_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       const std::array<SaveSlot, kSaveSlotCount>& slots, float mouse_x,
                       float mouse_y, float clock) {
    draw_title_backdrop(renderer, atlas, clock);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 8, 12, 178);
    const SDL_FRect veil{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                         static_cast<float>(kLogicalHeight)};
    SDL_RenderFillRect(renderer, &veil);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const float pw = 800.0f;
    const float ph = 580.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    draw_serif_centered(renderer, atlas, cx, py + 34.0f, "SAVED GAMES", 0.86f, 246, 214, 189, 255,
                        5.0f);
    draw_rule(renderer, cx, py + 94.0f, 260.0f, 206, 176, 134, 180);

    for (int i = 0; i < kSaveSlotCount; ++i) {
        const SaveSlot& slot = slots[static_cast<std::size_t>(i)];
        const bool sel = i == menu.slot_sel;
        const SDL_FRect card = slot_card_rect(i);
        const float ry = card.y;

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        if (sel) {
            SDL_SetRenderDrawColor(renderer, 32, 38, 46, 225);
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 224, 192, 146, 220);
            SDL_RenderRect(renderer, &card);
            draw_diamond(renderer, card.x + 22.0f, ry + 47.0f, 5.0f, 246, 214, 189, 240);
        } else {
            SDL_SetRenderDrawColor(renderer, 16, 21, 28, 200);
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 62, 74, 88, 160);
            SDL_RenderRect(renderer, &card);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        char heading[32]{};
        SDL_snprintf(heading, sizeof(heading), "SAVE %d", i + 1);
        draw_serif(renderer, atlas, card.x + 44.0f, ry + 16.0f, heading, 0.66f,
                   sel ? static_cast<Uint8>(246) : static_cast<Uint8>(176),
                   sel ? static_cast<Uint8>(214) : static_cast<Uint8>(184),
                   sel ? static_cast<Uint8>(189) : static_cast<Uint8>(194), 255, 2.5f);

        if (slot.occupied) {
            char sub[64]{};
            const FloorMeta& fmeta = floor_meta(slot.floor_num);
            SDL_snprintf(sub, sizeof(sub), "Floor %02d  -  %s", slot.floor_num, fmeta.title_mixed);
            draw_serif(renderer, atlas, card.x + 44.0f, ry + 54.0f, sub, 0.48f, 168, 178, 188, 225,
                       1.0f);
            char stats[64]{};
            SDL_snprintf(stats, sizeof(stats), "Tasks %d/%d  |  Coins %d", slot.cleared(),
                         kTaskCount, slot.coins);
            const SDL_FRect erase_btn = slot_erase_rect(i);
            const float sw = serif_width(atlas, stats, 0.44f, 1.0f);
            draw_serif(renderer, atlas, erase_btn.x - sw - 20.0f, ry + 34.0f, stats, 0.44f, 226,
                       198, 162, 235, 1.0f);
            draw_action_button(renderer, atlas, erase_btn, "ERASE",
                               point_in_rect(mouse_x, mouse_y, erase_btn), true);
        } else {
            draw_serif(renderer, atlas, card.x + 44.0f, ry + 54.0f, "Empty  -  Begin Floor 01",
                       0.48f, 118, 128, 140, 210, 1.0f);
        }
    }

    if (menu.confirm_delete) {
        char warn[64]{};
        SDL_snprintf(warn, sizeof(warn), "Erase Save %d?", menu.slot_sel + 1);
        draw_serif_centered(renderer, atlas, cx, py + ph - 114.0f, warn, 0.52f, 228, 152, 152, 255,
                            1.5f);
        const SDL_FRect c_btn = slot_confirm_rect();
        const SDL_FRect x_btn = slot_cancel_rect();
        draw_action_button(renderer, atlas, c_btn, "CONFIRM",
                           point_in_rect(mouse_x, mouse_y, c_btn), true);
        draw_action_button(renderer, atlas, x_btn, "CANCEL", point_in_rect(mouse_x, mouse_y, x_btn),
                           false);
    } else {
        const SDL_FRect back_btn = slot_back_rect();
        draw_action_button(renderer, atlas, back_btn, "BACK",
                           point_in_rect(mouse_x, mouse_y, back_btn), false);
    }
}

void draw_volume_bar(SDL_Renderer* renderer, float x, float y, int pct, bool selected) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const int filled = std::clamp(pct / 10, 0, 10);
    for (int i = 0; i < 10; ++i) {
        const SDL_FRect seg{x + static_cast<float>(i) * 18.0f, y + 6.0f, 13.0f, 18.0f};
        if (i < filled) {
            SDL_SetRenderDrawColor(renderer, selected ? 246 : 196, selected ? 214 : 172,
                                   selected ? 189 : 144, 240);
        } else {
            SDL_SetRenderDrawColor(renderer, 42, 50, 62, 190);
        }
        SDL_RenderFillRect(renderer, &seg);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_settings_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                          const Settings& settings) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 8, 12, 182);
    const SDL_FRect veil{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                         static_cast<float>(kLogicalHeight)};
    SDL_RenderFillRect(renderer, &veil);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const float pw = 860.0f;
    const float ph = 568.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    draw_serif_centered(renderer, atlas, cx, py + 30.0f, "SETTINGS", 0.86f, 246, 214, 189, 255,
                        5.0f);
    draw_rule(renderer, cx, py + 88.0f, 260.0f, 206, 176, 134, 180);

    static constexpr std::array<const char*, 8> kRows = {
        "Master Volume", "SFX Volume", "Music Volume", "Fullscreen",
        "VSync",         "Key Hints",  "Auto-Save",    "Back"};
    const float left_x = px + 76.0f;
    const float val_x = px + pw - 295.0f;

    for (int i = 0; i < 8; ++i) {
        const bool sel = i == menu.settings_sel;
        const SDL_FRect hl = settings_row_rect(i);
        const float ry = hl.y + 4.0f;
        if (sel) {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 32, 39, 48, 210);
            SDL_RenderFillRect(renderer, &hl);
            draw_diamond(renderer, px + 60.0f, ry + 15.0f, 4.5f, 246, 214, 189, 245);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        }
        const Uint8 lr = sel ? 246 : 168;
        const Uint8 lg = sel ? 214 : 178;
        const Uint8 lb = sel ? 189 : 190;
        draw_serif(renderer, atlas, left_x, ry, kRows[static_cast<std::size_t>(i)], 0.58f, lr, lg,
                   lb, 255, 1.5f);

        if (i == 0 || i == 1 || i == 2) {
            const int pct = i == 0 ? settings.master_volume
                                   : (i == 1 ? settings.sfx_volume : settings.music_volume);
            draw_volume_bar(renderer, val_x - 36.0f, ry, pct, sel);
            char num[16]{};
            SDL_snprintf(num, sizeof(num), "%d%%", pct);
            draw_serif(renderer, atlas, val_x + 160.0f, ry, num, 0.54f, lr, lg, lb, 255, 1.0f);
        } else if (i >= 3 && i <= 6) {
            const bool on = i == 3 ? settings.fullscreen
                                   : (i == 4 ? settings.vsync
                                             : (i == 5 ? settings.key_hints : settings.auto_save));
            draw_serif(renderer, atlas, val_x + 74.0f, ry, on ? "On" : "Off", 0.58f,
                       on ? static_cast<Uint8>(246) : static_cast<Uint8>(136),
                       on ? static_cast<Uint8>(214) : static_cast<Uint8>(144),
                       on ? static_cast<Uint8>(189) : static_cast<Uint8>(156), 255, 1.5f);
        }
    }
}

void draw_pause_screen(SDL_Renderer* renderer, const Atlas& atlas, int floor_num,
                       const MenuState& menu, float clock) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 8, 12, 178);
    const SDL_FRect veil{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                         static_cast<float>(kLogicalHeight)};
    SDL_RenderFillRect(renderer, &veil);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const float pw = 540.0f;
    const float ph = 442.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = (static_cast<float>(kLogicalHeight) - ph) * 0.5f;
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    draw_serif_centered(renderer, atlas, cx, py + 34.0f, "PAUSED", 0.84f, 246, 214, 189, 255, 5.0f);
    const FloorMeta& fmeta = floor_meta(floor_num);
    char sub[64]{};
    SDL_snprintf(sub, sizeof(sub), "Floor %02d  -  %s", floor_num, fmeta.title_mixed);
    draw_serif_centered(renderer, atlas, cx, py + 86.0f, sub, 0.46f, 152, 164, 176, 215, 1.5f);
    draw_rule(renderer, cx, py + 122.0f, 180.0f, 206, 176, 134, 175);

    static constexpr std::array<const char*, 5> kItems = {"RESUME", "RESTART FLOOR", "SETTINGS",
                                                          "SAVE & TITLE", "QUIT GAME"};
    for (int i = 0; i < 5; ++i) {
        const SDL_FRect row = pause_row_rect(i);
        draw_menu_row(renderer, atlas, cx, row.y + 4.0f, kItems[static_cast<std::size_t>(i)],
                      i == menu.pause_sel, clock, 0.66f);
    }
}

struct IntroSlideDef {
    Sheet sheet;
    const char* line1;
    const char* line2;
    int align1;
    int align2;
    float x1;
    float y1;
    float x2;
    float y2;
    float pan_y0;
    float pan_y1;
};

constexpr std::array<IntroSlideDef, kIntroSlideCount> kIntroSlides = {{
    {kSheetIntro01, "The Black Brand kept this rotting kingdom standing.",
     "Until some bastard tore a name out of the Book and let it all go to hell.", 0, 2, 112.0f,
     82.0f, 1808.0f, 902.0f, 0.46f, 0.44f},
    {kSheetIntro02, "The kingdom choked on its own ash.",
     "Up on that damned throne, the Hollow Sovereign still waits.", 0, 2, 112.0f, 112.0f, 1808.0f,
     900.0f, 0.54f, 0.36f},
    {kSheetIntro03, "At the bottom, in dead black water, a nameless bastard wakes.",
     "No tongue. No memory. No past. Only the Black Brand seared raw into his flesh.", 1, 1, 960.0f,
     846.0f, 960.0f, 904.0f, 0.48f, 0.44f},
    {kSheetIntro04, "No rotting soul in these ruins can read the Black Brand anymore.",
     "Only the nameless bastard still sees it - claw upward, and carve back a name.", 1, 2, 960.0f,
     74.0f, 1808.0f, 900.0f, 0.46f, 0.46f},
}};

int count_words(const char* text) {
    int count = 0;
    bool in_word = false;
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p == ' ') {
            in_word = false;
        } else if (!in_word) {
            ++count;
            in_word = true;
        }
    }
    return count;
}

float intro_slide_ready_time(int slide) {
    const IntroSlideDef& def =
        kIntroSlides[static_cast<std::size_t>(std::clamp(slide, 0, kIntroSlideCount - 1))];
    const int w1 = count_words(def.line1);
    const int w2 = count_words(def.line2);
    return kIntroTextDelay + static_cast<float>(w1) * kIntroWordStep + kIntroLinePause +
           static_cast<float>(w2) * kIntroWordStep + 0.18f;
}

void draw_scrim_band(SDL_Renderer* renderer, float y_start, float height, bool fade_down,
                     Uint8 max_alpha) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    constexpr int kSteps = 32;
    const float lw = static_cast<float>(kLogicalWidth);
    const float sh = height / static_cast<float>(kSteps);
    for (int i = 0; i < kSteps; ++i) {
        const float u = static_cast<float>(i + 1) / static_cast<float>(kSteps);
        const float t = fade_down ? (1.0f - u) : u;
        const Uint8 a = static_cast<Uint8>(static_cast<float>(max_alpha) * t * t);
        SDL_SetRenderDrawColor(renderer, 5, 7, 11, a);
        const SDL_FRect band{0.0f, y_start + static_cast<float>(i) * sh, lw, sh + 1.0f};
        SDL_RenderFillRect(renderer, &band);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_word_reveal_line(SDL_Renderer* renderer, const Atlas& atlas, const char* text, int align,
                           float anchor_x, float y, float scale, float tracking, float start_t,
                           float intro_t, float slide_alpha, Uint8 br, Uint8 bg, Uint8 bb,
                           float& out_end_x) {
    const float full_w = serif_width(atlas, text, scale, tracking);
    float x = anchor_x;
    if (align == 1) {
        x = anchor_x - full_w * 0.5f;
    } else if (align == 2) {
        x = anchor_x - full_w;
    }
    const float space_w = serif_width(atlas, " ", scale, tracking) + tracking;

    int word_idx = 0;
    const char* p = text;
    float cx = x;
    while (*p != '\0') {
        while (*p == ' ') {
            ++p;
        }
        if (*p == '\0') {
            break;
        }
        const char* start = p;
        while (*p != '\0' && *p != ' ') {
            ++p;
        }
        const std::string word(start, static_cast<std::size_t>(p - start));
        const float ww = serif_width(atlas, word.c_str(), scale, tracking);
        const float appear_t = start_t + static_cast<float>(word_idx) * kIntroWordStep;
        if (intro_t >= appear_t) {
            const float age = intro_t - appear_t;
            const float ease = std::clamp(age / 0.28f, 0.0f, 1.0f);
            const float glow = std::clamp(1.0f - age / 0.52f, 0.0f, 1.0f);
            const Uint8 r = static_cast<Uint8>(static_cast<float>(br) +
                                               (255.0f - static_cast<float>(br)) * glow);
            const Uint8 g = static_cast<Uint8>(static_cast<float>(bg) +
                                               (232.0f - static_cast<float>(bg)) * glow);
            const Uint8 b = static_cast<Uint8>(static_cast<float>(bb) +
                                               (174.0f - static_cast<float>(bb)) * glow);
            const Uint8 a = static_cast<Uint8>(ease * slide_alpha * 255.0f);
            const float rise = (1.0f - ease) * 6.0f;
            draw_serif(renderer, atlas, cx, y + rise, word.c_str(), scale, r, g, b, a, tracking);
        }
        cx += ww + space_w;
        ++word_idx;
    }
    out_end_x = x + full_w;
}

void draw_intro_screen(SDL_Renderer* renderer, const Atlas& atlas, const MenuState& menu,
                       float clock) {
    SDL_SetRenderDrawColor(renderer, 5, 7, 11, 255);
    SDL_RenderClear(renderer);

    const int slide = std::clamp(menu.intro_slide, 0, kIntroSlideCount - 1);
    const IntroSlideDef& def = kIntroSlides[static_cast<std::size_t>(slide)];

    float alpha = std::clamp(menu.intro_t / kIntroFadeIn, 0.0f, 1.0f);
    if (menu.intro_exiting) {
        alpha *= std::clamp(1.0f - menu.intro_exit_t / kIntroFadeOut, 0.0f, 1.0f);
    }
    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);

    const float motion_t = std::clamp(menu.intro_t / 12.0f, 0.0f, 1.0f);
    const float zoom = 1.0f + 0.055f * motion_t;
    const float lw = static_cast<float>(kLogicalWidth);
    const float lh = static_cast<float>(kLogicalHeight);
    const float dw = lw * zoom;
    const float dh = lh * zoom;
    const float pan_y = def.pan_y0 + (def.pan_y1 - def.pan_y0) * motion_t;
    const SDL_FRect img_dst{(lw - dw) * 0.5f, (lh - dh) * pan_y, dw, dh};

    SDL_Texture* img = atlas[def.sheet];
    SDL_SetTextureBlendMode(img, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(img, ua);
    SDL_RenderTexture(renderer, img, nullptr, &img_dst);
    SDL_SetTextureAlphaMod(img, 255);

    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(motes, 246, 214, 189);
    for (int i = 0; i < 14; ++i) {
        const float fi = static_cast<float>(i);
        const float phase =
            std::fmod(clock * (0.04f + 0.007f * static_cast<float>(i % 3)) + fi * 0.21f, 1.0f);
        const float mx =
            220.0f + std::fmod(fi * 239.0f, 1480.0f) + std::sin(clock * 0.8f + fi * 1.5f) * 28.0f;
        const float my = 880.0f - phase * 760.0f;
        const float fade = std::sin(phase * 3.1415926f) * alpha;
        const float sz = 9.0f + static_cast<float>(i % 3) * 4.0f;
        SDL_SetTextureAlphaMod(motes, static_cast<Uint8>(fade * 92.0f));
        const SDL_FRect msrc{0.0f, 0.0f, 64.0f, 64.0f};
        const SDL_FRect mdst{mx, my, sz, sz};
        SDL_RenderTexture(renderer, motes, &msrc, &mdst);
    }
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);

    if (def.y1 < 220.0f) {
        draw_scrim_band(renderer, 0.0f, 210.0f, true, 185);
    }
    draw_scrim_band(renderer, 740.0f, 165.0f, false, 236);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 7, 11, 240);
    const SDL_FRect floor_band{0.0f, 905.0f, lw, lh - 905.0f};
    SDL_RenderFillRect(renderer, &floor_band);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    if (def.align1 == 0 && menu.intro_t >= kIntroTextDelay) {
        const float bar_a =
            std::clamp((menu.intro_t - kIntroTextDelay) / 0.35f, 0.0f, 1.0f) * alpha;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 224, 190, 138, static_cast<Uint8>(bar_a * 210.0f));
        const SDL_FRect accent{def.x1 - 22.0f, def.y1 + 6.0f, 3.0f, 32.0f};
        SDL_RenderFillRect(renderer, &accent);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    if (slide == 2) {
        draw_rule(renderer, lw * 0.5f, 818.0f, 220.0f, 206, 176, 134,
                  static_cast<Uint8>(static_cast<float>(ua) * 0.72f));
    }

    const int w1 = count_words(def.line1);
    const float line2_start =
        kIntroTextDelay + static_cast<float>(w1) * kIntroWordStep + kIntroLinePause;
    float end_x1 = 0.0f;
    float end_x2 = 0.0f;
    draw_word_reveal_line(renderer, atlas, def.line1, def.align1, def.x1, def.y1, 0.64f, 1.4f,
                          kIntroTextDelay, menu.intro_t, alpha, 246, 214, 189, end_x1);
    draw_word_reveal_line(renderer, atlas, def.line2, def.align2, def.x2, def.y2, 0.62f, 1.3f,
                          line2_start, menu.intro_t, alpha, 222, 204, 182, end_x2);

    const float ready_t = intro_slide_ready_time(slide);
    if (menu.intro_t >= ready_t && !menu.intro_exiting) {
        const float since = menu.intro_t - ready_t;
        const float fade_in = std::clamp(since / 0.45f, 0.0f, 1.0f);
        const float pulse = 0.55f + 0.45f * std::sin(clock * 3.6f);
        const Uint8 pa = static_cast<Uint8>(fade_in * pulse * alpha * 245.0f);
        const float px = def.align2 == 2 ? end_x2 + 24.0f : (lw * 0.5f);
        const float py = def.align2 == 2 ? def.y2 + 20.0f : def.y2 + 54.0f;
        draw_diamond(renderer, px, py, 5.5f, 246, 214, 172, pa);
    }

    const float cx = lw * 0.5f;
    for (int i = 0; i < kIntroSlideCount; ++i) {
        const float px = cx + (static_cast<float>(i) - 1.5f) * 28.0f;
        if (i == slide) {
            draw_diamond(renderer, px, 1024.0f, 5.0f, 246, 214, 189, ua);
        } else if (i < slide) {
            draw_diamond(renderer, px, 1024.0f, 3.0f, 186, 158, 122,
                         static_cast<Uint8>(alpha * 185.0f));
        } else {
            draw_diamond(renderer, px, 1024.0f, 3.0f, 78, 88, 102,
                         static_cast<Uint8>(alpha * 155.0f));
        }
    }
}

constexpr std::array<IntroSlideDef, kDealerSlideCount> kDealerSlides = {{
    {kSheetDealer01, "A hunched chain-broker bars the iron gate, lantern smoking over wet stone.",
     "His dead white eyes drop to the glowing brands seared into the bastard's wrists.", 0, 2,
     112.0f, 76.0f, 1808.0f, 898.0f, 0.42f, 0.48f},
    {kSheetDealer01, "Another mute rat crawling up from the flooded pit. Still breathing, somehow.",
     "Thought a few stiff steps meant anything down here? That cellar was empty.", 2, 0, 1808.0f,
     76.0f, 112.0f, 898.0f, 0.48f, 0.44f},
    {kSheetDealer01,
     "Past these padlocks sits the Ashen Gallery - choked with bone-starved Thralls.",
     "Bare hands won't even chip their ribs. They tear flesh off and leave scraps for the damp.", 0,
     2, 112.0f, 76.0f, 1808.0f, 898.0f, 0.44f, 0.52f},
    {kSheetDealer01,
     "The nameless bastard holds out scarred hands. The Black Brand flares brighter in the dark.",
     "The broker grins through rotten teeth. Step keeps a coward alive. Sever clears a room.", 1, 1,
     960.0f, 76.0f, 960.0f, 898.0f, 0.52f, 0.46f},
    {kSheetDealer01,
     "He drags a length of spiked iron from his shoulders and drops it onto the steps.",
     "Eight coins for the chain - press D, then a direction, and tear them apart.", 1, 1, 960.0f,
     72.0f, 960.0f, 796.0f, 0.48f, 0.38f},
}};

float dealer_slide_ready_time(int slide) {
    const IntroSlideDef& def =
        kDealerSlides[static_cast<std::size_t>(std::clamp(slide, 0, kDealerSlideCount - 1))];
    const int w1 = count_words(def.line1);
    const int w2 = count_words(def.line2);
    return kIntroTextDelay + static_cast<float>(w1) * kIntroWordStep + kIntroLinePause +
           static_cast<float>(w2) * kIntroWordStep + 0.18f;
}

SDL_FRect dealer_buy_rect() {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    return SDL_FRect{cx - 320.0f, 922.0f, 304.0f, 52.0f};
}

SDL_FRect dealer_back_rect(bool can_buy) {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    if (can_buy) {
        return SDL_FRect{cx + 16.0f, 922.0f, 304.0f, 52.0f};
    }
    return SDL_FRect{cx - 156.0f, 922.0f, 312.0f, 52.0f};
}

void draw_dealer_screen(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                        const MenuState& menu, float mouse_x, float mouse_y, float clock) {
    SDL_SetRenderDrawColor(renderer, 5, 7, 11, 255);
    SDL_RenderClear(renderer);

    const int slide = std::clamp(menu.dealer_slide, 0, kDealerSlideCount - 1);
    const IntroSlideDef& def = kDealerSlides[static_cast<std::size_t>(slide)];

    float alpha = std::clamp(menu.dealer_t / kIntroFadeIn, 0.0f, 1.0f);
    if (menu.dealer_exiting) {
        alpha *= std::clamp(1.0f - menu.dealer_exit_t / kIntroFadeOut, 0.0f, 1.0f);
    }
    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);

    const float motion_t = std::clamp(menu.dealer_t / 12.0f, 0.0f, 1.0f);
    const float base_zoom = 1.0f + static_cast<float>(slide) * 0.014f;
    const float zoom = base_zoom + 0.055f * motion_t;
    const float lw = static_cast<float>(kLogicalWidth);
    const float lh = static_cast<float>(kLogicalHeight);
    const float dw = lw * zoom;
    const float dh = lh * zoom;
    const float pan_y = def.pan_y0 + (def.pan_y1 - def.pan_y0) * motion_t;
    const SDL_FRect img_dst{(lw - dw) * 0.5f, (lh - dh) * pan_y, dw, dh};

    SDL_Texture* img = atlas[def.sheet];
    SDL_SetTextureBlendMode(img, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(img, ua);
    SDL_RenderTexture(renderer, img, nullptr, &img_dst);
    SDL_SetTextureAlphaMod(img, 255);

    SDL_Texture* motes = atlas[kSheetDecals];
    SDL_SetTextureBlendMode(motes, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(motes, 246, 214, 189);
    for (int i = 0; i < 14; ++i) {
        const float fi = static_cast<float>(i);
        const float phase =
            std::fmod(clock * (0.04f + 0.007f * static_cast<float>(i % 3)) + fi * 0.21f, 1.0f);
        const float mx =
            220.0f + std::fmod(fi * 239.0f, 1480.0f) + std::sin(clock * 0.8f + fi * 1.5f) * 28.0f;
        const float my = 880.0f - phase * 760.0f;
        const float fade = std::sin(phase * 3.1415926f) * alpha;
        const float sz = 9.0f + static_cast<float>(i % 3) * 4.0f;
        SDL_SetTextureAlphaMod(motes, static_cast<Uint8>(fade * 92.0f));
        const SDL_FRect msrc{0.0f, 0.0f, 64.0f, 64.0f};
        const SDL_FRect mdst{mx, my, sz, sz};
        SDL_RenderTexture(renderer, motes, &msrc, &mdst);
    }
    SDL_SetTextureAlphaMod(motes, 255);
    SDL_SetTextureColorMod(motes, 255, 255, 255);

    draw_scrim_band(renderer, 0.0f, 200.0f, true, 195);
    draw_scrim_band(renderer, 690.0f, 190.0f, false, 240);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 7, 11, 244);
    const SDL_FRect floor_band{0.0f, 880.0f, lw, lh - 880.0f};
    SDL_RenderFillRect(renderer, &floor_band);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    if (def.align1 == 0 && menu.dealer_t >= kIntroTextDelay) {
        const float bar_a =
            std::clamp((menu.dealer_t - kIntroTextDelay) / 0.35f, 0.0f, 1.0f) * alpha;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 224, 190, 138, static_cast<Uint8>(bar_a * 210.0f));
        const SDL_FRect accent{def.x1 - 22.0f, def.y1 + 6.0f, 3.0f, 32.0f};
        SDL_RenderFillRect(renderer, &accent);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    const int w1 = count_words(def.line1);
    const float line2_start =
        kIntroTextDelay + static_cast<float>(w1) * kIntroWordStep + kIntroLinePause;
    float end_x1 = 0.0f;
    float end_x2 = 0.0f;
    draw_word_reveal_line(renderer, atlas, def.line1, def.align1, def.x1, def.y1, 0.62f, 1.4f,
                          kIntroTextDelay, menu.dealer_t, alpha, 246, 214, 189, end_x1);
    draw_word_reveal_line(renderer, atlas, def.line2, def.align2, def.x2, def.y2, 0.60f, 1.3f,
                          line2_start, menu.dealer_t, alpha, 222, 204, 182, end_x2);

    const float ready_t = dealer_slide_ready_time(slide);
    const float cx = lw * 0.5f;
    if (menu.dealer_t >= ready_t && !menu.dealer_exiting) {
        if (slide < kDealerSlideCount - 1) {
            const float since = menu.dealer_t - ready_t;
            const float fade_in = std::clamp(since / 0.45f, 0.0f, 1.0f);
            const float pulse = 0.55f + 0.45f * std::sin(clock * 3.6f);
            const Uint8 pa = static_cast<Uint8>(fade_in * pulse * alpha * 245.0f);
            const float px = def.align2 == 1 ? cx : (end_x2 + 24.0f);
            const float py = def.align2 == 1 ? (def.y2 + 54.0f) : (def.y2 + 20.0f);
            draw_diamond(renderer, px, py, 5.5f, 246, 214, 172, pa);
        } else {
            const bool can_buy = progress.coins >= kChainPrice;
            draw_rule(renderer, cx, 858.0f, 320.0f, 206, 176, 134, 175);
            char status[96]{};
            if (can_buy) {
                SDL_snprintf(status, sizeof(status),
                             "COINS HELD %d    |    CHAIN COST %d    |    SEALS REFILLED",
                             progress.coins, kChainPrice);
                draw_serif_centered(renderer, atlas, cx, 874.0f, status, 0.44f, 226, 200, 162, 245,
                                    2.0f);
                const SDL_FRect buy_btn = dealer_buy_rect();
                const SDL_FRect back_btn = dealer_back_rect(true);
                draw_action_button(renderer, atlas, buy_btn, "BUY CHAIN  -  8 COINS",
                                   menu.dealer_sel == 0 || point_in_rect(mouse_x, mouse_y, buy_btn),
                                   false);
                draw_action_button(
                    renderer, atlas, back_btn, "BACK TO FLOOR 01",
                    menu.dealer_sel == 1 || point_in_rect(mouse_x, mouse_y, back_btn), false);
            } else {
                SDL_snprintf(status, sizeof(status),
                             "COINS HELD %d / %d    -    NOT ENOUGH COIN. SCOUR FLOOR 01.",
                             progress.coins, kChainPrice);
                draw_serif_centered(renderer, atlas, cx, 874.0f, status, 0.44f, 232, 148, 142, 250,
                                    2.0f);
                const SDL_FRect back_btn = dealer_back_rect(false);
                draw_action_button(
                    renderer, atlas, back_btn, "BACK TO FLOOR 01",
                    menu.dealer_sel == 0 || point_in_rect(mouse_x, mouse_y, back_btn), true);
            }
        }
    }

    const float mid = static_cast<float>(kDealerSlideCount - 1) * 0.5f;
    for (int i = 0; i < kDealerSlideCount; ++i) {
        const float px = cx + (static_cast<float>(i) - mid) * 28.0f;
        if (i == slide) {
            draw_diamond(renderer, px, 1024.0f, 5.0f, 246, 214, 189, ua);
        } else if (i < slide) {
            draw_diamond(renderer, px, 1024.0f, 3.0f, 186, 158, 122,
                         static_cast<Uint8>(alpha * 185.0f));
        } else {
            draw_diamond(renderer, px, 1024.0f, 3.0f, 78, 88, 102,
                         static_cast<Uint8>(alpha * 155.0f));
        }
    }
}

void draw_hjkl_guide(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                     const MenuState& menu, float clock) {
    if (progress.floor_num >= 2) {
        return;
    }
    const bool learned = progress.step_learned();
    if (learned && menu.step_learned_t <= 0.0f) {
        return;
    }
    if (menu.floor_card_t > 0.55f) {
        return;
    }

    float alpha = 1.0f;
    if (menu.floor_card_t > 0.0f) {
        alpha = 1.0f - (menu.floor_card_t / 0.55f);
    }
    if (learned) {
        alpha = std::min(alpha, std::clamp(menu.step_learned_t / 0.8f, 0.0f, 1.0f));
    }
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    if (alpha <= 0.01f) {
        return;
    }

    const float pw = 700.0f;
    const float ph = 128.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = static_cast<float>(kLogicalHeight) - 210.0f;
    const float cx = px + pw * 0.5f;
    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);
    const float warn_pulse =
        menu.wrong_key_flash > 0.0f ? 0.5f + 0.5f * std::sin(clock * 14.0f) : 0.0f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 9, 13, 19, static_cast<Uint8>(228.0f * alpha));
    const SDL_FRect fill{px, py, pw, ph};
    SDL_RenderFillRect(renderer, &fill);

    const Uint8 br = static_cast<Uint8>(156.0f + 90.0f * warn_pulse);
    const Uint8 bg = static_cast<Uint8>(134.0f + 78.0f * warn_pulse);
    const Uint8 bb = static_cast<Uint8>(98.0f + 64.0f * warn_pulse);
    SDL_SetRenderDrawColor(renderer, br, bg, bb, static_cast<Uint8>(215.0f * alpha));
    SDL_RenderRect(renderer, &fill);
    draw_diamond(renderer, px + 6.0f, py + 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + pw - 6.0f, py + 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + 6.0f, py + ph - 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + pw - 6.0f, py + ph - 6.0f, 3.5f, 212, 182, 138, ua);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const char* header = "THE BLACK BRAND  -  STEP   (TRY ALL FOUR KEYS)";
    Uint8 hr = 226;
    Uint8 hg = 202;
    Uint8 hb = 172;
    if (learned) {
        header = "STEP LEARNED  -  THE BASTARD REMEMBERS";
        hr = 246;
        hg = 220;
        hb = 174;
    } else if (menu.wrong_key_flash > 0.0f) {
        header = "DROP THE ARROWS - USE THE BLACK BRAND KEYS BELOW";
        hr = 250;
        hg = 216;
        hb = 160;
    }
    draw_serif_centered(renderer, atlas, cx, py + 14.0f, header, 0.48f, hr, hg, hb, ua, 2.5f);

    static constexpr std::array<SDL_Scancode, 4> kCodes = {SDL_SCANCODE_H, SDL_SCANCODE_J,
                                                           SDL_SCANCODE_K, SDL_SCANCODE_L};
    static constexpr std::array<const char*, 4> kDirs = {"Left", "Down", "Up", "Right"};
    static constexpr std::array<const char*, 4> kArrows = {"<", "v", "^", ">"};

    const float card_w = 148.0f;
    const float card_h = 56.0f;
    const float gap = 14.0f;
    const float start_x = cx - (card_w * 4.0f + gap * 3.0f) * 0.5f;
    const float row_y = py + 54.0f;

    for (int i = 0; i < 4; ++i) {
        const bool done = (progress.step_mask & (1U << static_cast<unsigned>(i))) != 0U;
        const float x = start_x + static_cast<float>(i) * (card_w + gap);
        const SDL_FRect card{x, row_y, card_w, card_h};
        const SDL_FRect cap{x + 10.0f, row_y + 10.0f, 36.0f, 36.0f};

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        if (done) {
            SDL_SetRenderDrawColor(renderer, 54, 45, 32, static_cast<Uint8>(228.0f * alpha));
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 236, 200, 146, static_cast<Uint8>(235.0f * alpha));
            SDL_RenderRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 86, 68, 42, static_cast<Uint8>(240.0f * alpha));
            SDL_RenderFillRect(renderer, &cap);
            SDL_SetRenderDrawColor(renderer, 246, 214, 174, ua);
            SDL_RenderRect(renderer, &cap);
        } else {
            SDL_SetRenderDrawColor(renderer, 17, 23, 31, static_cast<Uint8>(218.0f * alpha));
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 74, 86, 102, static_cast<Uint8>(190.0f * alpha));
            SDL_RenderRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 26, 34, 45, static_cast<Uint8>(235.0f * alpha));
            SDL_RenderFillRect(renderer, &cap);
            SDL_SetRenderDrawColor(renderer, 166, 152, 132, static_cast<Uint8>(205.0f * alpha));
            SDL_RenderRect(renderer, &cap);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const char* kname = SDL_GetKeyName(
            SDL_GetKeyFromScancode(kCodes[static_cast<std::size_t>(i)], SDL_KMOD_NONE, false));
        draw_serif_centered(renderer, atlas, cap.x + cap.w * 0.5f, cap.y + 1.0f, kname, 0.62f,
                            done ? static_cast<Uint8>(252) : static_cast<Uint8>(232),
                            done ? static_cast<Uint8>(224) : static_cast<Uint8>(210),
                            done ? static_cast<Uint8>(182) : static_cast<Uint8>(186), ua, 0.0f);

        char lbl[24]{};
        SDL_snprintf(lbl, sizeof(lbl), "%s %s", kArrows[static_cast<std::size_t>(i)],
                     kDirs[static_cast<std::size_t>(i)]);
        draw_serif(renderer, atlas, x + 56.0f, row_y + 15.0f, lbl, 0.50f,
                   done ? static_cast<Uint8>(246) : static_cast<Uint8>(178),
                   done ? static_cast<Uint8>(214) : static_cast<Uint8>(188),
                   done ? static_cast<Uint8>(176) : static_cast<Uint8>(200), ua, 1.0f);

        if (done) {
            draw_diamond(renderer, x + card_w - 12.0f, row_y + 12.0f, 3.5f, 246, 214, 174, ua);
        }
    }
}

void draw_sever_guide(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                      const vim::Parser& parser, const MenuState& menu, float clock) {
    if (progress.floor_num < 2 || !progress.has_chain) {
        return;
    }
    const bool learned = progress.sever_learned;
    if (learned && menu.sever_learned_t <= 0.0f) {
        return;
    }
    if (menu.floor_card_t > 0.55f) {
        return;
    }

    float alpha = 1.0f;
    if (menu.floor_card_t > 0.0f) {
        alpha = 1.0f - (menu.floor_card_t / 0.55f);
    }
    if (learned) {
        alpha = std::min(alpha, std::clamp(menu.sever_learned_t / 0.8f, 0.0f, 1.0f));
    }
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    if (alpha <= 0.01f) {
        return;
    }

    const float pw = 760.0f;
    const float ph = 128.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = static_cast<float>(kLogicalHeight) - 210.0f;
    const float cx = px + pw * 0.5f;
    const Uint8 ua = static_cast<Uint8>(alpha * 255.0f);
    const bool armed = parser.has_pending();
    const float pulse = armed ? 0.5f + 0.5f * std::sin(clock * 12.0f) : 0.0f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 9, 13, 19, static_cast<Uint8>(228.0f * alpha));
    const SDL_FRect fill{px, py, pw, ph};
    SDL_RenderFillRect(renderer, &fill);

    const Uint8 br = static_cast<Uint8>(168.0f + 78.0f * pulse);
    const Uint8 bg = static_cast<Uint8>(140.0f + 72.0f * pulse);
    const Uint8 bb = static_cast<Uint8>(102.0f + 60.0f * pulse);
    SDL_SetRenderDrawColor(renderer, br, bg, bb, static_cast<Uint8>(215.0f * alpha));
    SDL_RenderRect(renderer, &fill);
    draw_diamond(renderer, px + 6.0f, py + 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + pw - 6.0f, py + 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + 6.0f, py + ph - 6.0f, 3.5f, 212, 182, 138, ua);
    draw_diamond(renderer, px + pw - 6.0f, py + ph - 6.0f, 3.5f, 212, 182, 138, ua);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const char* header = "THE BLACK BRAND  -  SEVER   (PRESS D, THEN DIRECTION)";
    Uint8 hr = 226;
    Uint8 hg = 202;
    Uint8 hb = 172;
    if (learned) {
        header = "SEVER LEARNED  -  THE IRON CHAIN ANSWERS";
        hr = 246;
        hg = 220;
        hb = 174;
    } else if (armed) {
        header = "CHAIN ARMED  -  STRIKE WITH H / J / K / L";
        hr = 250;
        hg = 216;
        hb = 160;
    }
    draw_serif_centered(renderer, atlas, cx, py + 14.0f, header, 0.48f, hr, hg, hb, ua, 2.5f);

    static constexpr std::array<SDL_Scancode, 4> kCodes = {SDL_SCANCODE_H, SDL_SCANCODE_J,
                                                           SDL_SCANCODE_K, SDL_SCANCODE_L};
    static constexpr std::array<const char*, 4> kDirs = {"< Left", "v Down", "^ Up", "> Right"};
    const char* kd = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_D, SDL_KMOD_NONE, false));

    const float card_w = 164.0f;
    const float card_h = 56.0f;
    const float gap = 14.0f;
    const float start_x = cx - (card_w * 4.0f + gap * 3.0f) * 0.5f;
    const float row_y = py + 54.0f;

    for (int i = 0; i < 4; ++i) {
        const float x = start_x + static_cast<float>(i) * (card_w + gap);
        const SDL_FRect card{x, row_y, card_w, card_h};
        const SDL_FRect cap{x + 8.0f, row_y + 10.0f, 58.0f, 36.0f};
        const bool lit = learned || armed;

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        if (lit) {
            SDL_SetRenderDrawColor(renderer, 54, 45, 32, static_cast<Uint8>(228.0f * alpha));
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 236, 200, 146, static_cast<Uint8>(235.0f * alpha));
            SDL_RenderRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 86, 68, 42, static_cast<Uint8>(240.0f * alpha));
            SDL_RenderFillRect(renderer, &cap);
            SDL_SetRenderDrawColor(renderer, 246, 214, 174, ua);
            SDL_RenderRect(renderer, &cap);
        } else {
            SDL_SetRenderDrawColor(renderer, 17, 23, 31, static_cast<Uint8>(218.0f * alpha));
            SDL_RenderFillRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 74, 86, 102, static_cast<Uint8>(190.0f * alpha));
            SDL_RenderRect(renderer, &card);
            SDL_SetRenderDrawColor(renderer, 26, 34, 45, static_cast<Uint8>(235.0f * alpha));
            SDL_RenderFillRect(renderer, &cap);
            SDL_SetRenderDrawColor(renderer, 166, 152, 132, static_cast<Uint8>(205.0f * alpha));
            SDL_RenderRect(renderer, &cap);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const char* kname = SDL_GetKeyName(
            SDL_GetKeyFromScancode(kCodes[static_cast<std::size_t>(i)], SDL_KMOD_NONE, false));
        char chord[16]{};
        SDL_snprintf(chord, sizeof(chord), "%s%s", kd, kname);
        draw_serif_centered(renderer, atlas, cap.x + cap.w * 0.5f, cap.y + 1.0f, chord, 0.58f,
                            lit ? static_cast<Uint8>(252) : static_cast<Uint8>(232),
                            lit ? static_cast<Uint8>(224) : static_cast<Uint8>(210),
                            lit ? static_cast<Uint8>(182) : static_cast<Uint8>(186), ua, 1.0f);
        draw_serif(renderer, atlas, x + 74.0f, row_y + 15.0f, kDirs[static_cast<std::size_t>(i)],
                   0.48f, lit ? static_cast<Uint8>(246) : static_cast<Uint8>(178),
                   lit ? static_cast<Uint8>(214) : static_cast<Uint8>(188),
                   lit ? static_cast<Uint8>(176) : static_cast<Uint8>(200), ua, 1.0f);
    }
}

bool near_inscription(const Floor& floor, const Hero& hero) {
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (std::abs(dx) + std::abs(dy) <= 1 &&
                floor.at(hero.tile_x + dx, hero.tile_y + dy) == Tile::Inscription) {
                return true;
            }
        }
    }
    return false;
}

void draw_inscription_plaque(SDL_Renderer* renderer, const Atlas& atlas, const Floor& floor,
                             const Hero& hero, const Progress& progress, const MenuState& menu) {
    if (!near_inscription(floor, hero)) {
        return;
    }
    if (progress.floor_num == 1 && (!progress.step_learned() || menu.step_learned_t > 0.0f)) {
        return;
    }
    if (progress.floor_num >= 2 && (!progress.sever_learned || menu.sever_learned_t > 0.0f)) {
        return;
    }
    const float pw = 720.0f;
    const float ph = 136.0f;
    const float px = (static_cast<float>(kLogicalWidth) - pw) * 0.5f;
    const float py = static_cast<float>(kLogicalHeight) - 216.0f;
    const float cx = px + pw * 0.5f;
    draw_modal_panel(renderer, px, py, pw, ph);

    const char* kh = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_H, SDL_KMOD_NONE, false));
    const char* kj = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_J, SDL_KMOD_NONE, false));
    const char* kk = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_K, SDL_KMOD_NONE, false));
    const char* kl = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_L, SDL_KMOD_NONE, false));

    if (progress.floor_num >= 2) {
        const char* kd =
            SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_SCANCODE_D, SDL_KMOD_NONE, false));
        draw_serif_centered(renderer, atlas, cx, py + 16.0f, "CARVED INSCRIPTION  -  SEVER", 0.50f,
                            206, 178, 142, 245, 3.5f);
        draw_rule(renderer, cx, py + 50.0f, 210.0f, 206, 176, 134, 165);
        char keys[128]{};
        SDL_snprintf(keys, sizeof(keys), "%s + %s / %s / %s / %s   -   Whip the spiked iron chain",
                     kd, kh, kj, kk, kl);
        draw_serif_centered(renderer, atlas, cx, py + 62.0f, keys, 0.54f, 246, 214, 189, 255, 1.5f);
        draw_serif_centered(renderer, atlas, cx, py + 98.0f,
                            "Time slows while the severing mark waits for a direction.", 0.44f, 174,
                            184, 196, 225, 1.0f);
        return;
    }

    draw_serif_centered(renderer, atlas, cx, py + 16.0f, "CARVED INSCRIPTION  -  STEP", 0.50f, 206,
                        178, 142, 245, 3.5f);
    draw_rule(renderer, cx, py + 50.0f, 210.0f, 206, 176, 134, 165);

    char keys[128]{};
    SDL_snprintf(keys, sizeof(keys), "%s  Left       %s  Down       %s  Up       %s  Right", kh, kj,
                 kk, kl);
    draw_serif_centered(renderer, atlas, cx, py + 62.0f, keys, 0.56f, 246, 214, 189, 255, 1.5f);
    draw_serif_centered(renderer, atlas, cx, py + 98.0f,
                        "Step one tile. The body moves only by the Black Brand.", 0.44f, 174, 184,
                        196, 225, 1.0f);
}

struct HudSprite {
    SDL_FRect src{};
    float core_cx = 0.0f;
    float core_cy = 0.0f;
};

constexpr HudSprite kHudSealIntact{{4.0f, 4.0f, 68.0f, 57.0f}, 33.9f, 29.1f};
constexpr HudSprite kHudSealCracked{{76.0f, 4.0f, 65.0f, 54.0f}, 32.1f, 27.0f};
constexpr HudSprite kHudSealShattered{{145.0f, 4.0f, 59.0f, 57.0f}, 29.5f, 28.6f};
constexpr HudSprite kHudChainCapLeft{{208.0f, 4.0f, 57.0f, 61.0f}, 28.3f, 30.4f};
constexpr HudSprite kHudChainCapRight{{269.0f, 4.0f, 57.0f, 61.0f}, 28.3f, 30.4f};
constexpr HudSprite kHudChainConnector{{4.0f, 69.0f, 59.0f, 21.0f}, 29.3f, 10.5f};
constexpr HudSprite kHudCoinIdle{{67.0f, 69.0f, 43.0f, 44.0f}, 21.8f, 21.7f};
constexpr HudSprite kHudCoinGlint{{114.0f, 69.0f, 56.0f, 57.0f}, 28.2f, 28.5f};
constexpr HudSprite kHudFiligreeDivider{{174.0f, 69.0f, 302.0f, 38.0f}, 150.5f, 18.9f};

constexpr float kCoinGlintDuration = 0.18f;

void draw_hud_sprite(SDL_Renderer* renderer, SDL_Texture* sheet, const HudSprite& sp, float cx,
                     float cy, float scale = 1.0f) {
    const SDL_FRect dst{std::round(cx - sp.core_cx * scale), std::round(cy - sp.core_cy * scale),
                        std::round(sp.src.w * scale), std::round(sp.src.h * scale)};
    SDL_RenderTexture(renderer, sheet, &sp.src, &dst);
}

void draw_status_hud(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress) {
    SDL_Texture* sheet = atlas[kSheetHudIronSeals];
    SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND);

    constexpr float kLeftX = 24.0f;
    constexpr float kChainCy = 46.0f;
    constexpr float kSealStep = 80.0f;
    constexpr float kFirstSealCx = kLeftX + 76.0f;
    const float last_seal_cx = kFirstSealCx + static_cast<float>(kMaxLives - 1) * kSealStep;
    const float chain_cx = (kFirstSealCx + last_seal_cx) * 0.5f;

    for (int i = 0; i < kMaxLives - 1; ++i) {
        const float link_cx = kFirstSealCx + (static_cast<float>(i) + 0.5f) * kSealStep;
        draw_hud_sprite(renderer, sheet, kHudChainConnector, link_cx, kChainCy, 0.64f);
    }

    draw_hud_sprite(renderer, sheet, kHudChainCapLeft, kLeftX + kHudChainCapLeft.core_cx, kChainCy);
    draw_hud_sprite(renderer, sheet, kHudChainCapRight, last_seal_cx + 47.0f, kChainCy);

    for (int i = 0; i < kMaxLives; ++i) {
        const float sx = kFirstSealCx + static_cast<float>(i) * kSealStep;
        const bool intact = i < progress.lives;
        const bool cracking =
            !intact && progress.seal_crack_t > 0.0f && i == progress.seal_crack_idx;
        const HudSprite& sp =
            intact ? kHudSealIntact : (cracking ? kHudSealCracked : kHudSealShattered);
        draw_hud_sprite(renderer, sheet, sp, sx, kChainCy);
    }

    constexpr float kFiligreeCy = 93.0f;
    draw_hud_sprite(renderer, sheet, kHudFiligreeDivider, chain_cx, kFiligreeCy);

    const float filigree_left = chain_cx - kHudFiligreeDivider.core_cx;
    const float coin_cx = filigree_left + 26.0f;
    constexpr float kCoinCy = 128.0f;
    const HudSprite& coin_sp = progress.coin_glint_t > 0.0f ? kHudCoinGlint : kHudCoinIdle;
    draw_hud_sprite(renderer, sheet, coin_sp, coin_cx, kCoinCy);

    char ctxt[32]{};
    SDL_snprintf(ctxt, sizeof(ctxt), "x %d", progress.coins);
    const float tx = coin_cx + 30.0f;
    const float ty = kCoinCy - kGlyphSize * 0.5f;
    draw_text(renderer, atlas[kSheetFont], tx + 2.0f, ty + 2.0f, ctxt, 8, 10, 14, 215);
    draw_text(renderer, atlas[kSheetFont], tx, ty, ctxt, 246, 214, 189, 255);

    const float mark_cx = chain_cx + 22.0f;
    SDL_Texture* ov = atlas[kSheetOverlays];
    SDL_SetTextureBlendMode(ov, SDL_BLENDMODE_BLEND);
    if (progress.clear_flash > 0.0f) {
        SDL_SetTextureColorMod(ov, 255, 244, 200);
    } else {
        SDL_SetTextureColorMod(ov, 240, 214, 168);
    }
    const SDL_FRect mark_dst{std::round(mark_cx - 17.0f), std::round(kCoinCy - 14.5f), 34.0f,
                             29.0f};
    blit(renderer, ov, 4, kTileW, kTileH, mark_dst);
    SDL_SetTextureColorMod(ov, 255, 255, 255);

    char mtxt[32]{};
    SDL_snprintf(mtxt, sizeof(mtxt), "%d/%d", progress.cleared(), kTaskCount);
    const float mx = mark_cx + 26.0f;
    draw_text(renderer, atlas[kSheetFont], mx + 2.0f, ty + 2.0f, mtxt, 8, 10, 14, 215);
    draw_text(renderer, atlas[kSheetFont], mx, ty, mtxt, 246, 214, 189, 255);
}

SDL_FRect gameover_continue_rect() {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
    return SDL_FRect{cx - 208.0f, cy + 48.0f, 192.0f, 48.0f};
}

SDL_FRect gameover_menu_rect() {
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
    const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
    return SDL_FRect{cx + 16.0f, cy + 48.0f, 192.0f, 48.0f};
}

void draw_damage_and_gameover(SDL_Renderer* renderer, const Atlas& atlas, const Progress& progress,
                              const MenuState& menu, float mouse_x, float mouse_y) {
    if (progress.damage_flash > 0.0f) {
        const float a = std::clamp(progress.damage_flash / 0.65f, 0.0f, 1.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 152, 42, 48, static_cast<Uint8>(a * 115.0f));
        const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                             static_cast<float>(kLogicalHeight)};
        SDL_RenderFillRect(renderer, &full);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    if (progress.lives <= 0) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 6, 8, 12, 208);
        const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                             static_cast<float>(kLogicalHeight)};
        SDL_RenderFillRect(renderer, &full);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
        const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
        draw_modal_panel(renderer, cx - 300.0f, cy - 122.0f, 600.0f, 250.0f);
        draw_serif_centered(renderer, atlas, cx, cy - 84.0f, "OUT OF LIVES", 0.94f, 224, 118, 122,
                            255, 5.0f);
        draw_rule(renderer, cx, cy - 22.0f, 190.0f, 196, 116, 118, 190);
        draw_serif_centered(renderer, atlas, cx, cy - 2.0f, "The ruins claim another body.", 0.52f,
                            196, 184, 174, 235, 1.5f);

        const SDL_FRect cont = gameover_continue_rect();
        const SDL_FRect home = gameover_menu_rect();
        draw_action_button(renderer, atlas, cont, "CONTINUE",
                           menu.gameover_sel == 0 || point_in_rect(mouse_x, mouse_y, cont), false);
        draw_action_button(renderer, atlas, home, "MAIN MENU",
                           menu.gameover_sel == 1 || point_in_rect(mouse_x, mouse_y, home), true);
    } else if (progress.finished) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 6, 8, 12, 202);
        const SDL_FRect full{0.0f, 0.0f, static_cast<float>(kLogicalWidth),
                             static_cast<float>(kLogicalHeight)};
        SDL_RenderFillRect(renderer, &full);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const float cx = static_cast<float>(kLogicalWidth) * 0.5f;
        const float cy = static_cast<float>(kLogicalHeight) * 0.5f;
        const FloorMeta& fmeta = floor_meta(progress.floor_num);
        char cleared_hdr[48]{};
        SDL_snprintf(cleared_hdr, sizeof(cleared_hdr), "%s CLEARED", fmeta.code);
        draw_modal_panel(renderer, cx - 320.0f, cy - 134.0f, 640.0f, 268.0f);
        draw_serif_centered(renderer, atlas, cx, cy - 104.0f, cleared_hdr, 0.48f, 206, 178, 142,
                            235, 5.0f);
        draw_serif_centered(renderer, atlas, cx, cy - 70.0f, fmeta.title, 0.88f, 246, 214, 189, 255,
                            4.0f);
        draw_rule(renderer, cx, cy - 12.0f, 220.0f, 212, 182, 138, 195);
        char stats[96]{};
        SDL_snprintf(stats, sizeof(stats), "Presses %d    |    Coins %d    |    Seals %d/%d",
                     progress.presses, progress.coins, progress.lives, kMaxLives);
        draw_serif_centered(renderer, atlas, cx, cy + 6.0f, stats, 0.48f, 216, 198, 176, 240, 1.5f);

        const SDL_FRect cont = gameover_continue_rect();
        const SDL_FRect home = gameover_menu_rect();
        draw_action_button(renderer, atlas, cont, "REPLAY",
                           menu.gameover_sel == 0 || point_in_rect(mouse_x, mouse_y, cont), false);
        draw_action_button(renderer, atlas, home, "MAIN MENU",
                           menu.gameover_sel == 1 || point_in_rect(mouse_x, mouse_y, home), false);
    }
}

void draw_floor_card(SDL_Renderer* renderer, const Atlas& atlas, int floor_num, float timer) {
    if (timer <= 0.0f) {
        return;
    }
    const float elapsed = kFloorCardDuration - timer;
    float alpha = 1.0f;
    if (elapsed < 0.45f) {
        alpha = elapsed / 0.45f;
    } else if (timer < 0.65f) {
        alpha = timer / 0.65f;
    }
    const Uint8 ua = static_cast<Uint8>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f);
    const float cx = static_cast<float>(kLogicalWidth) * 0.5f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 6, 9, 14, static_cast<Uint8>(static_cast<float>(ua) * 0.62f));
    const SDL_FRect band{cx - 320.0f, 118.0f, 640.0f, 128.0f};
    SDL_RenderFillRect(renderer, &band);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const FloorMeta& fmeta = floor_meta(floor_num);
    draw_serif_centered(renderer, atlas, cx, 134.0f, fmeta.code, 0.48f, 206, 178, 142, ua, 6.0f);
    draw_serif_centered(renderer, atlas, cx, 164.0f, fmeta.title, 0.84f, 246, 214, 189, ua, 4.0f);
    draw_rule(renderer, cx, 224.0f, 190.0f, 212, 182, 138,
              static_cast<Uint8>(static_cast<float>(ua) * 0.8f));
}

void apply_settings(SDL_Window* window, SDL_Renderer* renderer, Audio& audio,
                    const Settings& settings) {
    SDL_SetWindowFullscreen(window, settings.fullscreen);
    SDL_SetRenderVSync(renderer, settings.vsync ? 1 : 0);
    audio.set_volume(settings.master_volume, settings.sfx_volume);
}

void open_dealer(MenuState& menu) {
    menu.dealer_slide = 0;
    menu.dealer_t = 0.0f;
    menu.dealer_exit_t = 0.0f;
    menu.dealer_exiting = false;
    menu.dealer_sel = 0;
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.screen = Screen::Dealer;
}

void leave_dealer_back_to_floor(const Floor& floor, Hero& hero, MenuState& menu) {
    static constexpr std::array<int, 4> kDx = {0, -1, 1, 0};
    static constexpr std::array<int, 4> kDy = {1, 0, 0, -1};
    for (int i = 0; i < 4; ++i) {
        const int nx = hero.tile_x + kDx[static_cast<std::size_t>(i)];
        const int ny = hero.tile_y + kDy[static_cast<std::size_t>(i)];
        if (floor.inside(nx, ny) && floor.is_walkable(nx, ny, true) &&
            floor.at(nx, ny) != Tile::Exit && floor.at(nx, ny) != Tile::Void) {
            hero.tile_x = nx;
            hero.tile_y = ny;
            hero.from_x = nx;
            hero.from_y = ny;
            break;
        }
    }
    hero.moving = false;
    hero.queued_steps = 0;
    menu.screen = Screen::Playing;
}

bool enter_floor(int floor_num, Floor& floor, const std::filesystem::path& save_dir,
                 std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                 std::vector<Thrall>& thralls, std::vector<CoinBurst>& bursts, Progress& progress,
                 vim::Parser& parser, MenuState& menu) {
    const FloorMeta& fmeta = floor_meta(floor_num);
    Floor next{};
    if (!load_floor(fmeta.path, next)) {
        std::fprintf(stderr, "could not load %s: %s\n", fmeta.path, SDL_GetError());
        return false;
    }
    floor = std::move(next);
    const int carry_coins = progress.coins;
    const bool carry_chain = progress.has_chain;
    const std::uint8_t carry_step = progress.step_mask;
    const bool carry_sever = progress.sever_learned;
    progress = Progress{};
    progress.floor_num = std::clamp(floor_num, 1, kFloorCount);
    progress.floor_start_coins = carry_coins;
    progress.coins = carry_coins;
    progress.lives = kMaxLives;
    progress.has_chain = carry_chain;
    progress.step_mask = carry_step;
    progress.sever_learned = carry_sever;
    parser = vim::Parser(abilities_for(progress.has_chain));
    hero.spawn(floor);
    thralls = spawn_thralls(floor);
    bursts.clear();
    menu.wrong_key_flash = 0.0f;
    menu.step_learned_t = 0.0f;
    menu.sever_learned_t = 0.0f;
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.cmd_msg.clear();
    menu.cmd_msg_t = 0.0f;
    menu.gameover_sel = 0;
    menu.floor_card_t = kFloorCardDuration;
    menu.screen = Screen::Playing;
    if (menu.active_slot >= 0) {
        write_slot(save_dir, menu.active_slot, hero, progress, slots);
    }
    return true;
}

void start_or_load_slot(int idx, Floor& floor, const std::filesystem::path& save_dir,
                        std::array<SaveSlot, kSaveSlotCount>& slots, Settings& settings, Hero& hero,
                        std::vector<Thrall>& thralls, std::vector<CoinBurst>& bursts,
                        Progress& progress, vim::Parser& parser, MenuState& menu) {
    menu.active_slot = idx;
    settings.last_slot = idx;
    save_settings(save_dir, settings);
    const SaveSlot& slot = slots[static_cast<std::size_t>(idx)];
    const int target_floor = slot.occupied ? std::clamp(slot.floor_num, 1, kFloorCount) : 1;
    Floor loaded{};
    if (load_floor(floor_meta(target_floor).path, loaded)) {
        floor = std::move(loaded);
    }
    progress = Progress{};
    progress.floor_num = target_floor;
    bursts.clear();
    menu.wrong_key_flash = 0.0f;
    menu.step_learned_t = 0.0f;
    menu.sever_learned_t = 0.0f;
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.cmd_msg.clear();
    menu.cmd_msg_t = 0.0f;
    if (slot.occupied) {
        progress.floor_start_coins = slot.floor_start_coins;
        progress.presses = slot.presses;
        progress.falls = slot.falls;
        progress.lives = std::clamp(slot.lives, 1, kMaxLives);
        progress.coins = slot.coins;
        progress.coin_mask = slot.coin_mask;
        progress.step_mask = slot.step_mask;
        progress.has_chain = slot.has_chain || target_floor >= 2;
        progress.sever_learned = slot.sever_learned;
        progress.finished = slot.finished && target_floor >= kFloorCount;
        progress.dirty = false;
        for (int i = 0; i < kTaskCount; ++i) {
            progress.done[static_cast<std::size_t>(i)] =
                (slot.done_mask & (1U << static_cast<unsigned>(i))) != 0U;
        }
        parser = vim::Parser(abilities_for(progress.has_chain));
        hero.spawn(floor);
        thralls = spawn_thralls(floor);
        if (floor.inside(slot.hero_x, slot.hero_y) &&
            floor.is_walkable(slot.hero_x, slot.hero_y, false)) {
            hero.tile_x = slot.hero_x;
            hero.tile_y = slot.hero_y;
            hero.from_x = slot.hero_x;
            hero.from_y = slot.hero_y;
        }
        if (target_floor == 1 &&
            (slot.finished ||
             (progress.ready() && floor.at(hero.tile_x, hero.tile_y) == Tile::Exit))) {
            open_dealer(menu);
        } else {
            menu.floor_card_t = kFloorCardDuration;
            menu.screen = Screen::Playing;
        }
    } else {
        parser = vim::Parser(abilities_for(false));
        hero.spawn(floor);
        thralls = spawn_thralls(floor);
        write_slot(save_dir, idx, hero, progress, slots);
        progress.dirty = false;
        menu.intro_slide = 0;
        menu.intro_t = 0.0f;
        menu.intro_exiting = false;
        menu.intro_exit_t = 0.0f;
        menu.floor_card_t = 0.0f;
        menu.screen = Screen::Intro;
    }
}

bool is_nav_down(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_DOWN;
}

bool is_nav_up(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_UP;
}

bool is_nav_left(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_LEFT;
}

bool is_nav_right(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_RIGHT;
}

bool is_nav_confirm(SDL_Scancode sc) {
    return sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE;
}

void activate_title_item(Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Settings& settings,
                         Hero& hero, std::vector<Thrall>& thralls, std::vector<CoinBurst>& bursts,
                         Progress& progress, vim::Parser& parser, MenuState& menu, bool& running) {
    const std::string_view chosen(title_item_label(slots, menu.title_sel));
    if (chosen == "CONTINUE") {
        const int idx = find_continue_slot(slots, settings.last_slot);
        if (idx >= 0) {
            start_or_load_slot(idx, floor, save_dir, slots, settings, hero, thralls, bursts,
                               progress, parser, menu);
        }
    } else if (chosen == "NEW GAME") {
        menu.confirm_delete = false;
        menu.screen = Screen::SaveSlots;
    } else if (chosen == "SETTINGS") {
        menu.settings_sel = 0;
        menu.settings_return = Screen::Title;
        menu.screen = Screen::Settings;
    } else if (chosen == "QUIT") {
        running = false;
    }
}

void restart_after_death(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                         std::vector<Thrall>& thralls, Progress& progress, vim::Parser& parser,
                         MenuState& menu) {
    const int cur_floor = progress.floor_num;
    const int start_coins = progress.floor_start_coins;
    const bool keep_chain = progress.has_chain;
    const std::uint8_t learned = progress.step_mask;
    const bool sever = progress.sever_learned;
    progress = Progress{};
    progress.floor_num = cur_floor;
    progress.floor_start_coins = start_coins;
    progress.coins = start_coins;
    progress.has_chain = keep_chain;
    progress.step_mask = learned;
    progress.sever_learned = sever;
    parser = vim::Parser(abilities_for(progress.has_chain));
    hero.spawn(floor);
    thralls = spawn_thralls(floor);
    menu.cmd_mode = false;
    menu.cmd_buf.clear();
    menu.cmd_msg.clear();
    menu.cmd_msg_t = 0.0f;
    menu.gameover_sel = 0;
    menu.floor_card_t = kFloorCardDuration;
    if (menu.active_slot >= 0) {
        write_slot(save_dir, menu.active_slot, hero, progress, slots);
    }
}

void activate_pause_item(const Floor& floor, const std::filesystem::path& save_dir,
                         std::array<SaveSlot, kSaveSlotCount>& slots, Hero& hero,
                         std::vector<Thrall>& thralls, std::vector<CoinBurst>& bursts,
                         Progress& progress, vim::Parser& parser, MenuState& menu, bool& running) {
    if (menu.pause_sel == 0) {
        menu.screen = Screen::Playing;
    } else if (menu.pause_sel == 1) {
        bursts.clear();
        restart_after_death(floor, save_dir, slots, hero, thralls, progress, parser, menu);
        menu.screen = Screen::Playing;
    } else if (menu.pause_sel == 2) {
        menu.settings_sel = 0;
        menu.settings_return = Screen::Pause;
        menu.screen = Screen::Settings;
    } else if (menu.pause_sel == 3) {
        if (menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        menu.title_sel = 0;
        menu.screen = Screen::Title;
    } else if (menu.pause_sel == 4) {
        if (menu.active_slot >= 0) {
            write_slot(save_dir, menu.active_slot, hero, progress, slots);
        }
        running = false;
    }
}

} // namespace

int main(int argc, char** argv) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    const std::filesystem::path save_dir = pref_dir();
    Settings settings{};
    load_settings(save_dir, settings);
    std::array<SaveSlot, kSaveSlotCount> slots{};
    load_slots(save_dir, slots);

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    const SDL_WindowFlags wflags =
        SDL_WINDOW_RESIZABLE | (settings.fullscreen ? SDL_WINDOW_FULLSCREEN : 0U);
    if (!SDL_CreateWindowAndRenderer("Unwritten", kWindowWidth, kWindowHeight, wflags, &window,
                                     &renderer)) {
        std::fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(renderer, settings.vsync ? 1 : 0);
    SDL_SetDefaultTextureScaleMode(renderer, SDL_SCALEMODE_NEAREST);

    Floor floor{};
    if (!load_floor("assets/floors/floor-01.txt", floor)) {
        std::fprintf(stderr, "could not load assets/floors/floor-01.txt: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    Atlas atlas{};
    if (!atlas.load(renderer)) {
        atlas.destroy();
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    SDL_Cursor* custom_cursor = nullptr;
    {
        const std::string cpath = asset_path("assets/art/ui/cursor.png");
        SDL_Surface* csurf = SDL_LoadPNG(cpath.c_str());
        if (csurf != nullptr) {
            custom_cursor = SDL_CreateColorCursor(csurf, 3, 3);
            SDL_DestroySurface(csurf);
            if (custom_cursor != nullptr) {
                SDL_SetCursor(custom_cursor);
            }
        }
    }
    SDL_ShowCursor();

    Hero hero{};
    hero.spawn(floor);
    std::vector<Thrall> thralls = spawn_thralls(floor);
    Audio audio{};
    audio.init();
    audio.set_volume(settings.master_volume, settings.sfx_volume);
    Progress progress{};
    vim::Parser parser(abilities_for(progress.has_chain));
    Lighting lighting{};
    std::vector<Sprite> sprites;
    std::vector<CoinBurst> bursts;
    MenuState menu{};
    bool freeze_combat_preview = false;

    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--screen") == 0) {
            const std::string_view arg(argv[i + 1]);
            if (arg == "splash") {
                menu.screen = Screen::Splash;
                menu.splash_t = 0.5f;
            } else if (arg == "title") {
                menu.screen = Screen::Title;
            } else if (arg == "slots") {
                menu.screen = Screen::SaveSlots;
            } else if (arg == "intro1") {
                menu.screen = Screen::Intro;
                menu.intro_slide = 0;
                menu.intro_t = intro_slide_ready_time(0) + 0.6f;
            } else if (arg == "intro2") {
                menu.screen = Screen::Intro;
                menu.intro_slide = 1;
                menu.intro_t = intro_slide_ready_time(1) + 0.6f;
            } else if (arg == "intro3") {
                menu.screen = Screen::Intro;
                menu.intro_slide = 2;
                menu.intro_t = intro_slide_ready_time(2) + 0.6f;
            } else if (arg == "intro4") {
                menu.screen = Screen::Intro;
                menu.intro_slide = 3;
                menu.intro_t = intro_slide_ready_time(3) + 0.6f;
            } else if (arg == "settings") {
                menu.screen = Screen::Settings;
            } else if (arg == "pause") {
                menu.screen = Screen::Pause;
            } else if (arg == "play") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 1.6f;
            } else if (arg == "teach") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x05U;
            } else if (arg == "plaque") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 8;
                hero.tile_y = 6;
                hero.from_x = 8;
                hero.from_y = 6;
            } else if (arg == "cmd") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.lives = 4;
                progress.coins = 3;
                progress.coin_mask = 0x0EU;
                menu.cmd_mode = true;
                menu.cmd_buf = "wq";
            } else if (arg == "damaged") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.lives = 3;
                progress.coins = 3;
                progress.coin_mask = 0x0EU;
                progress.seal_crack_idx = 3;
                progress.seal_crack_t = 2.0f;
                progress.coin_glint_t = 2.0f;
            } else if (arg == "screen1") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 5;
                hero.tile_y = 11;
                hero.from_x = 5;
                hero.from_y = 11;
            } else if (arg == "screen1b") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 29;
                hero.tile_y = 11;
                hero.from_x = 29;
                hero.from_y = 11;
            } else if (arg == "catacombs") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 32;
                hero.tile_y = 30;
                hero.from_x = 32;
                hero.from_y = 30;
            } else if (arg == "screen2") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 89;
                hero.tile_y = 14;
                hero.from_x = 89;
                hero.from_y = 14;
            } else if (arg == "screen3") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 141;
                hero.tile_y = 13;
                hero.from_x = 141;
                hero.from_y = 13;
            } else if (arg == "screen4") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.gate_timer = 2.4f;
                hero.tile_x = 215;
                hero.tile_y = 30;
                hero.from_x = 215;
                hero.from_y = 30;
            } else if (arg == "bridge") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 58;
                hero.tile_y = 10;
                hero.from_x = 58;
                hero.from_y = 10;
                hero.facing = kDirN;
            } else if (arg == "run") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 57;
                hero.tile_y = 11;
                hero.from_x = 56;
                hero.from_y = 11;
                hero.facing = kDirE;
                hero.moving = true;
                hero.move_t = 0.45f;
                hero.run_phase = 1.5f;
                hero.queued_steps = 30;
                hero.queued_dx = 1;
                hero.queued_dy = 0;
            } else if (arg == "stairs") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 194;
                hero.tile_y = 40;
                hero.from_x = 194;
                hero.from_y = 40;
            } else if (arg == "sanctum") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                hero.tile_x = 209;
                hero.tile_y = 47;
                hero.from_x = 209;
                hero.from_y = 47;
            } else if (arg == "cleared") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.done.fill(true);
                progress.presses = 420;
                progress.coins = 7;
                progress.lives = 4;
                progress.finished = true;
                hero.tile_x = 209;
                hero.tile_y = 43;
                hero.from_x = 209;
                hero.from_y = 43;
            } else if (arg == "gameover") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.lives = 0;
            } else if (arg == "combat") {
                menu.screen = Screen::Playing;
                menu.floor_card_t = 0.0f;
                progress.step_mask = 0x0FU;
                progress.lives = 4;
                progress.coins = 2;
                progress.seal_crack_idx = 4;
                progress.seal_crack_t = 2.0f;
                hero.tile_x = 33;
                hero.tile_y = 11;
                hero.from_x = 33;
                hero.from_y = 11;
                hero.facing = kDirE;
                hero.attacking = true;
                hero.attack_t = kHeroAttackFrameDur * 2.25f;
                hero.attack_id = 1;
                thralls.clear();
                Thrall t0{};
                t0.x = 34.8f;
                t0.y = 11.0f;
                t0.home_x = 35.0f;
                t0.home_y = 11.0f;
                t0.facing = kDirW;
                t0.hp = 1;
                t0.state = ThrallState::Attack;
                t0.state_t = kThrallAttackFrameDur * 2.15f;
                t0.hit_flash_t = 0.14f;
                t0.last_hero_swing = 1;
                t0.attack_did_hit = true;
                thralls.push_back(t0);
                Thrall t1{};
                t1.x = 37.8f;
                t1.y = 12.6f;
                t1.home_x = 38.0f;
                t1.home_y = 12.6f;
                t1.facing = kDirW;
                t1.state = ThrallState::Chase;
                t1.anim_phase = 1.4f;
                thralls.push_back(t1);
                Thrall t2{};
                t2.x = 36.2f;
                t2.y = 9.4f;
                t2.home_x = 36.2f;
                t2.home_y = 9.4f;
                t2.facing = kDirS;
                t2.hp = 0;
                t2.state = ThrallState::Dying;
                t2.state_t = kThrallDeathFrameDur * 2.15f;
                thralls.push_back(t2);
                freeze_combat_preview = true;
            } else if (arg == "dealer1") {
                menu.screen = Screen::Dealer;
                menu.dealer_slide = 0;
                menu.dealer_t = dealer_slide_ready_time(0) + 0.6f;
                progress.coins = 11;
            } else if (arg == "dealer2") {
                menu.screen = Screen::Dealer;
                menu.dealer_slide = kDealerSlideCount - 1;
                menu.dealer_t = dealer_slide_ready_time(kDealerSlideCount - 1) + 0.6f;
                menu.dealer_sel = 0;
                progress.coins = 11;
            } else if (arg == "dealer_mid") {
                menu.screen = Screen::Dealer;
                menu.dealer_slide = 2;
                menu.dealer_t = dealer_slide_ready_time(2) + 0.6f;
                progress.coins = 11;
            } else if (arg == "dealer_poor") {
                menu.screen = Screen::Dealer;
                menu.dealer_slide = kDealerSlideCount - 1;
                menu.dealer_t = dealer_slide_ready_time(kDealerSlideCount - 1) + 0.6f;
                menu.dealer_sel = 0;
                progress.coins = 4;
            } else if (arg == "floor2") {
                progress.coins = 3;
                progress.has_chain = true;
                progress.step_mask = 0x0FU;
                enter_floor(2, floor, save_dir, slots, hero, thralls, bursts, progress, parser,
                            menu);
                menu.floor_card_t = 0.0f;
            } else if (arg == "floor2_combat") {
                progress.coins = 5;
                progress.has_chain = true;
                progress.step_mask = 0x0FU;
                progress.sever_learned = true;
                enter_floor(2, floor, save_dir, slots, hero, thralls, bursts, progress, parser,
                            menu);
                menu.floor_card_t = 0.0f;
                progress.lives = 4;
                hero.tile_x = 81;
                hero.tile_y = 13;
                hero.from_x = 81;
                hero.from_y = 13;
                hero.facing = kDirE;
                hero.attacking = true;
                hero.attack_t = kHeroAttackFrameDur * 2.25f;
                hero.attack_id = 1;
                if (!thralls.empty()) {
                    thralls[0].x = 82.8f;
                    thralls[0].y = 13.0f;
                    thralls[0].facing = kDirW;
                    thralls[0].hp = 1;
                    thralls[0].state = ThrallState::Attack;
                    thralls[0].state_t = kThrallAttackFrameDur * 2.15f;
                    thralls[0].hit_flash_t = 0.14f;
                }
                freeze_combat_preview = true;
            }
        }
    }

    const char* video_driver = SDL_GetCurrentVideoDriver();
    const double perf_freq = static_cast<double>(SDL_GetPerformanceFrequency());
    std::uint64_t prev_counter = SDL_GetPerformanceCounter();
    double accumulator = 0.0;
    double frame_ms = 0.0;
    float clock = 0.0f;
    float cam_x = target_cam_x(floor, hero);
    float cam_y = target_cam_y(floor, hero);
    Screen prev_screen = menu.screen;
    float mouse_x = -100.0f;
    float mouse_y = -100.0f;
    bool running = true;

    while (running) {
        const std::uint64_t frame_start = SDL_GetPerformanceCounter();
        const double raw_dt = static_cast<double>(frame_start - prev_counter) / perf_freq;
        prev_counter = frame_start;
        frame_ms = raw_dt * 1000.0;
        const float clamped_dt = static_cast<float>(std::min(raw_dt, kMaxFrameDeltaSeconds));
        accumulator += std::min(raw_dt, kMaxFrameDeltaSeconds);
        clock += clamped_dt;

        if (menu.screen == Screen::Splash) {
            menu.splash_t += clamped_dt;
            if (menu.splash_exiting) {
                menu.splash_exit_t += clamped_dt;
                if (menu.splash_exit_t >= kSplashFadeOut) {
                    menu.splash_exiting = false;
                    menu.splash_exit_t = 0.0f;
                    menu.screen = Screen::Title;
                }
            }
        }
        if (menu.screen == Screen::Intro) {
            menu.intro_t += clamped_dt;
            if (menu.intro_exiting) {
                menu.intro_exit_t += clamped_dt;
                if (menu.intro_exit_t >= kIntroFadeOut) {
                    menu.intro_exiting = false;
                    menu.intro_exit_t = 0.0f;
                    ++menu.intro_slide;
                    menu.intro_t = 0.0f;
                    if (menu.intro_slide >= kIntroSlideCount) {
                        menu.floor_card_t = kFloorCardDuration;
                        menu.screen = Screen::Playing;
                    }
                }
            }
        }
        if (menu.screen == Screen::Dealer) {
            menu.dealer_t += clamped_dt;
            if (menu.dealer_exiting) {
                menu.dealer_exit_t += clamped_dt;
                if (menu.dealer_exit_t >= kIntroFadeOut) {
                    menu.dealer_exiting = false;
                    menu.dealer_exit_t = 0.0f;
                    menu.dealer_slide = std::min(menu.dealer_slide + 1, kDealerSlideCount - 1);
                    menu.dealer_t = 0.0f;
                    menu.dealer_sel = 0;
                }
            }
        }
        if (menu.screen == Screen::Playing) {
            if (menu.floor_card_t > 0.0f) {
                menu.floor_card_t = std::max(0.0f, menu.floor_card_t - clamped_dt);
            }
            if (menu.wrong_key_flash > 0.0f) {
                menu.wrong_key_flash = std::max(0.0f, menu.wrong_key_flash - clamped_dt);
            }
            if (menu.step_learned_t > 0.0f) {
                menu.step_learned_t = std::max(0.0f, menu.step_learned_t - clamped_dt);
            }
            if (menu.sever_learned_t > 0.0f) {
                menu.sever_learned_t = std::max(0.0f, menu.sever_learned_t - clamped_dt);
            }
            if (menu.cmd_msg_t > 0.0f) {
                menu.cmd_msg_t = std::max(0.0f, menu.cmd_msg_t - clamped_dt);
            }
            if (progress.damage_flash > 0.0f) {
                progress.damage_flash = std::max(0.0f, progress.damage_flash - clamped_dt);
            }
            if (progress.seal_crack_t > 0.0f) {
                progress.seal_crack_t = std::max(0.0f, progress.seal_crack_t - clamped_dt);
            }
            if (progress.coin_glint_t > 0.0f) {
                progress.coin_glint_t = std::max(0.0f, progress.coin_glint_t - clamped_dt);
            }
            for (CoinBurst& b : bursts) {
                b.t += clamped_dt;
            }
            bursts.erase(
                std::remove_if(bursts.begin(), bursts.end(),
                               [](const CoinBurst& b) { return b.t >= kCoinPickupDuration; }),
                bursts.end());
            const float desired_cam_x = target_cam_x(floor, hero);
            const float desired_cam_y = target_cam_y(floor, hero);
            if (prev_screen != Screen::Playing) {
                cam_x = desired_cam_x;
                cam_y = desired_cam_y;
            } else {
                const float blend = std::min(1.0f, clamped_dt * 6.5f);
                cam_x += (desired_cam_x - cam_x) * blend;
                cam_y += (desired_cam_y - cam_y) * blend;
            }
        }
        prev_screen = menu.screen;

        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) {
                if (settings.auto_save && menu.active_slot >= 0 && progress.lives > 0 &&
                    (menu.screen == Screen::Playing || menu.screen == Screen::Pause)) {
                    write_slot(save_dir, menu.active_slot, hero, progress, slots);
                }
                running = false;
                continue;
            }
            if (event.type == SDL_EVENT_MOUSE_MOTION) {
                if (window_to_logical(window, event.motion.x, event.motion.y, mouse_x, mouse_y)) {
                    if (menu.screen == Screen::Title) {
                        const int count = title_item_count(slots);
                        for (int i = 0; i < count; ++i) {
                            if (point_in_rect(mouse_x, mouse_y, title_row_rect(count, i))) {
                                menu.title_sel = i;
                                break;
                            }
                        }
                    } else if (menu.screen == Screen::SaveSlots && !menu.confirm_delete) {
                        for (int i = 0; i < kSaveSlotCount; ++i) {
                            if (point_in_rect(mouse_x, mouse_y, slot_card_rect(i))) {
                                menu.slot_sel = i;
                                break;
                            }
                        }
                    } else if (menu.screen == Screen::Settings) {
                        for (int i = 0; i < 8; ++i) {
                            if (point_in_rect(mouse_x, mouse_y, settings_row_rect(i))) {
                                menu.settings_sel = i;
                                break;
                            }
                        }
                    } else if (menu.screen == Screen::Dealer &&
                               menu.dealer_slide == kDealerSlideCount - 1 &&
                               menu.dealer_t >= dealer_slide_ready_time(kDealerSlideCount - 1)) {
                        const bool can_buy = progress.coins >= kChainPrice;
                        if (can_buy && point_in_rect(mouse_x, mouse_y, dealer_buy_rect())) {
                            menu.dealer_sel = 0;
                        } else if (point_in_rect(mouse_x, mouse_y, dealer_back_rect(can_buy))) {
                            menu.dealer_sel = can_buy ? 1 : 0;
                        }
                    } else if (menu.screen == Screen::Pause) {
                        for (int i = 0; i < 5; ++i) {
                            if (point_in_rect(mouse_x, mouse_y, pause_row_rect(i))) {
                                menu.pause_sel = i;
                                break;
                            }
                        }
                    } else if (menu.screen == Screen::Playing &&
                               (progress.lives <= 0 || progress.finished)) {
                        if (point_in_rect(mouse_x, mouse_y, gameover_continue_rect())) {
                            menu.gameover_sel = 0;
                        } else if (point_in_rect(mouse_x, mouse_y, gameover_menu_rect())) {
                            menu.gameover_sel = 1;
                        }
                    }
                }
                continue;
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                window_to_logical(window, event.button.x, event.button.y, mouse_x, mouse_y);
                if (menu.screen == Screen::Splash) {
                    if (menu.splash_t >= kSplashInputGrace && !menu.splash_exiting) {
                        menu.splash_exiting = true;
                        menu.splash_exit_t = 0.0f;
                    }
                } else if (menu.screen == Screen::Intro) {
                    if (!menu.intro_exiting) {
                        const float ready_t = intro_slide_ready_time(menu.intro_slide);
                        if (menu.intro_t < ready_t) {
                            menu.intro_t = ready_t;
                        } else {
                            menu.intro_exiting = true;
                            menu.intro_exit_t = 0.0f;
                        }
                    }
                } else if (menu.screen == Screen::Dealer) {
                    if (!menu.dealer_exiting) {
                        const float ready_t = dealer_slide_ready_time(menu.dealer_slide);
                        if (menu.dealer_t < ready_t) {
                            menu.dealer_t = ready_t;
                        } else if (menu.dealer_slide < kDealerSlideCount - 1) {
                            menu.dealer_exiting = true;
                            menu.dealer_exit_t = 0.0f;
                        } else {
                            const bool can_buy = progress.coins >= kChainPrice;
                            if (can_buy && point_in_rect(mouse_x, mouse_y, dealer_buy_rect())) {
                                progress.coins -= kChainPrice;
                                progress.has_chain = true;
                                audio.play_coin_pickup();
                                audio.play_chain_whip();
                                enter_floor(2, floor, save_dir, slots, hero, thralls, bursts,
                                            progress, parser, menu);
                                cam_x = target_cam_x(floor, hero);
                                cam_y = target_cam_y(floor, hero);
                            } else if (point_in_rect(mouse_x, mouse_y, dealer_back_rect(can_buy))) {
                                leave_dealer_back_to_floor(floor, hero, menu);
                                cam_x = target_cam_x(floor, hero);
                                cam_y = target_cam_y(floor, hero);
                            }
                        }
                    }
                } else if (menu.screen == Screen::Title) {
                    const int count = title_item_count(slots);
                    for (int i = 0; i < count; ++i) {
                        if (point_in_rect(mouse_x, mouse_y, title_row_rect(count, i))) {
                            menu.title_sel = i;
                            activate_title_item(floor, save_dir, slots, settings, hero, thralls,
                                                bursts, progress, parser, menu, running);
                            cam_x = target_cam_x(floor, hero);
                            cam_y = target_cam_y(floor, hero);
                            break;
                        }
                    }
                } else if (menu.screen == Screen::SaveSlots) {
                    if (menu.confirm_delete) {
                        if (point_in_rect(mouse_x, mouse_y, slot_confirm_rect())) {
                            erase_slot(save_dir, menu.slot_sel, slots);
                            if (settings.last_slot == menu.slot_sel) {
                                settings.last_slot = find_continue_slot(slots, -1);
                                save_settings(save_dir, settings);
                            }
                            menu.title_sel = 0;
                            menu.confirm_delete = false;
                        } else if (point_in_rect(mouse_x, mouse_y, slot_cancel_rect())) {
                            menu.confirm_delete = false;
                        }
                    } else if (point_in_rect(mouse_x, mouse_y, slot_back_rect())) {
                        menu.screen = Screen::Title;
                    } else {
                        for (int i = 0; i < kSaveSlotCount; ++i) {
                            if (slots[static_cast<std::size_t>(i)].occupied &&
                                point_in_rect(mouse_x, mouse_y, slot_erase_rect(i))) {
                                menu.slot_sel = i;
                                menu.confirm_delete = true;
                                break;
                            }
                            if (point_in_rect(mouse_x, mouse_y, slot_card_rect(i))) {
                                menu.slot_sel = i;
                                start_or_load_slot(i, floor, save_dir, slots, settings, hero,
                                                   thralls, bursts, progress, parser, menu);
                                cam_x = target_cam_x(floor, hero);
                                cam_y = target_cam_y(floor, hero);
                                break;
                            }
                        }
                    }
                } else if (menu.screen == Screen::Settings) {
                    for (int i = 0; i < 8; ++i) {
                        if (!point_in_rect(mouse_x, mouse_y, settings_row_rect(i))) {
                            continue;
                        }
                        menu.settings_sel = i;
                        if (i <= 2) {
                            const SDL_FRect bar = settings_bar_rect(i);
                            int& target =
                                i == 0 ? settings.master_volume
                                       : (i == 1 ? settings.sfx_volume : settings.music_volume);
                            if (mouse_x >= bar.x - 16.0f && mouse_x <= bar.x + bar.w + 12.0f) {
                                const float frac =
                                    std::clamp((mouse_x - bar.x) / bar.w, 0.0f, 1.0f);
                                target = std::clamp(static_cast<int>(std::round(frac * 10.0f)) * 10,
                                                    0, 100);
                            } else {
                                target = (target + 10) % 110;
                            }
                            apply_settings(window, renderer, audio, settings);
                            save_settings(save_dir, settings);
                        } else if (i == 3) {
                            settings.fullscreen = !settings.fullscreen;
                            apply_settings(window, renderer, audio, settings);
                            save_settings(save_dir, settings);
                        } else if (i == 4) {
                            settings.vsync = !settings.vsync;
                            apply_settings(window, renderer, audio, settings);
                            save_settings(save_dir, settings);
                        } else if (i == 5) {
                            settings.key_hints = !settings.key_hints;
                            save_settings(save_dir, settings);
                        } else if (i == 6) {
                            settings.auto_save = !settings.auto_save;
                            save_settings(save_dir, settings);
                        } else if (i == 7) {
                            save_settings(save_dir, settings);
                            menu.screen = menu.settings_return;
                        }
                        break;
                    }
                } else if (menu.screen == Screen::Pause) {
                    for (int i = 0; i < 5; ++i) {
                        if (point_in_rect(mouse_x, mouse_y, pause_row_rect(i))) {
                            menu.pause_sel = i;
                            activate_pause_item(floor, save_dir, slots, hero, thralls, bursts,
                                                progress, parser, menu, running);
                            break;
                        }
                    }
                } else if (menu.screen == Screen::Playing &&
                           (progress.lives <= 0 || progress.finished)) {
                    if (point_in_rect(mouse_x, mouse_y, gameover_continue_rect())) {
                        bursts.clear();
                        restart_after_death(floor, save_dir, slots, hero, thralls, progress, parser,
                                            menu);
                        cam_x = target_cam_x(floor, hero);
                        cam_y = target_cam_y(floor, hero);
                    } else if (point_in_rect(mouse_x, mouse_y, gameover_menu_rect())) {
                        load_slots(save_dir, slots);
                        progress = Progress{};
                        hero.spawn(floor);
                        cam_x = target_cam_x(floor, hero);
                        cam_y = target_cam_y(floor, hero);
                        menu.active_slot = -1;
                        menu.title_sel = 0;
                        menu.screen = Screen::Title;
                    }
                }
                continue;
            }
            if (event.type != SDL_EVENT_KEY_DOWN) {
                continue;
            }
            const SDL_Scancode sc = event.key.scancode;
            if (event.key.repeat) {
                const bool is_move = sc == SDL_SCANCODE_H || sc == SDL_SCANCODE_J ||
                                     sc == SDL_SCANCODE_K || sc == SDL_SCANCODE_L;
                const bool can_repeat = menu.screen == Screen::Playing && !menu.cmd_mode &&
                                        progress.lives > 0 && !progress.finished && is_move &&
                                        (!hero.moving || hero.queued_steps == 0);
                if (!can_repeat) {
                    continue;
                }
            }
            if (sc == SDL_SCANCODE_F11) {
                settings.fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) == 0;
                apply_settings(window, renderer, audio, settings);
                save_settings(save_dir, settings);
                continue;
            }

            if (menu.screen == Screen::Splash) {
                if (menu.splash_t >= kSplashInputGrace && !menu.splash_exiting) {
                    menu.splash_exiting = true;
                    menu.splash_exit_t = 0.0f;
                }
                continue;
            }

            if (menu.screen == Screen::Intro) {
                if (sc == SDL_SCANCODE_ESCAPE) {
                    menu.intro_exiting = false;
                    menu.intro_exit_t = 0.0f;
                    menu.floor_card_t = kFloorCardDuration;
                    menu.screen = Screen::Playing;
                } else if (!menu.intro_exiting) {
                    const float ready_t = intro_slide_ready_time(menu.intro_slide);
                    if (menu.intro_t < ready_t) {
                        menu.intro_t = ready_t;
                    } else {
                        menu.intro_exiting = true;
                        menu.intro_exit_t = 0.0f;
                    }
                }
                continue;
            }

            if (menu.screen == Screen::Dealer) {
                if (sc == SDL_SCANCODE_ESCAPE) {
                    leave_dealer_back_to_floor(floor, hero, menu);
                    cam_x = target_cam_x(floor, hero);
                    cam_y = target_cam_y(floor, hero);
                } else if (!menu.dealer_exiting) {
                    const float ready_t = dealer_slide_ready_time(menu.dealer_slide);
                    if (menu.dealer_t < ready_t) {
                        menu.dealer_t = ready_t;
                    } else if (menu.dealer_slide < kDealerSlideCount - 1) {
                        menu.dealer_exiting = true;
                        menu.dealer_exit_t = 0.0f;
                    } else {
                        const bool can_buy = progress.coins >= kChainPrice;
                        if (can_buy && (is_nav_left(sc) || is_nav_right(sc) || is_nav_up(sc) ||
                                        is_nav_down(sc))) {
                            menu.dealer_sel = 1 - menu.dealer_sel;
                        } else if (is_nav_confirm(sc)) {
                            if (can_buy && menu.dealer_sel == 0) {
                                progress.coins -= kChainPrice;
                                progress.has_chain = true;
                                audio.play_coin_pickup();
                                audio.play_chain_whip();
                                enter_floor(2, floor, save_dir, slots, hero, thralls, bursts,
                                            progress, parser, menu);
                                cam_x = target_cam_x(floor, hero);
                                cam_y = target_cam_y(floor, hero);
                            } else {
                                leave_dealer_back_to_floor(floor, hero, menu);
                                cam_x = target_cam_x(floor, hero);
                                cam_y = target_cam_y(floor, hero);
                            }
                        }
                    }
                }
                continue;
            }

            if (menu.screen == Screen::Title) {
                const int count = title_item_count(slots);
                if (is_nav_down(sc)) {
                    menu.title_sel = (menu.title_sel + 1) % count;
                } else if (is_nav_up(sc)) {
                    menu.title_sel = (menu.title_sel + count - 1) % count;
                } else if (is_nav_confirm(sc)) {
                    activate_title_item(floor, save_dir, slots, settings, hero, thralls, bursts,
                                        progress, parser, menu, running);
                    cam_x = target_cam_x(floor, hero);
                    cam_y = target_cam_y(floor, hero);
                }
                continue;
            }

            if (menu.screen == Screen::SaveSlots) {
                if (menu.confirm_delete) {
                    if (is_nav_confirm(sc)) {
                        erase_slot(save_dir, menu.slot_sel, slots);
                        if (settings.last_slot == menu.slot_sel) {
                            settings.last_slot = find_continue_slot(slots, -1);
                            save_settings(save_dir, settings);
                        }
                        menu.title_sel = 0;
                        menu.confirm_delete = false;
                    } else if (sc == SDL_SCANCODE_ESCAPE) {
                        menu.confirm_delete = false;
                    }
                    continue;
                }
                if (is_nav_down(sc)) {
                    menu.slot_sel = (menu.slot_sel + 1) % kSaveSlotCount;
                } else if (is_nav_up(sc)) {
                    menu.slot_sel = (menu.slot_sel + kSaveSlotCount - 1) % kSaveSlotCount;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    menu.screen = Screen::Title;
                } else if ((sc == SDL_SCANCODE_DELETE || sc == SDL_SCANCODE_BACKSPACE) &&
                           slots[static_cast<std::size_t>(menu.slot_sel)].occupied) {
                    menu.confirm_delete = true;
                } else if (is_nav_confirm(sc)) {
                    start_or_load_slot(menu.slot_sel, floor, save_dir, slots, settings, hero,
                                       thralls, bursts, progress, parser, menu);
                    cam_x = target_cam_x(floor, hero);
                    cam_y = target_cam_y(floor, hero);
                }
                continue;
            }

            if (menu.screen == Screen::Settings) {
                if (is_nav_down(sc)) {
                    menu.settings_sel = (menu.settings_sel + 1) % 8;
                } else if (is_nav_up(sc)) {
                    menu.settings_sel = (menu.settings_sel + 7) % 8;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    save_settings(save_dir, settings);
                    menu.screen = menu.settings_return;
                } else if (is_nav_left(sc) || is_nav_right(sc) || is_nav_confirm(sc)) {
                    const int delta = is_nav_left(sc) ? -10 : 10;
                    if (menu.settings_sel == 0 && (is_nav_left(sc) || is_nav_right(sc))) {
                        settings.master_volume = std::clamp(settings.master_volume + delta, 0, 100);
                    } else if (menu.settings_sel == 1 && (is_nav_left(sc) || is_nav_right(sc))) {
                        settings.sfx_volume = std::clamp(settings.sfx_volume + delta, 0, 100);
                    } else if (menu.settings_sel == 2 && (is_nav_left(sc) || is_nav_right(sc))) {
                        settings.music_volume = std::clamp(settings.music_volume + delta, 0, 100);
                    } else if (menu.settings_sel == 3) {
                        settings.fullscreen = !settings.fullscreen;
                    } else if (menu.settings_sel == 4) {
                        settings.vsync = !settings.vsync;
                    } else if (menu.settings_sel == 5) {
                        settings.key_hints = !settings.key_hints;
                    } else if (menu.settings_sel == 6) {
                        settings.auto_save = !settings.auto_save;
                    } else if (menu.settings_sel == 7 && is_nav_confirm(sc)) {
                        save_settings(save_dir, settings);
                        menu.screen = menu.settings_return;
                        continue;
                    }
                    apply_settings(window, renderer, audio, settings);
                    save_settings(save_dir, settings);
                }
                continue;
            }

            if (menu.screen == Screen::Pause) {
                if (is_nav_down(sc)) {
                    menu.pause_sel = (menu.pause_sel + 1) % 5;
                } else if (is_nav_up(sc)) {
                    menu.pause_sel = (menu.pause_sel + 4) % 5;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    menu.screen = Screen::Playing;
                } else if (is_nav_confirm(sc)) {
                    activate_pause_item(floor, save_dir, slots, hero, thralls, bursts, progress,
                                        parser, menu, running);
                }
                continue;
            }

            if (progress.lives <= 0 || progress.finished) {
                if (is_nav_left(sc) || is_nav_right(sc) || is_nav_up(sc) || is_nav_down(sc)) {
                    menu.gameover_sel = 1 - menu.gameover_sel;
                } else if (sc == SDL_SCANCODE_ESCAPE) {
                    load_slots(save_dir, slots);
                    progress = Progress{};
                    hero.spawn(floor);
                    cam_x = target_cam_x(floor, hero);
                    cam_y = target_cam_y(floor, hero);
                    menu.active_slot = -1;
                    menu.title_sel = 0;
                    menu.screen = Screen::Title;
                } else if (is_nav_confirm(sc)) {
                    if (menu.gameover_sel == 0) {
                        bursts.clear();
                        restart_after_death(floor, save_dir, slots, hero, thralls, progress, parser,
                                            menu);
                        cam_x = target_cam_x(floor, hero);
                        cam_y = target_cam_y(floor, hero);
                    } else {
                        load_slots(save_dir, slots);
                        progress = Progress{};
                        hero.spawn(floor);
                        cam_x = target_cam_x(floor, hero);
                        cam_y = target_cam_y(floor, hero);
                        menu.active_slot = -1;
                        menu.title_sel = 0;
                        menu.screen = Screen::Title;
                    }
                }
                continue;
            }

            if (menu.cmd_mode) {
                if (sc == SDL_SCANCODE_ESCAPE) {
                    menu.cmd_mode = false;
                    menu.cmd_buf.clear();
                } else if (sc == SDL_SCANCODE_BACKSPACE) {
                    if (menu.cmd_buf.empty()) {
                        menu.cmd_mode = false;
                    } else {
                        menu.cmd_buf.pop_back();
                    }
                } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) {
                    const std::string cmd = menu.cmd_buf;
                    menu.cmd_mode = false;
                    menu.cmd_buf.clear();
                    if (cmd == "wq" || cmd == "x") {
                        if (menu.active_slot >= 0) {
                            write_slot(save_dir, menu.active_slot, hero, progress, slots);
                            progress.dirty = false;
                        }
                        menu.active_slot = -1;
                        menu.title_sel = 0;
                        menu.screen = Screen::Title;
                    } else if (cmd == "q!") {
                        load_slots(save_dir, slots);
                        menu.active_slot = -1;
                        menu.title_sel = 0;
                        menu.screen = Screen::Title;
                    } else if (cmd == "w") {
                        if (menu.active_slot >= 0) {
                            write_slot(save_dir, menu.active_slot, hero, progress, slots);
                            progress.dirty = false;
                        }
                        menu.cmd_msg = "SAVED";
                        menu.cmd_msg_warn = false;
                        menu.cmd_msg_t = 1.8f;
                    } else if (cmd == "q") {
                        if (progress.dirty) {
                            menu.cmd_msg = "USE :wq OR :q!";
                            menu.cmd_msg_warn = true;
                            menu.cmd_msg_t = 2.4f;
                        } else {
                            load_slots(save_dir, slots);
                            menu.active_slot = -1;
                            menu.title_sel = 0;
                            menu.screen = Screen::Title;
                        }
                    } else if (!cmd.empty()) {
                        menu.cmd_msg = "UNKNOWN COMMAND";
                        menu.cmd_msg_warn = true;
                        menu.cmd_msg_t = 2.0f;
                    }
                } else {
                    const SDL_Keycode ch =
                        SDL_GetKeyFromScancode(event.key.scancode, event.key.mod, false);
                    if (ch >= 32 && ch <= 126 && menu.cmd_buf.size() < 12) {
                        menu.cmd_buf.push_back(static_cast<char>(ch));
                    }
                }
                continue;
            }

            const SDL_Keycode shifted_key =
                SDL_GetKeyFromScancode(event.key.scancode, event.key.mod, false);
            if (shifted_key == SDLK_COLON) {
                menu.cmd_mode = true;
                menu.cmd_buf.clear();
                menu.cmd_msg_t = 0.0f;
                parser.reset();
                continue;
            }

            if (sc == SDL_SCANCODE_F1) {
                g_greyscale = !g_greyscale;
                continue;
            }
            if (sc == SDL_SCANCODE_F2) {
                g_panel = !g_panel;
                continue;
            }
            if (sc == SDL_SCANCODE_M) {
                g_minimap = !g_minimap;
                continue;
            }
            if (sc == SDL_SCANCODE_F5) {
                hero.spawn(floor);
                thralls = spawn_thralls(floor);
                cam_x = target_cam_x(floor, hero);
                cam_y = target_cam_y(floor, hero);
                continue;
            }
            if (sc == SDL_SCANCODE_SPACE) {
                freeze_combat_preview = false;
                if (progress.has_chain && !hero.attacking) {
                    ++progress.presses;
                    progress.dirty = true;
                    hero.start_attack(hero.facing);
                    audio.play_chain_whip();
                }
                continue;
            }
            const vim::Key key = scancode_to_vim_key(sc);
            if (key == vim::Key::None) {
                if (!progress.step_learned() &&
                    (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_LEFT ||
                     sc == SDL_SCANCODE_RIGHT || sc == SDL_SCANCODE_W || sc == SDL_SCANCODE_A ||
                     sc == SDL_SCANCODE_S)) {
                    menu.wrong_key_flash = 2.2f;
                    menu.floor_card_t = 0.0f;
                }
                continue;
            }
            freeze_combat_preview = false;
            const vim::FeedResult res = parser.feed(key);
            if (res.command.valid()) {
                ++progress.presses;
                progress.dirty = true;
                progress.complete(1);
                const bool was_learned = progress.step_learned();
                if (res.command.op == vim::Operator::None) {
                    if (res.command.motion == vim::Motion::Left) {
                        progress.step_mask |= 1U << 0U;
                    } else if (res.command.motion == vim::Motion::Down) {
                        progress.step_mask |= 1U << 1U;
                    } else if (res.command.motion == vim::Motion::Up) {
                        progress.step_mask |= 1U << 2U;
                    } else if (res.command.motion == vim::Motion::Right) {
                        progress.step_mask |= 1U << 3U;
                    }
                }
                menu.wrong_key_flash = 0.0f;
                if (!was_learned && progress.step_learned()) {
                    menu.step_learned_t = 2.4f;
                    if (settings.auto_save && menu.active_slot >= 0) {
                        write_slot(save_dir, menu.active_slot, hero, progress, slots);
                        progress.dirty = false;
                    }
                }
                const bool was_attacking = hero.attacking;
                hero.execute(res.command, floor, progress.gate_timer > 0.0f);
                if (!was_attacking && hero.attacking) {
                    audio.play_chain_whip();
                    if (res.command.op == vim::Operator::Delete && !progress.sever_learned) {
                        progress.sever_learned = true;
                        menu.sever_learned_t = 2.4f;
                        if (settings.auto_save && menu.active_slot >= 0) {
                            write_slot(save_dir, menu.active_slot, hero, progress, slots);
                            progress.dirty = false;
                        }
                    }
                }
                if (hero.stepped) {
                    hero.stepped = false;
                    if (floor.at(hero.tile_x, hero.tile_y) == Tile::Water) {
                        audio.play_water_step();
                    }
                }
            } else if (key == vim::Key::Escape && !res.cancelled_pending) {
                menu.pause_sel = 0;
                menu.screen = Screen::Pause;
            }
        }

        const float time_scale = parser.has_pending() ? kSlowMoScale : 1.0f;
        while (accumulator >= kFixedStepSeconds) {
            if (menu.screen == Screen::Playing) {
                const float dt = static_cast<float>(kFixedStepSeconds);
                const bool on_plate = floor.at(hero.tile_x, hero.tile_y) == Tile::Plate;
                if (on_plate) {
                    progress.gate_timer = kGateGraceSeconds;
                    progress.complete(11);
                } else if (progress.gate_timer > 0.0f) {
                    progress.gate_timer = std::max(0.0f, progress.gate_timer - dt * time_scale);
                }

                hero.arrived = false;
                if (!freeze_combat_preview) {
                    hero.update(dt, floor, progress.gate_timer > 0.0f);
                    bool combat_gameover = false;
                    update_thralls(thralls, hero, progress, floor, audio, dt, time_scale,
                                   combat_gameover);
                    if (combat_gameover) {
                        menu.gameover_sel = 0;
                        menu.cmd_mode = false;
                        menu.cmd_buf.clear();
                    }
                }
                if (hero.stepped) {
                    hero.stepped = false;
                    if (floor.at(hero.tile_x, hero.tile_y) == Tile::Water) {
                        audio.play_water_step();
                    }
                }

                if (hero.arrived || !hero.moving) {
                    const int hx = hero.arrived ? hero.arrived_x : hero.tile_x;
                    const int hy = hero.arrived ? hero.arrived_y : hero.tile_y;
                    const int prev_cleared = progress.cleared();
                    const int prev_coins = progress.coins;
                    const Tile here = floor.at(hx, hy);
                    const int mark = floor.marker_at(hx, hy);
                    const int coin_id = floor.coin_id_at(hx, hy);
                    if (progress.coin_present(coin_id)) {
                        progress.coin_mask |= (1U << static_cast<unsigned>(coin_id - 1));
                        ++progress.coins;
                        progress.coin_glint_t = kCoinGlintDuration;
                        progress.dirty = true;
                        bursts.push_back(CoinBurst{hx, hy, 0.0f});
                        audio.play_coin_pickup();
                    }
                    if (here == Tile::Void) {
                        ++progress.falls;
                        progress.dirty = true;
                        progress.lives = std::max(0, progress.lives - 1);
                        progress.seal_crack_idx = progress.lives;
                        progress.seal_crack_t = kSealCrackDuration;
                        progress.damage_flash = 0.65f;
                        audio.play_pit_fall();
                        if (progress.lives <= 0) {
                            menu.gameover_sel = 0;
                            menu.cmd_mode = false;
                            menu.cmd_buf.clear();
                            hero.moving = false;
                            hero.queued_steps = 0;
                        } else {
                            hero.spawn(floor);
                            cam_x = target_cam_x(floor, hero);
                            cam_y = target_cam_y(floor, hero);
                        }
                    } else if (here == Tile::Exit) {
                        if (progress.ready()) {
                            progress.complete(kTaskCount);
                            hero.moving = false;
                            hero.queued_steps = 0;
                            if (progress.floor_num == 1) {
                                open_dealer(menu);
                                if (settings.auto_save && menu.active_slot >= 0) {
                                    write_slot(save_dir, menu.active_slot, hero, progress, slots);
                                    progress.dirty = false;
                                }
                            } else {
                                progress.finished = true;
                                menu.gameover_sel = 0;
                                menu.cmd_mode = false;
                                menu.cmd_buf.clear();
                                if (settings.auto_save && menu.active_slot >= 0) {
                                    write_slot(save_dir, menu.active_slot, hero, progress, slots);
                                    progress.dirty = false;
                                }
                            }
                        } else if (hero.arrived) {
                            char msg[64]{};
                            SDL_snprintf(msg, sizeof(msg), "SEALED - %d MARKS REMAIN",
                                         (kTaskCount - 1) - progress.cleared());
                            menu.cmd_msg = msg;
                            menu.cmd_msg_t = 2.0f;
                            menu.cmd_msg_warn = true;
                        }
                    } else {
                        progress.complete(mark);
                    }
                    if (settings.auto_save && menu.active_slot >= 0 && progress.lives > 0 &&
                        (progress.cleared() != prev_cleared || progress.coins != prev_coins)) {
                        write_slot(save_dir, menu.active_slot, hero, progress, slots);
                        progress.dirty = false;
                    }
                }
                if (progress.clear_flash > 0.0f) {
                    progress.clear_flash = std::max(0.0f, progress.clear_flash - dt);
                }
            }
            accumulator -= kFixedStepSeconds;
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        if (g_panel && menu.screen == Screen::Playing) {
            draw_panel(floor, hero, progress, parser, video_driver, frame_ms);
        }
        ImGui::Render();

        SDL_SetRenderLogicalPresentation(renderer, kLogicalWidth, kLogicalHeight,
                                         SDL_LOGICAL_PRESENTATION_LETTERBOX);
        SDL_SetRenderDrawColor(renderer, 7, 10, 14, 255);
        SDL_RenderClear(renderer);

        const bool draw_world =
            menu.screen == Screen::Playing || menu.screen == Screen::Pause ||
            (menu.screen == Screen::Settings && menu.settings_return == Screen::Pause);
        if (draw_world) {
            const float oy = -cam_y;
            lighting.build(floor, hero, cam_x, cam_y, clock);
            collect_sprites(atlas, floor, hero, thralls, progress, lighting, cam_x, oy, clock,
                            sprites);
            draw_floor_pass(renderer, atlas, floor, progress, lighting, cam_x, oy, clock);
            draw_decal_pass(renderer, atlas, floor, lighting, cam_x, oy);
            draw_overlay_pass(renderer, atlas, floor, hero, cam_x, oy, clock);
            draw_sprites(renderer, sprites);
            draw_coin_bursts(renderer, atlas, bursts, cam_x, oy);
            draw_lights(renderer, atlas, floor, hero, progress, cam_x, oy, clock);
            draw_vignette(renderer);
            draw_status_hud(renderer, atlas, progress);
            draw_ui(renderer, atlas, floor, hero, progress, parser, menu.cmd_mode, menu.cmd_buf,
                    menu.cmd_msg, menu.cmd_msg_t, menu.cmd_msg_warn, clock);
            if (menu.screen == Screen::Playing) {
                draw_floor_card(renderer, atlas, progress.floor_num, menu.floor_card_t);
                draw_hjkl_guide(renderer, atlas, progress, menu, clock);
                draw_sever_guide(renderer, atlas, progress, parser, menu, clock);
                draw_inscription_plaque(renderer, atlas, floor, hero, progress, menu);
                draw_damage_and_gameover(renderer, atlas, progress, menu, mouse_x, mouse_y);
            }
        }

        if (menu.screen == Screen::Splash) {
            draw_splash_screen(renderer, atlas, menu.splash_t, menu.splash_exiting,
                               menu.splash_exit_t, clock);
        } else if (menu.screen == Screen::Title) {
            draw_title_screen(renderer, atlas, menu, slots, clock);
        } else if (menu.screen == Screen::SaveSlots) {
            draw_slots_screen(renderer, atlas, menu, slots, mouse_x, mouse_y, clock);
        } else if (menu.screen == Screen::Intro) {
            draw_intro_screen(renderer, atlas, menu, clock);
        } else if (menu.screen == Screen::Dealer) {
            draw_dealer_screen(renderer, atlas, progress, menu, mouse_x, mouse_y, clock);
        } else if (menu.screen == Screen::Settings) {
            if (menu.settings_return != Screen::Pause) {
                draw_title_backdrop(renderer, atlas, clock);
            }
            draw_settings_screen(renderer, atlas, menu, settings);
        } else if (menu.screen == Screen::Pause) {
            draw_pause_screen(renderer, atlas, progress.floor_num, menu, clock);
        }

        SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
        FrameMark;
    }

    if (custom_cursor != nullptr) {
        SDL_DestroyCursor(custom_cursor);
    }
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    audio.destroy();
    atlas.destroy();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
