#include "ui/panel.hpp"

#include "core/config.hpp"

#include <imgui.h>

namespace uw {

void draw_panel(const Floor& floor, const Hero& hero, const Progress& progress,
                const vim::Parser& parser, const char* video_driver, double frame_ms) {
    ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(400.0f, 0.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Floor 01 - The Waking Floor")) {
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
        for (int task = 0; task < kTaskCount; ++task) {
            const bool done = progress.done[static_cast<std::size_t>(task)];
            ImGui::TextColored(
                done ? ImVec4(0.45f, 0.55f, 0.45f, 1.0f) : ImVec4(0.85f, 0.85f, 0.85f, 1.0f),
                "%s %2d %c  %s", done ? "x" : " ", task + 1, kMarks[static_cast<std::size_t>(task)],
                kTaskNames[static_cast<std::size_t>(task)]);
        }
    }
    ImGui::End();
}

} // namespace uw
