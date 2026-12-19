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
#include <string_view>

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;
constexpr int kLogicalWidth = 640;
constexpr int kLogicalHeight = 360;
constexpr double kFixedStepSeconds = 1.0 / 60.0;
constexpr double kMaxFrameDeltaSeconds = 0.25;
constexpr double kBudgetMs = 8.0;
constexpr std::size_t kHistorySize = 120;

constexpr int kMaxCols = 32;
constexpr int kMaxRows = 32;
constexpr float kTileWidth = 32.0f;
constexpr float kTileHeight = 26.0f;
constexpr float kWallHeight = 13.0f;
constexpr float kEnemyCell = 16.0f;
constexpr float kEnemyDraw = 24.0f;
constexpr float kHeroCellW = 16.0f;
constexpr float kHeroCellH = 20.0f;
constexpr float kHeroDrawW = 19.0f;
constexpr float kHeroDrawH = 24.0f;
constexpr float kMoveDuration = 0.12f;
constexpr float kIdleFps = 6.0f;
constexpr float kWalkFps = 18.0f;
constexpr float kSlowMoScale = 0.2f;

constexpr int kDirW = 0;
constexpr int kDirN = 2;
constexpr int kDirE = 4;
constexpr int kDirS = 6;

enum class TileKind : std::uint8_t { Floor, Wall, Pillar, Inscription };

struct Room {
    int cols = 0;
    int rows = 0;
    int spawn_x = 1;
    int spawn_y = 1;
    std::array<TileKind, static_cast<std::size_t>(kMaxCols) * kMaxRows> tiles{};

    TileKind at(int x, int y) const {
        if (x < 0 || x >= cols || y < 0 || y >= rows) {
            return TileKind::Wall;
        }
        return tiles[static_cast<std::size_t>(y) * static_cast<std::size_t>(cols) +
                     static_cast<std::size_t>(x)];
    }

    bool is_walkable(int x, int y) const {
        const TileKind kind = at(x, y);
        return kind == TileKind::Floor || kind == TileKind::Inscription;
    }
};

constexpr std::array<std::string_view, 11> kFirstRoomMap = {
    {"################", "#..............#", "#..O........O..#", "#..............#",
     "#......I.......#", "#..............#", "#..O........O..#", "#......@.......#",
     "#..............#", "#..............#", "################"}};

template <std::size_t N> Room load_room_from_ascii(const std::array<std::string_view, N>& layout) {
    Room room{};
    room.rows = static_cast<int>(N);
    room.cols = layout.empty() ? 0 : static_cast<int>(layout[0].size());
    for (int y = 0; y < room.rows; ++y) {
        const std::string_view row = layout[static_cast<std::size_t>(y)];
        for (int x = 0; x < room.cols; ++x) {
            const char ch = row[static_cast<std::size_t>(x)];
            TileKind kind = TileKind::Floor;
            if (ch == '#') {
                kind = TileKind::Wall;
            } else if (ch == 'O') {
                kind = TileKind::Pillar;
            } else if (ch == 'I') {
                kind = TileKind::Inscription;
            } else if (ch == '@') {
                room.spawn_x = x;
                room.spawn_y = y;
            }
            room.tiles[static_cast<std::size_t>(y) * static_cast<std::size_t>(room.cols) +
                       static_cast<std::size_t>(x)] = kind;
        }
    }
    return room;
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
    case SDL_SCANCODE_0:
        return vim::Key::Digit0;
    case SDL_SCANCODE_1:
        return vim::Key::Digit1;
    case SDL_SCANCODE_2:
        return vim::Key::Digit2;
    case SDL_SCANCODE_3:
        return vim::Key::Digit3;
    case SDL_SCANCODE_4:
        return vim::Key::Digit4;
    case SDL_SCANCODE_5:
        return vim::Key::Digit5;
    case SDL_SCANCODE_6:
        return vim::Key::Digit6;
    case SDL_SCANCODE_7:
        return vim::Key::Digit7;
    case SDL_SCANCODE_8:
        return vim::Key::Digit8;
    case SDL_SCANCODE_9:
        return vim::Key::Digit9;
    default:
        return vim::Key::None;
    }
}

struct FrameTelemetry {
    std::array<float, kHistorySize> work_ms_history{};
    std::size_t cursor = 0;
    double last_frame_ms = 0.0;
    double last_work_ms = 0.0;
    std::uint64_t ticks = 0;

    void record(double frame_ms, double work_ms) {
        last_frame_ms = frame_ms;
        last_work_ms = work_ms;
        work_ms_history[cursor] = static_cast<float>(work_ms);
        cursor = (cursor + 1) % kHistorySize;
    }
};

struct PatrolEnemy {
    float x = 3.0f;
    int y = 3;
    float min_x = 2.0f;
    float max_x = 13.0f;
    float speed = 3.2f;
    float dir = 1.0f;
    float hit_flash = 0.0f;

    void update(float dt) {
        if (hit_flash > 0.0f) {
            hit_flash = std::max(0.0f, hit_flash - dt);
        }
        x += dir * speed * dt;
        if (x >= max_x) {
            x = max_x;
            dir = -1.0f;
        } else if (x <= min_x) {
            x = min_x;
            dir = 1.0f;
        }
    }

    int tile_x() const { return static_cast<int>(std::lround(x)); }
};

struct Hero {
    int tile_x = 1;
    int tile_y = 1;
    int start_x = 1;
    int start_y = 1;
    int facing_row = kDirS;
    bool moving = false;
    float move_t = 0.0f;
    float anim_time = 0.0f;
    int queued_steps = 0;
    int queued_dx = 0;
    int queued_dy = 0;
    float strike_flash = 0.0f;
    int strike_x = 0;
    int strike_y = 0;

    void spawn(int x, int y) {
        tile_x = x;
        tile_y = y;
        start_x = x;
        start_y = y;
    }

    bool start_one_step(int dx, int dy, const Room& room) {
        const int next_x = tile_x + dx;
        const int next_y = tile_y + dy;
        if (!room.is_walkable(next_x, next_y)) {
            queued_steps = 0;
            return false;
        }
        start_x = tile_x;
        start_y = tile_y;
        tile_x = next_x;
        tile_y = next_y;
        moving = true;
        move_t = 0.0f;
        return true;
    }

    void execute(const vim::Command& cmd, const Room& room, PatrolEnemy& enemy) {
        int dx = 0;
        int dy = 0;
        switch (cmd.motion) {
        case vim::Motion::Left:
            dx = -1;
            facing_row = kDirW;
            break;
        case vim::Motion::Down:
            dy = 1;
            facing_row = kDirS;
            break;
        case vim::Motion::Up:
            dy = -1;
            facing_row = kDirN;
            break;
        case vim::Motion::Right:
            dx = 1;
            facing_row = kDirE;
            break;
        case vim::Motion::None:
            return;
        }

        if (cmd.op == vim::Operator::Delete) {
            for (int i = 1; i <= cmd.count; ++i) {
                const int tx = tile_x + dx * i;
                const int ty = tile_y + dy * i;
                if (!room.is_walkable(tx, ty)) {
                    break;
                }
                strike_x = tx;
                strike_y = ty;
                strike_flash = 0.22f;
                if (enemy.y == ty && enemy.tile_x() == tx) {
                    enemy.hit_flash = 0.45f;
                    enemy.x = enemy.min_x;
                    enemy.dir = 1.0f;
                }
            }
            return;
        }

        queued_dx = dx;
        queued_dy = dy;
        queued_steps = cmd.count;
        if (!moving && queued_steps > 0) {
            if (start_one_step(queued_dx, queued_dy, room)) {
                --queued_steps;
            }
        }
    }

    void update(float dt, const Room& room) {
        anim_time += dt;
        if (strike_flash > 0.0f) {
            strike_flash = std::max(0.0f, strike_flash - dt);
        }
        if (!moving) {
            return;
        }
        move_t += dt / kMoveDuration;
        if (move_t >= 1.0f) {
            move_t = 1.0f;
            moving = false;
            start_x = tile_x;
            start_y = tile_y;
            if (queued_steps > 0) {
                if (start_one_step(queued_dx, queued_dy, room)) {
                    --queued_steps;
                }
            }
        }
    }

    float render_x() const {
        if (!moving) {
            return static_cast<float>(tile_x);
        }
        return static_cast<float>(start_x) + static_cast<float>(tile_x - start_x) * move_t;
    }

    float render_y() const {
        if (!moving) {
            return static_cast<float>(tile_y);
        }
        return static_cast<float>(start_y) + static_cast<float>(tile_y - start_y) * move_t;
    }

    int frame_col() const {
        if (strike_flash > 0.0f) {
            return 12 + (static_cast<int>(anim_time * 18.0f) % 4);
        }
        if (moving) {
            return 4 + (static_cast<int>(anim_time * kWalkFps) % 8);
        }
        return static_cast<int>(anim_time * kIdleFps) % 4;
    }
};

bool g_greyscale = false;

struct Rgb {
    int r;
    int g;
    int b;
};

constexpr Rgb kVoid{8, 20, 30};
constexpr Rgb kFloor{15, 42, 63};
constexpr Rgb kFloorAlt{18, 48, 71};
constexpr Rgb kSeam{8, 20, 30};
constexpr Rgb kWallTop{32, 57, 79};
constexpr Rgb kWallFace{10, 26, 40};
constexpr Rgb kPillarBody{78, 73, 95};
constexpr Rgb kPillarCap{129, 98, 113};
constexpr Rgb kScript{246, 214, 189};
constexpr Rgb kEmber{153, 117, 119};

constexpr float kVignetteStrength = 0.55f;

float tile_light(const Room& room, int x, int y) {
    const float cx = static_cast<float>(room.cols - 1) * 0.5f;
    const float cy = static_cast<float>(room.rows - 1) * 0.5f;
    const float dx = (static_cast<float>(x) - cx) / (cx + 1.0f);
    const float dy = (static_cast<float>(y) - cy) / (cy + 1.0f);
    const float d = std::min(1.0f, std::sqrt(dx * dx + dy * dy));
    return 1.0f - kVignetteStrength * d * d;
}

void set_draw_color(SDL_Renderer* renderer, int r, int g, int b, int a) {
    if (g_greyscale) {
        const int v = (r * 54 + g * 183 + b * 19) >> 8;
        r = v;
        g = v;
        b = v;
    }
    SDL_SetRenderDrawColor(renderer, static_cast<Uint8>(r), static_cast<Uint8>(g),
                           static_cast<Uint8>(b), static_cast<Uint8>(a));
}

void set_shaded(SDL_Renderer* renderer, Rgb c, float light) {
    set_draw_color(renderer, static_cast<int>(static_cast<float>(c.r) * light),
                   static_cast<int>(static_cast<float>(c.g) * light),
                   static_cast<int>(static_cast<float>(c.b) * light), 255);
}

void draw_floor_layer(SDL_Renderer* renderer, const Room& room, const Hero& hero, float origin_x,
                      float origin_y) {
    for (int y = 0; y < room.rows; ++y) {
        for (int x = 0; x < room.cols; ++x) {
            const TileKind kind = room.at(x, y);
            const SDL_FRect tile{origin_x + static_cast<float>(x) * kTileWidth,
                                 origin_y + static_cast<float>(y) * kTileHeight, kTileWidth,
                                 kTileHeight};

            const float light = tile_light(room, x, y);

            if (kind == TileKind::Wall) {
                const SDL_FRect top{tile.x, tile.y - kWallHeight, tile.w, tile.h};
                const SDL_FRect face{tile.x, tile.y + tile.h - kWallHeight, tile.w, kWallHeight};
                set_shaded(renderer, kWallTop, light);
                SDL_RenderFillRect(renderer, &top);
                set_shaded(renderer, kWallFace, light);
                SDL_RenderFillRect(renderer, &face);
                continue;
            }

            set_shaded(renderer, ((x + y) % 2) == 0 ? kFloor : kFloorAlt, light);
            SDL_RenderFillRect(renderer, &tile);

            set_shaded(renderer, kSeam, light);
            const SDL_FRect seam_v{tile.x, tile.y, 1.0f, tile.h};
            const SDL_FRect seam_h{tile.x, tile.y, tile.w, 1.0f};
            SDL_RenderFillRect(renderer, &seam_v);
            SDL_RenderFillRect(renderer, &seam_h);

            if (kind == TileKind::Inscription) {
                const SDL_FRect glow{tile.x + 3.0f, tile.y + 3.0f, tile.w - 6.0f, tile.h - 6.0f};
                const SDL_FRect rune{tile.x + 10.0f, tile.y + 8.0f, tile.w - 20.0f, tile.h - 16.0f};
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                set_draw_color(renderer, kScript.r, kScript.g, kScript.b, 36);
                SDL_RenderFillRect(renderer, &glow);
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
                set_draw_color(renderer, kScript.r, kScript.g, kScript.b, 255);
                SDL_RenderFillRect(renderer, &rune);
            }

            if (hero.strike_flash > 0.0f && x == hero.strike_x && y == hero.strike_y) {
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                set_draw_color(renderer, kEmber.r, kEmber.g, kEmber.b, 190);
                SDL_RenderFillRect(renderer, &tile);
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            }

            if (x == hero.tile_x && y == hero.tile_y) {
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                set_draw_color(renderer, kScript.r, kScript.g, kScript.b, 28);
                SDL_RenderFillRect(renderer, &tile);
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            }
        }
    }
}

void draw_pillar(SDL_Renderer* renderer, const Room& room, int x, int y, float origin_x,
                 float origin_y) {
    const float light = tile_light(room, x, y);
    const float tx = origin_x + static_cast<float>(x) * kTileWidth;
    const float ty = origin_y + static_cast<float>(y) * kTileHeight;
    const SDL_FRect shadow{tx + 3.0f, ty + 8.0f, kTileWidth - 6.0f, kTileHeight - 10.0f};
    const SDL_FRect body{tx + 6.0f, ty - 11.0f, kTileWidth - 12.0f, kTileHeight + 6.0f};
    const SDL_FRect lit{tx + 6.0f, ty - 11.0f, 4.0f, kTileHeight + 6.0f};
    const SDL_FRect cap{tx + 5.0f, ty - 15.0f, kTileWidth - 10.0f, 5.0f};

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    set_draw_color(renderer, kVoid.r, kVoid.g, kVoid.b, 170);
    SDL_RenderFillRect(renderer, &shadow);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    set_shaded(renderer, kPillarBody, light);
    SDL_RenderFillRect(renderer, &body);
    set_shaded(renderer, kPillarCap, light);
    SDL_RenderFillRect(renderer, &lit);
    SDL_RenderFillRect(renderer, &cap);
}

void draw_enemy(SDL_Renderer* renderer, SDL_Texture* enemy_texture, const PatrolEnemy& enemy,
                float origin_x, float origin_y) {
    const float ex = origin_x + enemy.x * kTileWidth;
    const float ey = origin_y + static_cast<float>(enemy.y) * kTileHeight;
    const SDL_FRect shadow{ex + 5.0f, ey + 11.0f, kTileWidth - 10.0f, kTileHeight - 15.0f};
    const float cx = ex + kTileWidth * 0.5f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    set_draw_color(renderer, kVoid.r, kVoid.g, kVoid.b, 170);
    SDL_RenderFillRect(renderer, &shadow);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    const SDL_FRect src{0.0f, 0.0f, kEnemyCell, kEnemyCell};
    const SDL_FRect dst{cx - kEnemyDraw * 0.5f, ey + 16.0f - kEnemyDraw, kEnemyDraw, kEnemyDraw};
    if (enemy.hit_flash > 0.0f) {
        SDL_SetTextureColorMod(enemy_texture, 255, 150, 120);
    } else {
        SDL_SetTextureColorMod(enemy_texture, 255, 255, 255);
    }
    SDL_RenderTexture(renderer, enemy_texture, &src, &dst);
}

void draw_entities_sorted(SDL_Renderer* renderer, SDL_Texture* hero_texture,
                          SDL_Texture* enemy_texture, const Room& room, const Hero& hero,
                          const PatrolEnemy& enemy, float origin_x, float origin_y) {
    const int hero_sort_row = static_cast<int>(std::lround(hero.render_y()));
    bool hero_drawn = false;

    for (int y = 0; y < room.rows; ++y) {
        for (int x = 0; x < room.cols; ++x) {
            if (room.at(x, y) == TileKind::Pillar) {
                draw_pillar(renderer, room, x, y, origin_x, origin_y);
            }
        }
        if (y == enemy.y) {
            draw_enemy(renderer, enemy_texture, enemy, origin_x, origin_y);
        }
        if (!hero_drawn && y == hero_sort_row) {
            const float hero_cx = origin_x + (hero.render_x() + 0.5f) * kTileWidth;
            const float hero_cy = origin_y + (hero.render_y() + 0.5f) * kTileHeight;
            const SDL_FRect shadow{hero_cx - 10.0f, hero_cy + 2.0f, 20.0f, 7.0f};
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            set_draw_color(renderer, kVoid.r, kVoid.g, kVoid.b, 170);
            SDL_RenderFillRect(renderer, &shadow);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

            const SDL_FRect src_rect{0.0f, 0.0f, kHeroCellW, kHeroCellH};
            const SDL_FRect dst_rect{hero_cx - kHeroDrawW * 0.5f, hero_cy + 6.0f - kHeroDrawH,
                                     kHeroDrawW, kHeroDrawH};
            SDL_RenderTexture(renderer, hero_texture, &src_rect, &dst_rect);
            hero_drawn = true;
        }
    }
}

void draw_telemetry_panel(const FrameTelemetry& telemetry, const Room& room, const Hero& hero,
                          const vim::Parser& parser, float time_scale, const char* video_driver) {
    ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360.0f, 0.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Telemetry")) {
        const double fps = telemetry.last_frame_ms > 0.0 ? 1000.0 / telemetry.last_frame_ms : 0.0;
        const double headroom_ms = 16.6667 - telemetry.last_work_ms;
        ImGui::Text("Video driver: %s", video_driver ? video_driver : "unknown");
        ImGui::Text("Frame: %.2f ms (%.1f fps)", telemetry.last_frame_ms, fps);
        ImGui::Text("CPU work: %.2f ms / %.1f ms budget", telemetry.last_work_ms, kBudgetMs);
        ImGui::Text("Headroom: %.2f ms  |  Time: %.0f%%", headroom_ms, time_scale * 100.0f);
        ImGui::Text("Tile: (%d, %d)  |  3l, 4j, dl, Esc", hero.tile_x, hero.tile_y);
        ImGui::Text("Logical: %dx%d  |  F1 greyscale: %s", kLogicalWidth, kLogicalHeight,
                    g_greyscale ? "ON" : "off");

        char pending_buf[32]{};
        parser.format_pending(pending_buf, sizeof(pending_buf));
        if (parser.has_pending()) {
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "NORMAL  |  pending: %s  (SLOW-MO)",
                               pending_buf);
        } else {
            ImGui::Text("NORMAL  |  pending: -");
        }

        if (room.at(hero.tile_x, hero.tile_y) == TileKind::Inscription) {
            ImGui::TextColored(ImVec4(0.55f, 0.82f, 1.0f, 1.0f),
                               "Inscription: [The First Script glimmers]");
        }

        ImGui::PlotLines("##work_ms", telemetry.work_ms_history.data(),
                         static_cast<int>(kHistorySize), static_cast<int>(telemetry.cursor),
                         "CPU work (ms)", 0.0f, 16.67f, ImVec2(0.0f, 60.0f));
    }
    ImGui::End();
}

} // namespace

int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Unwritten", kWindowWidth, kWindowHeight, SDL_WINDOW_RESIZABLE,
                                     &window, &renderer)) {
        std::fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_SetRenderVSync(renderer, 1);
    SDL_SetDefaultTextureScaleMode(renderer, SDL_SCALEMODE_NEAREST);

    SDL_Surface* hero_surface = SDL_LoadPNG("assets/art/placeholder/PLACEHOLDER_hero_nameless.png");
    if (!hero_surface) {
        std::fprintf(stderr, "SDL_LoadPNG failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* hero_texture = SDL_CreateTextureFromSurface(renderer, hero_surface);
    SDL_DestroySurface(hero_surface);

    SDL_Surface* enemy_surface = SDL_LoadPNG("assets/art/placeholder/PLACEHOLDER_enemy_wraith.png");
    SDL_Texture* enemy_texture =
        enemy_surface ? SDL_CreateTextureFromSurface(renderer, enemy_surface) : nullptr;
    if (enemy_surface) {
        SDL_DestroySurface(enemy_surface);
    }
    if (!enemy_texture) {
        std::fprintf(stderr, "enemy placeholder failed to load: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    if (!hero_texture) {
        std::fprintf(stderr, "SDL_CreateTextureFromSurface failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    const Room room = load_room_from_ascii(kFirstRoomMap);
    Hero hero{};
    hero.spawn(room.spawn_x, room.spawn_y);
    PatrolEnemy enemy{};
    vim::Parser parser(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);

    const char* video_driver = SDL_GetCurrentVideoDriver();
    const double perf_freq = static_cast<double>(SDL_GetPerformanceFrequency());
    std::uint64_t prev_counter = SDL_GetPerformanceCounter();
    double accumulator = 0.0;
    FrameTelemetry telemetry{};
    bool running = true;

    while (running) {
        const std::uint64_t frame_start = SDL_GetPerformanceCounter();
        const double raw_dt = static_cast<double>(frame_start - prev_counter) / perf_freq;
        prev_counter = frame_start;
        const double clamped_dt = std::min(raw_dt, kMaxFrameDeltaSeconds);
        accumulator += clamped_dt;

        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
                if (event.key.scancode == SDL_SCANCODE_F1) {
                    g_greyscale = !g_greyscale;
                    continue;
                }
                const vim::Key key = scancode_to_vim_key(event.key.scancode);
                const vim::FeedResult res = parser.feed(key);
                if (res.command.valid()) {
                    hero.execute(res.command, room, enemy);
                } else if (key == vim::Key::Escape && !res.cancelled_pending) {
                    running = false;
                }
            }
        }

        const float time_scale = parser.has_pending() ? kSlowMoScale : 1.0f;
        while (accumulator >= kFixedStepSeconds) {
            const float world_dt = static_cast<float>(kFixedStepSeconds) * time_scale;
            hero.update(static_cast<float>(kFixedStepSeconds), room);
            enemy.update(world_dt);
            ++telemetry.ticks;
            accumulator -= kFixedStepSeconds;
        }

        const float room_w = static_cast<float>(room.cols) * kTileWidth;
        const float room_h = static_cast<float>(room.rows) * kTileHeight;
        const float origin_x = (static_cast<float>(kLogicalWidth) - room_w) * 0.5f;
        const float origin_y =
            (static_cast<float>(kLogicalHeight) - room_h) * 0.5f + kWallHeight * 0.5f;

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        draw_telemetry_panel(telemetry, room, hero, parser, time_scale, video_driver);

        ImGui::Render();
        SDL_SetRenderLogicalPresentation(renderer, kLogicalWidth, kLogicalHeight,
                                         SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
        set_draw_color(renderer, kVoid.r, kVoid.g, kVoid.b, 255);
        SDL_RenderClear(renderer);

        draw_floor_layer(renderer, room, hero, origin_x, origin_y);
        draw_entities_sorted(renderer, hero_texture, enemy_texture, room, hero, enemy, origin_x,
                             origin_y);

        SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);

        const std::uint64_t work_end = SDL_GetPerformanceCounter();
        const double work_ms = static_cast<double>(work_end - frame_start) * 1000.0 / perf_freq;
        telemetry.record(raw_dt * 1000.0, work_ms);

        SDL_RenderPresent(renderer);
        FrameMark;
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyTexture(enemy_texture);
    SDL_DestroyTexture(hero_texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
