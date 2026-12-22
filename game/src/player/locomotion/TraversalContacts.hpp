#pragma once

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
    const float action = std::max({pose.reloadAlpha, pose.equipLowerAlpha,
                                   targets.projectSupportRelease, pose.mantleAlpha});
    const float free = weapon.reloading ? 0.0F : std::clamp(1.0F - std::max({aim, action, pose.fireAlpha}), 0.0F, 1.0F);
    // The ready rifle keeps its firing palm on the trigger. Its support
    // hand can finish withdrawing through recoil even on the last wall tick.
    targets.allowWallWithdrawal = !weapon.reloading && action <= .001F && aim < 1.0F &&
        (targets.projectRifleGrip || !wall || pose.fireAlpha <= .001F);
    targets.slideAlpha = pose.slideAlpha * free;
    targets.platformThrowAlpha = pose.platformThrowAlpha * free;
    targets.platformThrowPhase = pose.platformThrowPhase;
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
    targets.supportWall->weight *= pose.wallRunAlpha * free;
}

} // namespace nemisis::player
