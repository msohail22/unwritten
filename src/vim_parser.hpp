#pragma once

#include <cstddef>
#include <cstdint>

namespace vim {

enum class Mode : std::uint8_t {
    Normal,
    Insert,
    Visual
};

enum class Key : std::uint8_t {
    None,
    Escape,
    H,
    J,
    K,
    L,
    D,
    Digit0,
    Digit1,
    Digit2,
    Digit3,
    Digit4,
    Digit5,
    Digit6,
    Digit7,
    Digit8,
    Digit9
};

enum class Operator : std::uint8_t {
    None,
    Delete
};

enum class Motion : std::uint8_t {
    None,
    Left,
    Down,
    Up,
    Right
};

enum Ability : std::uint32_t {
    kAbilityMove = 1u << 0,
    kAbilityCount = 1u << 1,
    kAbilityDelete = 1u << 2
};

struct Command {
    int count = 1;
    Operator op = Operator::None;
    Motion motion = Motion::None;

    bool valid() const {
        return motion != Motion::None;
    }
};

struct FeedResult {
    Command command{};
    bool consumed = false;
    bool cancelled_pending = false;
};

class Parser {
public:
    explicit Parser(std::uint32_t unlocked_abilities);

    FeedResult feed(Key key);
    void reset();

    Mode mode() const { return mode_; }
    bool has_pending() const { return count_ > 0 || op_ != Operator::None; }
    std::uint32_t unlocked() const { return unlocked_; }
    void unlock(std::uint32_t ability_mask) { unlocked_ |= ability_mask; }

    std::size_t format_pending(char* out, std::size_t capacity) const;

private:
    Mode mode_ = Mode::Normal;
    std::uint32_t unlocked_ = 0;
    int count_ = 0;
    Operator op_ = Operator::None;
};

}
