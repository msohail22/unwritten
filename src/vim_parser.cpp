#include "vim_parser.hpp"

#include <algorithm>
#include <cstdio>

namespace vim {

namespace {

constexpr int kMaxCount = 99;

int key_to_digit(Key key) {
    switch (key) {
    case Key::Digit0:
        return 0;
    case Key::Digit1:
        return 1;
    case Key::Digit2:
        return 2;
    case Key::Digit3:
        return 3;
    case Key::Digit4:
        return 4;
    case Key::Digit5:
        return 5;
    case Key::Digit6:
        return 6;
    case Key::Digit7:
        return 7;
    case Key::Digit8:
        return 8;
    case Key::Digit9:
        return 9;
    default:
        return -1;
    }
}

Motion key_to_motion(Key key) {
    switch (key) {
    case Key::H:
        return Motion::Left;
    case Key::J:
        return Motion::Down;
    case Key::K:
        return Motion::Up;
    case Key::L:
        return Motion::Right;
    default:
        return Motion::None;
    }
}

} // namespace

Parser::Parser(std::uint32_t unlocked_abilities) : unlocked_(unlocked_abilities) {
}

void Parser::reset() {
    count_ = 0;
    op_ = Operator::None;
}

FeedResult Parser::feed(Key key) {
    FeedResult result{};

    if (key == Key::Escape) {
        if (has_pending()) {
            reset();
            result.consumed = true;
            result.cancelled_pending = true;
        }
        return result;
    }

    const int digit = key_to_digit(key);
    if (digit >= 0) {
        if ((unlocked_ & kAbilityCount) == 0) {
            return result;
        }
        if (digit == 0 && count_ == 0) {
            return result;
        }
        count_ = std::min(count_ * 10 + digit, kMaxCount);
        result.consumed = true;
        return result;
    }

    if (key == Key::D) {
        if ((unlocked_ & kAbilityDelete) == 0) {
            return result;
        }
        if (op_ == Operator::None) {
            op_ = Operator::Delete;
            result.consumed = true;
            return result;
        }
        reset();
        result.consumed = true;
        return result;
    }

    const Motion motion = key_to_motion(key);
    if (motion != Motion::None) {
        if ((unlocked_ & kAbilityMove) == 0) {
            return result;
        }
        result.command.count = count_ > 0 ? count_ : 1;
        result.command.op = op_;
        result.command.motion = motion;
        result.consumed = true;
        reset();
        return result;
    }

    return result;
}

std::size_t Parser::format_pending(char* out, std::size_t capacity) const {
    if (capacity == 0) {
        return 0;
    }
    const char* op_str = op_ == Operator::Delete ? "d" : "";
    int written = 0;
    if (count_ > 0) {
        written = std::snprintf(out, capacity, "%d%s", count_, op_str);
    } else {
        written = std::snprintf(out, capacity, "%s", op_str);
    }
    if (written < 0) {
        out[0] = '\0';
        return 0;
    }
    return std::min(static_cast<std::size_t>(written), capacity - 1);
}

} // namespace vim
