#pragma once

#include "LocomotionReplay.hpp"

namespace locomotion_replay {

inline bool slideSteering() {
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    const auto world = deck(2.F);
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    const auto start = [&](float speed) {
        State m;
        m.position.y = 2.F;
        m.mode = Mode::Sliding;
        m.velocity.z = m.lastHorizontalSpeed = speed;
        m.crouched = true;
        m.crouchFraction = 1.F;
        m.slideTimeRemaining = tuning.slideMaxDurationSeconds;
        return m;
    };
    const auto advance = [&](State& m, float x, float z, bool jump = false, bool slide = false) {
        player::PlayerInputCommand cmd;
        cmd.move = {x, z};
        cmd.jumpPressed = jump;
        cmd.slidePressed = slide;
        movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
    };
    const auto angle = [](const State& m) { return std::atan2(m.velocity.x, m.velocity.z); };

    for (const float side : {-1.F, 1.F}) {
        auto slow = start(6.F), fast = start(tuning.slideMaxSpeed);
        advance(slow, side, 0);
        advance(fast, side, 0);
        if (fast.velocity.x * side <= .1F || slow.velocity.x * side < fast.velocity.x * side * 1.4F)
            return false;

        // Same integrated stick pressure, concentrated in the middle or
        // spread across the bend. The exit headings should agree within 1°.
        auto hard = start(10.F), gentle = hard, repeated = hard;
        for (int tick = 0; tick < 24; ++tick) {
            const float steer = tick >= 6 && tick < 18 ? side : 0.F;
            advance(hard, steer, 0);
            advance(gentle, side * .5F, 0);
            advance(repeated, steer, 0, false, tick % 3 == 0);
            if (hard.mode != Mode::Sliding || gentle.mode != Mode::Sliding ||
                (repeated.velocity - hard.velocity).lengthSquared() != 0.F) return false;
        }
        std::cout << "SLIDE_STEER side=" << side << " slow_dx=" << slow.velocity.x
                  << " fast_dx=" << fast.velocity.x << " hard=" << hard.lastHorizontalSpeed
                  << " gentle=" << gentle.lastHorizontalSpeed << " angle=" << angle(hard) << '\n';
        if (angle(hard) * side < .25F || std::abs(angle(hard) - angle(gentle)) > .01745F ||
            gentle.lastHorizontalSpeed - hard.lastHorizontalSpeed < .07F) return false;

        // Countersteer on the very tick of the jump. The boost can change
        // speed but must use the same new heading as the grounded carve.
        auto turn = hard, jump = hard;
        advance(turn, -side, 0);
        advance(jump, -side, 0, true, true);
        if ((angle(hard) - angle(turn)) * side < .01F || !close(angle(jump), angle(turn)) ||
            jump.mode != Mode::Airborne || jump.velocity.y <= 0.F || jump.groundJumpAvailable ||
            jump.slideTimeRemaining > 0.F || jump.lastHorizontalSpeed <= turn.lastHorizontalSpeed ||
            jump.lastHorizontalSpeed > tuning.slideMaxSpeed + .0002F) return false;
    }

    // Brake to the end of the slide, then release to stop on the deck.
    auto stop = start(9.F);
    for (int tick = 0; tick < 48; ++tick) {
        const auto before = stop.velocity.z;
        advance(stop, 0, stop.mode == Mode::Sliding && before > tuning.slideEndSpeed ? -1.F : 0.F);
        if (stop.velocity.z < 0.F || stop.velocity.z > before) return false;
    }
    return stop.mode == Mode::Grounded && close(stop.lastHorizontalSpeed, 0.F) && stop.position.z < 2.8F;
}

} // namespace locomotion_replay
