#pragma once

#include "nemisis/movement/MovementSystem.hpp"

namespace nemisis::movement {

// The motor owns permission and charge. Only a crossing inside the boot
// footprint grants lift. Rendering reads the resulting cues after the tick.
void throwHoloStep(PlayerMovementState& state, novacore::math::Vec3 facing);
void cancelHoloStep(PlayerMovementState& state);
void advanceHoloStep(PlayerMovementState& state, const MovementTuning& tuning, float dt, bool legacyFloor);
void resolveHoloStep(PlayerMovementState& state, novacore::math::Vec3 previousFeet, const MovementTuning& tuning);

} // namespace nemisis::movement
