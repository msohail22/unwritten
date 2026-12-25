#include "core/floor.hpp"
#include "core/hero.hpp"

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

    return 0;
}
