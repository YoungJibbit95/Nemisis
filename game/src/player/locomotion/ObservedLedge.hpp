#pragma once

#include "../../movement/surfaces/MantleClearance.hpp"
#include "nemisis/player/PlayerAnimation.hpp"

namespace nemisis::player {

// Match snapshots encode ADS as a bit. Keep that edge in adsHeld for
// events, but let adsBlend raise the rifle without a full-weight override
// on sprint carry or the final pose. Seed a player first seen aiming.
inline void prepareObservedRifleAds(CharacterAnimationState& state, CharacterAnimationInput& input) {
    if (input.weapon.weaponId != "ar_01") return;
    if (!state.simulationTick) state.adsBlend = input.adsHeld ? 1.F : 0.F;
    input.weapon.adsAlpha = 0.F;
}

// Remote snapshots carry mode, feet and velocity, but the full traversal
// record only travels to its owner. Resolve the matching static lip once
// at entry. Neither the collision world nor the received state is modified.
[[nodiscard]] inline CharacterAnimationFrame updateObservedCharacterAnimation(
    CharacterAnimationState& state, const CharacterAnimationInput& input,
    const movement::PlayerMovementState& remote, const movement::MovementTuning& tuning,
    const novacore::physics::PhysicsWorld& world, novacore::math::Vec3 feet) {
    using namespace movement::locomotion;
    if (remote.mode != movement::MovementMode::Mantling || remote.mantleTimeRemaining > 0.F) {
        return updateCharacterAnimation(state, input, remote, tuning);
    }

    auto& candidate = state.observedLedge;
    if (state.previousMode != movement::MovementMode::Mantling) {
        candidate = {};
        const auto travel = horizontalVelocity(remote.velocity);
        const auto forward = horizontalSpeed(travel) > .1F ? normalizedOrZero(travel) : input.facingForward;
        const float height = dev::playerCapsuleHeight(remote.crouchFraction);
        const auto lip = world.probeMantle({feet, forward, dev::kPlayerCapsuleRadius, height,
                                            tuning.mantleMaxRange, .01F, tuning.mantleMaxHeight});
        if (lip.hit) {
            dev::GreyboxCollisionResult hit{};
            hit.position = feet;
            hit.mantleObstaclePoint = lip.obstaclePoint;
            hit.mantleNormal = lip.normal;
            hit.mantleTargetPosition = lip.targetPosition;
            hit.mantlePrimitiveId = lip.colliderId;
            PlayerInputCommand along{};
            along.move = {-lip.normal.x, -lip.normal.z};
            const auto approach = horizontalSpeed(state.previousTravel) > .1F ? state.previousTravel : travel;
            candidate = planMantle(world, hit, tuning, along, approach, height, true, true);
            state.observedEntry = feet;
        }
    }
    if (!candidate.available || !candidate.obstaclePoint) return updateCharacterAnimation(state, input, remote, tuning);

    auto sample = remote;
    sample.position = feet;
    sample.mantleStartPosition = state.observedEntry;
    sample.mantleTargetPosition = candidate.targetPosition;
    sample.mantleNormal = sample.tech.mantleNormal = candidate.normal;
    sample.tech.mantleTargetPosition = *candidate.obstaclePoint;
    sample.lastHorizontalSpeed = candidate.approachSpeed;
    const auto path = mantlePath(sample, tuning);
    // Both the rise and the forward segment are monotone. Ignore the
    // downward component of the runout so a vault cannot rewind its arms.
    const auto progress = [&](novacore::math::Vec3 position) {
        const float distance = dotHorizontal(position - path.start, path.forward);
        return distance + (path.vault && distance >= path.distance - vaultRunout ? path.top : position.y);
    };
    const float target = progress(feet);
    float lo = 0.F, hi = path.duration();
    for (int i = 0; i < 15; ++i) {
        const float t = .5F * (lo + hi);
        if (progress(path.positionAt(t)) < target) lo = t;
        else hi = t;
    }
    sample.mantleTimeRemaining = path.duration() - lo;
    sample.mantleProgressSeconds = tuning.mantleDurationSeconds * lo / path.duration();
    return updateCharacterAnimation(state, input, sample, tuning);
}

} // namespace nemisis::player
