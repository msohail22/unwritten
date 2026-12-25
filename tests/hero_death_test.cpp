#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/hero_death.hpp"

#include <cassert>

static uw::Floor make_arena() {
    uw::Floor floor_grid{};
    const bool parsed = uw::parse_floor("#########\n"
                                        "#..@..^.#\n"
                                        "#.......#\n"
                                        "#########\n",
                                        floor_grid);
    assert(parsed);
    return floor_grid;
}

int main() {
    const uw::Floor floor = make_arena();
    uw::Hero hero{};

    hero.spawn(floor);
    hero.start_death(uw::HeroDeathKind::Combat, true, 1.0f, 0.0f);
    assert(!hero.death_flip_x);
    assert(uw::hero_death_frame(hero) == 0);
    hero.update(0.15f, floor, false);
    assert(uw::hero_death_frame(hero) == 0);
    assert(hero.death_off_x == 0.0f);
    hero.update(0.02f, floor, false);
    assert(uw::hero_death_frame(hero) == 1);
    assert(hero.death_off_x > 0.0f);

    for (int step = 0; step < 60; ++step) {
        hero.update(1.0f / 60.0f, floor, false);
    }
    assert(hero.pos_x() < 5.5f);

    hero.spawn(floor);
    hero.start_death(uw::HeroDeathKind::Combat, true, -1.0f, 0.0f);
    assert(hero.death_flip_x);
    for (int step = 0; step < 90; ++step) {
        hero.update(1.0f / 60.0f, floor, false);
    }
    assert(hero.pos_x() > 0.5f);

    hero.spawn(floor);
    hero.start_death(uw::HeroDeathKind::Combat, true);
    hero.death_t = 0.04f;
    assert(uw::hero_death_impact_stage(hero) == 1);
    assert(uw::hero_death_world_scale(hero) == 0.0f);
    assert(uw::hero_death_enemy_scale(hero) == 0.0f);
    assert(uw::hero_death_hud_alpha(hero) == 1.0f);

    hero.death_t = 0.85f;
    assert(uw::hero_death_hud_alpha(hero) == 0.0f);
    assert(uw::hero_death_enemy_scale(hero) == 0.0f);
    assert(uw::hero_death_veil_alpha(hero) == 0.0f);

    hero.death_t = 1.90f;
    assert(uw::hero_death_frame(hero) == uw::kHeroDeathFrames - 1);
    assert(uw::hero_death_veil_alpha(hero) == 0.0f);
    assert(uw::hero_death_modal_alpha(hero) == 0.0f);
    assert(!uw::hero_death_input_ready(hero));
    assert(uw::hero_death_zoom(hero) > 1.50f && uw::hero_death_zoom(hero) <= 1.56f);

    hero.death_t = 2.79f;
    assert(!uw::hero_death_input_ready(hero));
    hero.death_t = 2.81f;
    assert(uw::hero_death_modal_alpha(hero) >= 0.80f);
    assert(uw::hero_death_input_ready(hero));

    hero.spawn(floor);
    hero.start_death(uw::HeroDeathKind::Pit, false);
    hero.death_t = 0.10f;
    assert(uw::hero_death_pit_frame(hero) == 0);
    assert(uw::hero_death_pit_blackout(hero) == 0.0f);
    hero.death_t = 0.45f;
    assert(uw::hero_death_pit_frame(hero) == 2);
    hero.death_t = 1.10f;
    assert(uw::hero_death_pit_blackout(hero) == 1.0f);

    hero.spawn(floor);
    hero.respawn_fade_t = uw::kHeroRespawnFadeDur * 0.5f;
    assert(uw::hero_death_pit_blackout(hero) > 0.45f && uw::hero_death_pit_blackout(hero) < 0.55f);

    return 0;
}
