#pragma once

#include "BuildingRunReplay.hpp"
#include "TraversalChains.hpp"

namespace locomotion_replay {

// Reuse the building and right ramp approaches. No state edits after spawn.
// Both exits take the same bend. Release the stick for a clean launch or
// keep pressing across the path on the takeoff tick.
struct CarveLine {
    net::MatchMap map;
    Vec spawn;
    unsigned contact, jump;
    novacore::math::Vec2 steer;
    bool ramp() const { return map == net::MatchMap::DevRange; }
    bool freight() const { return map == net::MatchMap::Helion; }

    player::PlayerInputCommand command(unsigned tick, bool hard) const {
        player::PlayerInputCommand cmd;
        if (tick <= contact) {
            cmd = ramp() ? chainInput(Chain::Wall, tick) : BuildingLine{!freight()}.command(tick);
        } else {
            cmd.tick = tick;
            cmd.slideHeld = tick < jump;
            if (tick < jump || (hard && tick == jump)) cmd.move = steer;
            cmd.jumpPressed = cmd.doubleJumpPressed = tick == jump;
        }
        cmd.crouchHeld = cmd.slideHeld;
        cmd.fireHeld = tick == jump - 5 || tick == jump + 5;
        return cmd;
    }
};

inline bool carveReplay(const CarveLine& line) {
    using namespace net;
    MatchArena arena(line.map);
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
    const auto ticks = line.jump + 56;
    std::vector<std::vector<std::uint8_t>> reference(ticks);
    std::vector<Vec> rays(ticks);
    bool ok = true;
    float clean = 0.F;
    for (bool hard : {false, true}) for (unsigned hz : {60,120,165,240}) {
        arena.clearRewindHistory();
        MatchFrame frame;
        frame.phase = MatchPhase::Playing;
        frame.rules.map = line.map;
        frame.layoutFingerprint = arena.layoutFingerprint();
        const bool lore = frame.layoutFingerprint != 0;
        if (!arena.supports(frame.rules)) return false;
        auto& self = frame.players[0];
        arena.spawn(self, 0);
        arena.spawn(frame.players[1], 1);
        self.view = {line.freight() ? 90.F : 0.F, 0};
        self.movement.position = line.spawn;
        auto local = self.movement;
        auto view = self.view;
        MatchCommandQueue server;
        MatchCommandHistory history;
        history.reconcile(arena, self, frame.phase);
        std::vector<std::uint8_t> delayed;
        player::CameraTravel path;
        player::CameraRigState rig;
        Vec priorEye{}, endpoint{}, tangent{};
        float priorRoll = 0, roll = 0, aim = 0, slip = 0, peak = 0, rise = 0, error = 0, penetration = 0, cut = 0;
        float turn = 0, distance = 0, lateral = 0, entry = 0, exit = 0;
        unsigned sample = 0, slides = 0, launches = 0, landings = 0, shots = 0, pushes = 0, lifts = 0;
        for (unsigned tick = 1; tick <= ticks; ++tick) {
            const auto prior = history.predicted().movement.position;
            if (tick % 6 == 5 && !delayed.empty()) {
                const auto snapshot = decodeMatch(delayed);
                if (!snapshot || snapshot->frame.players[0].acknowledged != tick - 5) return false;
                history.reconcile(arena, snapshot->frame.players[0], frame.phase);
            }
            const auto cmd = line.command(tick, hard);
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
            if (events.fired[0] != shot.has_value() || sweep.groundPrimitiveId != hit.groundPrimitiveId ||
                authoritative.groundPrimitiveId != hit.groundPrimitiveId) return false;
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
            pushes += m.tech.wallJumpDetachTriggered;
            lifts += before.holoStep.active && !m.holoStep.active && m.tech.energyPlatformSeconds > 0.F;
            slides += m.mode == Mode::Sliding && m.landedThisTick;
            launches += before.mode == Mode::Sliding && m.mode == Mode::Airborne && m.velocity.y > 0.F;
            landings += tick > line.jump && m.landedThisTick;
            if (tick > line.jump && m.landedThisTick)
                ok &= hit.groundPrimitiveId == (line.ramp() ? "cover_right_mid" : "ground");
            if (tick == line.contact) {
                ok &= m.landedThisTick && hit.grounded && (!line.ramp() || hit.groundPrimitiveId == "ramp_right_slide");
                entry = m.lastHorizontalSpeed;
                tangent = {m.velocity.x, 0, m.velocity.z};
            }
            if (tick >= line.contact && tick < line.jump) ok &= m.mode == Mode::Sliding && hit.grounded;
            if (tick > line.contact && tick < line.jump) {
                // Use solved chords, including any clipping. The contact
                // tangent defines the response in the first steering tick.
                const Vec stride{m.position.x - before.position.x, 0, m.position.z - before.position.z};
                const float cross = tangent.z * stride.x - tangent.x * stride.z;
                const float dot = tangent.x * stride.x + tangent.z * stride.z;
                if (tick == line.contact + 1) lateral = std::abs(cross) / (step * entry);
                turn += std::abs(std::atan2(cross, dot));
                distance += length(stride);
                tangent = stride;
            }
            if (tick == line.jump) {
                ok &= m.mode == Mode::Airborne && m.velocity.y > 0.F && !m.groundJumpAvailable;
                exit = m.lastHorizontalSpeed;
            }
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
            const bool measure = tick >= line.contact && tick <= line.jump + 15;
            const bool aiming = tick >= line.contact && (!landings || m.landedThisTick);
            if (measure) cut = std::max(cut, length(at(0.) - endpoint));
            while (sample * 60 < tick * hz) {
                const double alpha = double((sample * 60) % hz) / hz;
                const auto shown = at(alpha);
                novacore::render::RenderCamera3D camera;
                camera.yawDegrees = eye.view.yawDegrees + 2.F;
                camera.pitchDegrees = eye.view.pitchDegrees - 3.F;
                path.applyLens(camera, actor.view, alpha);
                if (aiming) {
                    if (tick > line.contact) {
                        const auto expected = prior + (m.position - prior) * static_cast<float>(alpha);
                        slip = std::max(slip, std::hypot(shown.x - expected.x, shown.z - expected.z));
                    }
                    aim = std::max({aim, std::abs(camera.yawDegrees - (eye.view.yawDegrees + 2.F)),
                                         std::abs(camera.pitchDegrees - (eye.view.pitchDegrees - 3.F))});
                }
                if (measure) {
                    roll = std::max(roll, std::abs(camera.rollDegrees - priorRoll));
                    peak = std::max(peak, length(shown - priorEye));
                    rise = std::max(rise, std::abs(shown.y - priorEye.y));
                }
                penetration = std::max(penetration, clearance(shown - Vec{0,.08F,0}, .08F, .16F));
                priorEye = shown;
                priorRoll = camera.rollDegrees;
                ++sample;
            }
            const auto priorHeight = endpoint.y;
            endpoint = at(1.);
            if (tick == line.contact) {
                const float fall = before.position.y - m.position.y;
                ok &= priorHeight > endpoint.y && priorHeight - endpoint.y < fall;
            }
            if (aiming) slip = std::max(slip, std::hypot(endpoint.x - m.position.x, endpoint.z - m.position.z));
        }
        const float radius = distance / std::max(turn, .00001F);
        std::cout << "MOV60C " << arena.world().id << " hard=" << hard << " hz=" << hz << " entry=" << entry
            << " radius=" << radius << " response=" << lateral << " exit=" << exit << " bend=" << turn
            << " roll_deg=" << roll << " peak_mm=" << 1000*peak << " vertical_mm=" << 1000*rise
            << " cut_mm=" << 1000*cut << " aim_deg=" << aim << " slip_mm=" << 1000*slip
            << " error_mm=" << 1000*error << " penetration_mm=" << 1000*penetration << " shots=" << shots
            << " slides=" << slides << " launches=" << launches << " landings=" << landings
            << " pushes=" << pushes << " lifts=" << lifts << '\n';
        if (!hard) clean = exit;
        ok &= pushes == 1 && lifts == 1 && slides == 1 && launches == 1 && landings == 1 && shots == 2 &&
            local.mode == Mode::Grounded && !local.holoStep.active && error == 0.F && penetration < .002F &&
            exit <= motor.tuning().slideMaxSpeed + .0002F && (!hard || exit < clean - .25F) &&
            aim == 0.F && slip < .00001F && cut < .0001F && roll * hz < 25.F &&
            lateral > .14F && radius < (line.ramp() ? 12.F : 8.F);
    }
    return ok;
}

inline bool carveReplay() {
    using net::MatchMap;
    bool ok = true;
    for (const CarveLine line : {
        CarveLine{MatchMap::OuterFacility, {-21.70F,0,8.F}, 114,136, {1,-1}},
        CarveLine{MatchMap::Helion, {-24.65F,0,-13.70F}, 178,200, {1,0}},
        CarveLine{MatchMap::DevRange, {17.82F,0,-8.55F}, 88,96, {1,-1}}}) {
        ok &= carveReplay(line);
    }
    return ok;
}

} // namespace locomotion_replay
