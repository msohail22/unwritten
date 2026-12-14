#include "vim_parser.hpp"

#include <cassert>
#include <cstring>

int main() {
    {
        vim::Parser p(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);
        const auto r = p.feed(vim::Key::L);
        assert(r.consumed);
        assert(r.command.valid());
        assert(r.command.count == 1);
        assert(r.command.op == vim::Operator::None);
        assert(r.command.motion == vim::Motion::Right);
        assert(!p.has_pending());
    }

    {
        vim::Parser p(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);
        assert(p.feed(vim::Key::Digit3).consumed);
        assert(p.has_pending());
        char buf[16]{};
        p.format_pending(buf, sizeof(buf));
        assert(std::strcmp(buf, "3") == 0);

        const auto r = p.feed(vim::Key::J);
        assert(r.command.valid());
        assert(r.command.count == 3);
        assert(r.command.op == vim::Operator::None);
        assert(r.command.motion == vim::Motion::Down);
        assert(!p.has_pending());
    }

    {
        vim::Parser p(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);
        assert(p.feed(vim::Key::Digit2).consumed);
        assert(p.feed(vim::Key::D).consumed);
        assert(p.has_pending());
        char buf[16]{};
        p.format_pending(buf, sizeof(buf));
        assert(std::strcmp(buf, "2d") == 0);

        const auto r = p.feed(vim::Key::H);
        assert(r.command.valid());
        assert(r.command.count == 2);
        assert(r.command.op == vim::Operator::Delete);
        assert(r.command.motion == vim::Motion::Left);
        assert(!p.has_pending());
    }

    {
        vim::Parser p(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);
        p.feed(vim::Key::Digit5);
        assert(p.has_pending());
        const auto r = p.feed(vim::Key::Escape);
        assert(r.consumed);
        assert(r.cancelled_pending);
        assert(!p.has_pending());
    }

    {
        vim::Parser p(vim::kAbilityMove);
        assert(!p.feed(vim::Key::Digit3).consumed);
        assert(!p.feed(vim::Key::D).consumed);
        assert(!p.has_pending());
        const auto r = p.feed(vim::Key::K);
        assert(r.command.valid());
        assert(r.command.count == 1);
        assert(r.command.motion == vim::Motion::Up);
    }

    return 0;
}
