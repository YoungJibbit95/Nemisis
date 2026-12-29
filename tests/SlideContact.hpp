#pragma once

#include "LocomotionReplay.hpp"

namespace locomotion_replay {

// Same approach speed on the flat and on a 1:2 grade rising toward +Z.
// Hit the ramp and the toe wall in one sweep to exercise both clipping passes.
inline bool slideContact() {
    dev::GreyboxWorld ramp{};
    ramp.authored = true;
    ramp.primitives.push_back({"grade", Kind::Ramp, {}, {8,4,8}, {}, true, dev::GreyboxRampDirection::PositiveZ});
    auto corner = ramp;
    corner.primitives.push_back({"wall", Kind::Wall, {0,0,-.49F}, {8,4,.05F}, {}, true});
    const auto flat = deck(0);
    const auto physics = dev::buildGreyboxPhysicsWorld(ramp);
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    player::PlayerInputCommand press;
    press.slideHeld = press.slidePressed = true;
    bool valid = true;
    const auto land = [&](const dev::GreyboxWorld& world, Vec incoming, movement::MovementTuning settings = {}) {
        State state;
        state.mode = Mode::Airborne;
        state.position.y = .065F;
        state.velocity = incoming;
        const auto hit = movement::stepFacilityMotor(state, movement::MovementSystem(settings), world,
            dev::buildGreyboxPhysicsWorld(world), press, {0,0,1}, step);
        valid &= hit.grounded && state.landedThisTick && state.velocity.y == 0.F &&
            close(state.lastHorizontalSpeed, std::hypot(state.velocity.x, state.velocity.z)) &&
            (state.mode == Mode::Sliding || state.lastHorizontalSpeed == 0.F);
        return state;
    };
    const auto level = land(flat, {0,-8,6});
    const auto uphill = land(ramp, {0,-8,6});
    const auto downhill = land(ramp, {0,-8,-6});
    auto cross = land(ramp, {6,-8,0});
    if (!close(level.velocity.z, 6.F * (1.F - tuning.airDrag * step) + tuning.slideImpulse) ||
        !(uphill.velocity.z > 0.F && uphill.velocity.z < level.velocity.z - .3F &&
          -downhill.velocity.z > level.velocity.z + .1F) ||
        !close(cross.velocity.x, level.velocity.z) || cross.velocity.z >= -.2F) return false;

    // A wall cancels only travel into the wall. A complete stop cannot
    // start a slide from the downward component alone.
    const auto skim = land(corner, {6,-8,-3});
    const auto stop = land(corner, {0,-8,-6});
    if (!close(skim.velocity.x, cross.velocity.x) || !close(skim.velocity.z, 0.F) ||
        stop.mode != Mode::Grounded || !close(stop.lastHorizontalSpeed, 0.F)) return false;

    // The excess speed of a hard fall is absorbed. The stricter of the
    // movement and slide limits still applies after downhill conversion.
    const auto soft = land(ramp, {6,-5,0});
    const auto hard = land(ramp, {6,-10,0});
    const auto extreme = land(ramp, {6,-40,0});
    if (!close(hard.velocity.z, extreme.velocity.z) || hard.velocity.z >= soft.velocity.z) return false;
    for (bool networkLimit : {false, true}) {
        auto capped = tuning;
        (networkLimit ? capped.maxValidatedHorizontalSpeed : capped.slideMaxSpeed) = 8.7F;
        if (!close(land(ramp, {0,-8,-6}, capped).lastHorizontalSpeed, 8.7F)) return false;
    }

    // With the ordinary slide impulse disabled, even the fastest line
    // cannot leave with more kinetic energy than it brought to the slope.
    auto passive = tuning;
    passive.slideImpulse = 0.F;
    const auto glide = land(ramp, {0,-7,-6}, passive);
    if (glide.lastHorizontalSpeed <= 6.F ||
        glide.velocity.lengthSquared() > 36.F + glide.lastLandingSpeed * glide.lastLandingSpeed) return false;

    // Run past the cooldown. Extra presses must not spend the impact twice.
    auto coast = cross;
    for (int tick = 0; tick < 20; ++tick) {
        movement::stepFacilityMotor(cross, motor, ramp, physics, press, {0,0,1}, step);
        movement::stepFacilityMotor(coast, motor, ramp, physics, {}, {0,0,1}, step);
        if (cross.mode != Mode::Sliding || cross.landedThisTick ||
            (cross.velocity - coast.velocity).lengthSquared() != 0.F) return false;
    }
    return valid;
}

} // namespace locomotion_replay
