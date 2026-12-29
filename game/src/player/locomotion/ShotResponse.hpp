#pragma once

#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerHandConstraints.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player::pose_detail {

[[nodiscard]] inline bool applyShotResponse(const novacore::animation::Skeleton& skeleton,
    const PlayerHandConstraintRig& rig, novacore::animation::LocalPose& pose,
    const RifleShot& shot, float ads, float clearance) {
    using namespace novacore::animation;
    using novacore::math::Quat;

    const auto weight = [](float value) { return value > 0.F ? std::min(value, 1.F) : 0.F; };
    const float impact = weight(shot.shoulder);
    const float recovery = weight(shot.rebound);
    const float bracing = weight(shot.burst);
    if (impact + recovery + bracing == 0.F || !rig.valid || pose.joints.size() != skeleton.joints.size()) return false;

    const auto& joints = skeleton.joints;
    const auto rightArm = rig.arms[0].shoulder;
    const auto leftArm = rig.arms[1].shoulder;
    if (rightArm >= joints.size() || leftArm >= joints.size()) return false;
    const auto right = static_cast<JointIndex>(joints[rightArm].parent);
    const auto left = static_cast<JointIndex>(joints[leftArm].parent);
    if (right >= joints.size() || left >= joints.size() ||
        joints[right].name != "ORG-shoulder.R" || joints[left].name != "ORG-shoulder.L") return false;
    const auto chest = static_cast<JointIndex>(joints[right].parent);
    const auto ribcage = findJoint(skeleton, "DEF-spine.003");
    if (!ribcage || chest >= joints.size() || joints[chest].name != "ORG-spine.003" ||
        joints[left].parent != joints[right].parent) return false;

    // The cooked weighted chest is separate from the weapon and head mounts.
    // Skip rigs whose sockets use any of the joints that absorb the shot.
    for (const auto name : {"socket_fps_eye", "socket_rifle_ready"}) {
        const auto socket = findSocket(skeleton, name);
        if (!socket) return false;
        for (auto joint = skeleton.sockets[*socket].joint; joint < joints.size();
             joint = static_cast<JointIndex>(joints[joint].parent)) {
            if (joint == right || joint == left || joint == *ribcage) return false;
        }
    }

    // ADS starts with the stock seated and cover already folds both arms.
    // Damp the added response as their remaining shoulder travel decreases.
    const float travel = std::lerp(1.F, .74F, weight(ads)) * std::lerp(1.F, .38F, weight(clearance));
    const float load = travel * impact;
    const float regain = travel * recovery;
    const float brace = travel * bracing;
    const auto turn = [](float pitch, float yaw, float roll) {
        constexpr float halfRadians = std::numbers::pi_v<float> / 360.F;
        pitch *= halfRadians;
        yaw *= halfRadians;
        roll *= halfRadians;
        return multiply(multiply(Quat{0, 0, std::sin(roll), std::cos(roll)},
                                 Quat{0, std::sin(yaw), 0, std::cos(yaw)}),
                        {std::sin(pitch), 0, 0, std::cos(pitch)});
    };

    // The stock-side clavicle yields rearward and rises. The support side
    // follows by a smaller amount. Hand IK then carries the elbows around
    // those shoulder pivots while keeping the palms on the weapon targets.
    auto& stock = pose.joints[right].rotation;
    stock = normalize(multiply(turn(-1.35F * load + .52F * regain,
        -5.10F * load + 1.15F * regain - .60F * brace,
        -1.65F * load + .40F * regain - .38F * brace), stock));
    auto& support = pose.joints[left].rotation;
    support = normalize(multiply(turn(-.70F * load + .24F * regain,
        -.90F * load + .48F * regain - .40F * brace,
        .85F * load - .28F * regain + .27F * brace), support));

    auto& torso = pose.joints[*ribcage].rotation;
    torso = normalize(multiply(torso, turn(-2.85F * load + 1.28F * regain - .60F * brace,
        -1.65F * load + .51F * regain - .36F * brace,
        -.74F * load + .34F * regain - .22F * brace)));
    return true;
}

} // namespace nemisis::player::pose_detail
