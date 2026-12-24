#pragma once

#include "HorizontalMotion.hpp"

namespace nemisis::movement::locomotion {

// Let a player feather the impulse while braking into a turn or off a
// ledge. Coasting and lateral carving keep their full momentum. A full
// reverse command must not accelerate the player in the opposite direction.
[[nodiscard]] inline float driveFraction(novacore::math::Vec3 heading, HorizontalInput input) {
    return clamp01(1.F + input.magnitude * dotHorizontal(heading, input.direction));
}

inline bool beginSlide(PlayerMovementState& state, const player::PlayerInputCommand& command,
                       const MovementTuning& tuning) {
    // A second edge during a slide cannot buy another impulse from
    // the analytic floor when its shorter cooldown expires.
    if (state.mode != MovementMode::Grounded) return false;
    if (state.slideBufferRemaining <= 0.0F || state.slideCooldownRemaining > 0.0F) {
        return false;
    }
    const float entrySpeed = horizontalSpeed(state.velocity);
    if (entrySpeed < tuning.slideMinEntrySpeed) {
        return false;
    }
    auto direction = normalizedOrZero(horizontalVelocity(state.velocity));
    if (direction.lengthSquared() <= 0.0001F) {
        const auto inputDirection = horizontalInput(command.move).direction;
        direction = inputDirection.lengthSquared() > 0.0001F
            ? inputDirection
            : novacore::math::Vec3{0.0F, 0.0F, 1.0F};
    }
    const float slideSpeed = std::min({tuning.slideMaxSpeed, tuning.maxValidatedHorizontalSpeed,
        entrySpeed + tuning.slideImpulse * driveFraction(direction, horizontalInput(command.move))});
    state.velocity.x = direction.x * slideSpeed;
    state.velocity.z = direction.z * slideSpeed;
    state.lastHorizontalSpeed = slideSpeed;
    state.slideCooldownRemaining = tuning.slideCooldownSeconds;
    state.slideTimeRemaining = tuning.slideMaxDurationSeconds;
    state.slideBufferRemaining = 0.0F;
    state.slideHeldConsumed = command.slideHeld;
    state.crouched = true;
    state.crouchFraction = 1.0F;
    state.landingRecoveryRemaining = 0.0F;
    state.mode = MovementMode::Sliding;
    return true;
}

inline void bufferSlide(PlayerMovementState& state, const player::PlayerInputCommand& command,
                        float currentHorizontalSpeed, const MovementTuning& tuning) {
    const bool sprintSlideIntent = command.slideHeld &&
        !state.slideHeldConsumed &&
        (command.sprintHeld || command.tacticalSprintHeld || currentHorizontalSpeed >= tuning.walkSpeed * 0.80F);
    if (state.mode != MovementMode::Sliding && (command.slidePressed || sprintSlideIntent)) {
        state.slideBufferRemaining = tuning.slideBufferSeconds;
    }
}

inline void expireSlide(PlayerMovementState& state, const MovementTuning& tuning) {
    if (state.mode == MovementMode::Sliding &&
        (state.slideTimeRemaining <= 0.0F || horizontalSpeed(state.velocity) <= tuning.slideEndSpeed)) {
        // The last sweep confirmed this stance, even on an upper deck.
        // Leave the crouch in place until the next overhead clearance test.
        state.mode = MovementMode::Grounded;
        state.slideTimeRemaining = 0.F;
    }
}

inline void steerSlide(PlayerMovementState& state, HorizontalInput input, const MovementTuning& tuning,
                       float fixedDeltaSeconds) {
    const float speed = horizontalSpeed(state.velocity);
    if (speed > 0.001F) {
        const auto forward = horizontalVelocity(state.velocity) * (1.0F / speed);
        const novacore::math::Vec3 lateral{forward.z, 0.0F, -forward.x};
        const float steeringStep = std::max(0.0F, tuning.slideSteeringAcceleration) * input.magnitude * fixedDeltaSeconds;
        const float sideStep = dotHorizontal(input.direction, lateral) * steeringStep;
        const float brakingStep = std::max(0.0F, -dotHorizontal(input.direction, forward)) * steeringStep;
        const auto heading = normalizedOrZero(horizontalVelocity(state.velocity) + lateral * sideStep);
        const float newSpeed = std::max(0.0F, speed - tuning.slideFriction * fixedDeltaSeconds - brakingStep);
        state.velocity.x = heading.x * newSpeed;
        state.velocity.z = heading.z * newSpeed;
    }
}

inline void boostSlideJump(PlayerMovementState& state, HorizontalInput input, const MovementTuning& tuning) {
    const auto slideDirection = normalizedOrZero(horizontalVelocity(state.velocity));
    const float boostedSpeed = std::min(
        std::min(tuning.slideMaxSpeed, tuning.maxValidatedHorizontalSpeed),
        horizontalSpeed(state.velocity) + tuning.slideJumpBoost * driveFraction(slideDirection, input));
    state.velocity.x = slideDirection.x * boostedSpeed;
    state.velocity.z = slideDirection.z * boostedSpeed;
    state.slideTimeRemaining = 0.0F;
}

} // namespace nemisis::movement::locomotion
