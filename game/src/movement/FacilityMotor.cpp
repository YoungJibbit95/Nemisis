#include "nemisis/movement/FacilityMotor.hpp"
#include "LandingImpact.hpp"
#include "abilities/HoloStep.hpp"
#include "surfaces/TraversalResponse.hpp"

#include <algorithm>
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
    // A buffered press while falling is not an upward impulse. The sweep
    // still needs its skin clearance to confirm contact on this very tick.
    return state.velocity.y > 0.05F ||
        ((command.jumpPressed || command.doubleJumpPressed) && state.velocity.y >= 0.0F);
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
    if ((command.jumpPressed || command.doubleJumpPressed) && state.velocity.y >= 0.0F) {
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
    const bool wasSliding = state.mode == MovementMode::Sliding;
    const bool wasRunning = state.mode == MovementMode::WallRunning;
    const bool wasMantling = state.mode == MovementMode::Mantling;
    const bool wasAirborne = state.mode == MovementMode::Airborne;
    const bool wasInFlight = wasAirborne || wasRunning;
    const float previousGroundedTime = state.groundedTimeSeconds;
    const float tickSeconds = std::clamp(dt, 0.0F, 1.0F / 30.0F);

    if (state.crouched && !movementCommand.crouchHeld &&
        state.mode != movement::MovementMode::Sliding &&
        !dev::canStandFromCrouch(collisionWorld, previousMovementPosition, state.crouchFraction)) {
        movementCommand.crouchHeld = true;
    }
    // Defer touchdowns to the sweep even on the implicit floor. Otherwise
    // the analytic floor can spend a jump before the actual contact is known.
    state = motor.simulateForSweep(state, movementCommand,
        dt, viewForward, !world.authored && !wasInFlight);
    const bool airborneDash = wasAirborne && state.mode == MovementMode::Dashing;
    const bool sweepingInFlight = state.mode == MovementMode::Airborne ||
        state.mode == MovementMode::WallRunning || airborneDash;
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
    if (sweepingInFlight) {
        // A sweep stops just short of impact. Close that small clearance
        // on descent, but reserve step-sized ground following for walking.
        collisionQuery.snapDownDistance = 2.0F * novacore::physics::CharacterSweepQuery{}.skinWidth;
    }
    collisionQuery.enableStepUp =
        state.mode == movement::MovementMode::Grounded ||
        state.mode == movement::MovementMode::Sliding ||
        (state.mode == movement::MovementMode::Dashing && !airborneDash);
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
    // Preserve impact before clipping. Resolve the jump only after any
    // simultaneous wall contact has removed blocked horizontal velocity.
    // A fast descent can reach the ground before the wall probe detaches.
    // Capture that transition here, before resolving the contact frame.
    const bool touchingDown = wasInFlight && sweepingInFlight && stableGroundContact && state.velocity.y < 0.0F;
    const float impactSpeed = -state.velocity.y;
    if (!activeMantleInterpolation) {
        const auto contact = locomotion::wallContact(
            state, collisionWorld, collisionSample, motor.tuning(), collisionQuery.height);
        state = motor.applyWallRunContact(state, movementCommand, contact, tickSeconds);
    }
    const bool wallRunning = state.mode == MovementMode::WallRunning;
    if (stableGroundContact && state.mode == MovementMode::Sliding) {
        locomotion::applySlideSupport(state, collisionSample, motor.tuning(), tickSeconds, wasSliding);
    }
    if (!activeMantleInterpolation) {
        locomotion::clipTraversalVelocity(state, collisionSample, wasRunning);
        if (touchingDown) {
            state.lastHorizontalSpeed = std::hypot(state.velocity.x, state.velocity.z);
        }
    }
    if (stableGroundContact && state.velocity.y < 0.0F && !activeMantleInterpolation) {
        state.velocity.y = 0.0F;
    }
    const bool relaunched = touchingDown && tryBufferedLandingJump(state, motor.tuning(), tickSeconds);
    if (stableGroundContact && !relaunched && !wallRunning && !activeMantleInterpolation) {
        if (touchingDown) {
            recordLandingImpact(state, impactSpeed, motor.tuning());
            state.doubleJumpBufferRemaining = 0.0F;
        }
        state.groundJumpAvailable = true;
        state.hasDoubleJump = true;
        state.coyoteTimeRemaining = motor.tuning().coyoteTimeSeconds;
        state.airborneTimeSeconds = 0.0F;
        state.groundedTimeSeconds = touchingDown ? tickSeconds : previousGroundedTime + tickSeconds;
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
        state.slideTimeRemaining = 0.F;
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
