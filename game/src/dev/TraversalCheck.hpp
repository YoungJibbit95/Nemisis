#pragma once

#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerHandConstraints.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"

#include <iostream>
#include <optional>
#include <stdexcept>

namespace nemisis::dev {

// Fixed 60 Hz Dev Range capture. Reset only at cuts. Every action between
// cuts uses regular inputs, the level's actual surfaces and the shared motor.
inline player::PlayerInputCommand traversalCheckInput(
    std::uint64_t tick, movement::PlayerMovementState& motion, player::PlayerViewComponent& view,
    player::CameraRigState& camera, player::CharacterAnimationState& animation) {
    const bool wall = tick >= 150;
    const auto t = wall ? (tick - 150) % 75 : tick;
    if (t == 0) {
        motion = {};
        motion.position = wall ? novacore::math::Vec3{tick < 225 ? 17.78F : -17.78F, 0, -10.0F}
                               : novacore::math::Vec3{9.5F, 0, -19.0F};
        view = {};
        player::resetCameraRig(camera);
        player::resetCharacterAnimation(animation);
    }

    player::PlayerInputCommand input{};
    input.tick = tick;
    input.move.y = (wall || t < 64) ? 1.0F : 0.0F;
    input.sprintHeld = input.move.y > 0;
    if (wall) {
        input.jumpPressed = t == 15 || t == 51;
        input.look.y = t < 8 ? -1.5F : 0.0F;
    } else {
        input.slidePressed = t == 29;
        input.slideHeld = t >= 29 && t < 56;
        input.jumpPressed = t == 56;
        input.doubleJumpPressed = t == 77;
        input.look.y = t >= 24 && t < 42 ? -2.35F : (t >= 47 && t < 65 ? 1.55F : 0.0F);
        if (t >= 67 && t < 81) input.look.y = -2.5F;
        if (t >= 86 && t < 106) input.look.y = 1.75F;
        input.adsHeld = t >= 132;
    }
    return input;
}

inline void recordTraversalCheck(unsigned& seen, const player::CharacterAnimationFrame& pose,
                                 const player::PlayerHandConstraintResult& contacts, float roll, std::uint64_t tick,
                                 const std::optional<player::SupportWall>& wall, std::optional<float> projectTriggerGap) {
    enum : unsigned { Slide = 1, Jump = 2, Cast = 4, Landing = 8, Left = 16, Right = 32, Retained = 64 };
    if (pose.slideAlpha > .95F) seen |= Slide;
    if (pose.jumpAlpha > .95F) seen |= Jump;
    if (pose.platformThrowAlpha > .90F) seen |= Cast;
    if (pose.landAlpha > .7F) seen |= Landing;
    if (wall && contacts.brace && contacts.brace->weight > .95F && contacts.reached[0] && contacts.reached[1]) {
        if (wall->normal.x < -.95F && pose.wallRunLean < -.95F && roll < -14.0F && contacts.brace->side == 1) seen |= Left;
        if (wall->normal.x > .95F && pose.wallRunLean > .95F && roll > 14.0F && contacts.brace->side == 0) seen |= Right;
    }
    // A Project trigger grip cannot certify the bilateral A1 capture. Require
    // fresh right-panel contact, two solved hands and a measured socket gap.
    if (projectTriggerGap && wall && wall->normal.x > .95F) {
        if (contacts.brace || !contacts.reached[0] || !contacts.reached[1] ||
            !(*projectTriggerGap >= 0.F && *projectTriggerGap < .001F))
            throw std::runtime_error("Project traversal lost the trigger grip");
        if (pose.wallRunLean > .95F && roll > 14.F) seen |= Retained;
    }
    const unsigned required = Slide | Jump | Cast | Landing | Left | (projectTriggerGap ? Retained : Right);
    if (tick == 299 && seen != required)
        throw std::runtime_error("Incomplete traversal capture, observed mask " + std::to_string(seen));
}

inline void traceTraversalCheck(unsigned& seen, const player::CharacterAnimationFrame& pose,
                                const player::PlayerHandConstraintResult& contacts, float roll, float fov,
                                std::uint64_t tick, const std::optional<player::SupportWall>& wall,
                                std::optional<float> projectTriggerGap) {
    recordTraversalCheck(seen, pose, contacts, roll, tick, wall, projectTriggerGap);
    if (tick == 299) std::cout << "traversal_mask," << (projectTriggerGap ? "project" : "a1") << ',' << seen << '\n';
    std::cout << "traversal," << tick << ',' << player::characterAnimationClipName(pose.locomotionClip)
              << ',' << pose.slideAlpha << ',' << pose.wallRunLean << ',' << pose.platformThrowAlpha
              << ',' << pose.landAlpha << ',' << roll << ',' << fov << ','
              << (contacts.brace ? contacts.brace->weight : 0.0F) << '\n';
}

} // namespace nemisis::dev
