#include "nemisis/movement/FacilityMotor.hpp"
#include "LandingImpact.hpp"
#include "abilities/HoloStep.hpp"
#include "surfaces/MantleClearance.hpp"
#include "surfaces/TraversalResponse.hpp"
#include "surfaces/WallFaces.hpp"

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

// A departure must at least clear the same skin that counts as a landing.
// A real jump can still hit a low beam farther up the arc.
constexpr float landingClearance = 2.F * novacore::physics::CharacterSweepQuery{}.skinWidth;
[[nodiscard]] bool canRelaunch(const novacore::physics::PhysicsWorld& world,
                               novacore::math::Vec3 feet, float height, float rise) {
    novacore::physics::CharacterSweepQuery probe;
    probe.startPosition = feet;
    probe.radius = dev::kPlayerCapsuleRadius;
    probe.height = height;
    probe.desiredDisplacement.y = rise;
    probe.enableGroundSnap = false;
    probe.enableStepUp = false;
    const auto swept = world.sweepCharacter(probe);
    return !swept.ceilingHit || swept.appliedDisplacement.y > landingClearance;
}

[[nodiscard]] bool inFlight(MovementMode from, MovementMode to) {
    return to == MovementMode::Airborne || to == MovementMode::WallRunning ||
        (to == MovementMode::Dashing && (from == MovementMode::Airborne || from == MovementMode::WallRunning));
}

[[nodiscard]] dev::GreyboxCollisionQuery movementSweep(const PlayerMovementState& start,
    const PlayerMovementState& desired, const MovementTuning& tuning, novacore::math::Vec3 viewForward) {
    dev::GreyboxCollisionQuery query{};
    query.position = desired.position;
    query.previousPosition = start.position;
    query.height = dev::playerCapsuleHeight(desired.crouchFraction);
    query.mantleForward = viewForward;
    query.mantleMaxDistance = tuning.mantleMaxRange;
    query.mantleMinHeight = query.maxStepHeight + 0.02F;
    if (start.mode == MovementMode::Grounded && desired.mode == MovementMode::Airborne) {
        // The probe runs at the swept feet, one jump sample above takeoff.
        // Keep the same minimum hurdle height as on the approach.
        query.mantleMinHeight -= std::max(0.F, desired.position.y - start.position.y);
    }
    query.mantleMaxHeight = tuning.mantleMaxHeight;
    query.wallProbeDistance = tuning.wallRunProbeDistance;
    query.useSweep = true;
    const bool flying = inFlight(start.mode, desired.mode);
    query.enableStepUp = desired.mode == MovementMode::Grounded || desired.mode == MovementMode::Sliding ||
        (desired.mode == MovementMode::Dashing && !flying);
    if (flying) {
        // Disabling snap still allows 1 mm of downward correction. Request
        // zero reach until descent, even on the last tick of ascent.
        query.enableGroundSnap = true;
        query.snapDownDistance = desired.velocity.y < 0.F ? landingClearance : 0.F;
    } else {
        query.enableGroundSnap = desired.mode != MovementMode::Mantling && desired.velocity.y <= .05F;
    }
    return query;
}

[[nodiscard]] dev::GreyboxCollisionResult sweepMantleTick(const dev::GreyboxWorld& world,
    const novacore::physics::PhysicsWorld& physics, dev::GreyboxCollisionQuery query, float top) {
    const auto from = query.previousPosition;
    const auto to = query.position;
    query.enableStepUp = query.enableGroundSnap = false;
    if ((from.y == top || to.y == top) && from.y != to.y && (from.x != to.x || from.z != to.z)) {
        // A tick can cross either edge. Lift before crossing the front face
        // and cross the rear face before descending, never sweep the chord.
        query.position = to.y > from.y ? novacore::math::Vec3{from.x, top, from.z}
                                       : novacore::math::Vec3{to.x, top, to.z};
        auto corner = dev::resolveGreyboxPlayerCollision(world, physics, query);
        if (corner.sweepHit || corner.blocked ||
            !locomotion::reachedMantlePosition(corner.position, query.position)) return corner;
        query.previousPosition = corner.position;
        query.position = to;
    }
    return dev::resolveGreyboxPlayerCollision(world, physics, query);
}

}

dev::GreyboxCollisionResult stepFacilityMotor(PlayerMovementState& state, const MovementSystem& motor,
    const dev::GreyboxWorld& world, const novacore::physics::PhysicsWorld& collisionWorld,
    player::PlayerInputCommand movementCommand, novacore::math::Vec3 viewForward, float dt) {
    const auto previousMovementPosition = state.position;
    const auto incomingVelocity = state.velocity;
    const bool wasSliding = state.mode == MovementMode::Sliding;
    const bool wasRunning = state.mode == MovementMode::WallRunning;
    const bool wasMantling = state.mode == MovementMode::Mantling;
    const bool wasAirborne = state.mode == MovementMode::Airborne;
    const bool wasInFlight = wasAirborne || wasRunning || wasMantling;
    const float previousGroundedTime = state.groundedTimeSeconds;
    const float tickSeconds = std::clamp(dt, 0.0F, 1.0F / 30.0F);

    if (state.crouched && !movementCommand.crouchHeld &&
        state.mode != movement::MovementMode::Sliding &&
        !dev::canStandFromCrouch(collisionWorld, previousMovementPosition, state.crouchFraction)) {
        movementCommand.crouchHeld = true;
    }
    // Defer touchdowns to the sweep even on the implicit floor. Otherwise
    // the analytic floor can spend a jump before the actual contact is known.
    const bool legacyFloor = !world.authored && !wasInFlight;
    auto desired = motor.simulateForSweep(state, movementCommand, dt, viewForward, legacyFloor);
    auto collisionQuery = movementSweep(state, desired, motor.tuning(), viewForward);
    const bool followingMantle = wasMantling &&
        (desired.mode == MovementMode::Mantling || desired.mode == MovementMode::Grounded);
    if (followingMantle && !locomotion::mantleSupported(collisionWorld, state.tech.mantleTargetPosition,
            state.mantleTargetPosition, collisionQuery.height)) {
        locomotion::abortMantle(desired);
        collisionQuery.position = previousMovementPosition;
    }
    const auto sweep = [&] {
        auto hit = dev::resolveGreyboxPlayerCollision(world, collisionWorld, collisionQuery);
        if (!hit.grounded && inFlight(state.mode, desired.mode)) {
            hit.nearWallRunSurface = locomotion::supportedWallFace(collisionWorld, hit, state,
                locomotion::horizontalInput(movementCommand.move));
            // A stride can clip the lip of an offset module and slide just
            // beyond it. Use the actual clipping plane for this step if
            // the probe confirms the same surface on the far side.
            if (wasRunning && hit.nearWallRunSurface && hit.sweepHit &&
                hit.sweepPrimitiveId == hit.wallPrimitiveId && std::abs(hit.sweepNormal.y) < .001F &&
                locomotion::dotHorizontal(hit.sweepNormal, state.wallRunNormal) >= locomotion::minWallAlignment &&
                locomotion::dotHorizontal(hit.sweepNormal, hit.wallNormal) >= locomotion::minWallAlignment) {
                hit.wallNormal = hit.sweepNormal;
                hit.wallTangent = {-hit.wallNormal.z, 0, hit.wallNormal.x};
            }
        }
        return hit;
    };
    auto collisionSample = followingMantle ? sweepMantleTick(world, collisionWorld, collisionQuery,
        state.tech.mantleTargetPosition.y) : sweep();
    const bool lostStride = wasRunning && desired.mode == MovementMode::WallRunning &&
        state.wallRunContactGraceRemaining >= motor.tuning().wallRunContactGraceSeconds &&
        !collisionSample.nearWallRunSurface && !collisionSample.grounded && !collisionSample.blocked &&
        !collisionSample.ceilingHit;
    if (lostStride && collisionSample.wallPrimitiveId.empty() &&
        locomotion::followBend(collisionWorld, state, collisionQuery)) {
        collisionSample = sweep();
    }
    if (lostStride && !collisionSample.nearWallRunSurface) {
        // The last confirmed stride predicted support beyond the edge.
        // Sweep the ballistic path from the same feet, including its
        // vertical drop. Keep the jump grace and advance timers only once.
        desired.velocity = locomotion::clampHorizontalSpeed(state.velocity, motor.tuning().maxValidatedHorizontalSpeed);
        desired.velocity.y += motor.tuning().gravity * tickSeconds;
        desired.position = previousMovementPosition + desired.velocity * tickSeconds;
        collisionQuery = movementSweep(state, desired, motor.tuning(), viewForward);
        collisionSample = sweep();
    }
    if ((wasSliding || state.mode == MovementMode::Grounded) &&
        desired.mode == MovementMode::Airborne && desired.velocity.y > 0.F &&
        collisionSample.ceilingHit && collisionSample.appliedDisplacement.y <= landingClearance) {
        // Recompute from the original tick, so a denied slide jump neither
        // awards the exit boost nor moves the feet by the boosted distance.
        movementCommand.jumpPressed = movementCommand.doubleJumpPressed = false;
        state.jumpBufferRemaining = state.doubleJumpBufferRemaining = 0.F;
        desired = motor.simulateForSweep(state, movementCommand, dt, viewForward, legacyFloor);
        collisionQuery = movementSweep(state, desired, motor.tuning(), viewForward);
        collisionSample = sweep();
    }
    const bool sweepingInFlight = inFlight(state.mode, desired.mode);
    state = desired;
    state.position = collisionSample.position;
    if (followingMantle && (collisionSample.sweepHit || collisionSample.blocked ||
        (state.mode == MovementMode::Grounded && !collisionSample.grounded) ||
        !locomotion::reachedMantlePosition(state.position, collisionQuery.position))) {
        locomotion::abortMantle(state);
    }
    if (!wasMantling && !state.tech.wallJumpDetachTriggered && !collisionSample.ceilingHit &&
        collisionSample.mantleCandidate && (movementCommand.mantlePressed || movementCommand.mantleHeld ||
            movementCommand.jumpPressed || movementCommand.jumpHeld)) {
        const bool canCatch = (state.mode == MovementMode::Airborne || state.mode == MovementMode::WallRunning) &&
            state.velocity.y <= motor.tuning().jumpVelocity * .5F;
        const bool canRun = !wasSliding && !state.tech.doubleJumpPlatformThrown &&
            (state.mode == MovementMode::Grounded || state.mode == MovementMode::Airborne);
        const auto plan = locomotion::planMantle(collisionWorld, collisionSample, motor.tuning(), movementCommand,
            incomingVelocity, movementCommand.crouchHeld ? collisionQuery.height : dev::kPlayerStandingHeight,
            canCatch, canRun);
        if (plan.available) {
            // Only velocity that survived the sweep can enter the lift.
            if (tickSeconds > 0.F) state.velocity = (state.position - previousMovementPosition) * (1.F / tickSeconds);
            state = motor.applyMantleCandidate(state, movementCommand, plan, dt);
        }
    }
    const bool activeMantleInterpolation =
        state.mode == movement::MovementMode::Mantling &&
        state.mantleTimeRemaining > 0.0F;
    // A flush contact at the apex is not yet a landing.
    const bool stableGroundContact = collisionSample.grounded && state.mode != MovementMode::Mantling &&
        (sweepingInFlight ? state.velocity.y < 0.F : state.velocity.y <= .08F);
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
        if (!contact.available && state.mode == MovementMode::WallRunning) {
            // A measured edge ends support immediately. Keep only the
            // existing jump window and last frame for a late takeoff.
            const float grace = state.wallRunContactGraceRemaining;
            locomotion::detachWallRun(state, motor.tuning().wallRunDetachCooldownSeconds * .5F);
            state.wallRunContactGraceRemaining = grace;
        }
    }
    const bool wallRunning = state.mode == MovementMode::WallRunning;
    if (stableGroundContact && state.mode == MovementMode::Sliding) {
        locomotion::applySlideSupport(state, collisionSample, motor.tuning(), tickSeconds, wasSliding, movementCommand);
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
    if (touchingDown && state.jumpBufferRemaining > 0.F &&
        !canRelaunch(collisionWorld, state.position, collisionQuery.height, motor.tuning().jumpVelocity * tickSeconds)) {
        state.jumpBufferRemaining = 0.F;
    }
    const bool relaunched = touchingDown && tryBufferedLandingJump(state, motor.tuning(), tickSeconds);
    if (stableGroundContact && !relaunched && !wallRunning && !activeMantleInterpolation) {
        state.wallRunContactGraceRemaining = 0.F;
        if (touchingDown) {
            recordLandingImpact(state, impactSpeed, motor.tuning());
        }
        state.doubleJumpBufferRemaining = 0.0F;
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
            if (state.landedThisTick && motor.tryBeginBufferedSlide(state, movementCommand)) {
                // A snap or a wall-first sweep has no measured ground time.
                if (collisionSample.sweepHit && collisionSample.sweepNormal.y >= collisionQuery.walkableSlopeCosine) {
                    locomotion::steerSlideLanding(state, dev::detail::clipRampWalls(incomingVelocity, collisionSample),
                        locomotion::horizontalInput(movementCommand.move), motor.tuning(), tickSeconds,
                        locomotion::clamp01(1.F - collisionSample.sweepFraction));
                }
                if (collisionSample.onRamp) {
                    applySlideLanding(state.velocity, collisionSample.groundNormal, impactSpeed, motor.tuning());
                }
                // Neither the turn nor the downhill component can reopen
                // a wall plane that was clipped in the touchdown sweep.
                locomotion::clipTraversalVelocity(state, collisionSample, wasRunning);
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
            if (!state.holoStep.active && state.tech.energyPlatformSeconds > 0.F) {
                // Only orient the light at the solved boot crossing. A wall
                // probe or a corrected player position is not the support.
                novacore::physics::CharacterQuery probe;
                probe.position = state.tech.energyPlatformCenter;
                probe.radius = .025F;
                probe.height = .05F;
                probe.wallProbeDistance = 0.F;
                probe.snapDownDistance = 4.F;
                probe.enableStepUp = false;
                const auto support = collisionWorld.resolveCharacter(probe);
                if (support.grounded && support.groundNormal.y >= probe.walkableSlopeCosine)
                    state.tech.energyPlatformNormal = support.groundNormal;
            }
        } else {
            cancelHoloStep(state);
        }
    }
    return collisionSample;
}
}
