#pragma once

#include "HorizontalMotion.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"

namespace nemisis::movement::locomotion {

// The replicated hand contact is the lip, the motor target is the landing.
// During traversal lastHorizontalSpeed holds the unassisted approach along
// the route. Velocity always describes the current segment, never the timer.
constexpr float vaultRunout = 1.F;
constexpr float edgeClearance = dev::kPlayerCapsuleRadius +
    2.F * novacore::physics::CharacterSweepQuery{}.skinWidth;

inline void abortMantle(PlayerMovementState& state) {
    state.mode = MovementMode::Airborne;
    state.mantleTimeRemaining = state.mantleProgressSeconds = 0.F;
    state.groundJumpAvailable = false;
    state.coyoteTimeRemaining = state.groundedTimeSeconds = 0.F;
    state.velocity = {};
    state.lastHorizontalSpeed = 0.F;
    state.tech.mantleClimbSeconds = state.tech.mantleReachSeconds = 0.F;
}

struct MantlePath {
    novacore::math::Vec3 start, end, forward;
    float top, distance, runIn, lift, transfer, entrySpeed, lipSpeed, exitSpeed;
    bool vault, running;

    [[nodiscard]] float duration() const { return lift + transfer; }

    [[nodiscard]] novacore::math::Vec3 positionAt(float seconds) const {
        const auto ease = [](float t) { return t * t * (3.F - 2.F * t); };
        const float rise = clamp01(seconds / lift);
        const float across = clamp01((seconds - lift) / transfer);
        // Hermite tangents in metres per second. Both spans share the
        // lip velocity, including zero on a pull-up against the face.
        const auto span = [&](float t, float length, float dt, float in, float out) {
            return length * ease(t) + dt * t * (1.F - t) * (in * (1.F - t) - out * t);
        };
        float travel = span(rise, runIn, lift, entrySpeed, lipSpeed) +
            span(across, distance - runIn, transfer, lipSpeed, exitSpeed);
        if (!vault) {
            // Ease the pull-up into a coast. This quartic term leaves
            // both end tangents intact and cancels terminal acceleration
            // where the carried speed permits it.
            const float carry = exitSpeed * transfer;
            const float bend = std::min(3.F * carry, 3.F * (distance - runIn) - 2.F * carry);
            const float weight = across * (1.F - across);
            travel += bend * weight * weight;
        }
        auto feet = start + forward * travel;
        // Observer estimate when only a compact remote pose is available.
        const float up = running ? rise * (1.5F - .5F * rise * rise) : ease(rise);
        feet.y = std::lerp(start.y, top, up);
        if (vault && travel > distance - vaultRunout) {
            const float down = clamp01(1.F - (distance - travel) / vaultRunout);
            feet.y = std::lerp(top, end.y, ease(down));
        }
        return feet;
    }

    void advance(PlayerMovementState& state, float elapsed, float dt) const {
        const auto from = state.position;
        const float previousSpeed = state.velocity.y;
        state.position = positionAt(elapsed);
        state.velocity = (state.position - from) * (1.F / dt);
        if (elapsed >= lift) return;

        // Fit the remaining vertical cubic from the confirmed height and
        // tangent. A catch starts at rest, an upward jump keeps its rise.
        // These two values also survive an owner snapshot in mid-lift.
        const float remaining = lift - elapsed + dt;
        const float t = dt / remaining;
        const float gap = std::max(0.F, top - from.y);
        const float speed = std::clamp(previousSpeed, 0.F, 3.F * gap / remaining);
        state.position.y = from.y + gap * t * t * (3.F - 2.F * t) + speed * dt * (1.F - t) * (1.F - t);
        state.velocity.y = (1.F - t) * (6.F * gap * t / remaining + speed * (1.F - 3.F * t));
    }
};

[[nodiscard]] inline MantlePath mantlePath(const PlayerMovementState& state, const MovementTuning& tuning,
                                          float tick = 1.F / 60.F) {
    const auto start = state.mantleStartPosition;
    const auto end = state.mantleTargetPosition;
    const auto lip = state.tech.mantleTargetPosition;
    const auto forward = normalizedOrZero(horizontalVelocity(end - start));
    const float distance = horizontalSpeed(end - start);
    const float halfTime = std::max(.001F, tuning.mantleDurationSeconds * .5F);
    const float riseTime = 1.5F * (lip.y - start.y) / std::max(1.F, tuning.jumpVelocity);
    // Fit the crossing to whole simulation ticks. Spending just the
    // fractional remainder on the last tick otherwise stalls the boots
    // for a frame before returning the requested exit velocity.
    const auto crossingTime = [tick](float lift, float transfer) {
        return tick > 0.F ? std::ceil((lift + transfer) / tick) * tick - lift : transfer;
    };
    if (lip.y > end.y && state.lastHorizontalSpeed > 0.F) {
        const float speed = state.lastHorizontalSpeed * .9F;
        const float runIn = std::max(0.F, dotHorizontal(lip - start, forward) - edgeClearance);
        const float lift = std::max({halfTime, riseTime, runIn / speed});
        // A short approach may require braking all the way to rest.
        // Limit tangents by available distance to keep the curve monotone
        // and extend the transfer instead of buying back time with a boost.
        const float entry = std::min(state.lastHorizontalSpeed, 2.F * runIn / lift);
        const float lipSpeed = std::min(speed, 1.5F * runIn / lift);
        const float transfer = (distance - runIn) / std::lerp(speed, lipSpeed, .25F);
        return {start, end, forward, lip.y, distance, runIn, lift, crossingTime(lift, transfer),
                entry, lipSpeed, speed, true, true};
    }
    const float lift = std::max(halfTime, riseTime);
    const float gap = dotHorizontal(start - lip, state.mantleNormal) - edgeClearance;
    const float runIn = std::clamp(gap, 0.F, .5F * state.lastHorizontalSpeed * lift);
    const float limit = std::max(1.F, std::min(tuning.sprintSpeed, tuning.maxValidatedHorizontalSpeed));
    const float transfer = crossingTime(lift, std::max(halfTime, 1.5F * (distance - runIn) / limit));
    return {start, end, forward, end.y, distance, runIn, lift, transfer,
            std::min(state.lastHorizontalSpeed, 3.F * runIn / lift), 0.F,
            std::min(state.lastHorizontalSpeed * .45F, (distance - runIn) / transfer),
            false, state.lastHorizontalSpeed > tuning.walkSpeed};
}

} // namespace nemisis::movement::locomotion
