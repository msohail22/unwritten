#include "core/floor.hpp"
#include "core/hero.hpp"
#include "core/hero_death.hpp"

#include <cassert>

static uw::Floor make_corridor() {
    uw::Floor floor_grid{};
    const bool parsed = uw::parse_floor("########\n"
                                        "#@...~~#\n"
                                        "########\n",
                                        floor_grid);
    assert(parsed);
    return floor_grid;
}

int main() {
    const uw::Floor floor = make_corridor();
    uw::Hero hero{};
    hero.spawn(floor);

    assert(!hero.animating_move());
    assert(!hero.is_running(floor));

    hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Right}, floor, false);
    assert(hero.moving);
    assert(!hero.is_running(floor));

    hero.update(uw::kMoveDuration + 0.01f, floor, false);
    assert(!hero.moving);
    assert(hero.animating_move());
    assert(!hero.is_running(floor));

    hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Right}, floor, false);
    assert(hero.moving);
    assert(hero.is_running(floor));

    hero.update(uw::kRunMoveDuration + 0.01f, floor, false);
    assert(!hero.moving);
    assert(hero.animating_move());
    hero.update(uw::kMoveGraceDuration + 0.01f, floor, false);
    assert(!hero.animating_move());
    assert(!hero.sprinting);

    hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Right}, floor, false);
    hero.update(uw::kMoveDuration + 0.01f, floor, false);
    hero.update(uw::kMoveGraceDuration + 0.01f, floor, false);

    hero.execute(vim::Command{2, vim::Operator::None, vim::Motion::Right}, floor, false);
    assert(hero.moving);
    assert(hero.sprinting);
    assert(!hero.is_running(floor));

    hero.spawn(floor);
    hero.execute(vim::Command{2, vim::Operator::None, vim::Motion::Right}, floor, false);
    assert(hero.moving);
    assert(hero.is_running(floor));

    hero.spawn(floor);
    hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Left}, floor, false);
    assert(!hero.moving);
    assert(!hero.animating_move());
    assert(!hero.sprinting);

    hero.spawn(floor);
    hero.snap_prev();
    hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Right}, floor, false);
    hero.update(uw::kMoveDuration * 0.5f, floor, false);
    hero.interp_alpha = 0.5f;
    assert(hero.render_x() > hero.prev_x && hero.render_x() < hero.pos_x());
    hero.interp_alpha = 1.0f;
    assert(hero.render_x() == hero.pos_x());

    hero.spawn(floor);
    hero.start_death(uw::HeroDeathKind::Combat, true, -1.0f, 0.0f);
    assert(hero.dying);
    assert(hero.death_flip_x);
    assert(hero.death_hitstop());
    assert(uw::hero_death_frame(hero) == 0);
    assert(uw::hero_death_modal_alpha(hero) == 0.0f);
    assert(!uw::hero_death_input_ready(hero));
    hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Right}, floor, false);
    assert(!hero.moving);
    hero.update(0.04f, floor, false);
    assert(uw::hero_death_impact_stage(hero) == 1);
    assert(uw::hero_death_world_scale(hero) == 0.0f);
    assert(uw::hero_death_enemy_scale(hero) == 0.0f);
    hero.update(0.14f, floor, false);
    assert(!hero.death_hitstop());
    assert(uw::hero_death_frame(hero) == 1);
    assert(uw::hero_death_enemy_scale(hero) > 0.0f);
    hero.update(0.40f, floor, false);
    assert(uw::hero_death_frame(hero) == 3);
    assert(uw::hero_death_enemy_scale(hero) == 0.0f);
    assert(uw::hero_death_hud_alpha(hero) < 1.0f);
    assert(uw::hero_death_veil_alpha(hero) == 0.0f);
    hero.update(1.20f, floor, false);
    assert(uw::hero_death_frame(hero) == uw::kHeroDeathFrames - 1);
    assert(uw::hero_death_hud_alpha(hero) == 0.0f);
    assert(uw::hero_death_veil_alpha(hero) == 0.0f);
    assert(uw::hero_death_zoom(hero) > 1.50f);
    hero.update(1.20f, floor, false);
    assert(uw::hero_death_veil_alpha(hero) == 1.0f);
    assert(uw::hero_death_modal_alpha(hero) == 1.0f);
    assert(uw::hero_death_input_ready(hero));

    hero.spawn(floor);
    assert(!hero.dying);
    hero.start_death(uw::HeroDeathKind::Pit, false);
    assert(!hero.death_respawn_ready);
    assert(!uw::hero_death_input_ready(hero));
    assert(uw::hero_death_modal_alpha(hero) == 0.0f);
    hero.update(0.95f, floor, false);
    assert(uw::hero_death_pit_blackout(hero) > 0.0f);
    hero.update(0.25f, floor, false);
    assert(hero.death_respawn_ready);

    hero.spawn(floor);
    hero.start_death(uw::HeroDeathKind::Pit, true);
    hero.update(1.20f, floor, false);
    assert(uw::hero_death_veil_alpha(hero) == 0.0f);
    hero.update(1.20f, floor, false);
    assert(!hero.death_respawn_ready);
    assert(uw::hero_death_modal_alpha(hero) == 1.0f);
    assert(uw::hero_death_input_ready(hero));

    {
        uw::Floor room{};
        assert(uw::parse_floor("########\n"
                               "#......#\n"
                               "#@.....#\n"
                               "#......#\n"
                               "########\n",
                               room));
        hero.spawn(room);
        const uw::SolidPoint foe_ahead[] = {{2.0f, 2.0f}};
        hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Right}, room, false,
                     foe_ahead);
        assert(!hero.moving);
        assert(hero.tile_x == 1 && hero.tile_y == 2);
        assert(hero.facing == uw::kDirE);

        const uw::SolidPoint foe_far[] = {{4.0f, 2.0f}};
        hero.execute(vim::Command{5, vim::Operator::None, vim::Motion::Right}, room, false,
                     foe_far);
        for (int tick = 0; tick < 60; ++tick) {
            hero.update(0.05f, room, false, foe_far);
        }
        assert(!hero.moving);
        assert(hero.tile_x == 3 && hero.tile_y == 2);
        assert(hero.queued_steps == 0);

        hero.spawn(room);
        const uw::SolidPoint foe_close[] = {{1.35f, 2.0f}};
        hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Right}, room, false,
                     foe_close);
        assert(!hero.moving);
        assert(hero.tile_x == 1 && hero.tile_y == 2);

        hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Up}, room, false, foe_close);
        assert(hero.moving);
        assert(hero.tile_x == 1 && hero.tile_y == 1);

        hero.spawn(room);
        const uw::SolidPoint foe_side_lane[] = {{2.0f, 3.0f}};
        hero.execute(vim::Command{1, vim::Operator::None, vim::Motion::Right}, room, false,
                     foe_side_lane);
        assert(hero.moving);
        assert(hero.tile_x == 2 && hero.tile_y == 2);
    }

    return 0;
}
