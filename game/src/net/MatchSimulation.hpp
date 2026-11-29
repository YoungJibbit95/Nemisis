#pragma once

#include "FacilityMatchCodec.hpp"

namespace nemisis::net {
struct MatchStepEvents {
    std::array<bool, maxMatchPlayers> fired{}, respawned{}, scored{};
    std::array<unsigned, maxMatchPlayers> hits{};
};

// Every seat supplies a regular input command. The host alone moves actors,
// records simultaneous poses, applies shots and advances the round.
MatchStepEvents advanceMatch(MatchArena& arena, MatchFrame& frame, std::span<const MatchInput> inputs,
                             dev::GreyboxCollisionResult* localSweep = nullptr);
} // namespace nemisis::net
