#pragma once

#include "LocomotionReplay.hpp"

namespace locomotion_replay {

inline bool slideTiming() {
    const auto world = deck(2.F);
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    const auto run = [&](State& m, player::PlayerInputCommand cmd) {
        return movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
    };
    State m;
    m.position.y = 2.F;
    m.velocity.z = 6.F;
    player::PlayerInputCommand cmd;
    cmd.slideHeld = cmd.slidePressed = true;
    run(m, cmd);
    if (m.mode != Mode::Sliding) return false;

    // The last fractional tick has the same tangent and single launch as
    // a full slide tick. Once expired, the same edge is a normal jump.
    auto last = m, active = m, expired = m;
    last.slideTimeRemaining = .25F * step;
    expired.slideTimeRemaining = 0.F;
    cmd.move = {1.F,0};
    cmd.jumpPressed = cmd.doubleJumpPressed = true;
    for (auto* sample : {&last, &active, &expired}) {
        run(*sample, cmd);
        if (sample->mode != Mode::Airborne || sample->groundJumpAvailable || sample->slideTimeRemaining != 0.F ||
            !close(sample->velocity.y, tuning.jumpVelocity + tuning.gravity * step)) return false;
    }
    if ((last.velocity - active.velocity).lengthSquared() || (last.position - active.position).lengthSquared() ||
        last.velocity.x <= .1F || last.lastHorizontalSpeed <= expired.lastHorizontalSpeed + .5F) return false;

    // Replayed slide edges on an unchanged hold must not relaunch the
    // slide when the cooldown expires in flight. A fresh press still works.
    auto repeated = active, held = active;
    unsigned landed = 0;
    for (int tick = 0; tick < 54; ++tick) {
        player::PlayerInputCommand repeat;
        repeat.move.y = 1.F;
        repeat.slideHeld = repeat.sprintHeld = true;
        run(held, repeat);
        repeat.slidePressed = true;
        run(repeated, repeat);
        landed += held.landedThisTick;
        if ((held.velocity - repeated.velocity).lengthSquared() || (held.position - repeated.position).lengthSquared() ||
            repeated.mode == Mode::Sliding || repeated.slideBufferRemaining > 0.F) return false;
    }
    if (landed != 1 || held.mode != Mode::Grounded) return false;
    cmd = {};
    cmd.move.y = 1.F;
    cmd.sprintHeld = true;
    run(held, cmd);
    cmd.slideHeld = cmd.slidePressed = true;
    run(held, cmd);
    if (held.mode != Mode::Sliding) return false;

    // A denied launch must not add any steering, distance, buffer or
    // impulse even on the final tick of a turn under a beam.
    auto low = world;
    low.primitives.push_back({"beam", Kind::Cover, {0,2.F + dev::kPlayerCrouchHeight + .104F,0},
        {4,.1F,5}, {}, true});
    const auto roof = dev::buildGreyboxPhysicsWorld(low);
    auto blocked = m, control = m;
    blocked.slideTimeRemaining = control.slideTimeRemaining = 9.5F * step;
    for (int tick = 0; tick < 10; ++tick) {
        cmd = {};
        cmd.crouchHeld = cmd.slideHeld = true;
        cmd.move.x = tick < 5 ? -1.F : 1.F;
        movement::stepFacilityMotor(control, motor, low, roof, cmd, {0,0,1}, step);
        cmd.jumpPressed = cmd.doubleJumpPressed = true;
        const auto hit = movement::stepFacilityMotor(blocked, motor, low, roof, cmd, {0,0,1}, step);
        if (!hit.grounded || (blocked.velocity - control.velocity).lengthSquared() ||
            (blocked.position - control.position).lengthSquared() || blocked.mode != control.mode ||
            blocked.jumpBufferRemaining != 0.F || blocked.doubleJumpBufferRemaining != 0.F) return false;
    }

    // Make first contact at different times in one tick. An early
    // touchdown must replace the corresponding share of air control.
    float early = 0.F, late = 0.F;
    for (float height : {.01F,.12F}) {
        State fall;
        fall.mode = Mode::Airborne;
        fall.position.y = 2.F + height;
        fall.velocity = {0,-8,8};
        cmd = {};
        cmd.slidePressed = true;
        cmd.move.x = 1.F;
        const auto hit = run(fall, cmd);
        if (!hit.sweepHit || !fall.landedThisTick || fall.mode != Mode::Sliding || fall.velocity.x <= 0.F) return false;
        (height < .05F ? early : late) = fall.velocity.x;
    }
    std::cout << "SLIDE_TIMING last=" << last.lastHorizontalSpeed << " expired=" << expired.lastHorizontalSpeed
              << " early_dx=" << early << " late_dx=" << late << " held_landings=" << landed << '\n';
    return early < late && early < .25F && late < .65F;
}

} // namespace locomotion_replay
