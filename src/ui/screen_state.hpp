#pragma once

#include <cstdint>
#include <string>

namespace uw {

constexpr int kIntroSlideCount = 4;
constexpr int kSettingsTabCount = 4;
constexpr float kSplashFadeIn = 0.80f;
constexpr float kSplashFadeOut = 0.42f;
constexpr float kSplashInputGrace = 0.35f;
constexpr float kIntroFadeIn = 0.78f;
constexpr float kIntroFadeOut = 0.48f;
constexpr float kIntroTextDelay = 0.55f;
constexpr float kIntroWordStep = 0.21f;
constexpr float kIntroLinePause = 0.42f;
constexpr float kFloorCardDuration = 2.4f;

enum class Screen : std::uint8_t { Splash, Title, SaveSlots, Intro, Settings, Playing, Pause };

struct MenuState {
    Screen screen = Screen::Splash;
    Screen settings_return = Screen::Title;
    float splash_t = 0.0f;
    float splash_exit_t = 0.0f;
    float intro_t = 0.0f;
    float intro_exit_t = 0.0f;
    float floor_card_t = 0.0f;
    float wrong_key_flash = 0.0f;
    float step_learned_t = 0.0f;
    float cmd_msg_t = 0.0f;
    int intro_slide = 0;
    int title_sel = 0;
    int slot_sel = 0;
    int settings_tab = 0;
    int settings_sel = 0;
    int pause_sel = 0;
    int gameover_sel = 0;
    int active_slot = -1;
    bool splash_exiting = false;
    bool intro_exiting = false;
    bool confirm_delete = false;
    bool cmd_mode = false;
    bool cmd_msg_warn = false;
    std::string cmd_buf;
    std::string cmd_msg;
};

} // namespace uw
