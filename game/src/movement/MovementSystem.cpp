#include "nemisis/movement/MovementSystem.hpp"
#include "LandingImpact.hpp"
#include "abilities/HoloStep.hpp"
#include "locomotion/Mantle.hpp"
#include "locomotion/Slide.hpp"
#include "locomotion/WallRun.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace nemisis::movement {
using namespace locomotion;

namespace {

[[nodiscard]] float smoothstep01(float value) {
    value = clamp01(value);
    return value * value * (3.0F - (2.0F * value));
}

[[nodiscard]] bool isGroundedLike(MovementMode mode) {
    return mode == MovementMode::Grounded ||
        mode == MovementMode::Sliding ||
        mode == MovementMode::Dashing;
}

} // namespace

MovementSystem::MovementSystem(MovementTuning tuning)
    : tuning_(tuning) {
}

void MovementSystem::setTuning(MovementTuning tuning) {
    tuning_ = tuning;
}

const MovementTuning& MovementSystem::tuning() const {
    return tuning_;
}

bool MovementSystem::tryBeginBufferedSlide(PlayerMovementState& state, const player::PlayerInputCommand& command) const {
    return beginSlide(state, command, tuning_);
}

PlayerMovementState MovementSystem::simulate(
    PlayerMovementState state,
    const player::PlayerInputCommand& command,
    float fixedDeltaSeconds,
    novacore::math::Vec3 facing, bool legacyFloor) const {
    const auto previousFeet = state.position;
    const bool climbing = state.mode == MovementMode::Mantling;
    state = simulateForSweep(state, command, fixedDeltaSeconds, facing, legacyFloor);
    if (climbing && state.mode == MovementMode::Grounded) {
        // The analytic simulation accepts the end of the path directly.
        // FacilityMotor restores these only after the final support sweep.
        state.hasDoubleJump = true;
        state.doubleJumpBufferRemaining = 0.F;
        state.airborneTimeSeconds = 0.F;
    }
    if (state.holoStep.active) {
        resolveHoloStep(state, previousFeet, tuning_);
    }
    return state;
}

PlayerMovementState MovementSystem::simulateForSweep(
    PlayerMovementState state,
    const player::PlayerInputCommand& command,
    float fixedDeltaSeconds,
    novacore::math::Vec3 facing, bool legacyFloor) const {
    fixedDeltaSeconds = std::clamp(fixedDeltaSeconds, 0.0F, 1.0F / 30.0F);
    const auto incomingVelocity = state.velocity;
    const float previousHeight = state.position.y;
    const bool slideJump = state.mode == MovementMode::Sliding && state.slideTimeRemaining > 0.F &&
        state.groundJumpAvailable && command.jumpPressed && horizontalSpeed(state.velocity) > tuning_.slideEndSpeed;
    beginMovementTechFrame(state.tech, fixedDeltaSeconds);
    if (state.holoStep.active && state.mode != MovementMode::Airborne) {
        cancelHoloStep(state);
    }
    state.landedThisTick = false;
    state.dashCooldownRemaining = consumeCooldown(state.dashCooldownRemaining, fixedDeltaSeconds);
    state.dashTimeRemaining = consumeCooldown(state.dashTimeRemaining, fixedDeltaSeconds);
    state.slideCooldownRemaining = consumeCooldown(state.slideCooldownRemaining, fixedDeltaSeconds);
    state.slideTimeRemaining = consumeCooldown(state.slideTimeRemaining, fixedDeltaSeconds);
    state.slideBufferRemaining = consumeCooldown(state.slideBufferRemaining, fixedDeltaSeconds);
    // Only a confirmed probe refreshes the full grace interval. A missed
    // probe keeps the jump opportunity, but cannot power another stride.
    const bool supportedByWall = state.wallRunContactGraceRemaining >= tuning_.wallRunContactGraceSeconds;
    state.wallRunTimeRemaining = consumeCooldown(state.wallRunTimeRemaining, fixedDeltaSeconds);
    state.wallRunContactGraceRemaining = consumeCooldown(state.wallRunContactGraceRemaining, fixedDeltaSeconds);
    state.wallRunDetachCooldownRemaining = consumeCooldown(state.wallRunDetachCooldownRemaining, fixedDeltaSeconds);
    state.mantleTimeRemaining = consumeCooldown(state.mantleTimeRemaining, fixedDeltaSeconds);
    state.landingRecoveryRemaining = consumeCooldown(state.landingRecoveryRemaining, fixedDeltaSeconds);
    state.jumpBufferRemaining = command.jumpPressed
        ? tuning_.jumpBufferSeconds
        : consumeCooldown(state.jumpBufferRemaining, fixedDeltaSeconds);
    state.doubleJumpBufferRemaining = command.doubleJumpPressed
        ? tuning_.doubleJumpBufferSeconds
        : consumeCooldown(state.doubleJumpBufferRemaining, fixedDeltaSeconds);
    state.coyoteTimeRemaining = isGroundedLike(state.mode)
        ? tuning_.coyoteTimeSeconds
        : consumeCooldown(state.coyoteTimeRemaining, fixedDeltaSeconds);
    // At 60 Hz six subtractions from 100 ms leave a few nanoseconds. Do
    // not let rounding turn the next air jump into a second ground launch.
    if (state.mode == MovementMode::Airborne &&
        state.coyoteTimeRemaining <= std::numeric_limits<float>::epsilon() * tuning_.coyoteTimeSeconds) {
        state.coyoteTimeRemaining = 0.F;
        state.groundJumpAvailable = false;
    }
    if (state.mode == MovementMode::Grounded && (!legacyFloor || state.position.y <= 0.001F) && state.velocity.y <= 0.001F) {
        state.groundJumpAvailable = true;
        state.hasDoubleJump = true;
    }
    if (!command.slideHeld) {
        state.slideHeldConsumed = false;
    }

    const bool wantsCrouch = command.crouchHeld || state.mode == MovementMode::Sliding;
    const float crouchDuration = wantsCrouch ? tuning_.crouchEnterSeconds : tuning_.crouchExitSeconds;
    const float crouchStep = crouchDuration > 0.0001F ? fixedDeltaSeconds / crouchDuration : 1.0F;
    state.crouchFraction = approachFloat(state.crouchFraction, wantsCrouch ? 1.0F : 0.0F, crouchStep);
    state.crouched = state.crouchFraction > 0.001F;

    const auto input = horizontalInput(command.move);
    const auto direction = input.direction;
    // Let go on a deliberate pull away from the face. A look change,
    // neutral stick or sideways input alone never drops the player.
    // The usual air controller consumes this very command, including
    // any fresh jump edge. Never launch with the scripted lift velocity.
    if (state.mode == MovementMode::Mantling &&
        dotHorizontal(direction, state.mantleNormal) * input.magnitude > .5F) {
        abortMantle(state);
    }
    const bool hasMoveInput = input.magnitude > 0.001F;
    state.inputMagnitude = input.magnitude;
    const bool bufferedJump = state.jumpBufferRemaining > 0.0F;
    const float currentHorizontalSpeed = horizontalSpeed(state.velocity);
    bufferSlide(state, command, currentHorizontalSpeed, tuning_);

    const float standingSpeed = command.tacticalSprintHeld ? tuning_.tacticalSprintSpeed :
        (command.sprintHeld ? tuning_.sprintSpeed : tuning_.walkSpeed);
    float targetSpeed = std::lerp(standingSpeed, tuning_.crouchSpeed,
        smoothstep01(state.crouchFraction)) * input.magnitude;
    if (!command.crouchHeld && state.crouchFraction > 0.0F) {
        // Standing up should not brake momentum already carried out of a slide.
        targetSpeed = std::max(targetSpeed, std::min(currentHorizontalSpeed, standingSpeed * input.magnitude));
    }

    if (state.mode == MovementMode::Dashing && state.dashTimeRemaining <= 0.0F) {
        state.mode = legacyFloor && state.position.y <= 0.001F ? MovementMode::Grounded : MovementMode::Airborne;
    }
    // The edge is sampled at the beginning of the last supported tick.
    if (!slideJump) expireSlide(state, tuning_);
    expireWallRun(state, tuning_);
    if (state.mode == MovementMode::WallRunning &&
        ((!supportedByWall && state.wallRunContactGraceRemaining <= 0.F) ||
         (!command.jumpPressed && steersOffWall(input, state.wallRunNormal)))) {
        detachWallRun(state, tuning_.wallRunDetachCooldownSeconds * .5F);
    }
    if (state.mode == MovementMode::Mantling) {
        const auto path = mantlePath(state, tuning_, fixedDeltaSeconds);
        // Subtracting a tick repeatedly can leave a sub-microsecond tail.
        if (state.mantleTimeRemaining < 1.e-6F) state.mantleTimeRemaining = 0.F;
        const float elapsed = path.duration() - state.mantleTimeRemaining;
        // The pose consumer normalizes this field against the base clip duration.
        state.mantleProgressSeconds = tuning_.mantleDurationSeconds * clamp01(elapsed / path.duration());
        if (state.mantleTimeRemaining > 0.F) {
            if (fixedDeltaSeconds > 0.F) path.advance(state, elapsed, fixedDeltaSeconds);
            return state;
        }
        state.position = path.end;
        state.velocity = path.forward * path.exitSpeed;
        state.lastHorizontalSpeed = path.exitSpeed;
        state.mantleProgressSeconds = 0.F;
        state.mode = MovementMode::Grounded;
        state.groundJumpAvailable = true;
        state.coyoteTimeRemaining = tuning_.coyoteTimeSeconds;
        state.groundedTimeSeconds = fixedDeltaSeconds;
        // The transfer already spent this tick's displacement.
        return state;
    }

    // Catch incoming momentum before steering. Slide friction starts on the next tick.
    const bool startedSlide = state.mode == MovementMode::Grounded && tryBeginBufferedSlide(state, command);
    if (state.mode == MovementMode::Grounded) {
        if (hasMoveInput) {
            const auto targetVelocity = direction * targetSpeed;
            const auto currentDirection = normalizedOrZero(horizontalVelocity(state.velocity));
            const float alignment = currentDirection.lengthSquared() > 0.0001F
                ? dotHorizontal(currentDirection, direction)
                : 1.0F;
            // Blend around the old .35 switch. Keep a full turn at 90
            // degrees and normal acceleration for forward diagonals.
            const float straight = smoothstep01(alignment / .70F);
            float acceleration = std::lerp(tuning_.groundTurnAcceleration, tuning_.groundAcceleration, straight);
            if (currentHorizontalSpeed > targetSpeed + 0.01F) {
                acceleration = std::max(acceleration, tuning_.groundDeceleration);
            }
            if (state.landingRecoveryRemaining > 0.0F) {
                acceleration *= tuning_.hardLandingControlScale;
            }
            state.velocity = approachHorizontalVelocity(
                state.velocity,
                targetVelocity,
                acceleration,
                fixedDeltaSeconds);
        } else {
            state.velocity = applyGroundFriction(state.velocity, tuning_, fixedDeltaSeconds);
        }
    } else if (state.mode == MovementMode::Airborne && state.wallRunContactGraceRemaining <= 0.F) {
        if (hasMoveInput) {
            const float wishSpeed = std::min(targetSpeed, tuning_.airMaxSpeed);
            state.velocity = accelerateAlongDirection(
                state.velocity,
                direction,
                wishSpeed,
                tuning_.airAcceleration,
                fixedDeltaSeconds);
            state.velocity = applyAirControl(
                state.velocity,
                direction,
                input.magnitude,
                tuning_,
                fixedDeltaSeconds);
            // A new wish direction can be below its projected speed limit on
            // every tick. Let it steer carried momentum without turning that
            // projection error into extra speed on alternating strafes.
            state.velocity = clampHorizontalSpeed(
                state.velocity, std::max(currentHorizontalSpeed, tuning_.airMaxSpeed));
        }
        const float drag = std::clamp(1.0F - (tuning_.airDrag * fixedDeltaSeconds), 0.0F, 1.0F);
        state.velocity.x *= drag;
        state.velocity.z *= drag;
    } else if (state.mode == MovementMode::Sliding && !startedSlide) {
        steerSlide(state, input, tuning_, fixedDeltaSeconds);
    } else if (state.mode == MovementMode::Dashing && hasMoveInput) {
        const auto desired = direction * std::max(horizontalSpeed(state.velocity), tuning_.sprintSpeed);
        state.velocity = approachHorizontalVelocity(
            state.velocity,
            desired,
            tuning_.dashSteeringAcceleration,
            fixedDeltaSeconds);
    } else if (state.mode == MovementMode::WallRunning) {
        if (supportedByWall) {
            accelerateWallRun(state, input, tuning_, fixedDeltaSeconds);
        } else {
            state.velocity.y += tuning_.gravity * fixedDeltaSeconds;
        }
    }

    // Starting a dash in free fall does not restore expired coyote support.
    const bool canUseGroundJump = state.groundJumpAvailable &&
        (isGroundedLike(state.mode) || state.coyoteTimeRemaining > 0.0F);
    if (command.dashPressed &&
        state.dashCooldownRemaining <= 0.0F &&
        state.mode != MovementMode::Sliding &&
        state.mode != MovementMode::WallRunning &&
        state.mode != MovementMode::Mantling) {
        auto dashDirection = hasMoveInput
            ? direction
            : normalizedOrZero(horizontalVelocity(state.velocity));
        if (dashDirection.lengthSquared() <= 0.0001F) {
            dashDirection = normalizedOrZero(horizontalVelocity(facing));
        }
        const auto impulseDirection = dashDirection.lengthSquared() > 0.0001F
            ? dashDirection
            : novacore::math::Vec3{0.0F, 0.0F, 1.0F};
        state.velocity = state.velocity + (impulseDirection * tuning_.dashImpulse);
        state.dashCooldownRemaining = tuning_.dashCooldownSeconds;
        state.dashTimeRemaining = tuning_.dashDurationSeconds;
        state.wallRunContactGraceRemaining = 0.F;
        state.groundJumpAvailable = canUseGroundJump;
        state.mode = MovementMode::Dashing;
    }

    const bool canUseAirJump = state.mode == MovementMode::Airborne &&
        state.hasDoubleJump &&
        state.airborneTimeSeconds >= tuning_.doubleJumpMinAirborneSeconds &&
        state.coyoteTimeRemaining <= 0.0F;
    if (command.jumpPressed &&
        state.mode == MovementMode::Airborne &&
        !canUseGroundJump &&
        state.hasDoubleJump) {
        state.doubleJumpBufferRemaining = std::max(
            state.doubleJumpBufferRemaining,
            tuning_.doubleJumpBufferSeconds);
    }

    const bool wantsAirJump =
        state.doubleJumpBufferRemaining > 0.0F ||
        command.doubleJumpPressed ||
        (command.jumpPressed && canUseAirJump);
    const bool lateWallJump = state.mode == MovementMode::Airborne && state.wallRunContactGraceRemaining > 0.F;
    if (command.jumpPressed && (state.mode == MovementMode::WallRunning || lateWallJump)) {
        jumpFromWall(state, tuning_, input);
    } else if (wantsAirJump && canUseAirJump) {
        state.wallRunContactGraceRemaining = 0.F;
        throwHoloStep(state, facing);
        state.hasDoubleJump = false;
        state.groundJumpAvailable = false;
        // Space/A requests both actions. A descending throw reserves the air
        // charge but has not lifted the player yet. Let the original ground
        // edge age normally until the boots or real support win the race.
        if (state.velocity.y > 0.0F) state.jumpBufferRemaining = 0.0F;
        state.doubleJumpBufferRemaining = 0.0F;
    } else if (bufferedJump && canUseGroundJump) {
        state.velocity.y = tuning_.jumpVelocity;
        if (startedSlide) {
            // Both edges are immediate. An exit boost requires a slide
            // carried from a previous tick, not this tick's entry impulse.
            state.slideTimeRemaining = 0.0F;
        } else if (state.mode == MovementMode::Sliding) {
            boostSlideJump(state, input, tuning_);
        }
        state.jumpBufferRemaining = 0.0F;
        state.doubleJumpBufferRemaining = 0.0F;
        state.coyoteTimeRemaining = 0.0F;
        state.groundJumpAvailable = false;
        state.hasDoubleJump = true;
        state.mode = MovementMode::Airborne;
    } else if ((command.mantlePressed || command.mantleHeld) && state.mode == MovementMode::Airborne) {
        triggerMantleReach(state.tech);
    }

    if (state.mode != MovementMode::Grounded &&
        state.mode != MovementMode::Mantling &&
        state.mode != MovementMode::WallRunning) {
        state.velocity.y += tuning_.gravity * fixedDeltaSeconds;
    }

    const bool wasAirborneBeforeIntegration =
        state.mode == MovementMode::Airborne || state.mode == MovementMode::WallRunning;
    const float impactSpeed = std::max(0.0F, -state.velocity.y);
    state.velocity = clampHorizontalSpeed(state.velocity, tuning_.maxValidatedHorizontalSpeed);
    state.position = state.position + (state.velocity * fixedDeltaSeconds);
    advanceHoloStep(state, tuning_, fixedDeltaSeconds, legacyFloor);

    if (legacyFloor && state.position.y <= 0.0F) {
        state.position.y = 0.0F;
        if (!tryBufferedLandingJump(state, tuning_, fixedDeltaSeconds)) {
            if (wasAirborneBeforeIntegration) {
                recordLandingImpact(state, impactSpeed, tuning_);
            }
            state.velocity.y = 0.0F;
            state.groundJumpAvailable = true;
            state.hasDoubleJump = true;
            state.coyoteTimeRemaining = tuning_.coyoteTimeSeconds;
            state.jumpBufferRemaining = 0.0F;
            state.doubleJumpBufferRemaining = 0.0F;
            state.mantleTimeRemaining = 0.0F;
            state.wallRunContactGraceRemaining = 0.0F;
            stopGravityBoots(state.tech);
            state.hasWallRunContact = false;
            if (state.mode == MovementMode::Airborne ||
                state.mode == MovementMode::Dashing ||
                state.mode == MovementMode::WallRunning) {
                state.mode = MovementMode::Grounded;
            }
            if (tryBeginBufferedSlide(state, command) && wasAirborneBeforeIntegration &&
                impactSpeed > 0.F && fixedDeltaSeconds > 0.F) {
                const float supported = clamp01(1.F - previousHeight / (impactSpeed * fixedDeltaSeconds));
                steerSlideLanding(state, incomingVelocity, input, tuning_, fixedDeltaSeconds, supported);
            }
            state.groundedTimeSeconds += fixedDeltaSeconds;
            state.airborneTimeSeconds = 0.0F;
        }
    } else {
        state.airborneTimeSeconds += fixedDeltaSeconds;
        state.groundedTimeSeconds = 0.0F;
    }

    state.lastHorizontalSpeed = horizontalSpeed(state.velocity);
    return state;
}

PlayerMovementState MovementSystem::applyWallRunContact(
    PlayerMovementState state,
    const player::PlayerInputCommand& command,
    WallRunContact contact,
    float fixedDeltaSeconds) const {
    fixedDeltaSeconds = std::clamp(fixedDeltaSeconds, 0.0F, 1.0F / 30.0F);
    const auto input = horizontalInput(command.move);
    resolveWallRun(state, input, contact, tuning_, fixedDeltaSeconds);
    return state;
}

PlayerMovementState MovementSystem::applyMantleCandidate(
    PlayerMovementState state,
    const player::PlayerInputCommand& command,
    MantleCandidate candidate,
    float fixedDeltaSeconds) const {
    if (!(command.mantlePressed || command.mantleHeld || command.jumpPressed || command.jumpHeld) || !candidate.available) {
        return state;
    }

    state.mantleStartPosition = state.position;
    state.mantleTargetPosition = candidate.targetPosition;
    state.mantleNormal = normalizedOrZero(candidate.normal);
    state.mode = MovementMode::Mantling;
    // Grabbing the ledge supersedes an unconfirmed throw. An impulse
    // already delivered stays spent until the boots reach the landing.
    if (state.holoStep.active) state.hasDoubleJump = true;
    state.groundJumpAvailable = false;
    state.hasWallRunContact = false;
    state.wallRunTimeRemaining = 0.0F;
    state.wallRunContactGraceRemaining = 0.F;
    state.mantleProgressSeconds = 0.0F;
    state.coyoteTimeRemaining = 0.F;
    state.jumpBufferRemaining = 0.0F;
    state.doubleJumpBufferRemaining = 0.0F;
    state.groundedTimeSeconds = 0.0F;
    state.lastHorizontalSpeed = candidate.approachSpeed;
    stopGravityBoots(state.tech);
    triggerMantleClimb(state.tech, candidate.obstaclePoint.value_or(candidate.targetPosition), candidate.normal);
    const auto path = mantlePath(state, tuning_, std::clamp(fixedDeltaSeconds, 0.F, 1.F / 30.F));
    state.mantleTimeRemaining = path.duration();
    // Arrest the fall while retaining the available forward approach.
    const float rise = std::clamp(state.velocity.y, 0.F, tuning_.jumpVelocity);
    state.velocity = path.forward * std::clamp(dotHorizontal(state.velocity, path.forward), 0.F, path.entrySpeed);
    state.velocity.y = rise;
    return state;
}

} // namespace nemisis::movement
