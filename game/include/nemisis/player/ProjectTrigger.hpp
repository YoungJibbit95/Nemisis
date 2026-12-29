#pragma once

#include "nemisis/player/PlayerFirstPersonRig.hpp"

#include <algorithm>

namespace nemisis::player {

// The baked M4 and Iris Trigger primitives share the same upper pivot,
// in metres in receiver space. Keep the pivot on the final cover-adjusted
// receiver even when the weapon is rolled or crossing the reload mount.
[[nodiscard]] inline novacore::animation::Mat4 projectTriggerTransform(
    const novacore::animation::Mat4& receiver, float pull) {
    using namespace novacore::animation;
    if (!(pull > 0.F)) return receiver;
    constexpr novacore::math::Vec3 pivot{0.F, .041F, .054F};
    auto turn = firstPersonAttachmentMatrix({.pitchDegrees = 15.F * std::min(pull, 1.F)});
    const auto offset = pivot - transformDirection(turn, pivot);
    turn.at(0, 3) = offset.x;
    turn.at(1, 3) = offset.y;
    turn.at(2, 3) = offset.z;
    return multiply(receiver, turn);
}

} // namespace nemisis::player
