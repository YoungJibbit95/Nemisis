#pragma once

#include "HorizontalMotion.hpp"

#include <limits>

namespace nemisis::movement::locomotion {

inline void accelerateWallRun(PlayerMovementState& state, const MovementTuning& tuning, float dt) {
    const auto tangent = state.wallRunTangent;
    const float targetSpeed = std::clamp(dotHorizontal(state.velocity, tangent),
        tuning.wallRunSpeed, tuning.wallRunMaxSpeed);
    state.velocity = approachHorizontalVelocity(state.velocity, tangent * targetSpeed,
        tuning.wallRunAcceleration, dt);
    state.velocity.y = approachFloat(state.velocity.y, tuning.wallRunVerticalTarget,
        tuning.wallRunVerticalAcceleration * dt);
}

inline void detachWallRun(PlayerMovementState& state, float cooldown) {
    stopGravityBoots(state.tech);
    state.wallRunTimeRemaining = 0.F;
    state.wallRunContactGraceRemaining = 0.F;
    state.wallRunDetachCooldownRemaining = std::max(state.wallRunDetachCooldownRemaining, cooldown);
    state.mode = MovementMode::Airborne;
    state.hasWallRunContact = false;
}

inline void expireWallRun(PlayerMovementState& state, const MovementTuning& tuning) {
    if (state.mode == MovementMode::WallRunning && state.wallRunTimeRemaining <= 0.F) {
        detachWallRun(state, tuning.wallRunDetachCooldownSeconds);
    }
}

inline void jumpFromWall(PlayerMovementState& state, const MovementTuning& tuning) {
    // A brief contact cannot award the speed of a fully accelerated run.
    // Keep the usual takeoff once that much tangential motion is available.
    const auto tangent = state.wallRunTangent;
    const float along = std::clamp(dotHorizontal(state.velocity, tangent),
        0.F, tuning.wallRunMaxSpeed);
    const float carried = std::min(along, .74F * std::max(along, tuning.wallRunSpeed));
    state.velocity =
        (tangent * carried) +
        (normalizedOrZero(state.wallRunNormal) * tuning.wallJumpImpulse) +
        novacore::math::Vec3{0.F, tuning.doubleJumpImpulse, 0.F};
    detachWallRun(state, tuning.wallRunDetachCooldownSeconds);
    state.jumpBufferRemaining = 0.F;
    state.doubleJumpBufferRemaining = 0.F;
    state.coyoteTimeRemaining = 0.F;
    state.groundJumpAvailable = false;
    state.hasDoubleJump = true;
    triggerWallJumpDetach(state.tech);
}

// Adjacent pieces of a facade may have different IDs. Follow the previous
// heading across a shallow join, but never turn a corner into a fresh entry.
inline constexpr float minWallAlignment = 0.70710678F; // 45 degrees

// Only an outward-dominant wish releases the boots. Include the 45-degree
// join and diagonal keyboard input in the run after vector normalization.
[[nodiscard]] inline bool steersOffWall(HorizontalInput input, novacore::math::Vec3 normal) {
    constexpr float outwardThreshold = minWallAlignment + 2.F * std::numeric_limits<float>::epsilon();
    return input.magnitude > .12F && dotHorizontal(input.direction, normal) > outwardThreshold;
}

inline void resolveWallRun(PlayerMovementState& state, HorizontalInput input, WallRunContact contact,
                           const MovementTuning& tuning, float dt) {
    const bool running = state.mode == MovementMode::WallRunning;
    const bool grace = running && state.wallRunContactGraceRemaining > 0.F;
    const auto normal = normalizedOrZero(horizontalVelocity(contact.available ? contact.normal : state.wallRunNormal));
    const auto axis = normalizedOrZero(horizontalVelocity(contact.available ? contact.tangent : state.wallRunTangent));
    const float along = dotHorizontal(state.velocity, axis);
    const float outward = dotHorizontal(state.velocity, running ? state.wallRunNormal : normal);
    const bool validFrame = normal.lengthSquared() > .99F && axis.lengthSquared() > .99F &&
        std::abs(dotHorizontal(normal, axis)) < .001F;
    const bool continuous = !running || dotHorizontal(normal, state.wallRunNormal) >= minWallAlignment;
    const bool speedAllowed = running || std::abs(along) >= tuning.wallRunEntryMinSpeed;
    // Standalone analytic simulations use the implicit floor. The swept
    // motor supplies measured walkable clearance at the resolved feet.
    const float clearance = contact.groundClearance.value_or(state.position.y);
    const bool allowed = (contact.available || grace) && !contact.obstructed &&
        validFrame && continuous && speedAllowed && outward <= tuning.wallRunMaxOutwardSpeed &&
        !steersOffWall(input, running ? state.wallRunNormal : normal) &&
        clearance >= tuning.wallRunMinHeight && state.wallRunDetachCooldownRemaining <= 0.F &&
        (input.magnitude > .12F || horizontalSpeed(state.velocity) >= tuning.wallRunEntryMinSpeed) &&
        (running || state.mode == MovementMode::Airborne || state.mode == MovementMode::Dashing);
    if (!allowed) {
        if (running) detachWallRun(state, tuning.wallRunDetachCooldownSeconds * .5F);
        state.hasWallRunContact = false;
        return;
    }

    state.mode = MovementMode::WallRunning;
    state.hasWallRunContact = true;
    const float heading = running ? dotHorizontal(state.wallRunTangent, axis) : along;
    const auto tangent = heading < 0.F ? axis * -1.F : axis;
    if (running && contact.available && std::abs(heading) < .99999F) {
        const float carried = dotHorizontal(state.velocity, state.wallRunTangent);
        state.velocity.x = tangent.x * carried;
        state.velocity.z = tangent.z * carried;
    }
    state.wallRunNormal = normal;
    state.wallRunTangent = tangent;
    if (contact.available) state.wallRunContactGraceRemaining = tuning.wallRunContactGraceSeconds;
    if (!running) {
        state.wallRunTimeRemaining = tuning.wallRunMaxDurationSeconds;
        triggerWallRunGravityTech(state.tech, normal);
        accelerateWallRun(state, tuning, dt);
    } else {
        keepGravityBootsActive(state.tech, normal);
    }
    state.hasDoubleJump = true;
    state.groundJumpAvailable = false;
    state.lastHorizontalSpeed = horizontalSpeed(state.velocity);
}

} // namespace nemisis::movement::locomotion
