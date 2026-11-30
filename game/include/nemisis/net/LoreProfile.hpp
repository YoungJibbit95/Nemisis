#pragma once

#include "nemisis/player/PlayerInputCommand.hpp"
#include "novacore/net/LocalDatagram.hpp"

namespace nemisis::net {

struct MatchFrame;
struct Duelist;

// Repeatable Helion duel route for opt-in graphical and headless profiling.
[[nodiscard]] player::PlayerInputCommand loreProfileInput(const MatchFrame& frame, unsigned slot);
// Separate functional route that exercises predicted and authoritative weapon effects.
[[nodiscard]] player::PlayerInputCommand loreCombatInput(const MatchFrame& frame, unsigned slot);
[[nodiscard]] player::PlayerInputCommand loreCombatViewInput(const MatchFrame& frame, unsigned slot,
    const Duelist& observer, novacore::math::Vec3 targetPosition, bool exerciseRespawn = false);
int runLoreProfileBot(novacore::net::DatagramEndpoint remote);
int runLoreCombatBot(novacore::net::DatagramEndpoint remote);

} // namespace nemisis::net
