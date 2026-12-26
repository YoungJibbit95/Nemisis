#pragma once

#include "PlayerPoseMath.hpp"
#include "nemisis/player/PlayerHandConstraints.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace nemisis::player::pose_detail {

using novacore::math::Vec3;

[[nodiscard]] inline Vec3 perpendicular(Vec3 v, Vec3 axis) {
    return v - axis * dot(v, axis);
}

// Directions include the inverse scale of the authored frame. In particular,
// transposing the palm frame would move the wrist pivot on the split sleeve.
struct InverseBasis {
    Vec3 x, y, z;

    [[nodiscard]] static std::optional<InverseBasis> from(const novacore::animation::Mat4& frame) {
        using novacore::animation::transformDirection;
        const auto i = transformDirection(frame, {1, 0, 0});
        const auto j = transformDirection(frame, {0, 1, 0});
        const auto k = transformDirection(frame, {0, 0, 1});
        const auto a = cross(j, k);
        const float det = dot(i, a);
        if (!std::isfinite(det) || std::abs(det) <= 1.e-12F) return std::nullopt;
        const float inverse = 1.F / det;
        return InverseBasis{a * inverse, cross(k, i) * inverse, cross(i, j) * inverse};
    }

    [[nodiscard]] Vec3 operator()(Vec3 v) const {
        return {dot(v, x), dot(v, y), dot(v, z)};
    }
};

[[nodiscard]] inline float elbowEase(float value) {
    const float t = std::clamp(value, 0.F, 1.F);
    return t * t * (3.F - 2.F * t);
}

// Limit only swivel about the current reach. The shoulder, wrist and grip
// target still move the full distance on this frame. Projection removes the
// component of the preceding pole that is no longer in the bend plane.
[[nodiscard]] inline Vec3 limitSwivel(Vec3 pole, Vec3 reach, Vec3 previous, Vec3 outside, float dt) {
    constexpr float maxRadiansPerSecond = 26.F;
    const auto projected = perpendicular(previous, reach);
    if (!(dt > 0.F && dt < .1F) || projected.lengthSquared() < .36F) return pole;
    const auto from = unit(projected);
    const float cosine = std::clamp(dot(from, pole), -1.F, 1.F);
    const float limit = dt * maxRadiansPerSecond;
    const float boundary = std::cos(limit);
    if (cosine >= boundary) return pole;
    // At a half turn the two arcs tie. Prefer the one outside the chest.
    auto across = cross(reach, from);
    const float side = dot(across, pole);
    if (std::abs(side) < 1.e-5F ? dot(across, outside) < 0.F : side < 0.F) across = across * -1.F;
    return unit(from * boundary + across * std::sin(limit));
}

[[nodiscard]] inline Vec3 elbowPlane(Vec3 reach, Vec3 outside, Vec3 palmBack, bool project, bool support) {
    auto down = unit(perpendicular(outside * .55F + Vec3{0, -1, 0}, reach));
    if (down.lengthSquared() < .9F) down = unit(perpendicular(outside, reach));

    // The projected wrist-to-middle-metacarpal axis minimizes wrist bend
    // around the two-bone circle. It loses leverage for an axial grip.
    const auto hand = perpendicular(palmBack, reach);
    const float along = dot(hand, down);
    const auto across = hand - down * along;
    if (project && support) {
        // Keep the split sleeve below the support hand as the magazine rolls.
        return unit(down * std::max(.40F, along + .30F) + across * .88F);
    }
    const float length = std::sqrt(hand.lengthSquared());
    const float hang = std::lerp(.36F, .12F, elbowEase((length - .20F) / .45F));
    if (project) {
        // A folded trigger arm can put the palm opposite the hanging arm.
        // Keep a positive restoring component in the poorly conditioned
        // region. Restore the knuckle plane at steep aim and when following
        // the hanging direction would fold the palm back across the cuff.
        const float palmWeight = std::max(elbowEase((length - .45F) / .33F),
                                          elbowEase((-along - .23F) / .13F));
        const float axial = std::lerp(std::max(.22F, along + hang), along + hang, palmWeight);
        return unit(down * axial + across);
    }
    // When the cell rises past the shoulder, steer the support elbow away
    // from the chest. Keep the low carry and the trigger grip independent.
    const float raised = support ? elbowEase((reach.y - .35F) / .45F) : 0.F;
    return unit(hand + down * hang + unit(perpendicular(outside, reach)) * (.17F * raised));
}

// For this cook the right clavicle and the rifle share the chest frame.
// In that frame an outward, downward and slightly rearward bias lets the
// elbow stay below the stock even when the grip passes through the reach axis.
[[nodiscard]] inline std::optional<Vec3> rifleTriggerPole(
    const novacore::animation::Skeleton& skeleton, const novacore::animation::GlobalPose& pose,
    novacore::animation::JointIndex shoulder, Vec3 reach, Vec3 palmBack) {
    using namespace novacore::animation;
    if (shoulder >= skeleton.joints.size() || skeleton.joints[shoulder].name != "DEF-upper_arm.R")
        return std::nullopt;
    const auto parent = skeleton.joints[shoulder].parent;
    if (parent < 0 || static_cast<std::size_t>(parent) >= skeleton.joints.size() ||
        skeleton.joints[parent].name != "ORG-shoulder.R") return std::nullopt;
    const auto chest = skeleton.joints[parent].parent;
    if (chest < 0 || static_cast<std::size_t>(chest) >= skeleton.joints.size() ||
        static_cast<std::size_t>(chest) >= pose.joints.size() ||
        skeleton.joints[chest].name != "ORG-spine.003") return std::nullopt;
    const auto& frame = pose.joints[chest];
    const auto x = unit(transformDirection(frame, {1, 0, 0}));
    const auto y = unit(transformDirection(frame, {0, 1, 0}));
    const auto z = unit(transformDirection(frame, {0, 0, 1}));
    if (!(dot(cross(x, y), z) > .99F)) return std::nullopt;
    const auto pole = unit(perpendicular(palmBack - x * .40F - y * .68F - z * .32F, reach));
    if (!isFinite(pole) || pole.lengthSquared() < .9F) return std::nullopt;
    return pole;
}

[[nodiscard]] inline std::optional<std::array<Vec3, 2>> fittedElbows(
    const novacore::animation::Skeleton& skeleton, const novacore::animation::GlobalPose& pose,
    const PlayerHandConstraintRig& rig, const PlayerHandTargets& targets,
    const std::optional<std::array<Vec3, 2>>& previous, float dt) {
    using namespace novacore::animation;
    const auto model = InverseBasis::from(targets.armsWorld);
    if (!model) return std::nullopt;
    const auto position = [&](JointIndex index) { return matrixTranslation(pose.joints[index]); };
    const auto span = unit(position(rig.arms[0].shoulder) - position(rig.arms[1].shoulder));
    if (span.lengthSquared() < .9F) return std::nullopt;

    std::array<Vec3, 2> poles;
    for (std::size_t side = 0; side < poles.size(); ++side) {
        const auto& arm = rig.arms[side];
        // The finger calibration stores three links per digit, index first.
        constexpr std::size_t middleBase = 3;
        const auto knuckle = arm.openHand[middleBase].joint;
        Mat4 palm;
        if (knuckle >= pose.joints.size() || !evaluateSocket(skeleton, pose, arm.socketIndex, palm))
            return std::nullopt;
        const auto local = InverseBasis::from(palm);
        if (!local) return std::nullopt;
        const auto& target = side ? targets.leftGripWorld : targets.rightGripWorld;
        const auto inArms = [&](Vec3 vector) { return (*model)(transformDirection(target, (*local)(vector))); };
        const auto wrist = position(arm.wrist);
        const auto palmBack = unit(inArms(wrist - position(knuckle)));
        const auto grip = (*model)(matrixTranslation(target) - matrixTranslation(targets.armsWorld));
        const auto reach = unit(grip + inArms(wrist - matrixTranslation(palm)) - position(arm.shoulder));
        if (reach.lengthSquared() < .9F || palmBack.lengthSquared() < .9F) return std::nullopt;
        const auto outside = side ? span * -1.F : span;
        const auto trigger = targets.projectRifleGrip && side == 0
            ? rifleTriggerPole(skeleton, pose, arm.shoulder, reach, palmBack) : std::nullopt;
        auto pole = trigger ? *trigger : elbowPlane(reach, outside, palmBack, targets.projectRifleGrip, side == 1);
        if (pole.lengthSquared() < .9F) pole = unit(perpendicular(outside, reach));
        if (!isFinite(pole) || pole.lengthSquared() < .9F) return std::nullopt;
        poles[side] = previous ? limitSwivel(pole, reach, (*previous)[side], outside, dt) : pole;
    }
    return poles;
}

} // namespace nemisis::player::pose_detail
