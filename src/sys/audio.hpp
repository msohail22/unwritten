#pragma once

#include "sys/assets.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <string>

namespace uw {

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
        const float master = std::clamp(static_cast<float>(master_pct) / 100.0f, 0.0f, 1.0f);
        const float sfx = std::clamp(static_cast<float>(sfx_pct) / 100.0f, 0.0f, 1.0f);
        sfx_gain = master * sfx * 0.85f;
    }

    static bool load_clip(const char* rel, SoundClip& out) {
        const std::string resolved = asset_path(rel);
        if (SDL_LoadWAV(resolved.c_str(), &out.spec, &out.data, &out.len)) {
            return true;
        }
        std::fprintf(stderr, "SDL_LoadWAV failed for %sfx: %sfx\n", resolved.c_str(),
                     SDL_GetError());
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
        for (std::size_t clip = 0; clip < kWaterStepPaths.size(); ++clip) {
            if (load_clip(kWaterStepPaths[clip], water_steps[clip])) {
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
        for (SDL_AudioStream*& voice : voices) {
            voice = SDL_CreateAudioStream(&spec, nullptr);
            if (voice != nullptr) {
                SDL_BindAudioStream(device, voice);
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
        for (SDL_AudioStream*& voice : voices) {
            if (voice != nullptr) {
                SDL_DestroyAudioStream(voice);
                voice = nullptr;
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

} // namespace uw
