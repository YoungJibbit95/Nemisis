#pragma once

#include "../locomotion/Mantle.hpp"

namespace nemisis::movement::locomotion {

constexpr float mantleSkin = novacore::physics::CharacterSweepQuery{}.skinWidth;
[[nodiscard]] inline bool reachedMantlePosition(novacore::math::Vec3 actual, novacore::math::Vec3 planned) {
    return (actual - planned).lengthSquared() <= mantleSkin * mantleSkin;
}

[[nodiscard]] inline auto mantleSupport(const novacore::physics::PhysicsWorld& world,
    novacore::math::Vec3 feet, float height, float down = 0.F, float radius = dev::kPlayerCapsuleRadius) {
    novacore::physics::CharacterQuery probe;
    probe.position = feet;
    probe.radius = radius;
    probe.height = height;
    probe.snapDownDistance = down;
    probe.enableStepUp = false;
    return world.resolveCharacter(probe);
}

// Probe the original lip independently of the current view. An empty space
// after the supporting box moved would otherwise pass every movement sweep.
[[nodiscard]] inline bool mantleSupported(const novacore::physics::PhysicsWorld& world,
    novacore::math::Vec3 lip, novacore::math::Vec3 end, float height) {
    using novacore::physics::SurfaceKind;
    const auto hand = mantleSupport(world, lip, height, 0.F, .01F);
    if (!hand.grounded || hand.blocked || hand.groundVelocity.lengthSquared() != 0.F ||
        (hand.groundKind != SurfaceKind::Ledge && hand.groundKind != SurfaceKind::Cover)) return false;
    const auto landing = mantleSupport(world, end, height);
    if (!landing.grounded || landing.blocked || !reachedMantlePosition(landing.position, end) ||
        landing.groundVelocity.lengthSquared() != 0.F) return false;
    // Full capsule clearance alone permits support by the extreme rim.
    // Keep checking under the boots right through the final transfer.
    const auto centre = mantleSupport(world, end, height, 0.F, .01F);
    return centre.grounded && !centre.blocked && centre.groundVelocity.lengthSquared() == 0.F &&
        (lip.y > end.y || centre.groundColliderId == hand.groundColliderId);
}

[[nodiscard]] inline bool mantleSegmentClear(const novacore::physics::PhysicsWorld& world,
    novacore::math::Vec3 from, novacore::math::Vec3 to, float height) {
    novacore::physics::CharacterSweepQuery query;
    query.height = height;
    query.radius = dev::kPlayerCapsuleRadius;
    query.enableStepUp = false;
    query.enableGroundSnap = false;
    query.startPosition = from;
    query.desiredDisplacement = to - from;
    const auto swept = world.sweepCharacter(query);
    return !swept.hit && reachedMantlePosition(swept.startPosition, from) &&
        reachedMantlePosition(swept.resolve.position, to);
}

[[nodiscard]] inline MantleCandidate planMantle(const novacore::physics::PhysicsWorld& world,
    const dev::GreyboxCollisionResult& hit, const MovementTuning& tuning, const player::PlayerInputCommand& cmd,
    novacore::math::Vec3 velocity, float height, bool canCatch, bool canRun) {
    const auto start = hit.position;
    const auto lip = hit.mantleObstaclePoint;
    const auto forward = hit.mantleNormal * -1.F;
    const float reach = dotHorizontal(lip - start, forward);
    const auto input = horizontalInput(cmd.move);
    const float drive = input.magnitude * dotHorizontal(input.direction, forward);
    const float speed = std::clamp(dotHorizontal(velocity, forward), 0.F, tuning.maxValidatedHorizontalSpeed);
    const bool running = canRun && drive > .5F && speed > tuning.walkSpeed;
    if ((!canCatch && !running) || drive < -.1F || dotHorizontal(velocity, forward) < -.1F ||
        horizontalSpeed(lip - start) > tuning.mantleMaxRange + mantleSkin ||
        reach < dev::kPlayerCapsuleRadius - mantleSkin) return {};

    const auto* box = world.findStaticCollider(hit.mantlePrimitiveId);
    if (!box || box->velocity.lengthSquared() != 0.F) return {};
    auto end = hit.mantleTargetPosition;
    const float depth = 2.F * dotHorizontal(box->center - lip, forward);
    // Measure against the takeoff floor. At the apex of a jump even a tall
    // wall can be only a few centimetres above the feet.
    constexpr float maxVaultHeight = 1.05F;
    constexpr float maxVaultDepth = 1.8F;
    // Rotating a box into world space can put an exact threshold a
    // fraction of a millimetre over the limit. Use the sweep tolerance.
    if (running && depth > 0.F && depth <= maxVaultDepth + mantleSkin) {
        const auto floor = mantleSupport(world, start, height, tuning.mantleMaxHeight);
        if (floor.grounded && lip.y - floor.groundHeight <= maxVaultHeight + mantleSkin) {
            // A glancing probe can see a corner off to the side. The chosen
            // route itself must cross this obstacle, including rotated cover.
            auto middle = start + forward * (reach + .5F * depth);
            middle.y = lip.y;
            const auto across = mantleSupport(world, middle, height, 0.F, .01F);
            if (!across.grounded || across.groundColliderId != hit.mantlePrimitiveId) return {};
            end = start + forward * (reach + depth + edgeClearance + vaultRunout);
            end.y = floor.groundHeight;
            // Require ground under the centre, not just a sliver of contact
            // at the capsule rim. Never convert a blocked vault to a climb.
            const auto back = mantleSupport(world, end, height, dev::GreyboxCollisionQuery{}.snapDownDistance, .01F);
            if (!back.grounded || back.blocked || back.groundColliderId == hit.mantlePrimitiveId) return {};
            end.y = back.groundHeight;
            const auto foot = end - forward * vaultRunout;
            if (!mantleSegmentClear(world, foot, end, height)) return {};
        }
    }
    const novacore::math::Vec3 raised{start.x, lip.y, start.z};
    const novacore::math::Vec3 above{end.x, lip.y, end.z};
    if (!mantleSupported(world, lip, end, height) ||
        !mantleSegmentClear(world, start, raised, height) ||
        !mantleSegmentClear(world, raised, above, height)) return {};
    return {true, end, hit.mantleNormal, lip, speed};
}

} // namespace nemisis::movement::locomotion
