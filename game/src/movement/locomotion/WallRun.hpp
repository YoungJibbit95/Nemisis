#pragma once

#include "HorizontalMotion.hpp"

#include <limits>

namespace nemisis::movement::locomotion {

inline constexpr float wallInputThreshold = .12F;

// Project the stick onto the carried heading, independent of which way
// the wall was authored. Leaning into the panel is not a request to stop.
[[nodiscard]] inline float wallDrive(HorizontalInput input, novacore::math::Vec3 tangent) {
    const float counter = -input.magnitude * dotHorizontal(input.direction, tangent);
    return 1.F - clamp01((counter - wallInputThreshold) / (1.F - wallInputThreshold));
}

inline void accelerateWallRun(PlayerMovementState& state, HorizontalInput input, const MovementTuning& tuning, float dt) {
    const auto tangent = state.wallRunTangent;
    const float targetSpeed = std::clamp(dotHorizontal(state.velocity, tangent),
        tuning.wallRunSpeed, tuning.wallRunMaxSpeed) * wallDrive(input, tangent);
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
    // The departure face only belongs to this flight. Ground support
    // starts a new line even when the next command immediately jumps.
    if (state.mode == MovementMode::Grounded || state.mode == MovementMode::Sliding) {
        state.wallRunNormal = state.wallRunTangent = {};
    }
    if (state.mode == MovementMode::WallRunning && state.wallRunTimeRemaining <= 0.F) {
        detachWallRun(state, tuning.wallRunDetachCooldownSeconds);
    }
}

inline void jumpFromWall(PlayerMovementState& state, const MovementTuning& tuning, HorizontalInput input) {
    // A brief contact cannot award the speed of a fully accelerated run.
    // Keep the usual takeoff once that much tangential motion is available.
    const auto tangent = state.wallRunTangent;
    const float along = std::clamp(dotHorizontal(state.velocity, tangent),
        0.F, tuning.wallRunMaxSpeed);
    const float carried = std::min(along, .74F * std::max(along, tuning.wallRunSpeed));
    // A diagonal away and back redirects the earned tangent. Pure braking
    // and ordinary forward takeoffs retain their existing carry. The
    // normal impulse and the total available energy do not grow with input.
    const auto normal = normalizedOrZero(state.wallRunNormal);
    const float away = std::max(0.F, dotHorizontal(input.direction, normal));
    const float back = std::max(0.F, -dotHorizontal(input.direction, tangent));
    const float reversal = clamp01(2.F * away * back * input.magnitude);
    state.velocity =
        (tangent * std::lerp(carried, -carried, reversal)) +
        (normal * tuning.wallJumpImpulse) +
        novacore::math::Vec3{0.F, tuning.doubleJumpImpulse, 0.F};
    detachWallRun(state, tuning.wallRunDetachCooldownSeconds);
    state.jumpBufferRemaining = 0.F;
    state.doubleJumpBufferRemaining = 0.F;
    state.coyoteTimeRemaining = 0.F;
    state.groundJumpAvailable = false;
    // The departure normal remains for the side lock. This stride and
    // any late-jump tangent have now been spent.
    state.wallRunTangent = {};
    triggerWallJumpDetach(state.tech);
}

// Adjacent pieces of a facade may have different IDs. Follow the previous
// heading across a shallow join, but never turn a corner into a fresh entry.
inline constexpr float minWallAlignment = 0.70710678F; // 45 degrees

// Only an outward-dominant wish releases the boots. Include the 45-degree
// join and diagonal keyboard input in the run after vector normalization.
[[nodiscard]] inline bool steersOffWall(HorizontalInput input, novacore::math::Vec3 normal) {
    constexpr float outwardThreshold = minWallAlignment + 2.F * std::numeric_limits<float>::epsilon();
    return input.magnitude > wallInputThreshold && dotHorizontal(input.direction, normal) > outwardThreshold;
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
    const float heading = running ? dotHorizontal(state.wallRunTangent, axis) : along;
    const auto tangent = heading < 0.F ? axis * -1.F : axis;
    // Let a supported runner brake down to the entry threshold. Reject
    // a new catch against the stick, including after the detach cooldown.
    // Test the old tangent before transporting it across a shallow join.
    const float drive = wallDrive(input, running ? state.wallRunTangent : tangent);
    const float minimum = tuning.wallRunEntryMinSpeed;
    const bool speedAllowed = running
        ? drive == 1.F || dotHorizontal(state.velocity, state.wallRunTangent) >= minimum
        : std::abs(along) >= minimum && (drive == 1.F || tuning.wallRunSpeed * drive >= minimum);
    // Standalone analytic simulations use the implicit floor. The swept
    // motor supplies measured walkable clearance at the resolved feet.
    const float clearance = contact.groundClearance.value_or(state.position.y);
    // The detach lock belongs to the departure side. A real approach
    // to the opposite face can catch before that lock would expire.
    const float alignment = dotHorizontal(normal, state.wallRunNormal);
    const bool opposite = !running && contact.available &&
        alignment <= -minWallAlignment && outward < 0.F;
    // Loss of support clears the visible wall timer. On reacquisition
    // bound it by the remaining flight budget, including time across gaps.
    const bool returning = !running && state.wallRunNormal.lengthSquared() > .99F;
    const bool spentSide = returning && state.wallRunTangent.lengthSquared() == 0.F &&
        alignment >= minWallAlignment;
    const float remaining = tuning.wallRunMaxDurationSeconds - (returning ? state.airborneTimeSeconds : 0.F);
    const bool allowed = (contact.available || grace) && !contact.obstructed &&
        !state.tech.wallJumpDetachTriggered && !spentSide && remaining > 0.F &&
        validFrame && continuous && speedAllowed && outward <= tuning.wallRunMaxOutwardSpeed &&
        !steersOffWall(input, running ? state.wallRunNormal : normal) &&
        clearance >= tuning.wallRunMinHeight && (state.wallRunDetachCooldownRemaining <= 0.F || opposite) &&
        (input.magnitude > wallInputThreshold || horizontalSpeed(state.velocity) >= tuning.wallRunEntryMinSpeed) &&
        (running || state.mode == MovementMode::Airborne || state.mode == MovementMode::Dashing);
    if (!allowed) {
        if (running) detachWallRun(state, tuning.wallRunDetachCooldownSeconds * .5F);
        state.hasWallRunContact = false;
        return;
    }

    state.mode = MovementMode::WallRunning;
    state.hasWallRunContact = true;
    if (running && contact.available && std::abs(heading) < .99999F) {
        const float carried = dotHorizontal(state.velocity, state.wallRunTangent);
        state.velocity.x = tangent.x * carried;
        state.velocity.z = tangent.z * carried;
    }
    state.wallRunNormal = normal;
    state.wallRunTangent = tangent;
    if (contact.available) state.wallRunContactGraceRemaining = tuning.wallRunContactGraceSeconds;
    if (!running) {
        state.wallRunDetachCooldownRemaining = 0.F;
        // Take up inward motion at the catch. Its magnitude never becomes
        // tangential speed, even when crossing a narrow gap at full impulse.
        if (outward < 0.F) {
            state.velocity.x = axis.x * along;
            state.velocity.z = axis.z * along;
        }
        state.wallRunTimeRemaining = remaining;
        triggerWallRunGravityTech(state.tech, normal);
        // A recatch may remove inward velocity. Its first powered stride
        // starts next tick, without refunding an already spent HoloStep.
        if (!returning) {
            state.hasDoubleJump = true;
            accelerateWallRun(state, input, tuning, dt);
        }
    } else {
        keepGravityBootsActive(state.tech, normal);
    }
    state.groundJumpAvailable = false;
    state.lastHorizontalSpeed = horizontalSpeed(state.velocity);
}

} // namespace nemisis::movement::locomotion
