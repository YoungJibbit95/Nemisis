#pragma once

#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerHandConstraints.hpp"

#include <algorithm>
#include <numbers>

namespace nemisis::player::pose_detail {

struct SlideBalance {
    float glide{}, compression{}, bank{}, twist{}, rise{};
};

// Velocity turns the hips first. The upper body counters that heading,
// but banks into the new turn even while the boots are still drifting out.
[[nodiscard]] inline SlideBalance slideBalance(const CharacterAnimationFrame& frame) {
    const auto& load = frame.slideLoad;
    const float speed = std::clamp(load.speed / 8.6F, 0.F, 1.F);
    const float weight = frame.slideAlpha * (1.F - load.exit);
    const float glide = weight * speed;
    return {
        glide,
        weight * (.42F * speed * (1.F - load.settle) + .58F * load.impact),
        glide * (.57F * load.drift + .43F * load.turn),
        glide * (.75F * load.drift - .25F * load.turn),
        frame.slideAlpha * speed * load.exit,
    };
}

[[nodiscard]] inline bool applySlideTorso(const novacore::animation::Skeleton& skeleton,
    const PlayerHandConstraintRig& rig, novacore::animation::LocalPose& pose,
    const CharacterAnimationFrame& frame) {
    using namespace novacore::animation;
    const auto& joints = skeleton.joints;
    if (!(frame.slideAlpha > 0.F) || !rig.valid || pose.joints.size() != joints.size()) return false;
    const auto load = slideBalance(frame);
    if (!(load.glide + load.compression + load.rise > 0.F)) return false;

    const auto stock = rig.arms[0].shoulder;
    const auto support = rig.arms[1].shoulder;
    if (stock >= joints.size() || support >= joints.size()) return false;
    const auto right = static_cast<JointIndex>(joints[stock].parent);
    const auto left = static_cast<JointIndex>(joints[support].parent);
    if (right >= joints.size() || left >= joints.size() ||
        joints[right].name != "ORG-shoulder.R" || joints[left].name != "ORG-shoulder.L") return false;

    // Both sockets live on the control hierarchy. Turn the jacket and
    // clavicles independently so neither aim nor the eye inherits the bank.
    const auto chest = findJoint(skeleton, "DEF-spine.003");
    if (!chest) return false;
    const auto turn = [](float pitch, float yaw, float roll) {
        constexpr float half = std::numbers::pi_v<float> / 360.F;
        return normalize({pitch * half, yaw * half, roll * half, 1.F});
    };
    const auto bend = turn(7.F * load.compression + 4.F * load.rise - 1.5F * load.glide,
                           7.F * load.twist, 8.F * load.bank);
    auto& ribs = pose.joints[*chest].rotation;
    ribs = normalize(multiply(ribs, bend));
    // The FP skin stops at the chest. Keep the observer's head level.
    const auto neck = findJoint(skeleton, "DEF-spine.004");
    if (neck && joints[*neck].parent == static_cast<int>(*chest)) {
        auto& collar = pose.joints[*neck].rotation;
        collar = normalize(multiply(conjugate(bend), collar));
    }

    // Leave room for the exchange and the shouldered sight. Protract the
    // free clavicle toward the brace before solving either hand in world space.
    const float travel = 1.F - .68F * std::max(frame.adsAlpha, frame.reloadAlpha);
    const float roll = 4.F * load.bank * travel;
    const float twist = 3.F * load.twist * travel;
    const float absorb = (load.compression - .55F * load.rise) * travel;
    const float reach = load.glide * frame.slideSupportAlpha;
    auto& triggerArm = pose.joints[right].rotation;
    auto& freeArm = pose.joints[left].rotation;
    triggerArm = normalize(multiply(turn(0.F, twist - 1.7F * absorb, roll + 3.F * absorb), triggerArm));
    freeArm = normalize(multiply(turn(0.F, twist - 3.F * reach, roll - 3.F * absorb - 2.F * reach), freeArm));
    return true;
}

} // namespace nemisis::player::pose_detail
