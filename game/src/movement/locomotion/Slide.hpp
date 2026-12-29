#pragma once

#include "HorizontalMotion.hpp"

namespace nemisis::movement::locomotion {

// Let a player feather the impulse while braking into a turn or off a
// ledge. Coasting keeps the full impulse. A full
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
    if (state.mode == MovementMode::Sliding || state.slideHeldConsumed) return;
    const bool sprintSlideIntent = command.slideHeld &&
        (command.sprintHeld || command.tacticalSprintHeld || currentHorizontalSpeed >= tuning.walkSpeed * 0.80F);
    if (command.slidePressed || sprintSlideIntent) {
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
                       float fixedDeltaSeconds, bool justEntered = false) {
    const float speed = horizontalSpeed(state.velocity);
    if (speed <= .001F || fixedDeltaSeconds <= 0.F) return;
    const auto velocity = horizontalVelocity(state.velocity);
    const auto forward = velocity * (1.F / speed);
    const novacore::math::Vec3 lateral{forward.z, 0.F, -forward.x};
    const float side = dotHorizontal(input.direction, lateral) * input.magnitude;
    const float steering = std::max(0.F, tuning.slideSteeringAcceleration);

    // At the speed cap the boots have only their base lateral grip. As
    // the slide slows they can bite harder, tightening the turn immediately.
    const float range = std::max(.001F, tuning.slideMaxSpeed - tuning.slideEndSpeed);
    const float pace = clamp01((speed - tuning.slideEndSpeed) / range);
    const float grip = 2.F - pace * pace;
    const auto heading = normalizedOrZero(velocity + lateral * (side * grip * steering * fixedDeltaSeconds));

    // Redirect existing momentum. Scrubbing costs up to one eighth of
    // full braking, with a quadratic discount for a gentle steering arc.
    // On touchdown the entry impulse already accounts for reverse input.
    const float scrub = .125F * steering * side * side;
    const float brake = steering * (1.F - driveFraction(forward, input));
    const float drag = justEntered ? 0.F : std::max(0.F, tuning.slideFriction) + brake;
    const float newSpeed = std::max(0.F, speed - (drag + scrub) * fixedDeltaSeconds);
    state.velocity.x = heading.x * newSpeed;
    state.velocity.z = heading.z * newSpeed;
    state.lastHorizontalSpeed = newSpeed;
}

// The air controller predicted a whole tick. Replace the supported part
// of that turn with grip, preserving the speed already accepted at contact.
// The sweep has spent the displacement, so this only sets the exit tangent.
inline void steerSlideLanding(PlayerMovementState& state, novacore::math::Vec3 incoming, HorizontalInput input,
                              const MovementTuning& tuning, float dt, float supportFraction) {
    if (input.magnitude <= 0.F || dt <= 0.F || supportFraction <= 0.F) return;
    const auto from = normalizedOrZero(horizontalVelocity(incoming));
    const auto to = normalizedOrZero(horizontalVelocity(state.velocity));
    if (dotHorizontal(from, to) <= 0.F) return;
    const auto heading = normalizedOrZero(to + (from - to) * supportFraction);
    state.velocity.x = heading.x * state.lastHorizontalSpeed;
    state.velocity.z = heading.z * state.lastHorizontalSpeed;
    steerSlide(state, input, tuning, dt * supportFraction, true);
}

inline void boostSlideJump(PlayerMovementState& state, HorizontalInput input, const MovementTuning& tuning) {
    const auto slideDirection = normalizedOrZero(horizontalVelocity(state.velocity));
    const float slip = (slideDirection.z * input.direction.x - slideDirection.x * input.direction.z) * input.magnitude;
    // At takeoff the planted foot can spend only part of its impulse
    // along the tangent when the player is still pushing across it.
    const float drive = driveFraction(slideDirection, input) * (1.F - .5F * slip * slip);
    const float boostedSpeed = std::min(
        std::min(tuning.slideMaxSpeed, tuning.maxValidatedHorizontalSpeed),
        horizontalSpeed(state.velocity) + tuning.slideJumpBoost * drive);
    state.velocity.x = slideDirection.x * boostedSpeed;
    state.velocity.z = slideDirection.z * boostedSpeed;
    state.slideTimeRemaining = 0.0F;
}

} // namespace nemisis::movement::locomotion
