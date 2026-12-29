#pragma once

#include "nemisis/player/PlayerInputCommand.hpp"

#include <cstddef>

namespace nemisis::net {
struct MatchFrame;
struct Duelist;

// Opt-in command source for the live two-client check. It cannot change a
// player's pose, ammunition or health. Those always come from the match.
class AureliaDuel {
public:
    [[nodiscard]] player::PlayerInputCommand next(const MatchFrame&, unsigned slot, const Duelist& predicted);
    [[nodiscard]] bool finished() const { return stage_ == Stage::Done; }

private:
    enum class Stage { Approach, Cross, Settle, Miss, Aim, Confirm, Turn, Shore, Done };
    Stage stage_ = Stage::Approach;
    std::size_t waypoint_ = 0;
    unsigned elapsed_ = 0;
};
} // namespace nemisis::net
