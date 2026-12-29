#pragma once

#include "nemisis/movement/MovementTech.hpp"

#include <cmath>

namespace nemisis::movement {

// The emitter and boots receive the same gravity. These values also
// determine the fraction of the final flight tick before their crossing.
inline constexpr float kStepReleaseHeight = 1.47F;
inline constexpr float kStepDescentSpeed = 23.F;
inline constexpr float kStepFlightSeconds = kStepReleaseHeight / kStepDescentSpeed;
inline constexpr auto kStepFlightTicks = [] {
    constexpr float ticks = kStepFlightSeconds * 60.F;
    constexpr auto whole = static_cast<unsigned>(ticks);
    return whole + (ticks > whole ? 1u : 0u);
}();

// Both views use a common world grid for the light, never for the motor.
// Relative coordinates in a snapshot can then follow a moving player
// without moving an already deployed platform by a fraction of a cell.
inline constexpr float kStepCellsPerMetre = 1024.F;
inline novacore::math::Vec3 stepDisplayPoint(novacore::math::Vec3 point) {
    const auto cell = [](float x) { return std::round(x * kStepCellsPerMetre) / kStepCellsPerMetre; };
    return {cell(point.x), cell(point.y), cell(point.z)};
}

inline void clearStepCue(MovementTechState& tech) {
    tech.doubleJumpPlatformThrown = false;
    tech.energyPlatformInFlight = false;
    tech.energyPlatformSeconds = 0.F;
}

} // namespace nemisis::movement
