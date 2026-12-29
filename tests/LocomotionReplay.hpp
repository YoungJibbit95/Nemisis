#pragma once

#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "../game/src/net/MatchCommandQueue.hpp"
#include "../game/src/net/MatchSimulation.hpp"
#include "novacore/core/FixedStep.hpp"
#include "novacore/render/CameraProjection.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numbers>
#include <string>
#include <string_view>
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

inline bool slideBrake(float side) {
    using namespace novacore::physics;
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    const auto world = deck(-12);
    auto physics = dev::buildGreyboxPhysicsWorld(world);
    physics.addStaticCollider({"slick", SurfaceKind::Slide, {}, {8,6.4F,8}, true,
        side > 0 ? RampDirection::NegativeZ : RampDirection::PositiveZ});
    for (float brake : {0.F, .5F, 1.F}) {
        State m;
        m.mode = Mode::Sliding;
        m.slideTimeRemaining = .8F;
        m.velocity.z = 7.F * side;
        player::PlayerInputCommand cmd;
        cmd.move.y = -side * brake;
        const float grip = std::lerp(surfaceResponseFor(SurfaceKind::Slide).frictionScale, 1.F, brake);
        const float change = -tuning.gravity * .8F / 1.64F - tuning.slideFriction * grip -
            tuning.slideSteeringAcceleration * brake;
        for (int tick = 1; tick <= 12; ++tick) {
            const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
            if (!hit.onRamp || !hit.grounded || hit.groundPrimitiveId != "slick" ||
                m.mode != Mode::Sliding || m.landedThisTick || !close(m.velocity.z * side, 7.F + change * tick * step) ||
                !close(m.lastHorizontalSpeed, m.velocity.z * side)) return false;
        }
        std::cout << "SLOPE_BRAKE side=" << side << " brake=" << brake << " speed=" << m.lastHorizontalSpeed
                  << " travel=" << m.position.z * side << '\n';
        if (brake == 1.F && m.lastHorizontalSpeed >= 7.F) return false;
    }
    return true;
}

inline bool groundTurn(float side) {
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    const auto world = deck(2);
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    State start;
    start.position.y = 2;
    start.velocity.z = tuning.sprintSpeed;
    player::PlayerInputCommand cmd;
    cmd.sprintHeld = true;
    float previous = 0;
    for (float alignment : {1.F, .35001F, .34999F, 0.F, -1.F}) {
        State m = start;
        cmd.move = {side * std::sqrt(1.F - alignment * alignment), alignment};
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        const float delta = std::sqrt((m.velocity - start.velocity).lengthSquared());
        if (!hit.grounded || m.lastHorizontalSpeed > tuning.sprintSpeed + .0001F ||
            delta > tuning.groundTurnAcceleration * step + .0001F || delta < previous - .0001F) return false;
        if (alignment == .34999F && !close(delta, previous)) return false;
        if (alignment <= 0.F && !close(delta, tuning.groundTurnAcceleration * step)) return false;
        previous = delta;
    }
    for (auto move : {novacore::math::Vec2{side, 1.F}, novacore::math::Vec2{-side, -1.F}, novacore::math::Vec2{}}) {
        cmd.move = move;
        for (int tick = 0; tick < 30; ++tick) {
            const auto hit = movement::stepFacilityMotor(start, motor, world, physics, cmd, {0,0,1}, step);
            if (!hit.grounded || start.landedThisTick || start.lastHorizontalSpeed > tuning.sprintSpeed + .0001F)
                return false;
        }
        if (move.y != 0 && (!close(start.lastHorizontalSpeed, tuning.sprintSpeed) ||
            !close(start.velocity.z * side, start.velocity.x) || start.velocity.z * move.y <= 0)) return false;
    }
    return start.lastHorizontalSpeed == 0.F;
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

inline bool wallBrake(float side) {
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    auto world = deck(0);
    world.primitives.push_back({"facade", Kind::Wall, {.7F * side, 2, 0}, {.2F, 2, 12}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    for (float sign : {-1.F, 1.F}) {
        State m;
        m.mode = Mode::Airborne;
        m.position.y = 2;
        m.velocity.z = 5 * sign;
        player::PlayerInputCommand cmd;
        cmd.move.y = -sign;
        auto refusing = m;
        const auto entry = movement::stepFacilityMotor(refusing, motor, world, physics, cmd, {0,0,1}, step);
        if (!entry.nearWallRunSurface || refusing.mode != Mode::Airborne || refusing.tech.wallRunArmTriggerPressed)
            return false;
        cmd.move.y = sign;
        movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (m.mode != Mode::WallRunning || !m.tech.wallRunArmTriggerPressed) return false;
        cmd.move.y = -sign;
        const float speed = m.velocity.z * sign;
        for (int tick = 1; tick <= 12; ++tick) {
            const auto before = m;
            const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
            if (!hit.nearWallRunSurface || m.tech.wallRunArmTriggerPressed || m.tech.wallJumpDetachTriggered ||
                m.velocity.z * sign >= before.velocity.z * sign || !close(m.lastHorizontalSpeed, std::abs(m.velocity.z)))
                return false;
            if (before.mode == Mode::WallRunning) {
                const float along = speed - tuning.wallRunAcceleration * step * tick;
                if (!close(m.velocity.z * sign, along) ||
                    (m.mode == Mode::WallRunning) != (along >= tuning.wallRunEntryMinSpeed)) return false;
                auto jump = before;
                auto press = cmd;
                press.jumpPressed = press.doubleJumpPressed = true;
                movement::stepFacilityMotor(jump, motor, world, physics, press, {0,0,1}, step);
                if (!jump.tech.wallJumpDetachTriggered || !close(jump.velocity.x * side, -tuning.wallJumpImpulse) ||
                    jump.velocity.z * sign > before.velocity.z * sign || !jump.hasDoubleJump) return false;
            } else if (m.hasWallRunContact || m.tech.gravityInvertersActive || m.mode != Mode::Airborne) return false;
        }
        std::cout << "WALL_BRAKE side=" << side << " sign=" << sign << " start=" << speed
                  << " end=" << m.velocity.z * sign << " travel=" << m.position.z * sign << '\n';
    }
    return true;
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
        if (m.mode != Mode::Airborne || m.hasWallRunContact || m.tech.gravityInvertersActive ||
            m.wallRunTimeRemaining > 0.F || !close(m.position.x, 0.F)) return false;
        if (m.wallRunContactGraceRemaining <= 0.F) return graceJump && expired;
        // Grace still permits a jump, but even the first missed sweep
        // must travel on the ballistic path, without one last stride.
        ++missed;
        if (!close(m.velocity.x, previous.x) || !close(m.velocity.z, previous.z) ||
            !close(m.velocity.y, previous.y + motor.tuning().gravity * step) ||
            !close(hit.requestedDisplacement.z, previous.z * step) ||
            !close(hit.requestedDisplacement.y, m.velocity.y * step)) return false;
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

inline bool wallModules(float side) {
    movement::MovementSystem motor;
    constexpr float skin = novacore::physics::CharacterSweepQuery{}.skinWidth;
    std::array<State, 100> reference;
    float error = 0.F;
    for (int pieces : {1, 4, 10}) {
        auto world = deck(0);
        const float span = 10.F / pieces;
        for (int i = pieces - 1; i >= 0; --i) {
            world.primitives.push_back({std::to_string(i), i % 2 ? Kind::Wall : Kind::Cover,
                {.7F * side, 2, -5.F + (i + .5F) * span}, {.2F, 2, .5F * span}, {}, true});
        }
        const auto physics = dev::buildGreyboxPhysicsWorld(world);
        State m;
        m.position.z = -3.9F;
        unsigned starts = 0, strides = 0, landings = 0;
        for (unsigned i = 0; i < reference.size(); ++i) {
            player::PlayerInputCommand cmd;
            cmd.move.y = 1;
            cmd.sprintHeld = true;
            cmd.jumpPressed = i == 20;
            const auto feet = m.position;
            const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
            if (pieces == 1) reference[i] = m;
            const auto& base = reference[i];
            error = std::max(error, std::sqrt((base.position - m.position).lengthSquared()));
            if (error > skin || m.mode != base.mode || m.wallRunTimeRemaining != base.wallRunTimeRemaining ||
                m.hasWallRunContact != base.hasWallRunContact || m.tech.wallJumpDetachTriggered) return false;
            if (m.mode == Mode::WallRunning) {
                if (!hit.nearWallRunSurface || m.position.z > 5.F + skin || !m.hasWallRunContact ||
                    !close(m.velocity.x, 0) || m.velocity.z > motor.tuning().wallRunSpeed + .0002F) return false;
                const auto travel = player::confirmedCameraTravel(hit, feet, m, 0);
                if ((travel - (m.position - feet)).lengthSquared() > 1e-8F) return false;
                ++strides;
            }
            starts += m.tech.wallRunArmTriggerPressed;
            landings += m.landedThisTick;
        }
        if (starts != 1 || strides < 45 || landings != 1 || m.mode != Mode::Grounded) return false;
    }
    std::cout << "WALL_MODULES side=" << side << " pieces=1,4,10 max_error_m=" << error << '\n';
    return true;
}

inline bool wallJoint(float side, float turn, float gap, float distance = .5F, int pieces = 1) {
    auto world = deck(0);
    auto physics = dev::buildGreyboxPhysicsWorld(world);
    const float yaw = turn * side, a = yaw * std::numbers::pi_v<float> / 180.F;
    const Vec forward{std::sin(a), 0, std::cos(a)}, right{forward.z, 0, -forward.x};
    using Surface = novacore::physics::SurfaceKind;
    const auto kind = pieces == 1 ? Surface::WallRun : Surface::Cover;
    const Vec half{.2F, 3, 3.F / pieces};
    for (int i = 0; i < pieces; ++i) {
        const float offset = half.z * (1 + 2 * i);
        physics.addStaticCollider({"a" + std::to_string(i), kind, {.7F * side, 3, -offset}, half, true});
        physics.addStaticCollider({"b" + std::to_string(i), kind,
            Vec{.5F * side, 3, gap} + forward * offset + right * (.2F * side), half, true, {}, 0, {}, yaw});
    }
    movement::MovementSystem motor;
    State m;
    m.position = {side * (.5F - distance), 0, -3.9F};
    for (int tick = 1; tick <= 42; ++tick) {
        player::PlayerInputCommand cmd;
        cmd.move.y = 1;
        cmd.sprintHeld = true;
        cmd.jumpPressed = tick == 21;
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        if (tick < 24) continue;
        // At tick 35 the stride passes from -109 mm to +28 mm, skipping
        // the entire 20 mm opening even with a perfect endpoint probe.
        if (tick == 35 && (gap > .003F || turn > 45.F))
            return m.mode == Mode::Airborne && !m.hasWallRunContact && !hit.nearWallRunSurface &&
                !m.tech.gravityInvertersActive && close(m.velocity.x, 0.F) && close(m.position.x, 0.F);
        if (m.mode != Mode::WallRunning || !m.hasWallRunContact || m.tech.wallRunArmTriggerPressed != (tick == 24) ||
            (tick >= 27 && !close(m.lastHorizontalSpeed, motor.tuning().wallRunSpeed))) return false;
    }
    return (m.wallRunTangent - forward).lengthSquared() < 1e-7F;
}

inline bool oppositeWall(float side) {
    auto world = deck(0);
    world.primitives.push_back({"takeoff", Kind::WallRunPanel, {.7F * side, 3, -3}, {.2F, 3, 3}, {}, true});
    world.primitives.push_back({"opposite", Kind::WallRunPanel, {-1.25F * side, 3, 3}, {.2F, 3, 8}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor;
    State m;
    m.position.z = -3.9F;
    player::CameraRigState camera;
    unsigned impulses = 0, catches = 0, changes = 0;
    float peak = 0.F, previous = 0.F;
    for (int tick = 1; tick <= 47; ++tick) {
        player::PlayerInputCommand cmd;
        cmd.move.y = 1;
        cmd.sprintHeld = true;
        cmd.jumpPressed = cmd.doubleJumpPressed = tick == 21 || tick == 29;
        cmd.jumpHeld = tick >= 29;
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        const auto eye = player::updateCameraRig(camera, {m.position, m.velocity, m.mode,
            {}, {}, false, true, false, 0, step, 1, m.wallRunNormal});
        if ((player::viewVectors(eye.view).forward - Vec{0,0,1}).lengthSquared() > 1e-8F ||
            m.tech.doubleJumpPlatformThrown) return false;
        if (tick >= 29) {
            peak = std::max(peak, std::abs(previous - eye.rollDegrees));
            changes += previous * eye.rollDegrees < 0;
        }
        previous = eye.rollDegrees;
        impulses += m.tech.wallJumpDetachTriggered;
        catches += m.tech.wallRunArmTriggerPressed;
        if (tick == 29 && (!m.tech.wallJumpDetachTriggered || !close(m.velocity.x * side, -motor.tuning().wallJumpImpulse) ||
            !close(m.velocity.y, motor.tuning().doubleJumpImpulse + motor.tuning().gravity * step))) return false;
        if (hit.wallPrimitiveId == "opposite" && hit.nearWallRunSurface &&
            (m.mode != Mode::WallRunning || !close(m.wallRunNormal.x * side, 1.F) || !close(m.velocity.x, 0.F)))
            return false;
    }
    std::cout << "WALL_TRANSFER side=" << side << " impulses=" << impulses << " catches=" << catches
        << " peak_roll_delta=" << peak << " final_roll=" << previous << '\n';
    return impulses == 1 && catches == 2 && changes == 1 && peak < 3.F && previous * side > 14.F &&
        m.mode == Mode::WallRunning && m.hasDoubleJump && close(m.velocity.z, motor.tuning().wallRunSpeed);
}

// Tick 20 crosses the lip at +0.0167 m/s. The lower decks bracket the
// 6 mm landing clearance and the controller's 1 mm contact tolerance.
inline bool rampJumpApex(float rise, bool clearsLip) {
    dev::GreyboxWorld world{};
    world.authored = true;
    const float launch = .24F - rise;
    world.primitives.push_back({"approach", Kind::Ramp, {0, launch - .25F, -2}, {2, .25F, 2},
        {}, true, dev::GreyboxRampDirection::PositiveZ});
    world.primitives.push_back({"deck", Kind::Cover, {0, .12F, 4.84F}, {2, .12F, 2}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor;
    State state{};
    state.position.y = launch;
    state.velocity.z = motor.tuning().sprintSpeed;
    for (unsigned tick = 1; tick <= 26; ++tick) {
        player::PlayerInputCommand cmd{};
        cmd.tick = tick;
        cmd.move.y = 1.F;
        cmd.sprintHeld = true;
        cmd.jumpPressed = tick == 1;
        const auto hit = movement::stepFacilityMotor(state, motor, world, physics, cmd, {0,0,1}, step);
        const bool landed = clearsLip && tick > 20;
        if (hit.stepped || state.landedThisTick != (clearsLip && tick == 21) ||
            state.mode != (landed ? Mode::Grounded : Mode::Airborne) || state.groundJumpAvailable != landed)
            return false;
        if (tick == 20) {
            if (state.velocity.y <= 0.F || hit.sweepHit == clearsLip) return false;
            if (!clearsLip && (hit.sweepNormal.z > -.99F || state.velocity.z != 0.F)) return false;
            if (clearsLip && (hit.grounded || !close(state.position.y, launch + 1.166667F))) return false;
        }
        if (landed && (!hit.grounded || !close(state.position.y, .24F) || state.velocity.y != 0.F)) return false;
    }
    return true;
}

inline bool stationaryApex() {
    const auto world = deck(0.F);
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor;
    State state{};
    state.mode = Mode::Airborne;
    state.groundJumpAvailable = state.hasDoubleJump = false;
    state.position.y = 0.F;
    state.velocity.y = -motor.tuning().gravity * step;
    const auto advance = [&] { return movement::stepFacilityMotor(state, motor, world, physics, {}, {0,0,1}, step); };
    advance();
    if (state.velocity.y != 0.F || state.mode != Mode::Airborne || state.landedThisTick ||
        state.groundJumpAvailable || state.hasDoubleJump) return false;
    if (!advance().grounded || !state.landedThisTick || state.mode != Mode::Grounded ||
        !state.groundJumpAvailable || !state.hasDoubleJump || state.lastLandingSpeed <= 0.F) return false;
    return advance().grounded && state.mode == Mode::Grounded && !state.landedThisTick && state.velocity.y == 0.F;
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
enum class Route { Wall, Slide, Chain, Release, Brake, BrakeJump, RampBrake, Gap, Transfer };

// Remote velocity is encoded in quarter metre/second units. Check the
// actual packet addressed to the other slot, including stance and contact.
inline bool observerMatches(const net::MatchFrame& frame) {
    const auto decoded = net::decodeMatch(net::encodeMatch(frame, 1, 2));
    if (!decoded || decoded->frame.tick != frame.tick) return false;
    const auto& remote = decoded->frame.players[0];
    const auto& self = frame.players[0];
    const auto& a = remote.movement;
    const auto& b = self.movement;
    const auto error = a.velocity - b.velocity;
    return (a.position - b.position).lengthSquared() == 0.F && a.mode == b.mode &&
        a.crouchFraction == b.crouchFraction && a.crouched == b.crouched &&
        a.hasWallRunContact == b.hasWallRunContact && std::abs(error.x) <= .125F &&
        std::abs(error.y) <= .125F && std::abs(error.z) <= .125F &&
        remote.view.yawDegrees == self.view.yawDegrees && remote.weapon.shotIndex == self.weapon.shotIndex;
}

inline bool matchRoute(float side, Route route) {
    using namespace net;
    const bool slide = route == Route::Slide;
    const bool rampBrake = route == Route::RampBrake;
    const bool chain = route == Route::Chain || rampBrake;
    const bool release = route == Route::Release;
    const bool brake = route == Route::Brake;
    const bool brakeJump = route == Route::BrakeJump;
    const bool gap = route == Route::Gap;
    const bool transfer = route == Route::Transfer;
    constexpr unsigned ticks = 100;
    constexpr std::array irregular{.004, .011, .038, .006, .015};
    MatchArena arena(MatchMap::DevRange);
    const auto physics = dev::buildGreyboxPhysicsWorld(arena.world());
    movement::MovementSystem motor;
    std::array<std::vector<std::uint8_t>, ticks> reference;
    std::array<Vec, ticks> directions{};
    for (int hz : {60, 120, 165, 240, 0}) {
        arena.clearRewindHistory();
        MatchFrame frame;
        frame.phase = MatchPhase::Playing;
        frame.rules.map = MatchMap::DevRange;
        auto& self = frame.players[0];
        arena.spawn(self, 0);
        arena.spawn(frame.players[1], 1);
        self.movement.position = slide ? Vec{9.5F * side, 0, -19.F} : Vec{17.82F * side, 0, -8.55F};
        if (gap) self.movement.position.z = -6.5F;
        if (transfer) self.movement.position.x = 19.18F * side;
        self.view = {};
        auto local = self.movement;
        player::CameraRigState camera;
        MatchCommandHistory history;
        MatchCommandQueue server;
        history.reconcile(arena, self, frame.phase);
        novacore::core::FixedStepAccumulator clock({60., .25});
        std::vector<std::uint8_t> delayed;
        unsigned entries = 0, slides = 0, shots = 0, replays = 0, landings = 0;
        unsigned rampTouch = 0;
        unsigned wallImpulses = 0, throws = 0;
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
                if (brake && tick >= 25) {
                    if (tick < 36) cmd.move = {0, -1};
                    else if (tick < 50) cmd.move = {side, 0};
                    cmd.jumpPressed = cmd.doubleJumpPressed = tick == 38;
                }
                if (brakeJump && tick >= 25) {
                    cmd.move = {0, tick <= 30 ? -1.F : 0.F};
                    cmd.jumpHeld = tick >= 30 && tick <= 46;
                    cmd.jumpPressed = cmd.doubleJumpPressed = tick == 30 || tick == 38 || tick == 40;
                }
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
                    if (rampBrake && tick >= 89 && tick <= 94) cmd.move = {-side, -1.F};
                }
                cmd.adsHeld = tick >= 30;
                cmd.fireHeld = tick == 31 || tick == 46;
                if (gap || transfer) {
                    // Inside the panel lane, coast over the opening to panel B.
                    // Outside, jump from panel A to the perimeter wall.
                    const unsigned launch = transfer ? 44 : 50;
                    cmd.move.y = transfer && tick > launch ? 0.F : 1.F;
                    cmd.sprintHeld = true;
                    cmd.jumpPressed = cmd.doubleJumpPressed = tick == 21 || tick == launch;
                    cmd.jumpHeld = tick >= launch && tick < launch + 15;
                    cmd.adsHeld = false;
                    cmd.fireHeld = gap && (tick == 51 || tick == 66);
                }
                dev::GreyboxCollisionResult predicted, confirmed;
                const auto shot = history.predict(arena, cmd, tick - 1, &predicted);
                const auto batch = decodeMatchCommands(encodeMatchCommands(0, 1, history.resendBatch()));
                if (!batch) return false;
                server.receive(self.acknowledged, batch->inputs);
                std::array<MatchInput, 2> inputs{};
                inputs[0] = server.takeNext(self.acknowledged);
                if (inputs[0].command.tick != tick || inputs[0].observedTick != tick - 1) return false;
                const auto incoming = local.velocity;
                const auto hit = movement::stepFacilityMotor(local, motor, arena.world(), physics,
                    player::commandRelativeToView(cmd, self.view), player::viewVectors(self.view).forward, step);
                // Replay the accepted shot on a copy. advanceMatch only
                // publishes fire flags, so capture the host ray here.
                if (shot) {
                    auto actor = self;
                    const auto host = arena.simulate(actor, inputs[0].command);
                    const auto origin = player::gameplayEyePosition(local.position, local.mode, local.crouchFraction);
                    if (!host || (host->direction - shot->direction).lengthSquared() != 0.F ||
                        (origin - shot->origin).lengthSquared() != 0.F || (origin - host->origin).lengthSquared() != 0.F)
                        return false;
                    if (hz == 60) directions[tick - 1] = shot->direction;
                    else if ((shot->direction - directions[tick - 1]).lengthSquared() != 0.F) return false;
                }
                const auto events = advanceMatch(arena, frame, inputs, &confirmed);
                const auto eye = player::updateCameraRig(camera, {local.position, local.velocity, local.mode,
                    self.view, self.weapon, cmd.adsHeld, cmd.sprintHeld, cmd.tacticalSprintHeld, local.crouchFraction,
                    step, 1.F, local.wallRunNormal, local.landedThisTick ? local.lastLandingSpeed : 0.F});
                if (!shots && !shot && (player::viewVectors(eye.view).forward -
                    player::viewVectors(self.view).forward).lengthSquared() != 0.F) return false;
                for (const auto* sample : {&predicted, &confirmed}) {
                    if (sample->grounded != hit.grounded || sample->groundPrimitiveId != hit.groundPrimitiveId ||
                        sample->wallPrimitiveId != hit.wallPrimitiveId || sample->ceilingHit != hit.ceilingHit ||
                        sample->nearWallRunSurface != hit.nearWallRunSurface) return false;
                }
                const auto packet = encodeMatch(frame, 0, 1);
                if (packet.empty() || events.fired[0] != shot.has_value() || !observerMatches(frame)) return false;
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
                wallImpulses += local.tech.wallJumpDetachTriggered;
                throws += local.tech.doubleJumpPlatformThrown;
                slides += local.mode == Mode::Sliding;
                shots += events.fired[0];
                if (transfer) {
                    if (tick == 43 && (local.mode != Mode::WallRunning || eye.rollDegrees * side < 14.F)) return false;
                    if (tick == 44 && (!local.tech.wallJumpDetachTriggered ||
                        !close(local.velocity.x * side, motor.tuning().wallJumpImpulse))) return false;
                    if (tick == 91 && (local.mode != Mode::WallRunning || eye.rollDegrees * side > -12.F ||
                        !close(local.wallRunNormal.x * side, -1.F) || !close(local.velocity.x, 0))) return false;
                    landings += local.landedThisTick;
                    continue;
                }
                if (gap) {
                    if (tick >= 24 && tick < 50) {
                        const bool supported = local.position.z <= -2.1F || local.position.z >= -.9F;
                        if (hit.nearWallRunSurface != supported || local.hasWallRunContact != supported ||
                            local.tech.gravityInvertersActive != supported ||
                            local.mode != (supported ? Mode::WallRunning : Mode::Airborne) ||
                            !close(local.position.x * side, 17.82F)) return false;
                    }
                    if (tick == 50 && (!local.tech.wallJumpDetachTriggered ||
                        !close(local.velocity.x * side, -motor.tuning().wallJumpImpulse))) return false;
                    landings += local.landedThisTick;
                    continue;
                }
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
                    if (rampBrake && tick >= 89 && tick <= 94) {
                        if (speed >= std::hypot(incoming.x, incoming.z)) return false;
                        if (hz == 60 && (tick == 89 || tick == 94))
                            std::cout << "RAMP_EXIT side=" << side << " tick=" << tick << " speed=" << speed << '\n';
                    }
                    if (!rampBrake && tick == 93 &&
                        (speed < 10.F || local.velocity.x * side >= -local.velocity.z)) return false;
                    if (tick == 94 && (local.mode != Mode::Airborne || local.velocity.y <= 0.F ||
                        (!rampBrake && !close(speed, tuning.slideMaxSpeed)) || local.slideTimeRemaining != 0.F)) return false;
                }
                if (brakeJump) {
                    const auto& tuning = motor.tuning();
                    if (tick >= 25 && tick < 30 && (!hit.nearWallRunSurface || local.mode != Mode::WallRunning ||
                        !close(local.velocity.z, incoming.z - tuning.wallRunAcceleration * step))) return false;
                    if (tick == 30) {
                        if (!close(local.velocity.x * side, -tuning.wallJumpImpulse) ||
                            !close(local.velocity.z, incoming.z - tuning.wallRunAcceleration * step) ||
                            !close(local.velocity.y, tuning.doubleJumpImpulse + tuning.gravity * step)) return false;
                        if (hz == 60) std::cout << "BRAKE_JUMP side=" << side << " tangent=" << local.velocity.z
                            << " normal=" << local.velocity.x << " vertical=" << local.velocity.y << '\n';
                    }
                    if (tick >= 30 && (wallImpulses != 1 || local.hasWallRunContact ||
                        local.tech.gravityInvertersActive || local.wallRunTimeRemaining != 0.F ||
                        local.wallRunContactGraceRemaining != 0.F)) return false;
                    if (tick > 30 && tick <= 47) {
                        const float coast = 1.F - tuning.airDrag * step;
                        if (!close(local.velocity.z, incoming.z * coast) || !close(local.velocity.x, incoming.x * coast))
                            return false;
                    }
                    if (tick == 41 && !close(local.velocity.y, tuning.doubleJumpImpulse)) return false;
                }
                if (brake) {
                    if (tick == 30 && (local.mode != Mode::WallRunning || local.velocity.z >= 6.F)) return false;
                    if (tick == 36 && (local.mode != Mode::Airborne || local.hasWallRunContact)) return false;
                    if (tick == 38 && !local.holoStep.active) return false;
                    if (tick == 41 && !close(local.velocity.y, motor.tuning().doubleJumpImpulse)) return false;
                    continue;
                }
                const bool wallJump = !slide && !release;
                if (tick == 30 && (local.mode != Mode::Airborne || local.tech.wallJumpDetachTriggered != wallJump))
                    return false;
            }
        }
        const unsigned expectedEntries = slide ? 0U : (gap || transfer ? 2U : 1U);
        if (frame.tick != ticks || replays != 7 || shots != (transfer ? 0U : 2U) || entries != expectedEntries)
            return false;
        if ((gap || transfer) && (wallImpulses != 1 || throws || landings != 1 || local.mode != Mode::Grounded))
            return false;
        if (brakeJump && (wallImpulses != 1 || throws != 1)) return false;
        if (brake && wallImpulses != 0) return false;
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

// A single Space edge on the same sprint approach must work for both
// training obstacles, including reconciliation from inside the traversal.
inline bool mantleRoute(bool low) {
    using namespace net;
    MatchArena arena(MatchMap::DevRange);
    const auto* obstacle = dev::findPrimitive(arena.world(), low ? "cover_center_low" : "ledge_training_mid");
    if (!obstacle) return false;
    const float top = obstacle->center.y + obstacle->halfExtents.y;
    const float front = obstacle->center.z - obstacle->halfExtents.z;
    const float back = obstacle->center.z + obstacle->halfExtents.z;
    const auto physics = dev::buildGreyboxPhysicsWorld(arena.world());
    movement::MovementSystem motor;
    MatchFrame frame;
    frame.phase = MatchPhase::Playing;
    frame.rules.map = MatchMap::DevRange;
    auto& self = frame.players[0];
    arena.spawn(self, 0);
    arena.spawn(frame.players[1], 1);
    self.view = {};
    self.movement.position = {obstacle->center.x, 0, front - 2.8F};
    MatchCommandHistory history;
    MatchCommandQueue server;
    history.reconcile(arena, self, frame.phase);
    auto local = self.movement;
    player::CameraRigState camera;
    player::CameraTravel path;
    Vec previousEye{};
    std::vector<std::uint8_t> delayed;
    unsigned entry = 0, replays = 0, lifted = 0, crossed = 0, descended = 0;
    float approach = 0;
    for (unsigned tick = 1; tick <= 75; ++tick) {
        player::PlayerInputCommand cmd;
        cmd.tick = tick;
        cmd.move.y = 1;
        cmd.sprintHeld = true;
        cmd.jumpPressed = cmd.doubleJumpPressed = cmd.mantlePressed = tick == 18;
        cmd.jumpHeld = cmd.mantleHeld = tick >= 18;
        if (tick == 18) approach = local.velocity.z;
        const auto before = local;
        const auto hit = movement::stepFacilityMotor(local, motor, arena.world(), physics, cmd, {0,0,1}, step);
        history.predict(arena, cmd, tick - 1);
        const auto batch = decodeMatchCommands(encodeMatchCommands(0, 1, history.resendBatch()));
        if (!batch) return false;
        server.receive(self.acknowledged, batch->inputs);
        std::array<MatchInput, 2> inputs{};
        inputs[0] = server.takeNext(self.acknowledged);
        if (inputs[0].command.tick != tick) return false;
        advanceMatch(arena, frame, inputs);
        const auto bytes = encodeMatch(frame, 0, 1);
        if (bytes.empty() || !observerMatches(frame)) return false;
        const auto matches = [&](const State& motion) {
            auto copy = frame;
            copy.players[0].movement = motion;
            return bytes == encodeMatch(copy, 0, 1);
        };
        if (!matches(local) || !matches(history.predicted().movement)) return false;
        if (local.tech.mantleClimbTriggered) {
            if (entry || hit.mantlePrimitiveId != obstacle->id) return false;
            entry = tick;
        }
        if (entry && local.mode == Mode::Mantling && (tick - entry) % 5 == 0) delayed = bytes;
        if (entry && ((tick - entry) % 5 == 4 || local.mode != Mode::Mantling)) {
            const auto ack = decodeMatch(delayed);
            if (!ack || ack->frame.players[0].movement.mode != Mode::Mantling) return false;
            history.reconcile(arena, ack->frame.players[0], frame.phase);
            if (!matches(history.predicted().movement)) return false;
            ++replays;
        }
        const auto eye = player::updateCameraRig(camera, {local.position, local.velocity, local.mode,
            self.view, self.weapon, false, true, false, 0, step, 0.F});
        if ((eye.position - player::gameplayEyePosition(local.position, local.mode, 0)).lengthSquared() > 1e-8F)
            return false;
        path.beginTick();
        path.confirm(hit, before.position, local, true);
        const auto middle = eye.position + path.renderOffset(physics, local.position, eye.position, .5);
        if (tick > 1 && (middle - (previousEye + eye.position) * .5F).lengthSquared() > 1e-8F) return false;
        previousEye = eye.position;
        if (!entry) continue;
        const auto travel = local.position - before.position;
        if (local.position.y < top - .003F && local.position.z > front - dev::kPlayerCapsuleRadius + .003F &&
            local.position.z < back + dev::kPlayerCapsuleRadius - .003F) return false;
        if (local.mode == Mode::Mantling) {
            if (travel.z < -.0001F || travel.z > approach * step + .0002F) return false;
            const auto view = player::confirmedCameraTravel(hit, before.position, local, before.crouchFraction);
            if (view.lengthSquared() > 0) {
                if ((view - travel).lengthSquared() > 1e-8F) return false;
                lifted += view.y > .001F;
                crossed += view.z > .001F && std::abs(view.y) < .001F;
                descended += view.y < -.001F;
            }
            continue;
        }
        std::cout << "MOV06 " << obstacle->id << " entry=" << entry << " exit=" << tick
            << " approach=" << approach << " carry=" << local.velocity.z << " y=" << local.position.y
            << " z=" << local.position.z << " replays=" << replays << " eye=" << lifted << "/"
            << crossed << "/" << descended << '\n';
        if (local.mode != Mode::Grounded || !hit.grounded || local.velocity.y != 0 ||
            !(local.velocity.z > 0 && local.velocity.z <= approach) || !close(approach, motor.tuning().sprintSpeed) ||
            !replays || !lifted || !crossed || local.mantleProgressSeconds != 0) return false;
        return low ? descended && close(local.position.y, 0) && local.position.z > back + dev::kPlayerCapsuleRadius
                   : hit.groundPrimitiveId == obstacle->id && close(local.position.y, top);
    }
    return false;
}

inline bool mantleClearance(float base, bool low) {
    const movement::MovementSystem motor;
    const float rise = low ? (base < 0 ? .50F : .85F) : 1.3F;
    auto world = deck(base);
    world.primitives.push_back({"hurdle", Kind::Cover, {0, base + rise / 2, .4F}, {2, rise / 2, .4F}, {}, true});
    State start;
    start.position = {0, base, -1.15F};
    start.velocity.z = motor.tuning().sprintSpeed;
    player::PlayerInputCommand cmd;
    cmd.sprintHeld = cmd.jumpPressed = cmd.mantlePressed = cmd.doubleJumpPressed = true;
    cmd.move.y = 1;
    const auto attempt = [&](const auto& course, State motion, player::PlayerInputCommand input) {
        const auto physics = dev::buildGreyboxPhysicsWorld(course);
        movement::stepFacilityMotor(motion, motor, course, physics, input, {0,0,1}, step);
        return motion;
    };
    const auto active = attempt(world, start, cmd);
    if (active.mode != Mode::Mantling || !close(active.mantleTargetPosition.y, base + (low ? 0.F : rise)))
        return false;
    auto walk = start;
    walk.velocity.z = motor.tuning().walkSpeed;
    auto noJump = cmd;
    noJump.jumpPressed = noJump.mantlePressed = noJump.doubleJumpPressed = false;
    if (attempt(world, start, noJump).mode != Mode::Grounded ||
        attempt(world, walk, cmd).mode == Mode::Mantling) return false;
    auto strafe = start;
    strafe.velocity = {motor.tuning().sprintSpeed, 0, 0};
    if (attempt(world, strafe, cmd).mode == Mode::Mantling) return false;
    auto roof = world;
    roof.primitives.push_back({"beam", Kind::Wall, {0, base + 2.2F, -.9F}, {2, .04F, .12F}, {}, true});
    auto blocked = world;
    const auto end = active.mantleTargetPosition;
    blocked.primitives.push_back({"stop", Kind::Wall, end + Vec{0, .35F, 0}, {2, .3F, .07F}, {}, true});
    if (attempt(roof, start, cmd).mode == Mode::Mantling || attempt(blocked, start, cmd).mode == Mode::Mantling)
        return false;
    if (low) {
        auto gap = world;
        gap.primitives[0].center.z = -5;
        gap.primitives[0].halfExtents.z = 5;
        if (attempt(gap, start, cmd).mode == Mode::Mantling) return false;
        auto obstacle = world;
        obstacle.primitives.push_back({"post", Kind::Wall, {0, base + .2F, 1.1F}, {2, .2F, .06F}, {}, true});
        if (attempt(obstacle, start, cmd).mode == Mode::Mantling) return false;
    }
    // Remove the lip or obstruct the target after a confirmed lift. Both
    // must stop before any more transfer, even if the player turned away.
    auto raised = attempt(world, active, {});
    auto missing = deck(base);
    for (const auto* changed : {&missing, &blocked}) {
        auto state = raised;
        const auto physics = dev::buildGreyboxPhysicsWorld(*changed);
        const auto hit = movement::stepFacilityMotor(state, motor, *changed, physics, {}, {1,0,0}, step);
        if (state.mode != Mode::Airborne || state.mantleTimeRemaining != 0 || state.mantleProgressSeconds != 0 ||
            state.velocity.lengthSquared() != 0 || state.groundJumpAvailable || state.tech.mantleClimbSeconds != 0 ||
            (state.position - raised.position).lengthSquared() > 1e-8F ||
            player::confirmedCameraTravel(hit, raised.position, state, 0).lengthSquared() != 0) return false;
    }
    // On the last tick the collider can keep its ID and still recede
    // beneath the boots. A contact at the rim is not a supported exit.
    auto last = raised;
    const auto intact = dev::buildGreyboxPhysicsWorld(world);
    for (int i = 0; i < 60 && last.mantleTimeRemaining > step; ++i)
        movement::stepFacilityMotor(last, motor, world, intact, {}, {0,0,1}, step);
    if (last.mode != Mode::Mantling) return false;
    auto receded = world;
    auto& support = receded.primitives[low ? 0 : 1];
    support.center.z = end.z - .35F - support.halfExtents.z;
    const auto interrupted = attempt(receded, last, {});
    if (interrupted.mode == Mode::Mantling || interrupted.velocity.lengthSquared() != 0.F ||
        (interrupted.position - last.position).lengthSquared() > 1e-8F) return false;
    const auto physics = dev::buildGreyboxPhysicsWorld(roof);
    for (int i = 0; i < 50 && raised.mode == Mode::Mantling; ++i)
        movement::stepFacilityMotor(raised, motor, roof, physics, {}, {1,0,0}, step);
    return raised.mode == Mode::Airborne && raised.position.z < 0 &&
        raised.position.y + dev::kPlayerStandingHeight <= base + 2.16F + .003F;
}

inline bool rotatedVault() {
    // At -89 degrees a 1.80 m box rounds just above the depth limit
    // when the contact is projected back from world space.
    const auto world = deck(0);
    auto physics = dev::buildGreyboxPhysicsWorld(world);
    novacore::physics::StaticCollider box{"lip", novacore::physics::SurfaceKind::Cover,
        {0, .45F, 0}, {2, .45F, .9F}};
    box.yawDegrees = -89.F;
    physics.addStaticCollider(box);
    const auto forward = player::viewVectors({box.yawDegrees, 0}).horizontalForward;
    movement::MovementSystem motor;
    State motion;
    motion.position = forward * -2.F;
    motion.velocity = forward * motor.tuning().tacticalSprintSpeed;
    for (unsigned tick = 0; tick < 60; ++tick) {
        player::PlayerInputCommand cmd;
        cmd.move = {forward.x, forward.z};
        cmd.tacticalSprintHeld = true;
        cmd.jumpPressed = cmd.doubleJumpPressed = cmd.mantlePressed = tick == 0;
        const auto hit = movement::stepFacilityMotor(motion, motor, world, physics, cmd,
            tick == 0 ? forward : Vec{0,0,-1}, step);
        if (motion.mode == Mode::Mantling) continue;
        const float carry = motion.velocity.x * forward.x + motion.velocity.z * forward.z;
        return tick > 0 && hit.grounded && motion.mode == Mode::Grounded && close(motion.position.y, 0) &&
            motion.position.x * forward.x + motion.position.z * forward.z > .9F + dev::kPlayerCapsuleRadius &&
            carry > 0 && carry <= motor.tuning().tacticalSprintSpeed;
    }
    return false;
}

inline bool predictedCameraCorrection() {
    using namespace net;
    MatchArena arena(MatchMap::DevRange);
    auto physics = dev::buildGreyboxPhysicsWorld(arena.world());
    Duelist host;
    arena.spawn(host, 0);
    host.movement.position = {9.5F, 0, -19.F};
    host.view = {};
    auto initial = host;
    initial.movement.position.x += .12F;
    MatchCommandHistory history;
    history.reconcile(arena, initial, MatchPhase::Playing);
    player::CameraTravel path;
    Duelist delayed;
    for (unsigned tick = 1; tick <= 32; ++tick) {
        const auto previous = history.predicted().movement.position;
        // The match client replays pending commands before the next sweep.
        if (tick == 6) history.reconcile(arena, delayed, MatchPhase::Playing);
        player::PlayerInputCommand cmd;
        cmd.tick = tick;
        cmd.move.y = 1;
        cmd.fireHeld = tick == 6;
        dev::GreyboxCollisionResult sweep;
        const auto predicted = history.predict(arena, cmd, tick - 1, &sweep);
        const auto shot = arena.simulate(host, cmd);
        host.acknowledged = tick;
        if (tick == 2) delayed = host;
        const auto& m = history.predicted().movement;
        const auto eye = player::gameplayEyePosition(m.position, m.mode, m.crouchFraction);
        path.beginTick();
        path.confirm(sweep, previous, m, true);
        const auto correction = path.renderOffset(physics, m.position, eye, 1.);
        if (tick >= 6 && ((m.position - host.movement.position).lengthSquared() != 0.F ||
            m.mode != host.movement.mode || (m.velocity - host.movement.velocity).lengthSquared() != 0.F))
            return false;
        if (tick == 6) {
            if (!shot || !predicted || (shot->origin - eye).lengthSquared() != 0.F ||
                (shot->origin - predicted->origin).lengthSquared() != 0.F ||
                (shot->direction - predicted->direction).lengthSquared() != 0.F ||
                !(correction.x > .06F && correction.x < .12F)) return false;
            std::cout << "CAMERA replay correction_mm=120 visual_residual_mm=" << correction.x * 1000
                << " authoritative_position_error=0 shot_error=0\n";
        }
        if (tick == 32 && correction.lengthSquared() > 1e-8F) return false;
    }
    return true;
}

// Sample both camera paths from the very same 60 Hz simulation. Count
// stationary frames only while the solved eye is actually moving.
inline bool cameraTravelReplay(int hz) {
    struct Samples {
        Vec previous{};
        float peak = 0;
        int stationary = 0;
        void add(Vec eye, bool moving) {
            if (moving) {
                const float jump = std::sqrt((eye - previous).lengthSquared());
                peak = std::max(peak, jump);
                stationary += jump < .00001F;
            }
            previous = eye;
        }
    };
    const movement::MovementSystem motor;
    for (std::string_view route : {"stairs", "ramp", "crouch", "landing", "abort", "opposite"}) {
        auto world = deck(0);
        State m;
        m.velocity.z = motor.tuning().sprintSpeed;
        if (route == "stairs") {
            for (int i = 1; i <= 3; ++i) world.primitives.push_back({std::to_string(i), Kind::Cover,
                {0,.1F * i, i + .5F}, {2,.1F * i,.5F}, {}, true});
        } else if (route == "ramp") {
            world = deck(-4);
            world.primitives.push_back({"grade", Kind::Ramp, {}, {8,2,8}, {}, true, dev::GreyboxRampDirection::PositiveZ});
        } else if (route == "landing") {
            m.mode = Mode::Airborne;
            m.position.y = 1.4F;
            m.velocity.y = -4.F;
        } else if (route == "abort") {
            m.position.z = -1.15F;
            world.primitives.push_back({"lip", Kind::Cover, {0,.65F,.4F}, {2,.65F,.4F}, {}, true});
        } else if (route == "opposite") {
            m.position.z = -3.9F;
            m.velocity = {};
            world.primitives.push_back({"start", Kind::WallRunPanel, {.7F,3,-3}, {.2F,3,3}, {}, true});
            world.primitives.push_back({"finish", Kind::WallRunPanel, {-1.25F,3,3}, {.2F,3,8}, {}, true});
        }
        auto physics = dev::buildGreyboxPhysicsWorld(world);
        player::CameraTravel path, loaded;
        player::CameraRigState rig;
        Samples old, current, presented;
        int frame = 0, contacts = 0;
        Vec priorEye{};
        for (int tick = 1; tick <= 48; ++tick) {
            player::PlayerInputCommand cmd;
            cmd.move.y = 1;
            cmd.sprintHeld = true;
            cmd.crouchHeld = route == "crouch" && tick >= 6 && tick < 30;
            cmd.jumpPressed = (route == "abort" && tick == 1) || (route == "opposite" && (tick == 21 || tick == 29));
            if (route == "abort" && tick == 10) {
                world = deck(0);
                physics = dev::buildGreyboxPhysicsWorld(world);
            }
            const auto before = m;
            const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
            if (route == "stairs") contacts += hit.stepped;
            if (route == "ramp") contacts += hit.onRamp;
            if (route == "crouch") contacts += m.crouchFraction != before.crouchFraction;
            if (route == "landing") contacts += m.landedThisTick;
            if (route == "abort") contacts += before.mode == Mode::Mantling && m.mode == Mode::Airborne;
            if (route == "opposite") contacts += m.tech.wallRunArmTriggerPressed;
            loaded.beginTick();
            loaded.confirm(hit, before.position, m);
            const auto eye = loaded.updateRig(rig, {m.position, m.velocity, m.mode, {}, {}, false, true,
                false, m.crouchFraction, step, 1.F, m.wallRunNormal, m.landedThisTick ? m.lastLandingSpeed : 0.F}, false);
            const auto travel = player::confirmedCameraTravel(hit, before.position, m, before.crouchFraction);
            path.beginTick();
            path.confirm(hit, before.position, m);
            while (frame * 60 < tick * hz) {
                const double alpha = double((frame * 60) % hz) / hz;
                // Tick one seeds the socket. At an exact tick boundary
                // alpha zero is that seed, before any travel has elapsed.
                const bool moving = (tick > 2 || (tick == 2 && alpha > 0.)) &&
                    (eye.position - priorEye).lengthSquared() > 1.e-7F;
                old.add(eye.position + player::cameraTravelRenderOffset(travel, alpha), moving);
                const auto shown = eye.position + path.renderOffset(physics, m.position, eye.position, alpha);
                current.add(shown, moving);
                const auto lens = eye.position + loaded.renderOffset(physics, m.position, eye.position, alpha);
                presented.add(lens, moving);
                if (!close(lens.y, shown.y)) return false;
                const auto expected = priorEye + (eye.position - priorEye) * static_cast<float>(alpha);
                if (tick > 1 && (shown - expected).lengthSquared() > 1.e-8F) return false;
                ++frame;
            }
            priorEye = eye.position;
        }
        std::cout << "CAMERA " << route << " hz=" << hz << " contacts=" << contacts
            << " peak_mm=" << old.peak * 1000 << "->" << current.peak * 1000
            << " stationary=" << old.stationary << "->" << current.stationary << '\n';
        std::cout << "MOV08 " << route << " hz=" << hz << " peak_mm=" << presented.peak * 1000
            << " stationary=" << presented.stationary << '\n';
        if (presented.stationary > current.stationary || presented.peak > current.peak + .002F) return false;
        if (!contacts || (route == "opposite" && contacts != 2) || current.stationary > old.stationary ||
            current.peak > old.peak + .0001F) return false;
        if (route != "opposite" && (current.peak >= old.peak || current.stationary >= old.stationary)) return false;
    }
    return true;
}

inline bool cameraLoadReplay(int hz) {
    using Lens = novacore::render::RenderCamera3D;
    auto world = deck(0);
    world.primitives.push_back({"bank", Kind::WallRunPanel, {.7F,3,2}, {.2F,3,10}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    State m;
    m.position.z = -6;
    std::array<player::CameraTravel, 2> paths{};
    std::array<player::CameraRigState, 2> rigs{};
    std::array<Lens, 2> previous{};
    Lens last;
    int frame = 0, slides = 0, banks = 0, jumps = 0, landings = 0;
    float ads = 0, rise = 0, nod = 0, bank = 0, lag = 0, maxZoomStep = 0, maxRollStep = 0, aimed = 0;
    for (int tick = 1; tick <= 270; ++tick) {
        player::PlayerInputCommand cmd;
        cmd.sprintHeld = (tick > 1 && tick < 60) || (tick >= 110 && tick < 140);
        cmd.move.y = cmd.sprintHeld ? 1.F : 0.F;
        cmd.slidePressed = tick == 22;
        cmd.jumpPressed = cmd.doubleJumpPressed = tick == 32 || tick == 50;
        if (tick > 89 && tick < 103) cmd.move.x = tick < 96 ? -1.F : 1.F;
        cmd.adsHeld = (tick >= 117 && tick < 122) || (tick >= 125 && tick < 185);
        ads = std::clamp(ads + (cmd.adsHeld ? .1F : -.1F), 0.F, 1.F);
        const auto before = m;
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, step);
        slides += m.mode == Mode::Sliding;
        banks += m.mode == Mode::WallRunning;
        jumps += m.tech.wallJumpDetachTriggered;
        landings += m.landedThisTick;
        if (tick == 32 && (before.mode != Mode::Sliding || m.mode != Mode::Airborne)) return false;
        player::CameraRigInput input{m.position, m.velocity, m.mode, {}, {}, cmd.adsHeld, cmd.sprintHeld,
            false, m.crouchFraction, step, .65F, m.wallRunNormal, m.landedThisTick ? m.lastLandingSpeed : 0.F};
        input.weapon.adsAlpha = ads;
        std::array<Vec, 2> socket;
        for (int i : {0,1}) {
            paths[i].beginTick();
            paths[i].confirm(hit, before.position, m, i == 1);
            socket[i] = paths[i].updateRig(rigs[i], input, i == 1).position;
        }
        if ((socket[0] - socket[1]).lengthSquared() != 0.F || rigs[0].rollDegrees != rigs[1].rollDegrees ||
            (rigs[0].weaponSwayOffset - rigs[1].weaponSwayOffset).lengthSquared() != 0.F) return false;
        // The project rig can add its own stride independently of shake.
        socket[1].y += .025F * std::sin(.4F * tick);
        const auto sample = [&](int i, double alpha) {
            Lens lens;
            lens.position = socket[i] + paths[i].renderOffset(physics, m.position, socket[i], alpha);
            paths[i].applyLens(lens, {}, alpha);
            return lens;
        };
        const std::array current{sample(0, 1.), sample(1, 1.)};
        if (tick == 1) previous = current;
        const auto stance = player::gameplayEyePosition(m.position, m.mode, m.crouchFraction);
        if (m.mode != Mode::Sliding && (stance - current[1].position).lengthSquared() > 1.e-8F) return false;
        if (ads == 1.F && current[0].verticalFovDegrees != current[1].verticalFovDegrees) return false;
        if (tick == 184) aimed = current[0].verticalFovDegrees;
        if (tick == 22 && std::abs(previous[0].position.y - current[0].position.y) > .12F) return false;
        lag = std::max(lag, socket[0].z - current[0].position.z);
        while (frame * 60 < tick * hz) {
            const float alpha = float((frame * 60) % hz) / hz;
            for (int i : {0,1}) {
                const auto lens = sample(i, alpha);
                const auto& a = previous[i];
                const auto& b = current[i];
                const auto expected = a.position + (b.position - a.position) * alpha;
                // A slide cancels the last sprint pitch at the command
                // edge, even on a frame at alpha zero.
                const float pitch = m.mode == Mode::Sliding ? 0.F : std::lerp(a.pitchDegrees, b.pitchDegrees, alpha);
                if ((expected - lens.position).lengthSquared() > 1.e-8F ||
                    !close(lens.rollDegrees, std::lerp(a.rollDegrees, b.rollDegrees, alpha)) ||
                    !close(lens.pitchDegrees, pitch) ||
                    !close(lens.verticalFovDegrees, std::lerp(a.verticalFovDegrees, b.verticalFovDegrees, alpha)))
                    return false;
                if (i == 1) {
                    if (lens.pitchDegrees != 0 || lens.rollDegrees != 0 || lens.verticalFovDegrees > 74.F ||
                        (tick < 117 && lens.verticalFovDegrees != 74.F)) return false;
                    continue;
                }
                if (tick < 22) rise = std::max(rise, lens.pitchDegrees);
                if (landings) nod = std::min(nod, lens.pitchDegrees);
                bank = std::max(bank, std::abs(lens.rollDegrees));
                maxZoomStep = std::max(maxZoomStep, std::abs(lens.verticalFovDegrees - last.verticalFovDegrees));
                maxRollStep = std::max(maxRollStep, std::abs(lens.rollDegrees - last.rollDegrees));
                last = lens;
            }
            ++frame;
        }
        previous = current;
    }
    const auto rest = player::gameplayEyePosition(m.position, m.mode, m.crouchFraction);
    const float drift = std::sqrt((previous[0].position - rest).lengthSquared());
    std::cout << "MOV08 hz=" << hz << " slide_ticks=" << slides << " wall_ticks=" << banks
        << " jumps=" << jumps << " landings=" << landings << " lag_mm=" << lag * 1000
        << " pitch=" << rise << "/" << nod << " bank=" << bank << " max_roll_step=" << maxRollStep
        << " max_fov_step=" << maxZoomStep << " ads=" << aimed << " drift_mm=" << drift * 1000 << '\n';
    return slides && banks && jumps == 1 && landings == 1 && lag > .006F && rise > .2F && nod < -.4F &&
        bank > 13.F && maxRollStep * hz < 155.F && maxZoomStep * hz < 110.F &&
        std::abs(aimed - 60.68F) < .01F && drift < 1.e-5F && close(last.rollDegrees, 0) &&
        close(last.pitchDegrees, 0) && close(last.verticalFovDegrees, 74);
}

inline bool run() {
    bool ok = true;
    const auto check = [&](bool result, const char* name) {
        if (!result) { std::cerr << "FAIL locomotion: " << name << '\n'; ok = false; }
    };
    for (int hz : {60,165,240}) check(cameraLoadReplay(hz), "sprint, slide jump, bank, landing and ADS with reduced motion");
    check(cameraTravelReplay(165), "165 Hz first-person camera on solved movement");
    check(cameraTravelReplay(240), "240 Hz first-person camera on solved movement");
    check(predictedCameraCorrection(), "visual correction leaves authoritative movement and shot untouched");
    check(rampJumpApex(1.159F, true), "descent within landing clearance");
    check(rampJumpApex(1.162F, true), "no ground snap on ascent");
    check(rampJumpApex(1.166F, true), "no jump refill inside the controller contact tolerance");
    check(rampJumpApex(1.170F, false), "high front face blocks the jump");
    check(stationaryApex(), "zero vertical speed in flight, touchdown, then standing support");
    for (float y : {0.F, 12.F, -8.F}) {
        check(mantleClearance(y, true), "vault intent, blocked descent, missing support and ceiling");
        check(mantleClearance(y, false), "climb intent, blocked target, missing support and ceiling");
        check(wallToDeck(y), "wall impact to buffered slide");
        check(sprintOverStep(y), "one step signal across a raised support");
        check(airOnlyOnDeck(y), "air-only input keeps support without a false landing");
        check(supportEdges(y), "sprint / slide coyote boundary");
        check(bufferedHeadroom(y), "buffered landing jump needs overhead clearance");
        check(lowSlideJump(y), "slide launch needs headroom, real head bump keeps tangent");
    }
    for (float side : {-1.F, 1.F}) {
        check(groundTurn(side), "continuous sprint steering, diagonal reversal and stop");
        check(slideBrake(side), "active braking on a steep low-traction ramp");
        check(wallBrake(side), "wall brake and jump priority on both headings");
        check(wallRelease(side), "outward steering releases without adding a wall jump");
        check(wallGap(side), "wall grace is ballistic once contact is lost");
        check(wallModules(side), "solid and segmented facades share the same strides and landing");
        check(wallJoint(side, 0, .020F), "gap shorter than a stride");
        check(wallJoint(side, 67, 0), "sharp outside corner");
        check(wallJoint(side, 30, 0, .525F) && wallJoint(side, -18, 0), "shallow outside and inside joints");
        check(wallJoint(side, 15, 0, .525F, 6), "joined bend between short cover modules");
        check(oppositeWall(side), "opposite catch, single takeoff and continuous camera bank");
        check(matchRoute(side, Route::Gap), "DevRange panel gap, recatch, launch and landing after replay");
        check(matchRoute(side, Route::Transfer), "DevRange opposite wall, aim and landing after replay");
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
        check(matchRoute(side, Route::Brake), "wall brake / HoloStep with delayed ack and remote observer");
        check(matchRoute(side, Route::BrakeJump), "brake / wall jump / lost contact / repeated jump edges");
        check(matchRoute(side, Route::RampBrake), "brake into and out of a landing slide on a ramp");
    }
    check(mantleRoute(true), "sprint over cover, confirmed eye travel and delayed replay");
    check(mantleRoute(false), "pull up onto ledge, confirmed eye travel and delayed replay");
    check(rotatedVault(), "rotated cover at vault depth limit and camera turn after entry");
    check(wallFrame(), "heading continuity, grace, detach and fast jump");
    check(slideCycle(), "slide distance, expiry, low beam and repeated edge");
    check(slideEdges(), "oblique clipping and support loss");
    check(slideDrive(), "analog braking gates both impulses");
    return ok;
}
} // namespace locomotion_replay
