#pragma once

#include "nemisis/net/MatchRules.hpp"

#include <cmath>
#include <cstdint>
#include <limits>

namespace nemisis::net {

// Presentation clock only. Absolute phase keeps near and far peers spread
// across renders without drifting when a render crosses a cadence boundary.
class RemotePoseCadence final {
public:
    [[nodiscard]] bool takeSample(double seconds, unsigned slot, bool nearby, bool immediate) {
        constexpr double closeHz = 30.0;
        if (slot >= maxMatchPlayers || !(seconds >= 0.0) ||
            seconds >= static_cast<double>(std::numeric_limits<std::int64_t>::max()) / closeHz) {
            return false;
        }
        const double phase = (static_cast<double>(slot) + 0.5) / maxMatchPlayers;
        const auto tick = static_cast<std::int64_t>(std::floor(seconds * closeHz - phase));
        const bool farLane = (static_cast<std::uint64_t>(tick) & 1U) == (slot & 1U);
        const auto due = !nearby && !farLane ? tick - 1 : tick;
        if (!immediate && due <= sampledTick_) return false;
        // An urgent pose satisfies any due work for this slot. Missed ticks
        // are coalesced to one update, including after a long render stall.
        sampledTick_ = immediate ? tick : due;
        return true;
    }

private:
    std::int64_t sampledTick_ = std::numeric_limits<std::int64_t>::min();
};

} // namespace nemisis::net
