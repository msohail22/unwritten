#pragma once

#include "vim_parser.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace uw {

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
constexpr float kHeroWalkCellW = 80.0f;
constexpr float kHeroRunCellW = 96.0f;
constexpr float kHeroCellH = 96.0f;
constexpr float kHeroAttackCellW = 160.0f;
constexpr float kHeroAttackCellH = 144.0f;
constexpr float kHeroAttackFootX = 80.0f;
constexpr float kHeroAttackFootY = 122.0f;
constexpr float kHeroAttackFrameDur = 0.085f;
constexpr float kHeroDeathCellW = 144.0f;
constexpr float kHeroDeathCellH = 144.0f;
constexpr float kHeroDeathFootX = 72.0f;
constexpr float kHeroDeathFootY = 128.0f;
constexpr int kHeroDeathFrames = 8;
constexpr std::array<float, kHeroDeathFrames> kHeroDeathFrameTimes = {0.00f, 0.16f, 0.32f, 0.50f,
                                                                      0.82f, 1.12f, 1.32f, 1.48f};
constexpr float kHeroPitCellW = 96.0f;
constexpr float kHeroPitCellH = 112.0f;
constexpr float kHeroPitFootX = 48.0f;
constexpr float kHeroPitFootY = 96.0f;
constexpr int kHeroPitFrames = 4;
constexpr float kHeroDeathHitstop = 0.16f;
constexpr float kHeroDeathInvertStart = 0.017f;
constexpr float kHeroDeathInvertEnd = 0.067f;
constexpr float kHeroDeathKbSpeed = 3.2f;
constexpr float kHeroDeathKbDrag = 9.5f;
constexpr float kHeroDeathVeilStart = 2.20f;
constexpr float kHeroDeathVeilDur = 0.50f;
constexpr float kHeroDeathModalDelay = 2.40f;
constexpr float kHeroDeathModalFade = 0.50f;
constexpr float kHeroDeathInputReady = 2.80f;
constexpr float kHeroDeathPitSlipDur = 0.16f;
constexpr float kHeroDeathPitPlungeDur = 0.82f;
constexpr float kHeroDeathPitLethalPlungeDur = 0.86f;
constexpr float kHeroDeathPitRespawnDur = 1.16f;
constexpr float kHeroDeathPitVeilStart = 1.55f;
constexpr float kHeroDeathPitModalDelay = 1.75f;
constexpr float kHeroDeathPitInputReady = 2.15f;
constexpr float kHeroRespawnFadeDur = 0.30f;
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
constexpr float kEnemyBlockRadius = 0.78f;
constexpr float kEnemyStepMidRadius = 0.52f;
constexpr float kThrallHeroMinDist = 0.82f;
constexpr float kThrallPatrolSpeed = 1.55f;
constexpr float kThrallChaseSpeed = 2.55f;
constexpr float kThrallWalkAnimFps = 7.5f;
constexpr float kThrallAttackFrameDur = 0.12f;
constexpr float kThrallAttackCooldown = 0.75f;
constexpr float kThrallDeathFrameDur = 0.12f;
constexpr float kThrallAshHold = 4.0f;
constexpr float kThrallAshFade = 1.0f;
constexpr std::uint32_t kAbilityBase = vim::kAbilityMove | vim::kAbilityDelete;
constexpr float kHeroFootAnchor = 0.72f;
constexpr float kWalkAnimFps = 8.5f;
constexpr float kRunAnimFps = 10.5f;
constexpr float kWaterAnimFps = 6.5f;
constexpr float kPassageArchW = 128.0f;
constexpr float kPassageArchH = 90.0f;
constexpr float kGlyphSize = 20.0f;
constexpr float kGlyphStep = 17.0f;
constexpr int kHeroFrames = 4;
constexpr int kHeroRunFrames = 6;
constexpr float kMoveDuration = 0.165f;
constexpr float kRunMoveDuration = 0.145f;
constexpr float kMoveGraceDuration = 0.09f;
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
constexpr int kSkullMaxKills = 3;
constexpr float kSkullCellW = 88.0f;
constexpr float kSkullCellH = 143.0f;
constexpr int kSkullFrames = 5;
constexpr float kSkullGainPopDuration = 0.22f;
constexpr float kSkullWispMoteDuration = 0.14f;
constexpr float kSkullWispFlightDuration = 0.56f;
constexpr float kSkullBurstDuration = 0.20f;
constexpr float kSkullSurgeDuration = 0.24f;
constexpr float kSkullRepairDelay = 0.14f;
constexpr float kSkullRepairDuration = 0.26f;
constexpr float kSealCrackDuration = 0.15f;
constexpr float kSealCrackLethalDuration = 0.35f;
constexpr int kCoinSpinFrames = 8;
constexpr int kCoinPickupFrames = 5;
constexpr float kCoinPickupDuration = 0.40f;
constexpr float kCoinGlintDuration = 0.18f;
constexpr std::string_view kMarks = "@23456789abcd";

constexpr std::string_view kGlyphs =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?.,:;-_+=/\\[]()";

constexpr std::array<const char*, kTaskCount> kTaskNames = {
    "Wake",       "Leave the water",    "Read the plaque", "The alcove",
    "The pocket", "The middle chamber", "The lamp behind", "The ledge",
    "The climb",  "The long corridor",  "The plate",       "The run",
    "The exit"};

} // namespace uw
