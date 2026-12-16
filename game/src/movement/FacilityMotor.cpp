#include "nemisis/movement/FacilityMotor.hpp"
#include "LandingImpact.hpp"
#include "abilities/HoloStep.hpp"
#include "surfaces/SlideDynamics.hpp"

#include <cmath>

namespace nemisis::movement {
namespace {
[[nodiscard]] bool canReceiveGroundCollision(movement::MovementMode mode) {
    return mode == movement::MovementMode::Airborne ||
        mode == movement::MovementMode::Dashing ||
        mode == movement::MovementMode::WallRunning ||
        mode == movement::MovementMode::Mantling;
}

[[nodiscard]] bool shouldDisableGroundSnapForJumpArc(
    const movement::PlayerMovementState& state,
    const player::PlayerInputCommand& command) {
    return state.velocity.y > 0.05F ||
        command.jumpPressed ||
        command.doubleJumpPressed ||
        state.mode == movement::MovementMode::WallRunning;
}

[[nodiscard]] bool acceptsStableGroundContact(
    const movement::PlayerMovementState& state,
    const player::PlayerInputCommand& command,
    const dev::GreyboxCollisionResult& collision) {
    if (!collision.grounded) {
        return false;
    }
    if (state.mode == movement::MovementMode::Mantling) {
        return false;
    }
    if (state.mode == movement::MovementMode::WallRunning) {
        return false;
    }
    if ((command.jumpPressed || command.doubleJumpPressed) && state.velocity.y > -0.25F) {
        return false;
    }
    return state.velocity.y <= 0.08F;
}

constexpr float mantleContactTolerance = novacore::physics::CharacterSweepQuery{}.skinWidth;
[[nodiscard]] bool reachedMantlePosition(novacore::math::Vec3 actual, novacore::math::Vec3 planned) {
    return (actual - planned).lengthSquared() <= mantleContactTolerance * mantleContactTolerance;
}

[[nodiscard]] bool mantlePathClear(const novacore::physics::PhysicsWorld& world,
    novacore::math::Vec3 start, novacore::math::Vec3 target, float height) {
    novacore::physics::CharacterSweepQuery query;
    query.height = height;
    query.radius = dev::kPlayerCapsuleRadius;
    query.enableStepUp = false;
    query.enableGroundSnap = false;
    query.startPosition = start;
    for (const auto end : {novacore::math::Vec3{start.x, target.y, start.z}, target}) {
        query.desiredDisplacement = end - query.startPosition;
        const auto swept = world.sweepCharacter(query);
        if (swept.hit || !reachedMantlePosition(swept.resolve.position, end)) {
            return false;
        }
        query.startPosition = swept.resolve.position;
    }
    return true;
}

[[nodiscard]] dev::GreyboxCollisionResult sweepMantleTick(const dev::GreyboxWorld& world,
    const novacore::physics::PhysicsWorld& physics, dev::GreyboxCollisionQuery query) {
    const auto from = query.previousPosition;
    const auto to = query.position;
    if (to.y > from.y && (from.x != to.x || from.z != to.z)) {
        // A fixed tick may straddle the instant the feet clear the ledge. Sweeping
        // its diagonal chord would hit the ledge face during a valid pull-up.
        query.position = {from.x, to.y, from.z};
        auto lift = dev::resolveGreyboxPlayerCollision(world, physics, query);
        if (lift.ceilingHit || !reachedMantlePosition(lift.position, query.position)) {
            return lift;
        }
        query.previousPosition = lift.position;
        query.position = to;
    }
    return dev::resolveGreyboxPlayerCollision(world, physics, query);
}

}

dev::GreyboxCollisionResult stepFacilityMotor(PlayerMovementState& state, const MovementSystem& motor,
    const dev::GreyboxWorld& world, const novacore::physics::PhysicsWorld& collisionWorld,
    player::PlayerInputCommand movementCommand, novacore::math::Vec3 viewForward, float dt) {
    dev::GreyboxCollisionResult collisionSample{};
    const auto previousMovementPosition = state.position;
    const bool wasMantling = state.mode == MovementMode::Mantling;

    if (state.crouched && !movementCommand.crouchHeld &&
        state.mode != movement::MovementMode::Sliding &&
        !dev::canStandFromCrouch(collisionWorld, previousMovementPosition, state.crouchFraction)) {
        movementCommand.crouchHeld = true;
    }
    state = motor.simulateForSweep(state, movementCommand,
        dt, viewForward, !world.authored);
    dev::GreyboxCollisionQuery collisionQuery{};
    collisionQuery.position = state.position;
    collisionQuery.previousPosition = previousMovementPosition;
    collisionQuery.height = dev::playerCapsuleHeight(state.crouchFraction);
    collisionQuery.mantleForward = viewForward;
    collisionQuery.mantleMaxDistance = motor.tuning().mantleMaxRange;
    collisionQuery.mantleMinHeight = collisionQuery.maxStepHeight + 0.02F;
    collisionQuery.mantleMaxHeight = motor.tuning().mantleMaxHeight;
    collisionQuery.wallProbeDistance = motor.tuning().wallRunProbeDistance;
    collisionQuery.useSweep = true;
    collisionQuery.maxSweepIterations = 4;
    collisionQuery.enableGroundSnap =
        state.mode != movement::MovementMode::Mantling &&
        !shouldDisableGroundSnapForJumpArc(state, movementCommand);
    collisionQuery.enableStepUp =
        state.mode == movement::MovementMode::Grounded ||
        state.mode == movement::MovementMode::Sliding ||
        state.mode == movement::MovementMode::Dashing;
    collisionSample = wasMantling ? sweepMantleTick(world, collisionWorld, collisionQuery) :
        dev::resolveGreyboxPlayerCollision(world, collisionWorld, collisionQuery);
    state.position = collisionSample.position;
    if (wasMantling && (collisionSample.ceilingHit ||
        !reachedMantlePosition(state.position, collisionQuery.position))) {
        state.mode = MovementMode::Airborne;
        state.mantleTimeRemaining = 0.0F;
        state.groundJumpAvailable = false;
        state.coyoteTimeRemaining = 0.0F;
        state.velocity = {};
        state.lastHorizontalSpeed = 0.0F;
        state.tech.mantleClimbSeconds = 0.0F;
    }
    const bool mantleActivationWindow = !wasMantling && !state.tech.wallJumpDetachTriggered &&
        (state.mode == MovementMode::Airborne || state.mode == MovementMode::WallRunning) &&
        state.velocity.y <= motor.tuning().jumpVelocity * 0.50F;
    if ((movementCommand.mantlePressed ||
            movementCommand.mantleHeld ||
            movementCommand.jumpPressed ||
            movementCommand.jumpHeld) &&
        !collisionSample.ceilingHit && collisionSample.mantleCandidate &&
        mantleActivationWindow &&
        mantlePathClear(collisionWorld, state.position, collisionSample.mantleTargetPosition,
            movementCommand.crouchHeld ? collisionQuery.height : dev::kPlayerStandingHeight)) {
        state = motor.applyMantleCandidate(
            state,
            movementCommand,
            movement::MantleCandidate{
                true,
                collisionSample.mantleTargetPosition,
                collisionSample.mantleNormal,
            },
            dt);
    }
    const bool activeMantleInterpolation =
        state.mode == movement::MovementMode::Mantling &&
        state.mantleTimeRemaining > 0.0F;
    const bool stableGroundContact = acceptsStableGroundContact(state, movementCommand, collisionSample);
    // The swept controller can acquire support before the analytic floor.
    // Sample downward speed while it still contains this tick's gravity.
    if (stableGroundContact && state.mode == MovementMode::Airborne &&
        state.velocity.y < 0.0F && state.jumpBufferRemaining <= 0.0F) {
        recordLandingImpact(state, -state.velocity.y, motor.tuning());
    }
    if (!activeMantleInterpolation) {
        state = motor.applyWallRunContact(
            state, movementCommand,
            {collisionSample.nearWallRunSurface && !stableGroundContact,
                collisionSample.wallNormal, collisionSample.wallTangent},
            dt);
    }
    const bool wallRunning = state.mode == movement::MovementMode::WallRunning;
    if (stableGroundContact && collisionSample.onRamp && state.mode == MovementMode::Sliding) {
        applySlideGravity(state.velocity, collisionSample.groundNormal, motor.tuning(), dt);
    }
    if (!activeMantleInterpolation) {
        state.velocity = dev::clipGreyboxVelocity(state.velocity, collisionSample, wallRunning);
        if (state.mode == MovementMode::Sliding && collisionSample.onRamp) {
            state.lastHorizontalSpeed = std::hypot(state.velocity.x, state.velocity.z);
        }
    }
    if (stableGroundContact && state.velocity.y < 0.0F && !activeMantleInterpolation) {
        state.velocity.y = 0.0F;
    }
    if (stableGroundContact && !wallRunning && !activeMantleInterpolation) {
        state.groundJumpAvailable = true;
        state.hasDoubleJump = true;
        state.coyoteTimeRemaining = motor.tuning().coyoteTimeSeconds;
        state.airborneTimeSeconds = 0.0F;
        if (canReceiveGroundCollision(state.mode) &&
            (state.mode != movement::MovementMode::Mantling ||
                state.mantleTimeRemaining <= 0.0F)) {
            state.mode = movement::MovementMode::Grounded;
            state.wallRunTimeRemaining = 0.0F;
            state.hasWallRunContact = false;
            if (state.landedThisTick) {
                motor.tryBeginBufferedSlide(state, movementCommand);
            }
        }
    } else if (!wallRunning &&
        (state.mode == movement::MovementMode::Grounded ||
            state.mode == movement::MovementMode::Sliding ||
            state.mode == movement::MovementMode::Dashing)) {
        state.mode = movement::MovementMode::Airborne;
        state.groundedTimeSeconds = 0.0F;
    }
    if (state.holoStep.active) {
        // A slide or recovery can bend the path. Only interpolate a confirmed
        // straight segment, never the chord across an obstruction.
        const bool clearFlight = state.mode == MovementMode::Airborne && collisionSample.swept &&
            !collisionSample.sweepHit && !collisionSample.blocked && !collisionSample.ceilingHit &&
            !collisionSample.grounded && !collisionSample.stepped &&
            (collisionSample.sweepStartPosition - previousMovementPosition).lengthSquared() == 0.0F;
        if (clearFlight) {
            resolveHoloStep(state, collisionSample.sweepStartPosition, motor.tuning());
        } else {
            cancelHoloStep(state);
        }
    }
    return collisionSample;
}
}
