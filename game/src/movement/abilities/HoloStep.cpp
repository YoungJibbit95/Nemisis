#include "HoloStep.hpp"

#include <cmath>

namespace nemisis::movement {

void throwHoloStep(PlayerMovementState& state, novacore::math::Vec3 facing) {
    auto forward = novacore::math::Vec3{facing.x, 0.0F, facing.z};
    if (forward.lengthSquared() <= 0.0001F) {
        forward = {0.0F, 0.0F, 1.0F};
    } else {
        forward = forward * (1.0F / std::sqrt(forward.lengthSquared()));
    }
    const novacore::math::Vec3 right{-forward.z, 0.0F, forward.x};
    // Release in front of the hand and aim down toward the leading edge of the boots.
    state.holoStep.position = state.position + forward * 0.90F + right * 0.18F +
        novacore::math::Vec3{0.0F, 1.47F, 0.0F};
    state.holoStep.velocity = state.velocity - forward * 8.5F - right * 2.5F +
        novacore::math::Vec3{0.0F, -23.0F, 0.0F};
    state.holoStep.ageSeconds = 0.0F;
    state.holoStep.active = true;
    triggerDoubleJumpPlatform(state.tech, state.holoStep.position);
}

void cancelHoloStep(PlayerMovementState& state) {
    state.holoStep.active = false;
    // Do not publish a throw cue for a release cancelled in the same tick.
    state.tech.doubleJumpPlatformThrown = false;
    state.tech.energyPlatformInFlight = false;
    state.tech.energyPlatformSeconds = 0.0F;
}

void advanceHoloStep(PlayerMovementState& state, const MovementTuning& tuning, float dt, bool legacyFloor) {
    auto& step = state.holoStep;
    if (!step.active) {
        return;
    }
    if (state.mode != MovementMode::Airborne || (legacyFloor && state.position.y <= 0.0F)) {
        cancelHoloStep(state);
        return;
    }
    const auto previousCenter = step.position;
    step.ageSeconds += dt;
    step.velocity.y += tuning.gravity * dt;
    step.position = step.position + step.velocity * dt;
    state.tech.energyPlatformPreviousCenter = previousCenter;
    state.tech.energyPlatformCenter = step.position;
}

void resolveHoloStep(PlayerMovementState& state, novacore::math::Vec3 previousFeet, const MovementTuning& tuning) {
    auto& step = state.holoStep;
    const auto previousCenter = state.tech.energyPlatformPreviousCenter;
    const float previousHeight = previousCenter.y - previousFeet.y;
    const float height = step.position.y - state.position.y;
    if (previousHeight > 0.0F && height <= 0.0F) {
        const float crossing = previousHeight / (previousHeight - height);
        const auto center = previousCenter + (step.position - previousCenter) * crossing;
        const auto feet = previousFeet + (state.position - previousFeet) * crossing;
        auto offset = center - feet;
        offset.y = 0.0F;
        constexpr float supportRadius = 0.50F;
        if (offset.lengthSquared() <= supportRadius * supportRadius) {
            state.tech.energyPlatformCenter = center;
            state.tech.energyPlatformSeconds = kEnergyPlatformCueSeconds;
            state.tech.energyPlatformInFlight = false;
            step.active = false;
            // A successful lift spends the shared jump edge exactly once.
            state.jumpBufferRemaining = 0.0F;
            state.velocity.y = tuning.doubleJumpImpulse;
        } else {
            cancelHoloStep(state);
        }
    } else if (step.ageSeconds >= 0.20F) {
        cancelHoloStep(state);
    }
}

} // namespace nemisis::movement
