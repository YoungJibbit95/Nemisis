#pragma once

#include "SlideTorso.hpp"
#include "TraversalMotion.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/dev/WallRunSurface.hpp"
#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerHandConstraints.hpp"

#include <algorithm>
#include <optional>

namespace nemisis::player {

// Motor grace can outlast the panel. Only a fresh hit can anchor the glove.
[[nodiscard]] inline std::optional<SupportWall> confirmedSupportWall(
    const dev::GreyboxWorld& world, const dev::GreyboxCollisionResult& sweep,
    const movement::PlayerMovementState& motion) {
    if (motion.mode != movement::MovementMode::WallRunning || !motion.hasWallRunContact ||
        !sweep.nearWallRunSurface || sweep.wallPrimitiveId.empty()) return std::nullopt;
    const auto* panel = dev::findPrimitive(world, sweep.wallPrimitiveId);
    if (!panel || !panel->blocksMovement || !dev::canRunAlongFace(
            panel->kind, panel->center, panel->halfExtents, sweep.wallNormal, motion.position.y))
        return std::nullopt;
    return SupportWall{panel->center, panel->halfExtents, sweep.wallNormal, 1.0F};
}

inline void applyTraversalContacts(PlayerHandTargets& targets, const CharacterAnimationFrame& pose,
                                   const weapons::WeaponRuntimeState& weapon,
                                   const std::optional<SupportWall>& wall = {}) {
    // Keep established grip and interaction poses in charge of both hands.
    const float aim = std::max(pose.adsAlpha, weapon.adsAlpha);
    const float otherAction = std::max({pose.equipLowerAlpha, targets.projectSupportRelease, pose.mantleAlpha});
    const float action = std::max(pose.reloadAlpha, otherAction);
    const float free = weapon.reloading ? 0.0F : std::clamp(1.0F - std::max({aim, action, pose.fireAlpha}), 0.0F, 1.0F);
    // New contacts still follow the upper-body blend. An already returning
    // rifle support hand may finish through recoil or that layer's early
    // completion, but full weapon ADS always owns both grips.
    const float gripAim = targets.projectRifleGrip ? weapon.adsAlpha : aim;
    const bool returningToRifle = targets.projectRifleGrip && weapon.reloading && beforeSupportExchange(pose) &&
        weapon.reloadProgress < kSupportLeavesGrip && otherAction <= .001F;
    targets.allowWallWithdrawal = (returningToRifle || (!weapon.reloading && action <= .001F)) && gripAim < 1.0F &&
        (targets.projectRifleGrip || !wall || pose.fireAlpha <= .001F);
    targets.slideAlpha = pose.slideAlpha * free;
    if (targets.projectRifleGrip && pose.simulationTick && (!weapon.reloading || returningToRifle)) {
        // The fixed-step grip transfer owns the hand through recoil. A new
        // magazine target, mantle, weapon switch or full aim still wins.
        // The elbow can still be returning after the pelvis clears the
        // slide. A new wall or platform contact takes precedence.
        const float occupied = std::max({aim, returningToRifle ? otherAction : action,
                                         pose.wallRunAlpha, pose.platformThrowAlpha});
        targets.slideAlpha = std::min(pose.slideSupportAlpha, std::clamp(1.F - occupied, 0.F, 1.F));
    }
    const auto slide = pose_detail::slideBalance(pose);
    targets.slideBank = targets.projectRifleGrip ? slide.bank : 0.F;
    targets.slideLoad = targets.projectRifleGrip ? .64F * slide.glide + .36F * slide.compression : 0.F;
    const float cast = targets.projectRifleGrip ? rifleCastWeight(pose, weapon) : pose.platformThrowAlpha;
    const float castFree = targets.projectRifleGrip && liveRifleCast(pose) && !weapon.reloading
        ? std::clamp(1.F - std::max(aim, action), 0.F, 1.F) : free;
    targets.platformThrowAlpha = cast * castFree;
    targets.platformThrowPhase = pose.platformThrowPhase;
    const auto& ledge = pose.ledge;
    targets.ledge = {};
    if (ledge.brace > 0.F && targets.projectRifleGrip && !weapon.reloading &&
        targets.projectSupportRelease <= .001F && pose.equipLowerAlpha <= .001F) {
        // The player root already carries pitch, roll and a heave. Strip
        // them before fitting the wrist so the palm stays on the lip.
        const LedgeSpace space(pose);
        using novacore::math::Vec3;
        const auto& f = ledge.forward;
        const Vec3 left{f.z, 0.F, -f.x};
        const Vec3 wrist = ledge.edge + left * .245F - f * .015F + Vec3{0,.05F,0};
        targets.ledge = {space.point(wrist), space.direction(f + left * .18F),
                         space.direction({0,-1,0}), ledge.brace};
        targets.supportWall.reset();
        targets.allowWallWithdrawal = false;
        targets.slideAlpha = targets.platformThrowAlpha = 0.F;
        return;
    }
    targets.supportWall = wall;
    if (!wall) return;
    // Use the current arm frame, not the bank angle still fading from a
    // previous wall. Model +X points left, and the normal faces the player.
    const auto& arms = targets.armsWorld;
    const float inward = wall->normal.x * arms.at(0, 0) + wall->normal.z * arms.at(2, 0);
    if (targets.projectRifleGrip && inward > 0.0F) {
        targets.supportWall.reset();
        return;
    }
    const float reach = targets.projectRifleGrip ? pose.wallReachAlpha : 1.F;
    targets.supportWall->weight *= pose.wallRunAlpha * free * reach;
}

} // namespace nemisis::player
