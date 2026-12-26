#pragma once

#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "../game/src/net/MatchCommandQueue.hpp"
#include "../game/src/net/MatchSimulation.hpp"
#include "novacore/core/FixedStep.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

namespace locomotion_replay {
using namespace nemisis;
using Mode = movement::MovementMode;
using State = movement::PlayerMovementState;
using Kind = dev::GreyboxPrimitiveKind;
using Vec = novacore::math::Vec3;
constexpr float step = 1.F / 60.F;
inline bool close(float a, float b) { return std::abs(a - b) < .0002F; }

inline dev::GreyboxWorld deck(float height) {
    dev::GreyboxWorld world{};
    world.authored = true;
    world.primitives.push_back({"deck", Kind::Floor, {0, height - .5F, 0}, {20, .5F, 20}, {}, true});
    return world;
}

// These are ordinary house proxies, not special wallrun panels. Test a
// flush seam, two elevations away from the origin and a perpendicular stop.
inline bool facade(float height, float side, bool corner) {
    auto world = deck(height);
    for (float end : {-1.F, 1.F}) {
        world.primitives.push_back({end < 0 ? "south" : "north", Kind::Cover,
            {.7F * side, height + 2, 4 * end}, {.2F, 2, 4}, {}, true});
    }
    if (corner) world.primitives.push_back({"end", Kind::Wall, {0, height + 2, 1.1F}, {4, 2, .1F}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor;
    State m;
    m.position = {0, height, -2.5F};
    unsigned starts = 0;
    bool crossed = false, stopped = false, jumped = false;
    for (int tick = 1; tick <= 36; ++tick) {
        player::PlayerInputCommand cmd;
        cmd.move.y = 1.F;
        cmd.sprintHeld = true;
        cmd.jumpPressed = tick == 21 || (!corner && tick == 30);
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (m.tech.wallRunArmTriggerPressed) {
            if (tick != 24 || m.position.y - height < motor.tuning().wallRunMinHeight) return false;
            ++starts;
        }
        if (m.mode == Mode::WallRunning && hit.wallPrimitiveId == "north") {
            if (m.wallRunNormal.x * side > -.99F || m.wallRunTangent.z < .99F) return false;
            crossed = true;
        }
        if (corner && hit.blocked && hit.sweepPrimitiveId == "end") {
            if (m.hasWallRunContact || m.tech.gravityInvertersActive || std::abs(m.velocity.z) > .001F ||
                m.wallRunContactGraceRemaining != 0.F || !close(m.lastHorizontalSpeed, std::hypot(m.velocity.x, m.velocity.z))) return false;
            stopped = true;
        }
        if (!corner && tick == 30) {
            jumped = m.tech.wallJumpDetachTriggered && !m.hasWallRunContact && m.hasDoubleJump &&
                close(m.velocity.x * side, -motor.tuning().wallJumpImpulse) &&
                close(m.velocity.z, motor.tuning().wallRunSpeed * .74F);
        }
    }
    return starts == 1 && crossed && (corner ? stopped : jumped);
}

inline bool wallFrame() {
    movement::MovementSystem motor;
    player::PlayerInputCommand cmd;
    cmd.move.y = 1;
    State m;
    m.mode = Mode::Airborne;
    m.position.y = 2;
    m.velocity.z = 10;
    m.hasDoubleJump = false;
    m = motor.applyWallRunContact(m, cmd, {true, {-1,0,0}, {0,0,1}}, step);
    if (!m.hasDoubleJump || !m.tech.wallRunArmTriggerPressed) return false;
    // At the maximum permitted turn, the original forward wish is exactly
    // diagonal to the new face. Keep the join even after its first tick.
    auto seam = m;
    for (unsigned i = 0; i < 2; ++i) {
        seam = motor.simulate(seam, cmd, step);
        seam = motor.applyWallRunContact(seam, cmd, {true, {-1,0,1}, {1,0,1}}, step);
        if (seam.mode != Mode::WallRunning || seam.tech.wallRunArmTriggerPressed ||
            !close(seam.lastHorizontalSpeed, 10.F)) return false;
    }
    m = motor.simulate(m, cmd, step);
    // Oppositely wound socket on a shallow join, followed by one missed probe.
    m = motor.applyWallRunContact(m, cmd, {true, {-.8F,0,.6F}, {-.6F,0,-.8F}}, step);
    if (!close(m.velocity.x, 6) || !close(m.velocity.z, 8) || m.tech.wallRunArmTriggerPressed) return false;
    m = motor.simulate(m, cmd, step);
    m = motor.applyWallRunContact(m, cmd, {}, step);
    if (!m.hasWallRunContact || m.wallRunContactGraceRemaining >= motor.tuning().wallRunContactGraceSeconds) return false;
    auto expired = m;
    for (unsigned tick = 0; tick < 8; ++tick) {
        expired = motor.applyWallRunContact(motor.simulate(expired, cmd, step), cmd, {}, step);
    }
    if (expired.mode != Mode::Airborne || expired.hasWallRunContact || expired.tech.gravityInvertersActive) return false;
    for (const auto invalid : {movement::WallRunContact{true, {.8F,0,-.6F}, {.6F,0,.8F}},
                               movement::WallRunContact{true, {-1,0,0}, {-1,0,0}}}) {
        const auto detached = motor.applyWallRunContact(m, cmd, invalid, step);
        if (detached.mode != Mode::Airborne || detached.hasWallRunContact ||
            detached.wallRunContactGraceRemaining > 0.F || detached.wallRunDetachCooldownRemaining <= 0.F) return false;
    }
    cmd.jumpPressed = true;
    m = motor.simulate(m, cmd, step);
    const float along = .6F * m.velocity.x + .8F * m.velocity.z;
    const float away = -.8F * m.velocity.x + .6F * m.velocity.z;
    std::cout << "WALL_JUMP tangent=" << along << " normal=" << away << " charge=" << m.hasDoubleJump << '\n';
    return close(along, 7.4F) && close(away, motor.tuning().wallJumpImpulse) &&
        close(m.velocity.y, motor.tuning().doubleJumpImpulse + motor.tuning().gravity * step) &&
        m.tech.wallJumpDetachTriggered && m.hasDoubleJump && !m.groundJumpAvailable;
}

inline bool slideCycle() {
    movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    const auto world = deck(8);
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    State m;
    m.position.y = 8;
    m.velocity.z = 9;
    player::PlayerInputCommand cmd;
    cmd.slidePressed = true;
    movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
    if (!close(m.velocity.z, tuning.slideMaxSpeed) || !m.crouched) return false;
    auto held = m;
    held.position.y = 0.F;
    cmd = {};
    constexpr int samples = 24;
    for (int i = 1; i <= samples; ++i) {
        cmd.slidePressed = i == 19; // cooldown expired, slide still active
        movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        held = motor.simulate(held, cmd, step);
        if (!close(m.velocity.z, held.velocity.z) || m.mode != Mode::Sliding) return false;
    }
    const float expected = tuning.slideMaxSpeed * (samples + 1) * step -
        tuning.slideFriction * step * step * samples * (samples + 1) * .5F;
    if (!close(m.position.z, expected) || !close(m.velocity.z, tuning.slideMaxSpeed - samples * tuning.slideFriction * step))
        return false;
    auto roof = deck(8);
    roof.primitives.push_back({"beam", Kind::Cover, {0,9.65F,0}, {8,.1F,16}, {}, true});
    const auto low = dev::buildGreyboxPhysicsWorld(roof);
    cmd.move.y = 1;
    cmd.sprintHeld = true;
    int tick = samples;
    while (m.mode == Mode::Sliding && tick < 80) {
        ++tick;
        movement::stepFacilityMotor(m, motor, roof, low, cmd, {0,0,1}, step);
    }
    std::cout << "SLIDE_EXIT tick=" << tick << " distance_25=" << expected << " speed=" << m.velocity.z << '\n';
    if (std::abs(tick * step - tuning.slideMaxDurationSeconds) > step + .00001F ||
        m.mode != Mode::Grounded || m.landedThisTick || !m.crouched || m.slideTimeRemaining != 0.F) return false;
    movement::stepFacilityMotor(m, motor, roof, low, cmd, {0,0,1}, step);
    return close(m.crouchFraction, 1.F) && close(m.position.y, 8.F);
}

inline bool slideDrive() {
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    for (float brake : {0.F, .5F, 1.F}) {
        State m;
        m.velocity.z = tuning.slideMinEntrySpeed + .2F;
        const float initial = m.velocity.z;
        player::PlayerInputCommand cmd;
        cmd.slidePressed = true;
        cmd.move.y = -brake;
        m = motor.simulate(m, cmd, step);
        const float entry = initial + tuning.slideImpulse * (1.F - brake);
        if (m.mode != Mode::Sliding || !close(m.velocity.z, entry)) return false;
        cmd.slidePressed = false;
        cmd.jumpPressed = true;
        m = motor.simulate(m, cmd, step);
        const float exit = entry - (tuning.slideFriction + tuning.slideSteeringAcceleration * brake) * step
            + tuning.slideJumpBoost * (1.F - brake);
        if (m.mode != Mode::Airborne || !close(m.velocity.z, std::min(exit, tuning.slideMaxSpeed))) return false;
    }
    return true;
}

inline bool slideSurface(float side) {
    using namespace novacore::physics;
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    auto world = deck(-4);
    auto physics = dev::buildGreyboxPhysicsWorld(world);
    // Material comes from physics. No name convention in the movement policy.
    physics.addStaticCollider({"polished", SurfaceKind::Slide, {}, {8,2,8}, true,
        side > 0 ? RampDirection::PositiveZ : RampDirection::NegativeZ});
    State m;
    m.mode = Mode::Sliding;
    m.velocity.z = 9.F;
    m.slideTimeRemaining = .8F;
    for (int tick = 0; tick < 12; ++tick) {
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, {}, {0,0,1}, step);
        if (!hit.onRamp || !hit.grounded || hit.groundPrimitiveId != "polished") return false;
    }
    const float drag = tuning.slideFriction * surfaceResponseFor(SurfaceKind::Slide).frictionScale;
    const float expected = 9.F + (side * tuning.gravity * 4.F / 17.F - drag) * 12 * step;
    std::cout << "SLIDE_TRACTION expected=" << expected << " measured=" << m.velocity.z << '\n';
    return close(m.velocity.z, expected) && close(m.lastHorizontalSpeed, expected);
}

inline bool angledImpact(Mode mode, float side) {
    using namespace novacore::physics;
    const movement::MovementSystem motor;
    const auto world = deck(0);
    auto physics = dev::buildGreyboxPhysicsWorld(world);
    // Keep this barrier too short for a wall run. Hit it diagonally with
    // either a grounded sprint or an airborne player below the attach height.
    physics.addStaticCollider({"angle", SurfaceKind::Wall, {0,.5F,0}, {.1F,.5F,8}, true,
                               RampDirection::None, 0.F, {}, 45.F * side});
    State m;
    m.mode = mode;
    m.position = {0, mode == Mode::Airborne ? .2F : 0.F, -.8F};
    m.velocity.z = motor.tuning().sprintSpeed;
    player::PlayerInputCommand cmd;
    cmd.move.y = 1.F;
    cmd.sprintHeld = true;
    for (unsigned tick = 0; tick < 3; ++tick) {
        const auto free = motor.simulate(m, cmd, step, {0,0,1}, false);
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (hit.sweepPrimitiveId != "angle") continue;
        const float tangent = free.velocity.z * .5F;
        return m.mode == mode && close(m.velocity.x * side, tangent) && close(m.velocity.z, tangent) &&
            close(m.lastHorizontalSpeed, std::hypot(m.velocity.x, m.velocity.z));
    }
    return false;
}

inline bool sprintOverStep(float y) {
    const movement::MovementSystem motor;
    auto world = deck(y);
    world.primitives.push_back({"curb", Kind::Cover, {0, y + .14F, 2}, {2,.14F,1}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    State m;
    m.position.y = y;
    m.velocity.z = motor.tuning().sprintSpeed;
    player::PlayerInputCommand cmd;
    cmd.move.y = 1.F;
    cmd.sprintHeld = true;
    unsigned steps = 0;
    for (unsigned tick = 0; tick < 35; ++tick) {
        const auto oldY = m.position.y;
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (!hit.grounded || m.landedThisTick || m.mode != Mode::Grounded ||
            !close(m.lastHorizontalSpeed, motor.tuning().sprintSpeed)) return false;
        if (hit.stepped) {
            if (hit.groundPrimitiveId != "curb" || !close(m.position.y - oldY, .28F)) return false;
            ++steps;
        }
    }
    return steps == 1 && close(m.position.y, y) && close(m.groundedTimeSeconds, 35 * step);
}

inline bool wallToDeck(float y) {
    const movement::MovementSystem motor;
    const auto world = deck(y);
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    State m;
    m.mode = Mode::Airborne;
    m.position.y = y + .37F;
    m.velocity = {0, -24.F, 7.F};
    player::PlayerInputCommand cmd;
    cmd.move.y = 1.F;
    // A fast descent can cross the entire wall clearance in one sweep.
    m = motor.applyWallRunContact(m, cmd, {true,{1,0,0},{0,0,1},.37F}, step);
    if (m.mode != Mode::WallRunning) return false;
    cmd.slidePressed = true;
    const float impact = -m.velocity.y - motor.tuning().wallRunVerticalAcceleration * step;
    const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
    if (!hit.grounded || !hit.sweepHit || !m.landedThisTick || !close(m.lastLandingSpeed, impact) ||
        m.mode != Mode::Sliding || m.hasWallRunContact || m.tech.gravityInvertersActive ||
        !close(m.position.y, y) || m.velocity.y != 0.F || !close(m.groundedTimeSeconds, step)) return false;
    const float entry = m.lastHorizontalSpeed;
    movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
    return !m.landedThisTick && m.mode == Mode::Sliding && m.lastHorizontalSpeed < entry;
}

inline bool slideEdges() {
    using namespace novacore::physics;
    const movement::MovementSystem motor;
    const auto world = deck(0);
    auto physics = dev::buildGreyboxPhysicsWorld(world);
    physics.addStaticCollider({"diagonal", SurfaceKind::Wall, {0,2,0}, {.1F,2,8}, true,
                               RampDirection::None, 0.F, {}, 45.F});
    State m;
    m.mode = Mode::Sliding;
    m.slideTimeRemaining = .8F;
    m.position.z = -1.05F;
    m.velocity.z = 9;
    bool touched = false;
    for (unsigned tick = 0; tick < 6; ++tick) {
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, {}, {0,0,1}, step);
        if (std::ranges::any_of(hit.sweepContacts, [](const auto& c) {
                return c.primitiveId == "diagonal" && c.blocking && !c.walkable;
            })) {
            if (!close(m.velocity.x, m.velocity.z) || m.velocity.z < 4.F || m.lastHorizontalSpeed > 6.4F) return false;
            touched = true;
        }
    }
    if (!touched || m.position.x <= .1F) return false;

    // Support loss must close the slide immediately, even while crouched.
    auto edge = deck(0);
    edge.primitives.front().halfExtents.z = 1.F;
    const auto drop = dev::buildGreyboxPhysicsWorld(edge);
    m = {};
    m.velocity.z = 7.F;
    player::PlayerInputCommand cmd;
    cmd.slidePressed = true;
    for (unsigned tick = 0; tick < 20; ++tick) {
        movement::stepFacilityMotor(m, motor, edge, drop, cmd, {0,0,1}, step);
        cmd.slidePressed = false;
        if (m.mode == Mode::Airborne) return m.slideTimeRemaining == 0.F && m.velocity.z > 6.F;
    }
    return false;
}

inline bool wallRelease(float side) {
    const movement::MovementSystem motor;
    auto world = deck(0);
    world.primitives.push_back({"facade", Kind::Wall, {.7F * side, 2, 0}, {.2F, 2, 4}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    State m;
    m.position.y = 1.5F;
    m.mode = Mode::Airborne;
    m.velocity.z = motor.tuning().walkSpeed;
    player::PlayerInputCommand cmd;
    cmd.move.y = 1;
    const auto first = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
    if (m.mode != Mode::WallRunning || !first.nearWallRunSurface) return false;
    auto diagonal = m;
    cmd.move = {-side, 1};
    movement::stepFacilityMotor(diagonal, motor, world, physics, cmd, {0,0,1}, step);
    if (diagonal.mode != Mode::WallRunning || diagonal.tech.wallRunArmTriggerPressed) return false;
    auto jump = m;
    cmd.move = {-side, 0};
    const auto previous = m.velocity;
    const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
    if (!hit.nearWallRunSurface || m.mode != Mode::Airborne || m.hasWallRunContact ||
        m.tech.gravityInvertersActive || m.tech.wallJumpDetachTriggered || m.position.x * side >= 0 ||
        m.velocity.z > previous.z || !close(m.velocity.y, previous.y + motor.tuning().gravity * step)) return false;
    // Still beside the face after cooldown with a fresh outward wish.
    m.position.x = m.velocity.x = m.wallRunDetachCooldownRemaining = 0;
    movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
    if (m.hasWallRunContact || m.tech.wallRunArmTriggerPressed) return false;
    cmd.jumpPressed = true;
    movement::stepFacilityMotor(jump, motor, world, physics, cmd, {0,0,1}, step);
    if (!jump.tech.wallJumpDetachTriggered || !close(jump.velocity.x * side, -motor.tuning().wallJumpImpulse))
        return false;

    // A dash out of a low run is still in flight, even inside walking snap
    // range. It must not grant a ground jump a third of a metre above the deck.
    State descending;
    descending.mode = Mode::Airborne;
    descending.position.y = .4F;
    descending.velocity = {0, -2, motor.tuning().walkSpeed};
    cmd = {};
    cmd.move.y = 1;
    movement::stepFacilityMotor(descending, motor, world, physics, cmd, {0,0,1}, step);
    if (descending.mode != Mode::WallRunning) return false;
    const float fall = descending.position.y + (descending.velocity.y + motor.tuning().gravity * step) * step;
    cmd.move = {-side, 0};
    cmd.dashPressed = true;
    const auto dash = movement::stepFacilityMotor(descending, motor, world, physics, cmd, {0,0,1}, step);
    return !dash.grounded && descending.mode == Mode::Airborne && !descending.groundJumpAvailable &&
        descending.dashCooldownRemaining > 0 && close(descending.position.y, fall);
}

inline bool wallGap(float side) {
    const movement::MovementSystem motor;
    auto world = deck(0);
    world.primitives.push_back({"end", Kind::Wall, {.7F * side, 2, 0}, {.2F, 2, 4}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    State m;
    m.position = {0, 1, 3.8F};
    m.mode = Mode::Airborne;
    m.velocity.z = 4.2F;
    player::PlayerInputCommand cmd;
    cmd.move.y = 1;
    unsigned missed = 0;
    bool graceJump = false, expired = false;
    for (unsigned tick = 0; tick < 16; ++tick) {
        const auto previous = m.velocity;
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (hit.nearWallRunSurface) {
            if (m.mode != Mode::WallRunning || missed) return false;
            continue;
        }
        if (m.mode == Mode::Airborne) return graceJump && expired && !m.hasWallRunContact && !m.tech.gravityInvertersActive;
        // Grace bridges a seam and still permits a jump. It cannot provide
        // repeated powered strides once the probe has lost the facade.
        if (++missed > 1 && (!close(m.velocity.x, previous.x) || !close(m.velocity.z, previous.z) ||
            !close(m.velocity.y, previous.y + motor.tuning().gravity * step))) return false;
        if (missed == 2 || m.wallRunContactGraceRemaining <= step) {
            auto launch = m;
            auto press = cmd;
            press.jumpPressed = press.doubleJumpPressed = true;
            movement::stepFacilityMotor(launch, motor, world, physics, press, {0,0,1}, step);
            if (launch.mode != Mode::Airborne || launch.hasWallRunContact) return false;
            if (missed == 2) {
                graceJump = launch.tech.wallJumpDetachTriggered && launch.hasDoubleJump && !launch.holoStep.active;
            } else {
                expired = !launch.tech.wallJumpDetachTriggered && !launch.hasDoubleJump && launch.holoStep.active;
            }
        }
    }
    return false;
}

inline bool airOnlyOnDeck(float y) {
    const movement::MovementSystem motor;
    const auto world = deck(y);
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    State start;
    start.position.y = y;
    player::PlayerInputCommand cmd;
    cmd.doubleJumpPressed = true;
    for (unsigned i = 0; i < 2; ++i) {
        const auto hit = movement::stepFacilityMotor(start, motor, world, physics, cmd, {0,0,1}, step);
        if (!hit.grounded || start.mode != Mode::Grounded || start.landedThisTick || start.holoStep.active ||
            start.doubleJumpBufferRemaining != 0 || !close(start.groundedTimeSeconds, (i + 1) * step)) return false;
        cmd.doubleJumpPressed = false;
    }
    return true;
}

inline bool supportEdges(float y) {
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    auto world = deck(y);
    world.primitives.front().halfExtents.z = 1;
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    for (bool slide : {false, true}) {
        State m;
        m.position = {0, y, 1.35F};
        m.velocity.z = tuning.sprintSpeed;
        player::PlayerInputCommand cmd;
        cmd.move.y = 1;
        cmd.sprintHeld = true;
        cmd.slidePressed = slide;
        const auto edge = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (edge.grounded || m.mode != Mode::Airborne || m.slideTimeRemaining != 0 ||
            !close(m.coyoteTimeRemaining, tuning.coyoteTimeSeconds)) return false;
        cmd.slidePressed = false;
        for (int i = 1; i <= 6; ++i) {
            if (i >= 5) {
                auto launch = m;
                auto press = cmd;
                press.jumpPressed = press.doubleJumpPressed = true;
                movement::stepFacilityMotor(launch, motor, world, physics, press, {0,0,1}, step);
                if (i == 5 && (!close(launch.velocity.y, tuning.jumpVelocity + tuning.gravity * step) ||
                    !launch.hasDoubleJump || launch.holoStep.active)) return false;
                if (i == 6 && (launch.velocity.y >= 0 || launch.hasDoubleJump || !launch.holoStep.active)) return false;
            }
            movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        }
        if (m.groundJumpAvailable || m.coyoteTimeRemaining != 0) return false;
    }
    return true;
}

inline bool bufferedHeadroom(float y) {
    const movement::MovementSystem motor;
    for (bool blocked : {false, true}) {
        auto world = deck(y);
        if (blocked) world.primitives.push_back({"beam", Kind::Cover,
            {0, y + dev::kPlayerCrouchHeight + .104F, 0}, {4, .1F, 1}, {}, true});
        const auto physics = dev::buildGreyboxPhysicsWorld(world);
        State m;
        m.position.y = y + .002F;
        m.mode = Mode::Airborne;
        m.hasDoubleJump = m.groundJumpAvailable = false;
        m.crouched = true;
        m.crouchFraction = 1.F;
        m.velocity = {0, -1, 5};
        m.jumpBufferRemaining = 2 * step;
        player::PlayerInputCommand cmd;
        cmd.crouchHeld = true;
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (!hit.grounded || m.landedThisTick != blocked || m.jumpBufferRemaining != 0 ||
            m.mode != (blocked ? Mode::Grounded : Mode::Airborne) ||
            !close(m.velocity.y, blocked ? 0.F : motor.tuning().jumpVelocity)) return false;
        movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (m.landedThisTick || (blocked ? !close(m.position.y, y) : m.position.y <= y)) return false;
    }
    return true;
}

inline bool lowSlideJump(float y) {
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    for (float gap : {0.F, .004F, .006F, .08F}) {
        auto world = deck(y);
        world.primitives.push_back({"beam", Kind::Cover, {0, y + dev::kPlayerCrouchHeight + gap + .1F, 0},
            {4, .1F, 1}, {}, true});
        const auto physics = dev::buildGreyboxPhysicsWorld(world);
        State m;
        m.position.y = y;
        m.velocity.z = tuning.walkSpeed;
        player::PlayerInputCommand cmd;
        cmd.slidePressed = true;
        movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        cmd = {};
        cmd.jumpPressed = cmd.doubleJumpPressed = true;
        const auto before = m;
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (gap > .01F) {
            if (!hit.ceilingHit || m.mode != Mode::Airborne || m.velocity.y != 0 ||
                m.position.y <= y || m.position.y > y + gap || m.velocity.z <= before.velocity.z) return false;
            continue;
        }
        const auto coast = before.velocity.z - tuning.slideFriction * step;
        if (!hit.grounded || m.mode != Mode::Sliding || m.landedThisTick || !close(m.position.y, y) ||
            !close(m.velocity.z, coast) || !close(m.position.z - before.position.z, coast * step) ||
            m.jumpBufferRemaining != 0 || m.doubleJumpBufferRemaining != 0) return false;
        for (unsigned i = 0; i < 14; ++i) {
            player::PlayerInputCommand repeat;
            repeat.jumpPressed = repeat.doubleJumpPressed = i < 6 && i % 2 == 1;
            const auto follow = movement::stepFacilityMotor(m, motor, world, physics, repeat, {0,0,1}, step);
            if (!follow.grounded || m.landedThisTick || m.mode != Mode::Sliding || m.velocity.y != 0 ||
                !close(m.velocity.z, coast - tuning.slideFriction * step * (i + 1))) return false;
        }
        if (m.position.z <= 1 + dev::kPlayerCapsuleRadius) return false;
        movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (m.mode != Mode::Airborne || m.velocity.y <= 0 || m.velocity.z < coast) return false;
    }
    return true;
}

// Compare the full local traversal payload, including cooldowns, contact
// basis and one-shot tech cues. Also verify the actual command history
// replay after delayed, encoded acknowledgements around jump and fire.
enum class Route { Wall, Slide, Chain, Release };

inline bool matchRoute(float side, Route route) {
    using namespace net;
    const bool slide = route == Route::Slide;
    const bool chain = route == Route::Chain;
    const bool release = route == Route::Release;
    constexpr unsigned ticks = 100;
    constexpr std::array irregular{.004, .011, .038, .006, .015};
    MatchArena arena(MatchMap::DevRange);
    const auto physics = dev::buildGreyboxPhysicsWorld(arena.world());
    movement::MovementSystem motor;
    std::array<std::vector<std::uint8_t>, ticks> reference;
    for (int hz : {60, 120, 165, 240, 0}) {
        arena.clearRewindHistory();
        MatchFrame frame;
        frame.phase = MatchPhase::Playing;
        frame.rules.map = MatchMap::DevRange;
        auto& self = frame.players[0];
        arena.spawn(self, 0);
        arena.spawn(frame.players[1], 1);
        self.movement.position = slide ? Vec{9.5F * side, 0, -19.F} : Vec{17.82F * side, 0, -8.55F};
        self.view = {};
        auto local = self.movement;
        MatchCommandHistory history;
        MatchCommandQueue server;
        history.reconcile(arena, self, frame.phase);
        novacore::core::FixedStepAccumulator clock({60., .25});
        std::vector<std::uint8_t> delayed;
        unsigned entries = 0, slides = 0, shots = 0, replays = 0, landings = 0;
        unsigned rampTouch = 0;
        for (unsigned present = 0; present < 600 && frame.tick < ticks; ++present) {
            clock.advance(hz ? 1. / hz : irregular[present % irregular.size()]);
            while (clock.shouldStep() && frame.tick < ticks) {
                clock.consumeStep();
                const unsigned tick = frame.tick + 1U;
                player::PlayerInputCommand cmd;
                cmd.tick = tick;
                cmd.move.y = tick < 36 ? 1.F : 0.F;
                cmd.sprintHeld = tick < 30;
                cmd.slidePressed = slide && tick == 20;
                if (slide && tick >= 23 && tick <= 29) cmd.move = {side, 0};
                cmd.jumpPressed = cmd.doubleJumpPressed = tick == 30 || (!slide && tick == 21);
                if (release) {
                    if (tick == 5) cmd.doubleJumpPressed = true;
                    if (tick >= 30 && tick <= 45) {
                        cmd.move = {side, 0};
                        cmd.jumpPressed = cmd.doubleJumpPressed = tick == 38;
                    }
                    cmd.slideHeld = tick >= 64;
                }
                if (chain) {
                    // Launch, spend one HoloStep, try one redundant jump,
                    // catch the slope, carve inward and spring off the slide.
                    if (tick == 38 || tick == 52 || tick == 94) cmd.jumpPressed = cmd.doubleJumpPressed = true;
                    cmd.slideHeld = tick >= 64 && tick <= 94;
                    if (tick > 86 && tick < 94) cmd.move.x = side;
                }
                cmd.adsHeld = tick >= 30;
                cmd.fireHeld = tick == 31 || tick == 46;
                dev::GreyboxCollisionResult predicted, confirmed;
                const auto shot = history.predict(arena, cmd, tick - 1, &predicted);
                const auto batch = decodeMatchCommands(encodeMatchCommands(0, 1, history.resendBatch()));
                if (!batch) return false;
                server.receive(self.acknowledged, batch->inputs);
                std::array<MatchInput, 2> inputs{};
                inputs[0] = server.takeNext(self.acknowledged);
                if (inputs[0].command.tick != tick || inputs[0].observedTick != tick - 1) return false;
                const auto hit = movement::stepFacilityMotor(local, motor, arena.world(), physics,
                    player::commandRelativeToView(cmd, self.view), player::viewVectors(self.view).forward, step);
                const auto events = advanceMatch(arena, frame, inputs, &confirmed);
                for (const auto* sample : {&predicted, &confirmed}) {
                    if (sample->grounded != hit.grounded || sample->groundPrimitiveId != hit.groundPrimitiveId ||
                        sample->wallPrimitiveId != hit.wallPrimitiveId || sample->ceilingHit != hit.ceilingHit ||
                        sample->nearWallRunSurface != hit.nearWallRunSurface) return false;
                }
                const auto packet = encodeMatch(frame, 0, 1);
                if (packet.empty() || events.fired[0] != shot.has_value()) return false;
                if (hz == 60) reference[tick - 1] = packet;
                else if (packet != reference[tick - 1]) return false;
                if (tick % 12 == 0) delayed = packet;
                if (!delayed.empty() && tick % 12 == 7) {
                    const auto ack = decodeMatch(delayed);
                    if (!ack || ack->frame.players[0].acknowledged != tick - 7) return false;
                    history.reconcile(arena, ack->frame.players[0], ack->frame.phase);
                    ++replays;
                }
                auto copy = frame;
                copy.players[0].movement = local;
                if (encodeMatch(copy, 0, 1) != packet) return false;
                copy.players[0].movement = history.predicted().movement;
                copy.players[0].weapon = history.predicted().weapon;
                if (encodeMatch(copy, 0, 1) != packet) return false;
                entries += local.tech.wallRunArmTriggerPressed;
                slides += local.mode == Mode::Sliding;
                shots += events.fired[0];
                if (release) {
                    if (tick == 5 && (!hit.grounded || local.mode != Mode::Grounded)) return false;
                    if (tick == 30 && (local.velocity.x * side >= 0 || !hit.nearWallRunSurface)) return false;
                    if (tick == 38 && !local.holoStep.active) return false;
                    if (tick == 41 && !close(local.velocity.y, motor.tuning().doubleJumpImpulse)) return false;
                    if (local.landedThisTick) {
                        if (!hit.grounded || local.mode != Mode::Sliding) return false;
                        if (hz == 60) std::cout << "WALL_RELEASE side=" << side << " land_tick=" << tick
                            << " impact=" << local.lastLandingSpeed << " slide=" << local.lastHorizontalSpeed << '\n';
                        ++landings;
                    }
                }
                if (chain) {
                    const auto& tuning = motor.tuning();
                    const float speed = std::hypot(local.velocity.x, local.velocity.z);
                    if (!std::isfinite(speed) || speed > tuning.maxValidatedHorizontalSpeed + .0002F) return false;
                    if (tick == 38 && !local.holoStep.active) return false;
                    if (tick == 41 && !close(local.velocity.y, tuning.doubleJumpImpulse)) return false;
                    if (tick >= 41 && tick < 86 && (local.hasDoubleJump || local.holoStep.active)) return false;
                    if (tick == 52 && !close(local.velocity.y, tuning.doubleJumpImpulse + tuning.gravity * 11 * step))
                        return false;
                    if (local.mode == Mode::Sliding) {
                        if (!hit.onRamp || !hit.grounded || speed > tuning.slideMaxSpeed + .0002F) return false;
                        if (!rampTouch) {
                            if (!local.landedThisTick || speed < 10.F) return false;
                            rampTouch = tick;
                        }
                    }
                    if (tick == 93 && (speed < 10.F || local.velocity.x * side >= -local.velocity.z)) return false;
                    if (tick == 94 && (local.mode != Mode::Airborne || local.velocity.y <= 0.F ||
                        !close(speed, tuning.slideMaxSpeed) || local.slideTimeRemaining != 0.F)) return false;
                }
                const bool wallJump = !slide && !release;
                if (tick == 30 && (local.mode != Mode::Airborne || local.tech.wallJumpDetachTriggered != wallJump))
                    return false;
            }
        }
        if (frame.tick != ticks || replays != 7 || shots != 2 || entries != (slide ? 0U : 1U)) return false;
        if (chain) {
            if (rampTouch < 86 || rampTouch > 88 || slides != 94 - rampTouch) return false;
        } else if (release) {
            if (landings != 1 || slides == 0) return false;
        } else if (slides != (slide ? 10U : 0U)) return false;
        if (hz == 60) std::cout << "LOCOMOTION_MATCH side=" << side << " route=" << int(route)
            << " ramp=" << rampTouch << " ticks=" << ticks << " clocks=5 delayed_ack=" << replays << '\n';
    }
    return true;
}

inline bool run() {
    bool ok = true;
    const auto check = [&](bool result, const char* name) {
        if (!result) { std::cerr << "FAIL locomotion: " << name << '\n'; ok = false; }
    };
    for (float y : {0.F, 12.F, -8.F}) {
        check(wallToDeck(y), "wall impact to buffered slide");
        check(sprintOverStep(y), "one step signal across a raised support");
        check(airOnlyOnDeck(y), "air-only input keeps support without a false landing");
        check(supportEdges(y), "sprint / slide coyote boundary");
        check(bufferedHeadroom(y), "buffered landing jump needs overhead clearance");
        check(lowSlideJump(y), "slide launch needs headroom, real head bump keeps tangent");
    }
    for (float side : {-1.F, 1.F}) {
        check(wallRelease(side), "outward steering releases without adding a wall jump");
        check(wallGap(side), "wall grace is ballistic once contact is lost");
        check(angledImpact(Mode::Grounded, side), "sprint keeps speed along a rotated wall");
        check(angledImpact(Mode::Airborne, side), "airborne player keeps speed along a rotated wall");
        for (float y : {0.F, 12.F, -8.F}) {
            check(facade(y, side, false), "house seam, relative clearance and launch");
            check(facade(y, side, true), "blocking perpendicular wall");
        }
        check(slideSurface(side), "confirmed low-traction slope");
        check(matchRoute(side, Route::Wall), "local / prediction / authority wall route");
        check(matchRoute(side, Route::Slide), "local / prediction / authority slide route");
        check(matchRoute(side, Route::Chain), "wall / step / ramp / slide / jump chain");
        check(matchRoute(side, Route::Release), "steer away / HoloStep / landing slide after delayed ack");
    }
    check(wallFrame(), "heading continuity, grace, detach and fast jump");
    check(slideCycle(), "slide distance, expiry, low beam and repeated edge");
    check(slideEdges(), "oblique clipping and support loss");
    check(slideDrive(), "analog braking gates both impulses");
    return ok;
}
} // namespace locomotion_replay
