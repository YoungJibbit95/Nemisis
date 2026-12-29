#pragma once

#include "nemisis/player/PlayerFirstPersonRig.hpp"
#include "novacore/animation/Skeleton.hpp"

namespace nemisis::player {

// The split Magazine primitive retains its baked weapon coordinates.
// Extract along the authored node's +X, then pivot about socket_reload_l
// so the magazine and the hand follow one rigid frame. +X of the weapon
// points to the support side. Both cooks use this same coordinate system.
[[nodiscard]] inline novacore::animation::Mat4 projectMagazineTransform(
    const ProjectWeaponMotion& motion, const novacore::animation::Mat4& magazine,
    const novacore::animation::Mat4& palm) {
    using namespace novacore::animation;
    const auto out = transformDirection(magazine, {1, 0, 0});
    const auto pivot = matrixTranslation(palm);
    const float sweep = motion.magazineSweep;
    const float feed = motion.magazineFeed;
    // Keep the entire upper lip parallel to the well until it is clear.
    // The return approaches from in front of the withdrawal path.
    const auto travel = out * (.082F * motion.magazineExtractionAlpha + .065F * sweep) +
        novacore::math::Vec3{.105F, 0, .105F * (feed - .5F)} * sweep;
    auto turn = firstPersonAttachmentMatrix({
        .yawDegrees = 12.F * sweep, .pitchDegrees = -11.F * sweep, .rollDegrees = -18.F * sweep});
    const auto origin = travel + (pivot - transformDirection(turn, pivot));
    turn.at(0, 3) = origin.x;
    turn.at(1, 3) = origin.y;
    turn.at(2, 3) = origin.z;
    return turn;
}

} // namespace nemisis::player
