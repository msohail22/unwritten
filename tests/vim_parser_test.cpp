#include "vim_parser.hpp"

#include <cassert>
#include <cstring>

int main() {
    {
        vim::Parser parser(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);
        const auto r = parser.feed(vim::Key::L);
        assert(r.consumed);
        assert(r.command.valid());
        assert(r.command.count == 1);
        assert(r.command.op == vim::Operator::None);
        assert(r.command.motion == vim::Motion::Right);
        assert(!parser.has_pending());
    }

    {
        vim::Parser parser(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);
        assert(parser.feed(vim::Key::Digit3).consumed);
        assert(parser.has_pending());
        char buf[16]{};
        parser.format_pending(buf, sizeof(buf));
        assert(std::strcmp(buf, "3") == 0);

        const auto r = parser.feed(vim::Key::J);
        assert(r.command.valid());
        assert(r.command.count == 3);
        assert(r.command.op == vim::Operator::None);
        assert(r.command.motion == vim::Motion::Down);
        assert(!parser.has_pending());
    }

    {
        vim::Parser parser(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);
        assert(parser.feed(vim::Key::Digit2).consumed);
        assert(parser.feed(vim::Key::D).consumed);
        assert(parser.has_pending());
        char buf[16]{};
        parser.format_pending(buf, sizeof(buf));
        assert(std::strcmp(buf, "2d") == 0);

        const auto r = parser.feed(vim::Key::H);
        assert(r.command.valid());
        assert(r.command.count == 2);
        assert(r.command.op == vim::Operator::Delete);
        assert(r.command.motion == vim::Motion::Left);
        assert(!parser.has_pending());
    }

    {
        vim::Parser parser(vim::kAbilityMove | vim::kAbilityCount | vim::kAbilityDelete);
        parser.feed(vim::Key::Digit5);
        assert(parser.has_pending());
        const auto r = parser.feed(vim::Key::Escape);
        assert(r.consumed);
        assert(r.cancelled_pending);
        assert(!parser.has_pending());
    }

    {
        vim::Parser parser(vim::kAbilityMove);
        assert(!parser.feed(vim::Key::Digit3).consumed);
        assert(!parser.feed(vim::Key::D).consumed);
        assert(!parser.has_pending());
        const auto r = parser.feed(vim::Key::K);
        assert(r.command.valid());
        assert(r.command.count == 1);
        assert(r.command.motion == vim::Motion::Up);
    }

    return 0;
}
