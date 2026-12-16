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
    const float busy = std::max({pose.adsAlpha, weapon.adsAlpha, pose.reloadAlpha, pose.equipLowerAlpha,
                                 pose.fireAlpha, targets.projectSupportRelease, pose.mantleAlpha});
    const float free = weapon.reloading ? 0.0F : std::clamp(1.0F - busy, 0.0F, 1.0F);
    targets.allowWallWithdrawal = free >= .999F;
    targets.slideAlpha = pose.slideAlpha * free;
    targets.platformThrowAlpha = pose.platformThrowAlpha * free;
    targets.platformThrowPhase = pose.platformThrowPhase;
    targets.supportWall = wall;
    if (targets.supportWall) targets.supportWall->weight *= pose.wallRunAlpha * free;
}

} // namespace nemisis::player
