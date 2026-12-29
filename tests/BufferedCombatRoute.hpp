#pragma once

#include "BufferedCombatInput.hpp"
#include "../game/src/net/MatchCommandQueue.hpp"
#include "../game/src/net/MatchSimulation.hpp"
#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/weapons/WeaponSimulation.hpp"
#include "nemisis/weapons/WeaponSystem.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <optional>
#include <vector>

namespace nemisis::buffered_tests {

inline constexpr float dt = 1.F / 60.F;
inline constexpr std::uint64_t token = 37;
using Bytes = std::vector<std::uint8_t>;
using Shot = std::optional<weapons::ShotTraceResult>;

inline bool sameShot(const Shot& a, const Shot& b) {
    if (!a || !b) return a.has_value() == b.has_value();
    return a->seed == b->seed && a->shotIndex == b->shotIndex &&
        std::abs(a->spreadDegrees - b->spreadDegrees) < .00001F &&
        a->recoilPitchDegrees == b->recoilPitchDegrees && a->recoilYawDegrees == b->recoilYawDegrees &&
        (a->origin - b->origin).lengthSquared() < 1.e-10F &&
        (a->direction - b->direction).lengthSquared() < 1.e-10F;
}

inline bool sameContact(const dev::GreyboxCollisionResult& a, const dev::GreyboxCollisionResult& b) {
    return a.swept == b.swept && a.grounded == b.grounded && a.sweepHit == b.sweepHit &&
        a.sweepFraction == b.sweepFraction && a.blocked == b.blocked && a.onRamp == b.onRamp &&
        a.wallPrimitiveId == b.wallPrimitiveId && a.groundPrimitiveId == b.groundPrimitiveId &&
        (a.position - b.position).lengthSquared() == 0.F;
}

// Compare the full wire-visible prediction state, without assigning client
// ownership of health, score, server tick or acknowledgement.
inline bool matchesActor(net::MatchFrame frame, const net::Duelist& candidate, const Bytes& wire) {
    auto& local = frame.players[0];
    local.view = candidate.view;
    local.movement = candidate.movement;
    local.weapon = candidate.weapon;
    local.holstered = candidate.holstered;
    return !wire.empty() && net::encodeMatch(frame, 0, token) == wire;
}

// Also exercise a command from a client that did not resolve simultaneous
// keys. Slot precedence must not depend on which gun is already equipped.
inline bool conflictingSlots(const net::MatchArena& arena) {
    for (bool startOnPrimary : {false, true}) {
        net::Duelist actor{};
        arena.spawn(actor, 0);
        player::PlayerInputCommand cmd{};
        cmd.tick = 1;
        cmd.switchWeaponSidearmPressed = !startOnPrimary;
        arena.simulate(actor, cmd);
        cmd.tick = 2;
        cmd.switchWeaponPrimaryPressed = cmd.switchWeaponSidearmPressed = cmd.fireHeld = true;
        const auto shot = arena.simulate(actor, cmd);
        if (!shot || actor.weapon.weaponId != "ar_01" || actor.weapon.shotIndex != 1 ||
            actor.holstered.shotIndex != 0) return false;
        cmd.tick = 3;
        cmd.reloadPressed = true;
        if (arena.simulate(actor, cmd) || !actor.weapon.reloading || actor.holstered.reloading) return false;
    }
    return true;
}

struct LocalStep {
    dev::GreyboxCollisionResult contact;
    weapons::FireResult fire;
    Shot shot;
};

// Training calls the motor, inventory, simulation and trace independently
// of MatchArena. Keep its sqrt speed calculation and equipWeapon path here.
inline LocalStep advanceTraining(net::Duelist& local, std::vector<weapons::WeaponRuntimeState>& stored,
    const player::PlayerInputCommand& cmd, const movement::MovementSystem& motor,
    const dev::GreyboxWorld& world, const novacore::physics::PhysicsWorld& collision,
    const weapons::WeaponDefinition& rifle, const weapons::WeaponDefinition& pistol) {
    player::applyLook(local.view, cmd.look);
    const auto forward = player::viewVectors(local.view).forward;
    auto& m = local.movement;
    LocalStep step{};
    step.contact = movement::stepFacilityMotor(m, motor, world, collision,
        player::commandRelativeToView(cmd, local.view), forward, dt);
    if (cmd.switchWeaponPrimaryPressed) weapons::equipWeapon(local.weapon, stored, rifle);
    else if (cmd.switchWeaponSidearmPressed) weapons::equipWeapon(local.weapon, stored, pistol);
    local.holstered = stored.front();
    const auto& def = local.weapon.weaponId == rifle.id ? rifle : pistol;
    const float speed = std::sqrt(m.velocity.x * m.velocity.x + m.velocity.z * m.velocity.z);
    const bool air = m.mode == movement::MovementMode::Airborne;
    const bool sprint = cmd.sprintHeld || cmd.tacticalSprintHeld;
    step.fire = weapons::simulateWeaponTick(def, local.weapon,
        {cmd.fireHeld, cmd.reloadPressed || cmd.reloadHeld, cmd.adsHeld, air, sprint, speed, dt});
    const auto& fire = step.fire;
    if (fire.fired) {
        step.shot = weapons::buildShotTrace(def, {
            player::gameplayEyePosition(m.position, m.mode, m.crouchFraction), forward,
            static_cast<std::uint32_t>(cmd.tick), fire.shotIndex, speed, fire.adsAlpha,
            fire.recoilPitchOffsetDegrees, fire.recoilYawOffsetDegrees, cmd.adsHeld, air, sprint});
    }
    return step;
}

struct Record {
    Bytes world;
    Shot shot;
    player::CameraRigFrame camera;
};

inline bool sameRecording(const Record& expected, const Record& actual) {
    const auto& a = expected.camera;
    const auto& b = actual.camera;
    return expected.world == actual.world && sameShot(expected.shot, actual.shot) &&
        (a.position - b.position).lengthSquared() == 0.F &&
        (a.weaponSwayOffset - b.weaponSwayOffset).lengthSquared() == 0.F &&
        a.view.yawDegrees == b.view.yawDegrees && a.view.pitchDegrees == b.view.pitchDegrees &&
        a.rollDegrees == b.rollDegrees && a.adsAlpha == b.adsAlpha && a.verticalFovDegrees == b.verticalFovDegrees;
}

inline bool verifyLanding(Scenario scenario, const net::MatchArena& arena, const net::MatchFrame& frame,
    const player::PlayerInputCommand& cmd, const LocalStep& local, const net::MatchStepEvents& events,
    const player::CameraRigState& rig) {
    using movement::MovementMode;
    const auto& actor = frame.players[0];
    const auto& m = actor.movement;
    const auto tick = frame.tick;
    const bool rebound = scenario.course == Course::Rebound;
    if (cmd.jumpPressed != (tick == 24 && rebound) || cmd.dashPressed != (tick == 25) ||
        cmd.reloadPressed != (tick == 28) || cmd.adsHeld != (tick >= 22 && tick <= 24) ||
        cmd.switchWeaponPrimaryPressed != (tick == 24 || tick == 31 || tick == 33) ||
        cmd.switchWeaponSidearmPressed != (tick == 30 || tick == 32) ||
        cmd.fireHeld != (tick == 24 || tick == 25 || tick == 28 || (tick >= 30 && tick <= 33)) ||
        local.fire.fired != (tick == 24 || tick == 30) ||
        local.fire.startedReload != (tick == 28) || m.landedThisTick != (tick == 24 && !rebound)) return false;
    if (tick < 24) return !local.contact.grounded;
    if (tick == 24) {
        const auto& target = frame.players[1];
        dev::DevTargetRangeState range;
        auto& body = range.lanes.emplace_back().target;
        body.position = target.movement.position + novacore::math::Vec3{0, 1.65F, 0};
        body.humanoidHitZones = true;
        if (!local.shot || actor.weapon.weaponId != "ar_01" || !local.contact.grounded ||
            local.fire.adsAlpha <= 0.F || local.fire.adsAlpha >= 1.F ||
            std::abs(local.shot->origin.y - 1.18F) > .001F ||
            !dev::traceShotToDebugTarget(body, *local.shot).hit) return false;
        const auto trace = dev::traceDevRangeShot(range, *local.shot, arena.world().primitives);
        if (trace.targetLane.has_value() == scenario.covered ||
            events.hits[0] != unsigned(!scenario.covered) ||
            (target.health.health < target.health.maxHealth) == scenario.covered ||
            (scenario.covered && std::abs(trace.distanceMeters - 1.F) > .01F)) return false;
        if (rebound) return m.mode == MovementMode::Airborne && !m.holoStep.active &&
            m.velocity.y == movement::MovementTuning{}.jumpVelocity && rig.landingKick == 0.F;
        return m.mode == MovementMode::Grounded && m.landingRecoveryRemaining > 0.F &&
            std::abs(m.lastLandingSpeed - 8.8F) < .001F && rig.landingKick > 0.F;
    }
    if (tick == 25) {
        const auto basis = player::viewVectors(actor.view);
        const auto along = [&](novacore::math::Vec3 axis) { return axis.x * m.velocity.x + axis.z * m.velocity.z; };
        const float forward = along(basis.horizontalForward);
        return cmd.move.x == scenario.side && cmd.move.y == 1.F && actor.view.yawDegrees == 20.F * scenario.side &&
            forward > 0.F && std::abs(along(basis.horizontalRight) * scenario.side - forward) < .001F &&
            m.dashCooldownRemaining > 0.F && actor.weapon.adsAlpha > 0.F;
    }
    if (cmd.move.lengthSquared() != 0.F || cmd.look.lengthSquared() != 0.F) return false;
    if (tick == 30 || tick == 32) return actor.weapon.weaponId == "sidearm_01" &&
        actor.holstered.reloading && actor.holstered.shotIndex == 1;
    return tick < 28 || (actor.weapon.reloading && actor.weapon.weaponId == "ar_01");
}

inline bool verifyWall(Scenario scenario, const net::Duelist& actor, const player::PlayerInputCommand& cmd,
    const LocalStep& local, const player::CameraRigState& camera, float previousRoll) {
    const auto tick = cmd.tick;
    const auto& m = actor.movement;
    if (cmd.jumpPressed != (tick == 21 || tick == 30 || tick == 69) ||
        cmd.reloadPressed != (tick == 39 || tick == 75) ||
        cmd.switchWeaponSidearmPressed != (tick == 35 || tick == 51) ||
        cmd.switchWeaponPrimaryPressed != (tick == 40 || tick == 52) ||
        cmd.fireHeld != (tick == 30 || tick == 31 || tick == 35 || tick == 39 ||
            (tick >= 41 && tick <= 51) || tick == 61 || tick == 71 || tick == 75) ||
        local.fire.startedReload != cmd.reloadPressed ||
        m.tech.wallJumpDetachTriggered != (tick == 30)) return false;
    if (tick == 29) return m.mode == movement::MovementMode::WallRunning && std::abs(camera.rollDegrees) > 1.F;
    if (tick == 30) return local.shot && m.mode == movement::MovementMode::Airborne &&
        local.fire.adsAlpha > 0.F && local.fire.adsAlpha < 1.F && std::abs(camera.rollDegrees) < std::abs(previousRoll);
    if (tick == 31) return !local.shot && actor.weapon.shotIndex == 1;
    if (tick == 35) return local.shot && actor.weapon.weaponId == "sidearm_01" && actor.weapon.shotIndex == 1;
    if (tick == 40) return actor.weapon.weaponId == "ar_01" && actor.holstered.reloading;
    if (tick == 51) return actor.weapon.reloading && !local.shot && actor.holstered.shotIndex == 3;
    if (tick == 61) return local.shot && local.shot->origin.y > 3.F && !local.contact.grounded;
    if (tick == 69) return m.holoStep.active && m.jumpBufferRemaining > 0.F;
    if (tick == 71) return local.shot && local.contact.grounded && local.contact.onRamp && local.contact.sweepHit &&
        local.contact.groundPrimitiveId == (scenario.side < 0 ? "ramp_left_slide" : "ramp_right_slide") &&
        m.mode == movement::MovementMode::Airborne && m.velocity.y == movement::MovementTuning{}.jumpVelocity &&
        !m.landedThisTick && !m.holoStep.active && m.jumpBufferRemaining == 0.F;
    return tick != 80 || (actor.weapon.reloading && actor.weapon.shotIndex == 5 && actor.holstered.shotIndex == 1);
}

inline bool verifyReplay(net::MatchCommandHistory& client, const net::MatchArena& arena,
    const net::MatchFrame& frame, const std::vector<Bytes>& snapshots) {
    // At least nine commands remain unacknowledged. Re-applying the same
    // authoritative prefix cannot spend another round or extend a reload.
    if (frame.tick < 11 || frame.tick % 5 != 1) return true;
    const auto ack = frame.tick - 9;
    const auto cut = net::decodeMatch(snapshots[ack - 1]);
    if (!cut || cut->frame.players[0].acknowledged != ack) return false;
    for (int copy = 0; copy != 2; ++copy) {
        client.reconcile(arena, cut->frame.players[0], cut->frame.phase);
        if (!matchesActor(frame, client.predicted(), snapshots.back())) return false;
        const auto batch = client.resendBatch();
        if (batch.size() != 8 || batch.front().command.tick != ack + 1 ||
            batch[1].command.tick != frame.tick - 6 || batch.back().command.tick != frame.tick) return false;
    }
    return true;
}

inline bool runRoute(Scenario scenario, int hz, net::MatchArena& arena,
    const novacore::physics::PhysicsWorld& collision, const weapons::WeaponDefinition& rifle,
    const weapons::WeaponDefinition& pistol, std::vector<Record>& baseline) {
    arena.clearRewindHistory();
    net::MatchFrame frame{};
    frame.phase = net::MatchPhase::Playing;
    frame.rules.map = net::MatchMap::DevRange;
    auto& actor = frame.players[0];
    auto& target = frame.players[1];
    arena.spawn(actor, 0);
    arena.spawn(target, 1);
    actor.view = target.view = {};
    auto& m = actor.movement;
    const bool wall = scenario.course == Course::Wall;
    if (wall) {
        m.position = {17.82F * scenario.side, 0, -8.55F};
    } else {
        const float x = scenario.side * (scenario.covered ? 8.F : 4.5F);
        m.position = {x, 1.8F, 2.F};
        m.mode = movement::MovementMode::Airborne;
        m.groundJumpAvailable = false;
        m.crouched = true;
        m.crouchFraction = 1.F;
        target.movement.position = {x, 0, 7.F};
    }
    const movement::MovementSystem motor;
    auto local = actor;
    std::vector<weapons::WeaponRuntimeState> stored{actor.holstered};
    net::MatchCommandHistory client;
    client.reconcile(arena, actor, frame.phase);
    net::MatchCommandQueue server;
    player::CameraRigState rig{};
    std::vector<Bytes> snapshots;
    const bool recording = baseline.empty();
    const auto failure = [&](const char* reason) {
        std::cerr << "Buffered route " << reason << " course=" << static_cast<int>(scenario.course)
                  << " side=" << scenario.side << " covered=" << scenario.covered << " tactical=" << scenario.tactical
                  << " hz=" << hz << " serverTick=" << frame.tick << '\n';
        return false;
    };
    const bool ok = driveRoute(scenario, hz, [&](const player::PlayerInputCommand& cmd) {
        dev::GreyboxCollisionResult predicted{}, contact{};
        const auto shot = client.predict(arena, cmd, frame.tick, &predicted);
        const auto packet = net::decodeMatchCommands(net::encodeMatchCommands(0, token, client.resendBatch()));
        if (!packet || packet->slot != 0 || packet->token != token) return failure("command packet");
        server.receive(actor.acknowledged, packet->inputs);
        server.receive(actor.acknowledged, packet->inputs);
        std::array<net::MatchInput, 2> inputs{};
        inputs[0] = server.takeNext(actor.acknowledged);
        if (inputs[0].command.tick != cmd.tick || inputs[0].observedTick != frame.tick ||
            server.takeNext(actor.acknowledged).command.tick) return failure("duplicate or gap");
        const auto training = advanceTraining(local, stored, cmd, motor, arena.world(), collision, rifle, pistol);
        const auto events = net::advanceMatch(arena, frame, inputs, &contact);
        snapshots.push_back(net::encodeMatch(frame, 0, token));
        const auto& wire = snapshots.back();
        if (actor.acknowledged != cmd.tick || !matchesActor(frame, local, wire) ||
            !matchesActor(frame, client.predicted(), wire) || !verifyReplay(client, arena, frame, snapshots))
            return failure("prediction, training or replay");
        if (!sameContact(contact, training.contact) || !sameContact(contact, predicted))
            return failure("capsule sweep");
        if (events.fired[0] != training.fire.fired || !sameShot(shot, training.shot)) return failure("shot parity");
        if (shot) {
            const auto& def = actor.weapon.weaponId == rifle.id ? rifle : pistol;
            const auto& fire = training.fire;
            const float base = def.hipSpreadDegrees * (1.F - fire.adsAlpha) + def.adsSpreadDegrees * fire.adsAlpha;
            if (shot->seed != cmd.tick || shot->shotIndex != fire.shotIndex ||
                std::abs(shot->spreadDegrees - base - fire.movementSpreadDegrees) > .00001F ||
                shot->recoilPitchDegrees != fire.recoilPitchOffsetDegrees ||
                shot->recoilYawDegrees != fire.recoilYawOffsetDegrees ||
                std::abs(fire.fireCooldownRemaining - 60.F / def.fireRateRpm) > .000001F)
                return failure("seed, recoil, ADS spread or cadence");
        }
        const float previousRoll = rig.rollDegrees;
        const auto camera = player::updateCameraRig(rig, {m.position, m.velocity, m.mode, actor.view, actor.weapon,
            cmd.adsHeld, cmd.sprintHeld, cmd.tacticalSprintHeld, m.crouchFraction, dt, 1.F, m.wallRunNormal,
            predicted.swept && m.landedThisTick ? m.lastLandingSpeed : 0.F});
        if (!std::isfinite(camera.position.y) || !std::isfinite(camera.view.yawDegrees) ||
            std::abs(camera.view.yawDegrees - actor.view.yawDegrees) > .5F) return failure("camera aim");
        if (wall) {
            if (cmd.tacticalSprintHeld != (scenario.tactical && cmd.tick < 30) ||
                !verifyWall(scenario, actor, cmd, training, rig, previousRoll)) return failure("wall transition");
        } else if (!verifyLanding(scenario, arena, frame, cmd, training, events, rig)) return failure("landing");
        const Record record{wire, shot, camera};
        if (recording) baseline.push_back(record);
        else if (frame.tick > baseline.size() || !sameRecording(baseline[frame.tick - 1], record))
            return failure("render cadence changed a recorded tick");
        return true;
    });
    if (!ok || frame.tick != baseline.size()) return false;
    client.reconcile(arena, actor, frame.phase);
    return client.empty() && client.resendBatch().empty() && matchesActor(frame, client.predicted(), snapshots.back());
}

// A full two-second transport window is an admission boundary. No delayed
// shot, look or inferred command number may leak out when an ACK frees space.
inline bool fullWindowRecovery(const net::MatchArena& arena) {
    net::Duelist confirmed{};
    arena.spawn(confirmed, 0);
    net::MatchCommandHistory client;
    client.reconcile(arena, confirmed, net::MatchPhase::Playing);
    for (unsigned i = 0; i < 120; ++i) client.predict(arena, {}, 0);
    const auto full = client.resendBatch();
    if (full.size() != 8 || full.front().command.tick != 1 || full.back().command.tick != 120) return false;
    player::PlayerInputCommand refused{};
    refused.look = {12.F, 1.F};
    refused.fireHeld = refused.switchWeaponSidearmPressed = true;
    dev::GreyboxCollisionResult sweep{};
    sweep.swept = true;
    if (client.predict(arena, refused, 0, &sweep) || sweep.swept ||
        client.predicted().weapon.weaponId != "ar_01" || client.predicted().view.yawDegrees != confirmed.view.yawDegrees)
        return false;
    player::PlayerInputCommand first{};
    first.tick = 1;
    arena.simulate(confirmed, first);
    confirmed.acknowledged = 1;
    client.reconcile(arena, confirmed, net::MatchPhase::Playing);
    player::PlayerInputCommand fresh{};
    fresh.jumpPressed = true;
    if (client.predict(arena, fresh, 1)) return false;
    const auto resumed = client.resendBatch();
    if (resumed.size() != 8 || resumed.front().command.tick != 2 || resumed.back().command.tick != 121 ||
        !resumed.back().command.jumpPressed || resumed.back().command.fireHeld ||
        client.predicted().weapon.shotIndex || client.predicted().holstered.shotIndex) return false;
    client.reconcile(arena, confirmed, net::MatchPhase::Finished);
    return client.empty() && client.resendBatch().empty();
}

// Check the real private-client entry point from spawn before the opponent
// can fire. Its host supplies the sequence, even for an unrelated UI tick.
inline bool privateHostParity(const net::MatchArena& arena) {
    net::FacilityMatchClient host(net::MatchRules{net::MatchMap::DevRange});
    host.confirmMapReady();
    net::MatchCommandHistory client;
    client.reconcile(arena, host.predicted(), net::MatchPhase::Playing);
    for (unsigned tick = 1; tick <= 12; ++tick) {
        player::PlayerInputCommand cmd{};
        cmd.tick = 500 + tick;
        cmd.adsHeld = tick <= 3;
        cmd.fireHeld = tick <= 6;
        cmd.reloadPressed = tick == 2 || tick == 4;
        cmd.switchWeaponPrimaryPressed = tick == 1 || tick == 5;
        cmd.switchWeaponSidearmPressed = tick == 1 || tick == 3;
        cmd.look.x = tick == 6 ? -20.F : 0.F;
        cmd.move = {1.F, 1.F};
        cmd.dashPressed = tick == 6;
        dev::GreyboxCollisionResult predicted{}, actual{};
        const auto shot = client.predict(arena, cmd, tick - 1, &predicted);
        host.tick(cmd, tick - 1, &actual);
        host.tick(std::nullopt);
        const auto& frame = host.authoritative();
        if (frame.tick != tick || host.predicted().acknowledged != tick || !sameContact(predicted, actual) ||
            shot.has_value() != (tick == 1 || tick == 3) ||
            !matchesActor(frame, client.predicted(), net::encodeMatch(frame, 0, token))) return false;
    }
    const auto& actor = host.predicted();
    return actor.weapon.reloading && actor.holstered.reloading &&
        actor.weapon.shotIndex == 1 && actor.holstered.shotIndex == 1;
}

inline bool checkBufferedCombatRoute() {
    net::MatchArena arena(net::MatchMap::DevRange);
    const auto collision = dev::buildGreyboxPhysicsWorld(arena.world());
    weapons::WeaponSystem registry;
    registry.registerPrototypeLoadout();
    const auto* rifle = registry.findWeapon("ar_01");
    const auto* pistol = registry.findWeapon("sidearm_01");
    if (!rifle || !pistol) return false;
    if (!conflictingSlots(arena)) { std::cerr << "Equipped slot changed key precedence\n"; return false; }
    if (!fullWindowRecovery(arena)) { std::cerr << "Input admission after a full window failed\n"; return false; }
    if (!privateHostParity(arena)) { std::cerr << "Private host differs from prediction\n"; return false; }
    for (int side : {-1, 1}) {
        for (auto scenario : {Scenario{Course::Wall, side, false}, Scenario{Course::Wall, side, false, true},
                              Scenario{Course::Landing, side, true}, Scenario{Course::Landing, side, false},
                              Scenario{Course::Rebound, side, true}, Scenario{Course::Rebound, side, false}}) {
            std::vector<Record> baseline;
            for (int hz : {60, 120, 165, 240, 0, 0, 60})
                if (!runRoute(scenario, hz, arena, collision, *rifle, *pistol, baseline)) return false;
            const auto& fired = baseline[scenario.course == Course::Wall ? 29 : 23];
            const auto& next = baseline[scenario.course == Course::Wall ? 30 : 24];
            if (!fired.shot) return false;
            std::cout << "PLAY32 course=" << static_cast<int>(scenario.course) << " side=" << side
                      << " tactical=" << scenario.tactical << " covered=" << scenario.covered
                      << " tick=" << fired.shot->seed << " eye_y=" << fired.shot->origin.y
                      << " spread=" << fired.shot->spreadDegrees << " roll=" << fired.camera.rollDegrees
                      << " next_yaw=" << next.camera.view.yawDegrees << " shots=";
            for (const auto& entry : baseline) if (entry.shot) std::cout << entry.shot->seed << ',';
            std::cout << '\n';
        }
    }
    return true;
}

} // namespace nemisis::buffered_tests
