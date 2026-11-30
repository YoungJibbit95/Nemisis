#pragma once

#include "nemisis/movement/MovementSystem.hpp"

#include <algorithm>

namespace nemisis::movement {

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
