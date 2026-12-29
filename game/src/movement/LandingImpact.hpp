#pragma once

#include "nemisis/movement/MovementSystem.hpp"

#include <algorithm>

namespace nemisis::movement {

// Both support paths have already integrated this tick's displacement.
// Relaunch at the resolved feet, without a second gravity or steering step.
[[nodiscard]] inline bool tryBufferedLandingJump(
    PlayerMovementState& state, const MovementTuning& tuning, float dt) {
    if (state.jumpBufferRemaining <= 0.0F ||
        state.mode == MovementMode::Mantling || state.mode == MovementMode::WallRunning) {
        return false;
    }
    state.velocity.y = tuning.jumpVelocity;
    state.groundJumpAvailable = false;
    state.hasDoubleJump = true;
    state.coyoteTimeRemaining = 0.0F;
    state.jumpBufferRemaining = 0.0F;
    state.doubleJumpBufferRemaining = 0.0F;
    state.mantleTimeRemaining = 0.0F;
    state.wallRunTimeRemaining = 0.0F;
    // This landing consumes the ground edge immediately, so no grounded
    // simulation tick will clear the previous wall's departure frame.
    state.wallRunNormal = state.wallRunTangent = {};
    state.wallRunContactGraceRemaining = 0.0F;
    state.hasWallRunContact = false;
    stopGravityBoots(state.tech);
    state.mode = MovementMode::Airborne;
    state.groundedTimeSeconds = 0.0F;
    state.airborneTimeSeconds = dt;
    return true;
}

inline void recordLandingImpact(PlayerMovementState& state, float impactSpeed, const MovementTuning& tuning) {
    state.landedThisTick = true;
    state.lastLandingSpeed = impactSpeed;
    if (impactSpeed >= tuning.hardLandingSpeed) {
        const float severity = std::clamp((impactSpeed - tuning.hardLandingSpeed) /
            std::max(0.01F, tuning.hardLandingSpeed), 0.0F, 1.0F);
        state.landingRecoveryRemaining = tuning.hardLandingRecoverySeconds * (0.55F + 0.45F * severity);
    }
}

} // namespace nemisis::movement
