#pragma once

#include "core/config.hpp"
#include "core/hero.hpp"

#include <algorithm>
#include <cmath>

namespace uw {

inline float death_smoothstep(float edge0, float edge1, float val) {
    if (edge1 <= edge0) {
        return val >= edge1 ? 1.0f : 0.0f;
    }
    const float frac = std::clamp((val - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return frac * frac * (3.0f - 2.0f * frac);
}

inline int hero_death_frame(const Hero& hero) {
    if (!hero.dying || hero.death_kind != HeroDeathKind::Combat) {
        return 0;
    }
    int frame = 0;
    for (int idx = 1; idx < kHeroDeathFrames; ++idx) {
        if (hero.death_t >= kHeroDeathFrameTimes[static_cast<std::size_t>(idx)]) {
            frame = idx;
        }
    }
    return frame;
}

inline int hero_death_pit_frame(const Hero& hero) {
    if (!hero.dying || hero.death_kind != HeroDeathKind::Pit) {
        return 0;
    }
    if (hero.death_t < kHeroDeathPitSlipDur) {
        return 0;
    }
    if (hero.death_t < 0.36f) {
        return 1;
    }
    if (hero.death_t < 0.60f) {
        return 2;
    }
    return 3;
}

inline int hero_death_impact_stage(const Hero& hero) {
    if (!hero.dying || hero.death_kind != HeroDeathKind::Combat) {
        return 0;
    }
    if (hero.death_t >= kHeroDeathInvertStart && hero.death_t < kHeroDeathInvertEnd) {
        return 1;
    }
    if (hero.death_t >= kHeroDeathInvertEnd && hero.death_t < kHeroDeathHitstop) {
        return 2;
    }
    return 0;
}

inline float hero_death_world_scale(const Hero& hero) {
    if (!hero.dying) {
        return 1.0f;
    }
    if (hero.death_kind == HeroDeathKind::Pit) {
        if (!hero.death_lethal) {
            return 0.20f;
        }
        return hero.death_t < 0.86f ? 0.15f : 0.10f;
    }
    if (hero.death_t < kHeroDeathHitstop) {
        return 0.0f;
    }
    if (hero.death_t < 0.50f) {
        return 0.06f;
    }
    if (hero.death_t < 0.82f) {
        return 0.08f;
    }
    if (hero.death_t < 1.48f) {
        return 0.10f;
    }
    return 0.12f;
}

inline float hero_death_enemy_scale(const Hero& hero) {
    if (!hero.dying) {
        return 1.0f;
    }
    if (hero.death_kind == HeroDeathKind::Pit) {
        if (hero.death_lethal && hero.death_t >= 0.60f) {
            return 0.0f;
        }
        return 0.15f;
    }
    if (hero.death_t < kHeroDeathHitstop || hero.death_t >= 0.42f) {
        return 0.0f;
    }
    return 0.18f;
}

inline float hero_death_eclipse(const Hero& hero) {
    if (!hero.dying) {
        return 0.0f;
    }
    if (hero.death_kind == HeroDeathKind::Pit) {
        const float peak = hero.death_lethal ? 0.76f : 0.42f;
        return peak * death_smoothstep(0.0f, hero.death_lethal ? 0.55f : 0.35f, hero.death_t);
    }
    if (hero.death_t < kHeroDeathInvertEnd) {
        return 0.94f;
    }
    if (hero.death_t < kHeroDeathHitstop) {
        return 0.86f;
    }
    if (hero.death_t < 1.48f) {
        return 0.82f;
    }
    return 0.82f - 0.04f * death_smoothstep(1.48f, 2.10f, hero.death_t);
}

inline float hero_death_zoom(const Hero& hero) {
    if (!hero.dying) {
        return 1.0f;
    }
    const float elapsed = hero.death_t;
    if (hero.death_kind == HeroDeathKind::Pit) {
        if (!hero.death_lethal) {
            return 1.0f + 0.22f * death_smoothstep(0.0f, kHeroDeathPitPlungeDur, elapsed);
        }
        const float plunge = death_smoothstep(0.0f, kHeroDeathPitLethalPlungeDur, elapsed);
        const float creep = death_smoothstep(kHeroDeathPitLethalPlungeDur, 1.55f, elapsed);
        return 1.0f + 0.38f * plunge + 0.04f * creep;
    }
    if (elapsed < kHeroDeathInvertEnd) {
        return 1.0f + 0.05f * death_smoothstep(0.0f, kHeroDeathInvertEnd, elapsed);
    }
    if (elapsed < kHeroDeathHitstop) {
        return 1.05f;
    }
    if (elapsed < 0.50f) {
        return 1.05f + 0.23f * death_smoothstep(kHeroDeathHitstop, 0.50f, elapsed);
    }
    if (elapsed < 0.82f) {
        return 1.28f + 0.14f * death_smoothstep(0.50f, 0.82f, elapsed);
    }
    if (elapsed < 1.48f) {
        return 1.42f + 0.08f * death_smoothstep(0.82f, 1.48f, elapsed);
    }
    return 1.50f + 0.05f * death_smoothstep(1.48f, kHeroDeathVeilStart, elapsed);
}

inline float hero_death_focus_blend(const Hero& hero) {
    if (!hero.dying) {
        return 0.0f;
    }
    if (hero.death_kind == HeroDeathKind::Pit) {
        return death_smoothstep(0.05f, 0.75f, hero.death_t);
    }
    return death_smoothstep(kHeroDeathHitstop, 1.45f, hero.death_t);
}

inline void hero_death_shake(const Hero& hero, float& out_x, float& out_y) {
    out_x = 0.0f;
    out_y = 0.0f;
    if (!hero.dying || hero.death_kind != HeroDeathKind::Combat) {
        return;
    }
    const float elapsed = hero.death_t;
    if (elapsed < 0.09f) {
        const float kick = 14.0f * std::exp(-elapsed * 22.0f);
        out_x += hero.death_hit_dx * kick;
        out_y += hero.death_hit_dy * kick;
    }
    if (elapsed >= kHeroDeathInvertStart && elapsed < kHeroDeathInvertEnd) {
        const float phase = std::floor(elapsed * 60.0f);
        out_x += (std::fmod(phase, 2.0f) < 0.5f ? 2.0f : -2.0f);
    }
    if (elapsed >= kHeroDeathHitstop && elapsed < 0.54f) {
        const float st = elapsed - kHeroDeathHitstop;
        const float amp = 11.5f * std::exp(-st * 5.8f);
        out_x += std::sin(st * 76.0f) * amp;
        out_y += std::cos(st * 94.0f) * amp * 0.72f;
    }
    if (elapsed >= 0.50f && elapsed < 0.78f) {
        const float st = elapsed - 0.50f;
        out_y -= 5.5f * std::exp(-st * 16.0f) * std::sin(st * 42.0f + 0.5f);
    }
    if (elapsed >= 1.12f && elapsed < 1.45f) {
        const float st = elapsed - 1.12f;
        out_y -= 7.5f * std::exp(-st * 11.0f) * std::cos(st * 24.0f);
    }
}

inline float hero_death_hud_alpha(const Hero& hero) {
    if (!hero.dying || !hero.death_lethal) {
        return 1.0f;
    }
    if (hero.death_kind == HeroDeathKind::Pit) {
        return 1.0f - death_smoothstep(0.32f, 0.78f, hero.death_t);
    }
    return 1.0f - death_smoothstep(0.35f, 0.82f, hero.death_t);
}

inline float hero_death_vignette(const Hero& hero) {
    if (!hero.dying) {
        return 0.0f;
    }
    if (hero.death_kind == HeroDeathKind::Pit) {
        const float peak = hero.death_lethal ? 0.72f : 0.35f;
        return peak * death_smoothstep(0.15f, kHeroDeathPitLethalPlungeDur, hero.death_t);
    }
    const float first = 0.45f * death_smoothstep(0.35f, 0.82f, hero.death_t);
    const float second = 0.25f * death_smoothstep(0.82f, 1.48f, hero.death_t);
    return first + second;
}

inline float hero_death_veil_alpha(const Hero& hero) {
    if (!hero.dying || !hero.death_lethal) {
        return 0.0f;
    }
    const float start =
        hero.death_kind == HeroDeathKind::Pit ? kHeroDeathPitVeilStart : kHeroDeathVeilStart;
    return death_smoothstep(start, start + kHeroDeathVeilDur, hero.death_t);
}

inline float hero_death_modal_alpha(const Hero& hero) {
    if (!hero.dying || !hero.death_lethal) {
        return 0.0f;
    }
    const float start =
        hero.death_kind == HeroDeathKind::Pit ? kHeroDeathPitModalDelay : kHeroDeathModalDelay;
    return death_smoothstep(start, start + kHeroDeathModalFade, hero.death_t);
}

inline bool hero_death_input_ready(const Hero& hero) {
    if (!hero.dying) {
        return true;
    }
    if (!hero.death_lethal) {
        return false;
    }
    const float ready =
        hero.death_kind == HeroDeathKind::Pit ? kHeroDeathPitInputReady : kHeroDeathInputReady;
    return hero.death_t >= ready;
}

inline float hero_death_lantern_scale(const Hero& hero) {
    if (!hero.dying) {
        return 1.0f;
    }
    if (hero.death_kind == HeroDeathKind::Pit) {
        return 1.0f - death_smoothstep(0.0f, 0.22f, hero.death_t);
    }
    return 0.0f;
}

inline float hero_death_strike_pool(const Hero& hero) {
    if (!hero.dying || hero.death_kind != HeroDeathKind::Combat) {
        return 0.0f;
    }
    if (hero.death_t < kHeroDeathHitstop) {
        return 1.0f;
    }
    return 1.0f - death_smoothstep(kHeroDeathHitstop, 1.35f, hero.death_t);
}

inline float hero_death_pit_blackout(const Hero& hero) {
    if (hero.dying && hero.death_kind == HeroDeathKind::Pit && !hero.death_lethal) {
        return death_smoothstep(kHeroDeathPitPlungeDur, 1.08f, hero.death_t);
    }
    if (hero.respawn_fade_t > 0.0f) {
        return std::clamp(hero.respawn_fade_t / kHeroRespawnFadeDur, 0.0f, 1.0f);
    }
    return 0.0f;
}

} // namespace uw
