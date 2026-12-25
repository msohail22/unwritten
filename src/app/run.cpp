#include "app/app.hpp"

#include "core/config.hpp"
#include "core/hero_death.hpp"

#include <tracy/Tracy.hpp>

#include <algorithm>

namespace uw {

void App::run() {
    while (running) {
        const std::uint64_t frame_start = SDL_GetPerformanceCounter();
        const double raw_dt = static_cast<double>(frame_start - prev_counter) / perf_freq;
        prev_counter = frame_start;
        frame_ms = raw_dt * 1000.0;
        const float clamped_dt = static_cast<float>(std::min(raw_dt, kMaxFrameDeltaSeconds));
        accumulator += std::min(raw_dt, kMaxFrameDeltaSeconds);
        clock += clamped_dt;
        const float w_scale = menu.screen == Screen::Playing ? hero_death_world_scale(hero) : 1.0f;
        world_clock += clamped_dt * w_scale;

        advance_timers(clamped_dt);
        handle_events();
        if (menu.screen == Screen::Playing && prev_screen != Screen::Playing) {
            snap_camera();
        }
        prev_screen = menu.screen;
        update();
        render();
        FrameMark;
    }
}

} // namespace uw
