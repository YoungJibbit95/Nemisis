#pragma once

#include "LocomotionReplay.hpp"

namespace locomotion_replay {

// Turn through a shallow join. Only the away-and-back diagonal reverses
// the carried tangent, including during the last supported jump window.
inline bool wallCounterJump(float side) {
    movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    player::PlayerInputCommand cmd;
    cmd.move.y = 1.F;
    State m;
    m.mode = Mode::Airborne;
    m.position.y = 2.F;
    m.velocity.z = 10.F;
    m = motor.applyWallRunContact(m, cmd, {true, {-side,0,0}, {0,0,1}}, step);
    const Vec normal{-.8F * side,0,.6F}, tangent{.6F * side,0,.8F};
    m = motor.applyWallRunContact(motor.simulate(m, cmd, step), cmd, {true, normal, tangent * -1.F}, step);
    if (m.mode != Mode::WallRunning || m.tech.wallRunArmTriggerPressed) return false;
    const auto diagonal = (normal - tangent) * (.5F * std::numbers::sqrt2_v<float>);
    cmd.move = {diagonal.x, diagonal.z};
    cmd.jumpPressed = cmd.doubleJumpPressed = true;
    for (bool late : {false, true}) {
        auto launch = m;
        if (late) {
            launch.mode = Mode::Airborne;
            launch.hasWallRunContact = false;
            launch.wallRunTimeRemaining = 0.F;
        }
        launch = motor.simulate(launch, cmd, step);
        const auto v = launch.velocity;
        const float carry = v.x * tangent.x + v.z * tangent.z;
        if (!launch.tech.wallJumpDetachTriggered || launch.tech.doubleJumpPlatformThrown ||
            !close(v.x * normal.x + v.z * normal.z, tuning.wallJumpImpulse) ||
            !close(v.y, tuning.doubleJumpImpulse + tuning.gravity * step) ||
            carry >= 0.F || -carry > 7.4002F || (late && !close(carry, -7.4F))) return false;
    }
    return true;
}

// A long unbroken wall must run out, even with forward held. After a
// takeoff, steering straight back into that face cannot restart the run.
inline bool finiteWallRun(float side) {
    auto world = deck(0.F);
    world.primitives.push_back({"same", Kind::Wall, {.7F * side,4,0}, {.2F,4,50}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor;
    player::PlayerInputCommand cmd;
    cmd.move.y = 1.F;
    auto tick = [&](State& state) {
        movement::stepFacilityMotor(state, motor, world, physics, cmd, {0,0,1}, step);
    };
    State m;
    m.mode = Mode::Airborne;
    m.position.y = 4.F;
    m.velocity.z = 7.F;
    tick(m);
    if (!m.tech.wallRunArmTriggerPressed) return false;
    auto jump = m;
    for (int i = 0; i < 180 && m.mode != Mode::Grounded; ++i) {
        tick(m);
        if (m.tech.wallRunArmTriggerPressed) return false;
    }
    if (m.mode != Mode::Grounded) return false;
    cmd.jumpPressed = cmd.doubleJumpPressed = true;
    tick(jump);
    if (!jump.tech.wallJumpDetachTriggered || !jump.hasDoubleJump) return false;
    cmd = {};
    cmd.move = {side, .2F};
    for (int i = 1; i <= 80 && jump.mode != Mode::Grounded; ++i) {
        cmd.jumpPressed = cmd.doubleJumpPressed = i == 2;
        cmd.jumpHeld = i >= 2;
        tick(jump);
        if (jump.mode == Mode::WallRunning || jump.tech.wallJumpDetachTriggered ||
            jump.tech.doubleJumpPlatformThrown != (i == 2) ||
            (i >= 2 && jump.mode != Mode::Grounded && jump.hasDoubleJump)) return false;
    }
    if (jump.mode != Mode::Grounded || !jump.hasDoubleJump) return false;

    // A lip in reach on the launch tick may catch the held key only
    // after the wall push has actually left the face.
    world.primitives.push_back({"lip", Kind::Cover, {-side,1.1F,2.4F}, {1.4F,1.1F,1.F}, {}, true});
    const auto ledge = dev::buildGreyboxPhysicsWorld(world);
    State climb;
    climb.mode = Mode::Airborne;
    climb.position.y = 1.F;
    climb.velocity.z = 7.F;
    cmd = {};
    cmd.move.y = 1.F;
    cmd.sprintHeld = true;
    unsigned catches = 0;
    for (int i = 1; i <= 36; ++i) {
        cmd.jumpPressed = cmd.doubleJumpPressed = i == 3;
        cmd.jumpHeld = i >= 3;
        const auto hit = movement::stepFacilityMotor(climb, motor, world, ledge, cmd, {0,0,1}, step);
        if (climb.tech.wallJumpDetachTriggered != (i == 3) || climb.tech.doubleJumpPlatformThrown ||
            (i == 3 && (!hit.mantleCandidate || climb.mode != Mode::Airborne))) return false;
        catches += climb.tech.mantleClimbTriggered;
    }
    return catches == 1 && climb.mode == Mode::Grounded && close(climb.position.y, 2.2F);
}

// Spend the HoloStep crossing from panel A to the DevRange perimeter.
// The far wall still allows a deliberate push, but cannot refund the
// charge for the redundant edge two ticks later. Replay across both jumps.
inline bool wallStepTransfer(float side) {
    using namespace net;
    MatchArena arena(MatchMap::DevRange);
    MatchFrame frame;
    frame.phase = MatchPhase::Playing;
    frame.rules.map = MatchMap::DevRange;
    auto& self = frame.players[0];
    arena.spawn(self, 0);
    arena.spawn(frame.players[1], 1);
    self.movement.position = {19.18F * side,0,-8.55F};
    self.view = {};
    MatchCommandHistory history;
    history.reconcile(arena, self, frame.phase);
    const auto tuning = movement::MovementSystem{}.tuning();
    unsigned entries = 0, jumps = 0, throws = 0, lifts = 0, landings = 0;
    std::vector<std::uint8_t> delayed;
    for (unsigned tick = 1; tick <= 150; ++tick) {
        player::PlayerInputCommand cmd;
        cmd.tick = tick;
        cmd.move.y = tick <= 44 ? 1.F : 0.F;
        cmd.sprintHeld = true;
        cmd.jumpPressed = cmd.doubleJumpPressed = tick == 21 || tick == 44 || tick == 47 || tick == 92 || tick == 94;
        cmd.jumpHeld = cmd.jumpPressed || (tick >= 47 && tick < 91) || tick >= 94;
        cmd.slideHeld = tick >= 95;
        const auto before = self.movement;
        (void)history.predict(arena, cmd, tick - 1);
        std::array<MatchInput, 2> inputs{};
        inputs[0].command = cmd;
        inputs[0].observedTick = tick - 1;
        (void)advanceMatch(arena, frame, inputs);
        const auto& m = self.movement;
        entries += m.tech.wallRunArmTriggerPressed;
        jumps += m.tech.wallJumpDetachTriggered;
        throws += m.tech.doubleJumpPlatformThrown;
        lifts += before.holoStep.active && !m.holoStep.active && m.tech.energyPlatformSeconds > 0.F;
        landings += m.landedThisTick;
        if (m.tech.wallRunArmTriggerPressed && entries == 2 &&
            (!close(m.wallRunNormal.x * side, -1.F) || m.velocity.z > before.velocity.z ||
             m.wallRunTimeRemaining + m.airborneTimeSeconds > tuning.wallRunMaxDurationSeconds + .0002F)) return false;
        if (tick >= 47 && !landings && m.hasDoubleJump) return false;
        if ((tick == 44 || tick == 92) && (!m.tech.wallJumpDetachTriggered ||
            !close(m.velocity.x * side, tick == 44 ? tuning.wallJumpImpulse : -tuning.wallJumpImpulse))) return false;
        const auto packet = encodeMatch(frame, 0, 1);
        if (packet.empty()) return false;
        if (tick % 12 == 0) delayed = packet;
        if (!delayed.empty() && tick % 12 == 7) {
            const auto ack = decodeMatch(delayed);
            if (!ack) return false;
            history.reconcile(arena, ack->frame.players[0], ack->frame.phase);
        }
        auto copy = frame;
        copy.players[0].movement = history.predicted().movement;
        if (encodeMatch(copy, 0, 1) != packet) return false;
    }
    return entries == 2 && jumps == 2 && throws == 1 && lifts == 1 && landings == 1 &&
        self.movement.mode == Mode::Sliding && self.movement.hasDoubleJump;
}

// The last step of a pull-up is provisional until the exit sweep.
// A moving lip must neither grant a spent charge nor eat a buffered edge.
inline bool releaseAtLip() {
    const movement::MovementSystem motor;
    const auto empty = deck(0.F);
    auto world = empty;
    world.primitives.push_back({"lip", Kind::Cover, {0, .75F, .6F}, {2, .75F, .6F}, {}, true});
    const auto intact = dev::buildGreyboxPhysicsWorld(world);
    const auto missing = dev::buildGreyboxPhysicsWorld(empty);
    for (bool charged : {false, true}) {
        State m;
        m.mode = Mode::Airborne;
        m.position = {0, .5F, -.88F};
        m.velocity.y = -2.F;
        m.airborneTimeSeconds = .4F;
        m.hasDoubleJump = charged;
        player::PlayerInputCommand cmd;
        cmd.mantleHeld = true;
        movement::stepFacilityMotor(m, motor, world, intact, cmd, {0,0,1}, step);
        if (!m.tech.mantleClimbTriggered || m.hasDoubleJump != charged) return false;
        auto drop = m;
        cmd = {};
        cmd.move.y = -1.F;
        cmd.jumpPressed = cmd.doubleJumpPressed = true;
        movement::stepFacilityMotor(drop, motor, world, intact, cmd, {0,0,1}, step);
        if (drop.mode != Mode::Airborne || drop.velocity.z >= 0.F || drop.velocity.y >= 0.F ||
            drop.tech.doubleJumpPlatformThrown != charged || drop.hasDoubleJump) return false;
        for (int i = 0; i < 60 && m.mantleTimeRemaining > step; ++i)
            movement::stepFacilityMotor(m, motor, world, intact, {}, {0,0,1}, step);
        if (m.mode != Mode::Mantling) return false;
        cmd.move = {};
        movement::stepFacilityMotor(m, motor, empty, missing, cmd, {0,0,1}, step);
        if (m.mode != Mode::Airborne || m.hasDoubleJump != charged || m.airborneTimeSeconds < .4F) return false;
        movement::stepFacilityMotor(m, motor, empty, missing, {}, {0,0,1}, step);
        if (m.tech.doubleJumpPlatformThrown != charged || m.hasDoubleJump) return false;
    }
    return true;
}

inline bool wallTransitions() {
    if (!releaseAtLip()) {
        std::cerr << "Failed pull-up release or last-tick support loss\n";
        return false;
    }
    for (float side : {1.F, -1.F}) {
        if (!wallCounterJump(side) || !finiteWallRun(side) || !wallStepTransfer(side)) {
            std::cerr << "Failed wall transition on side " << side << '\n';
            return false;
        }
    }
    return true;
}

} // namespace locomotion_replay
