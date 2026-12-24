#pragma once

#include "VelocityResponse.hpp"
#include "nemisis/player/PlayerAnimation.hpp"

namespace nemisis::player::motion {

inline void advanceCarry(CarryState& state, const CharacterAnimationInput& input, float side, float dt) {
    using Mode = movement::MovementMode;
    advanceVelocity(state.inertia, input.velocity, 24.F, dt);
    const float speed = std::hypot(input.velocity.x, input.velocity.z);
    const float load = std::isfinite(speed) ? std::min(1.F, speed / 8.6F) : 0.F;
    const float follow = 1.F - std::exp(-21.F * dt);
    const auto mode = input.movementMode;
    const bool brace = mode == Mode::WallRunning && input.hasWallRunContact;
    state.footLoad = std::lerp(state.footLoad, mode == Mode::Grounded ? load : 0.F, follow);
    state.slideLoad = std::lerp(state.slideLoad, mode == Mode::Sliding ? load : 0.F, follow);
    state.wallLoad = std::lerp(state.wallLoad, brace ? side * load : 0.F, follow);
}

[[nodiscard]] inline CarryPose mountCarry(const CharacterAnimationFrame& frame, float ads) {
    // Zoom, physical ADS and the authored pose can arrive on different
    // ticks. Whichever has closed furthest owns the remaining freedom.
    const float weight = freeCarry(std::max(frame.adsAlpha, ads)) *
        freeCarry(std::max({frame.reloadAlpha, frame.equipLowerAlpha, frame.mantleAlpha}));
    const auto& c = frame.carry;
    return {c.position * weight, c.pitchDegrees * weight, c.yawDegrees * weight, c.rollDegrees * weight};
}

// Evaluate once from the tick history. Neither drawing again nor querying
// the weapon, arm pose and sockets advances a second oscillator.
inline void composeCarry(CharacterAnimationFrame& frame, const CarryState& state,
                         novacore::math::Vec3 right, novacore::math::Vec3 forward) {
    const auto load = state.inertia.pulse;
    const float side = std::tanh((load.x * right.x + load.z * right.z) / 5.F);
    const float drive = std::tanh((load.x * forward.x + load.z * forward.z) / 6.F);
    const float vertical = std::tanh(load.y / 8.F);

    // Left/right markers stay at 0 and pi. The supporting shoulder takes
    // weight first, the fore-end settles a little later on both contacts.
    const float phase = frame.gaitPhase;
    const float gait = state.footLoad * (1.F - .45F * frame.crouchAlpha) *
        (1.F - std::max(frame.airborneAlpha, frame.landAlpha));
    const float shift = std::cos(phase - .24F) * gait;
    const float settle = std::cos(2.F * phase - .66F) * gait;
    const float stride = std::sin(phase - .35F) * gait;
    const float wall = state.wallLoad;
    const float plant = wall * (.65F + .35F * std::cos(2.F * phase));
    const float carve = state.slideLoad * frame.locomotionRight;
    const float freeArm = 1.F - .72F * std::max(std::abs(wall), frame.platformThrowAlpha);

    auto& weapon = frame.carry;
    weapon.position = {
        (.006F * shift - .018F * side) * freeArm - .006F * plant - .007F * carve,
        -.006F * settle - .010F * vertical - .004F * std::abs(plant) - .005F * state.slideLoad,
        .006F * stride - .021F * drive - .006F * std::abs(side) - .005F * std::abs(plant)
    };
    weapon.pitchDegrees = .54F * settle + .48F * vertical + .62F * drive;
    weapon.yawDegrees = (.55F * stride + 1.55F * side) * freeArm + .45F * plant + .8F * carve;
    weapon.rollDegrees = .92F * shift - 1.75F * side - 1.05F * plant - 1.4F * carve;

    const auto arms = mountCarry(frame, 0.F);
    frame.firstPersonArmsOffset = frame.firstPersonArmsOffset + arms.position * .68F;
    frame.firstPersonArmsYawAddDegrees += .6F * arms.yawDegrees;
    frame.firstPersonArmsPitchAddDegrees += .7F * arms.pitchDegrees;
    frame.firstPersonArmsRollAddDegrees += .72F * arms.rollDegrees;
    frame.firstPersonBodyOffset = frame.firstPersonBodyOffset + arms.position * .24F;
    frame.firstPersonBodyPitchDegrees += .5F * arms.pitchDegrees;
    frame.firstPersonBodyRollDegrees += .45F * arms.rollDegrees;
}

} // namespace nemisis::player::motion
