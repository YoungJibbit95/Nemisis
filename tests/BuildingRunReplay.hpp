#pragma once

#include "LocomotionReplay.hpp"

namespace locomotion_replay {

// Turn with the mouse while holding the inside strafe. On Helion push
// back off the new face, cross the yard and catch the salvage stack.
struct BuildingLine {
    bool west;
    unsigned push() const { return west ? 48U : 44U; }
    unsigned entry() const { return west ? 24U : 32U; }
    player::PlayerInputCommand command(unsigned tick) const {
        player::PlayerInputCommand cmd;
        cmd.tick = tick;
        cmd.sprintHeld = tick < push() || (!west && tick >= 98 && tick <= 170);
        cmd.move.y = cmd.sprintHeld ? 1.F : 0.F;
        if (tick >= 31 && tick <= 36) cmd.move.x = west ? -1.F : 1.F;
        if (tick >= 36 && tick <= 41) cmd.look.x = west ? -15.F : 15.F;
        if (!west) {
            if (tick == push()) cmd.move = {-1.F, -1.F};
            if (tick >= 76 && tick < 85) cmd.look.x = -10.F;
            cmd.jumpHeld = cmd.mantleHeld = tick >= 85 && tick <= 116;
        }
        cmd.jumpPressed = cmd.doubleJumpPressed = tick == entry() - 3 || tick == push() || tick == push() + 8;
        cmd.slideHeld = west ? tick >= 78 && tick <= 137 : tick >= 163 && tick <= 210;
        cmd.fireHeld = tick == 43 || tick == 66;
        return cmd;
    }
};

// Fork a real owner packet one command before the release. The west
// branch leaves the wall, then presses jump. The freight branch drops
// the grip while turning around with the only HoloStep already spent.
inline bool abruptRelease(bool west, const net::MatchArena& arena, const novacore::physics::PhysicsWorld& physics,
                          const std::vector<std::uint8_t>& packet, player::CameraTravel path,
                          player::CameraRigState rig, unsigned hz) {
    auto snapshot = net::decodeMatch(packet);
    if (!snapshot) return false;
    auto& frame = snapshot->frame;
    auto& host = frame.players[0];
    if (host.movement.mode != (west ? Mode::WallRunning : Mode::Mantling)) return false;
    net::MatchCommandHistory history;
    history.resume(host);
    const auto turn = frame.tick + 1;
    unsigned lifts = 0;
    for (unsigned tick = turn; tick < turn + 8; ++tick) {
        player::PlayerInputCommand cmd;
        cmd.tick = tick;
        cmd.move.y = 1.F;
        if (tick == turn) cmd.look = {west ? 90.F : 180.F, 12.F};
        cmd.jumpPressed = cmd.doubleJumpPressed = tick == turn + unsigned(west);
        const auto before = host.movement;
        dev::GreyboxCollisionResult sweep;
        history.predict(arena, cmd, tick - 1, &sweep);
        arena.simulate(host, cmd);
        const auto& actor = history.predicted();
        const auto& m = actor.movement;
        auto predicted = frame;
        predicted.players[0].movement = m;
        if (net::encodeMatch(frame, 0, 1) != net::encodeMatch(predicted, 0, 1) ||
            actor.view.yawDegrees != (west ? 0.F : -90.F) || actor.view.pitchDegrees != 12.F ||
            m.mode != Mode::Airborne || m.hasWallRunContact || m.tech.wallJumpDetachTriggered ||
            m.tech.doubleJumpPlatformThrown != (west && tick == turn + 1) ||
            (west ? m.position.z <= before.position.z : m.position.x >= before.position.x)) return false;
        lifts += before.holoStep.active && !m.holoStep.active && m.tech.energyPlatformSeconds > 0.F;
        path.beginTick();
        path.confirm(sweep, before.position, m, true);
        const auto eye = path.updateRig(rig, {m.position, m.velocity, m.mode, actor.view, actor.weapon,
            false, false, false, m.crouchFraction, step, .65F, m.wallRunNormal, 0.F}, false);
        for (unsigned sample = 0; sample < hz; sample += 60) {
            const double alpha = double(sample) / hz;
            const auto travel = path.renderOffset(physics, m.position, eye.position, alpha);
            if (!std::isfinite(travel.lengthSquared())) return false;
            novacore::render::RenderCamera3D camera;
            camera.yawDegrees = eye.view.yawDegrees + 2.F;
            camera.pitchDegrees = eye.view.pitchDegrees - 3.F;
            path.applyLens(camera, actor.view, alpha);
            if (camera.yawDegrees != eye.view.yawDegrees + 2.F ||
                camera.pitchDegrees != eye.view.pitchDegrees - 3.F) return false;
        }
    }
    return lifts == unsigned(west) && !host.movement.hasDoubleJump;
}

inline bool buildingRun(bool west) {
    using namespace net;
    constexpr unsigned ticks = 250;
    const BuildingLine line{west};
    const auto map = west ? MatchMap::OuterFacility : MatchMap::Helion;
    MatchArena arena(map);
    const auto physics = dev::buildGreyboxPhysicsWorld(arena.world());
    const movement::MovementSystem motor;
    const auto length = [](Vec v) { return std::sqrt(v.lengthSquared()); };
    const auto clearance = [&](Vec feet, float radius, float height) {
        novacore::physics::CharacterQuery probe;
        probe.position = feet;
        probe.radius = radius;
        probe.height = height;
        probe.snapDownDistance = probe.wallProbeDistance = 0.F;
        probe.enableStepUp = false;
        return length(physics.resolveCharacter(probe).position - feet);
    };
    std::array<std::vector<std::uint8_t>, ticks> reference;
    std::array<Vec, ticks> rays{};
    bool ok = true;
    for (unsigned hz : {60, 120, 165, 240}) {
        arena.clearRewindHistory();
        MatchFrame frame;
        frame.phase = MatchPhase::Playing;
        frame.rules.map = map;
        frame.layoutFingerprint = arena.layoutFingerprint();
        const bool lore = frame.layoutFingerprint != 0;
        if (!arena.supports(frame.rules)) return false;
        auto& self = frame.players[0];
        arena.spawn(self, 0);
        arena.spawn(frame.players[1], 1);
        self.view = {west ? 0.F : 90.F, 0};
        self.movement.position = west ? Vec{-21.70F, 0, 8.F} : Vec{-24.65F, 0, -13.70F};
        auto local = self.movement;
        auto view = self.view;
        MatchCommandQueue server;
        MatchCommandHistory history;
        history.reconcile(arena, self, frame.phase);
        std::vector<std::uint8_t> delayed;
        player::CameraTravel path;
        player::CameraRigState rig;
        Vec priorEye{}, endpoint{};
        float cut = 0;
        float priorRoll = 0, roll = 0, pitch = 0, peak = 0, error = 0, penetration = 0;
        unsigned sample = 0, starts = 0, support = 0, jumps = 0, throws = 0, lifts = 0, catches = 0, slides = 0, shots = 0;
        for (unsigned tick = 1; tick <= ticks; ++tick) {
            const auto prior = history.predicted().movement.position;
            // Keep four unacknowledged commands across the turn and push.
            if (tick % 6 == 5 && !delayed.empty()) {
                const auto snapshot = decodeMatch(delayed);
                if (!snapshot || snapshot->frame.players[0].acknowledged != tick - 5) return false;
                history.reconcile(arena, snapshot->frame.players[0], frame.phase);
            }
            const auto cmd = line.command(tick);
            const auto before = local;
            player::applyLook(view, cmd.look);
            const auto hit = movement::stepFacilityMotor(local, motor, arena.world(), physics,
                player::commandRelativeToView(cmd, view), player::viewVectors(view).forward, step);
            dev::GreyboxCollisionResult sweep, authoritative;
            const auto shot = history.predict(arena, cmd, tick - 1, &sweep);
            const auto batch = decodeMatchCommands(encodeMatchCommands(0, 1, history.resendBatch(), lore), lore);
            if (!batch) return false;
            server.receive(self.acknowledged, batch->inputs);
            std::array<MatchInput, 2> inputs{};
            inputs[0] = server.takeNext(self.acknowledged);
            if (inputs[0].command.tick != tick) return false;
            if (shot) {
                auto host = self;
                const auto fired = arena.simulate(host, inputs[0].command);
                const auto origin = player::gameplayEyePosition(local.position, local.mode, local.crouchFraction);
                if (!fired || length(fired->origin - origin) || length(shot->origin - origin) ||
                    length(fired->direction - shot->direction)) return false;
                if (hz == 60) rays[tick - 1] = shot->direction;
                else if (length(rays[tick - 1] - shot->direction)) return false;
                ++shots;
            }
            const auto events = advanceMatch(arena, frame, inputs, &authoritative);
            if (events.fired[0] != shot.has_value() || sweep.wallPrimitiveId != hit.wallPrimitiveId ||
                authoritative.wallPrimitiveId != hit.wallPrimitiveId) return false;
            const auto packet = encodeMatch(frame, 0, 1);
            if (packet.empty()) return false;
            if (hz == 60) reference[tick - 1] = packet;
            else if (packet != reference[tick - 1]) return false;
            if (tick % 6 == 0) delayed = packet;
            const auto& actor = history.predicted();
            const auto& m = actor.movement;
            for (const State* state : std::array<const State*, 2>{&local, &m}) {
                error = std::max(error, length(state->position - self.movement.position));
                auto copy = frame;
                copy.players[0].movement = *state;
                if (encodeMatch(copy, 0, 1) != packet) return false;
            }
            starts += m.tech.wallRunArmTriggerPressed;
            if (tick >= line.entry() && tick < line.push() && m.hasWallRunContact && hit.nearWallRunSurface)
                ++support;
            if (m.tech.wallJumpDetachTriggered) {
                ++jumps;
                const float normal = west ? m.velocity.z : m.velocity.x;
                ok &= tick == line.push() && close(normal, motor.tuning().wallJumpImpulse) &&
                    (west ? m.velocity.x > 0.F : m.velocity.z < 0.F);
            }
            throws += m.tech.doubleJumpPlatformThrown;
            lifts += before.holoStep.active && !m.holoStep.active && m.tech.energyPlatformSeconds > 0.F;
            catches += m.tech.mantleClimbTriggered && hit.mantlePrimitiveId == "salvage_0";
            if (before.mode == Mode::Mantling && m.mode != Mode::Mantling)
                ok &= hit.grounded && hit.groundPrimitiveId == "salvage_0" && close(m.position.y, 2.5F);
            slides += m.mode == Mode::Sliding && m.landedThisTick;
            penetration = std::max(penetration, clearance(m.position, dev::kPlayerCapsuleRadius,
                dev::playerCapsuleHeight(m.crouchFraction)));
            path.beginTick();
            path.confirm(sweep, prior, m, true);
            const auto eye = path.updateRig(rig, {m.position, m.velocity, m.mode, actor.view, actor.weapon,
                cmd.adsHeld, cmd.sprintHeld, false, m.crouchFraction, step, .65F, m.wallRunNormal,
                m.landedThisTick ? m.lastLandingSpeed : 0.F}, false);
            const auto at = [&](double alpha) {
                return eye.position + path.renderOffset(physics, m.position, eye.position, alpha);
            };
            if (tick > 1) cut = std::max(cut, length(at(0.) - endpoint));
            while (sample * 60 < tick * hz) {
                const double alpha = double((sample * 60) % hz) / hz;
                const auto shown = at(alpha);
                novacore::render::RenderCamera3D camera;
                camera.yawDegrees = eye.view.yawDegrees;
                camera.pitchDegrees = eye.view.pitchDegrees;
                path.applyLens(camera, actor.view, alpha);
                if (sample > 0) {
                    roll = std::max(roll, std::abs(camera.rollDegrees - priorRoll));
                    peak = std::max(peak, length(shown - priorEye));
                }
                // Compare to the weapon basis including intentional recoil.
                if (tick >= line.entry() && (m.mode == Mode::WallRunning || m.mode == Mode::Airborne ||
                    m.mode == Mode::Mantling) && (!catches || m.mode == Mode::Mantling) && !slides) {
                    if (camera.yawDegrees != eye.view.yawDegrees) return false;
                    pitch = std::max(pitch, std::abs(camera.pitchDegrees - eye.view.pitchDegrees));
                }
                penetration = std::max(penetration, clearance(shown - Vec{0, .08F, 0}, .08F, .16F));
                priorEye = shown;
                priorRoll = camera.rollDegrees;
                ++sample;
            }
            endpoint = at(1.);
            if (tick == (west ? line.push() - 1 : 97U)) {
                const bool released = abruptRelease(west, arena, physics, packet, path, rig, hz);
                if (!released) std::cerr << "Release failed on " << arena.world().id << " at " << hz << " Hz\n";
                ok &= released;
            }
        }
        std::cout << "MOV60B " << arena.world().id << " hz=" << hz << " support=" << support << " starts=" << starts
            << " jumps=" << jumps << " throws=" << throws << " lifts=" << lifts << " catches=" << catches
            << " slides=" << slides << " shots=" << shots << " roll_deg=" << roll << " pitch_deg=" << pitch
            << " cut_mm=" << cut*1000 << " peak_mm=" << peak*1000 << " error_mm=" << error*1000 << " penetration_mm=" << penetration*1000
            << " end=" << local.position.x << "," << local.position.y << "," << local.position.z << '\n';
        ok &= starts == 1 && support == line.push() - line.entry() && jumps == 1 && throws == 1 && lifts == 1 &&
            catches == unsigned(!west) && slides == 1 && shots == 2 && local.mode == Mode::Grounded &&
            !local.holoStep.active && error == 0.F && penetration < .002F && pitch == 0.F &&
            cut < .0001F && roll * hz < 110.F;
    }
    return ok;
}
} // namespace locomotion_replay
