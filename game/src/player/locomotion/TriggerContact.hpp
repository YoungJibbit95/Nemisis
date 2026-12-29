#pragma once

#include "nemisis/player/PlayerHandConstraints.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <span>

namespace nemisis::player::pose_detail {

// Apply once to a freshly solved Project M4 grip. Iris uses the same trigger,
// grip and phalange geometry. Neither channel changes the wrist or its socket.
[[nodiscard]] inline bool applyTriggerContact(const PlayerHandConstraintRig& rig,
                                              novacore::animation::LocalPose& pose,
                                              float pull, float squeeze) {
    const auto weight = [](float value) {
        return std::isfinite(value) ? std::clamp(value, 0.F, 1.F) : 0.F;
    };
    pull = weight(pull);
    squeeze = weight(squeeze);
    if (!rig.valid || (pull == 0.F && squeeze == 0.F)) return false;

    struct Hinge {
        novacore::math::Vec3 axis;
        float degrees;
    };
    // Axes in the cooked phalange frames from project_m4_armed_idle_pose.json.
    // The trigger pad follows the side of the trigger toward the receiver.
    // Redistribute the other fingers' curl along the grip, with the thumb bracing.
    constexpr std::array phalanges{
        std::array{Hinge{{.90172F, 0.F, -.43232F}, 8.F}, Hinge{{.86627F, 0.F, -.49958F}, 3.2F},
                   Hinge{{.85006F, 0.F, -.52669F}, .65F}},
        std::array{Hinge{{.99281F, 0.F, -.11971F}, 1.F}, Hinge{{.98977F, 0.F, -.14265F}, -1.F},
                   Hinge{{.98339F, 0.F, -.18151F}, .2F}},
        std::array{Hinge{{.99577F, 0.F, -.09191F}, -.8F}, Hinge{{.99335F, 0.F, -.11514F}, .2F},
                   Hinge{{.98643F, 0.F, -.16418F}, .5F}},
        std::array{Hinge{{.99955F, 0.F, -.03006F}, -.5F}, Hinge{{.99923F, 0.F, -.03911F}, .7F},
                   Hinge{{.99936F, 0.F, -.03569F}, -.2F}}
    };
    const std::array channel{pull, squeeze, squeeze * squeeze, squeeze * squeeze * squeeze};
    const auto hand = std::span{rig.arms[0].openHand};
    constexpr float halfRadiansPerDegree = std::numbers::pi_v<float> / 360.F;
    bool changed = false;
    for (std::size_t finger = 0; finger < phalanges.size(); ++finger) {
        if (channel[finger] == 0.F) continue;
        const auto joints = hand.subspan(3 * finger, 3);
        if (std::ranges::any_of(joints, [&](const auto& link) { return link.joint >= pose.joints.size(); })) {
            continue;
        }
        for (std::size_t link = 0; link < joints.size(); ++link) {
            const auto& hinge = phalanges[finger][link];
            const float halfAngle = hinge.degrees * channel[finger] * halfRadiansPerDegree;
            const auto vector = hinge.axis * std::sin(halfAngle);
            auto& rotation = pose.joints[joints[link].joint].rotation;
            rotation = novacore::animation::multiply(rotation, {vector.x, vector.y, vector.z, std::cos(halfAngle)});
        }
        changed = true;
    }
    return changed;
}

} // namespace nemisis::player::pose_detail
