#pragma once

#include "LocomotionReplay.hpp"

namespace locomotion_replay {

enum class Chain { West, East, Wall, Vault, Climb, CorrectedLanding };

inline player::PlayerInputCommand chainInput(Chain route, unsigned tick) {
    player::PlayerInputCommand cmd;
    cmd.tick = tick;
    if (route == Chain::West || route == Chain::East) {
        // Two approaches under the facility roofs. Spring out of the
        // slide, bank, push off, bump the roof, catch the console on
        // descent, run across it and land on the far side.
        const bool west = route == Chain::West;
        const unsigned slide = west ? 17 : 11;
        const unsigned launch = west ? 27 : 16;
        const unsigned detach = west ? 36 : 20;
        cmd.move.y = tick < 110 ? 1.F : 0.F;
        cmd.sprintHeld = tick < 110;
        cmd.slideHeld = tick >= slide && tick < launch;
        cmd.jumpPressed = tick == launch || tick == detach;
        cmd.mantleHeld = cmd.jumpHeld = tick > detach && tick < 80;
    } else if (route == Chain::Wall) {
        // Panel A, detach, HoloStep, redundant edge, ramp slide, carve,
        // spring out onto the high cover.
        cmd.move.y = tick < 36 ? 1.F : 0.F;
        cmd.sprintHeld = tick < 30;
        cmd.jumpPressed = tick == 21 || tick == 30 || tick == 38 || tick == 52 || tick == 94;
        cmd.slideHeld = tick >= 64 && tick <= 94;
        if (tick > 86 && tick < 94) cmd.move.x = 1;
    } else {
        // The same approach to low and high cover. The second launch is
        // from the slide after the vault or the roof of the high cover.
        cmd.move.y = tick < 100 ? 1.F : 0.F;
        cmd.sprintHeld = tick < 100;
        cmd.mantlePressed = tick == 18;
        cmd.mantleHeld = cmd.jumpHeld = tick >= 18 && tick <= 25;
        cmd.jumpPressed = tick == 18 || tick == (route == Chain::Vault ? 77 : 56);
        cmd.slideHeld = tick >= 60 && tick <= 95;
        if (tick >= 89 && tick < 100) cmd.move = {-1, 0};
    }
    cmd.doubleJumpPressed = cmd.jumpPressed;
    cmd.fireHeld = tick == 103 || tick == 123;
    return cmd;
}

// Replay delayed owner snapshots during the crossing and at the exact
// touchdown tick. All render rates consume the same simulation commands.
inline bool traversalChain(Chain route) {
    using namespace net;
    constexpr unsigned ticks = 200;
    const bool west = route == Chain::West;
    const bool east = route == Chain::East;
    const bool console = west || east;
    const bool wall = route == Chain::Wall;
    const bool low = route == Chain::Vault;
    const bool correction = route == Chain::CorrectedLanding;
    const auto map = wall || low ? MatchMap::DevRange : MatchMap::OuterFacility;
    MatchArena arena(map);
    const auto physics = dev::buildGreyboxPhysicsWorld(arena.world());
    const movement::MovementSystem motor;
    const auto length = [](Vec v) { return std::sqrt(v.lengthSquared()); };
    const auto clearanceError = [&](Vec feet, float radius, float height) {
        novacore::physics::CharacterQuery query;
        query.position = feet;
        query.height = height;
        query.radius = radius;
        query.snapDownDistance = query.wallProbeDistance = 0.F;
        query.enableStepUp = false;
        return length(physics.resolveCharacter(query).position - feet);
    };
    std::array<std::vector<std::uint8_t>, ticks> reference;
    std::array<Vec, ticks> rays{};
    bool ok = true;
    for (int hz : {60, 120, 165, 240}) {
        arena.clearRewindHistory();
        MatchFrame frame;
        frame.phase = MatchPhase::Playing;
        frame.rules.map = map;
        auto& self = frame.players[0];
        arena.spawn(self, 0);
        arena.spawn(frame.players[1], 1);
        self.view = {};
        self.movement.position = west ? Vec{-20.33F, 0, -7.25F} : east ? Vec{23.33F, 0, 6.65F} :
            wall ? Vec{17.82F, 0, -8.55F} : low ? Vec{0, 0, 3.90F} : Vec{12, 0, -16.55F};
        auto local = self.movement;
        MatchCommandHistory history;
        auto seed = self;
        if (correction) seed.movement.position.x += .12F;
        history.reconcile(arena, seed, frame.phase);
        player::CameraTravel path;
        player::CameraRigState rig;
        Vec priorEye{}, endpoint{};
        std::vector<std::uint8_t> delayed;
        float peak = 0, vertical = 0, error = 0, penetration = 0, entry = 0, exit = 0, cut = 0;
        unsigned sample = 0, slides = 0, jumps = 0, throws = 0, lifts = 0, catches = 0, landings = 0, shots = 0;
        bool hard = false, slope = false, roof = false;
        for (unsigned tick = 1; tick <= ticks; ++tick) {
            const auto prior = history.predicted().movement.position;
            if (tick % 12 == 7 && !delayed.empty() && (!correction || tick >= 103)) {
                const auto snapshot = decodeMatch(delayed);
                if (!snapshot || snapshot->frame.players[0].acknowledged != tick - 7) return false;
                history.reconcile(arena, snapshot->frame.players[0], frame.phase);
            }
            const auto cmd = chainInput(route, tick);
            dev::GreyboxCollisionResult sweep;
            const auto shot = history.predict(arena, cmd, tick - 1, &sweep);
            const auto before = local;
            const auto hit = movement::stepFacilityMotor(local, motor, arena.world(), physics,
                player::commandRelativeToView(cmd, self.view), player::viewVectors(self.view).forward, step);
            if (shot) {
                auto host = self;
                const auto fired = arena.simulate(host, cmd);
                const auto origin = player::gameplayEyePosition(local.position, local.mode, local.crouchFraction);
                if (!fired || length(fired->origin - origin) || length(shot->origin - origin) ||
                    length(fired->direction - shot->direction)) return false;
                if (hz == 60) rays[tick - 1] = shot->direction;
                else if (length(rays[tick - 1] - shot->direction)) return false;
                ++shots;
            }
            std::array<MatchInput, 2> inputs{};
            inputs[0] = {cmd, tick - 1};
            const auto events = advanceMatch(arena, frame, inputs);
            if (events.fired[0] != shot.has_value()) return false;
            const auto packet = encodeMatch(frame, 0, 1);
            if (packet.empty()) return false;
            if (hz == 60) reference[tick - 1] = packet;
            else if (packet != reference[tick - 1]) return false;
            if (tick % 12 == 0) delayed = packet;
            const auto& actor = history.predicted();
            const auto& m = actor.movement;
            if (!correction || tick >= 103) {
                error = std::max(error, length(m.position - self.movement.position));
                auto copy = frame;
                for (const State* state : std::array<const State*, 2>{&local, &m}) {
                    copy.players[0].movement = *state;
                    if (encodeMatch(copy, 0, 1) != packet) return false;
                }
            } else if (tick == 102 && !close(length(m.position - self.movement.position), .12F)) return false;
            slides += local.mode == Mode::Sliding && before.mode != Mode::Sliding;
            jumps += local.tech.wallJumpDetachTriggered;
            throws += local.tech.doubleJumpPlatformThrown;
            lifts += before.holoStep.active && !local.holoStep.active && local.tech.energyPlatformSeconds > 0.F;
            if (local.tech.wallJumpDetachTriggered &&
                !close(std::abs(local.velocity.x), motor.tuning().wallJumpImpulse)) return false;
            catches += local.tech.mantleClimbTriggered;
            landings += local.landedThisTick;
            slope |= hit.onRamp && local.mode == Mode::Sliding;
            hard |= local.landedThisTick && local.lastLandingSpeed >= motor.tuning().hardLandingSpeed;
            roof |= hit.ceilingHit;
            if (local.tech.mantleClimbTriggered && console &&
                (hit.mantlePrimitiveId != (west ? "west_console" : "east_console") ||
                    !roof || before.velocity.y >= 0.F || local.velocity.y != 0.F ||
                    std::abs(before.velocity.z - local.velocity.z) > .02F)) ok = false;
            if (before.tech.mantleClimbTriggered) entry = length(local.velocity - before.velocity);
            if (before.mode == Mode::Mantling && local.mode != Mode::Mantling) {
                exit = std::abs((local.position.z - before.position.z) / step - local.velocity.z);
                if (!hit.grounded || local.mode != Mode::Grounded || !close(local.position.y, console ? .9F : low ? 0.F : 1.3F))
                    return false;
            }
            penetration = std::max(penetration, clearanceError(m.position, dev::kPlayerCapsuleRadius,
                dev::playerCapsuleHeight(m.crouchFraction)));
            path.beginTick();
            path.confirm(sweep, prior, m, true);
            const auto rigFrame = path.updateRig(rig, {m.position, m.velocity, m.mode, actor.view, actor.weapon,
                cmd.adsHeld, cmd.sprintHeld, false, m.crouchFraction, step, .65F, m.wallRunNormal,
                m.landedThisTick ? m.lastLandingSpeed : 0.F}, false);
            const auto eye = [&](double alpha) {
                return rigFrame.position + path.renderOffset(physics, m.position, rigFrame.position, alpha);
            };
            if (tick > 1) cut = std::max(cut, length(eye(0) - endpoint));
            while (sample * 60 < tick * hz) {
                const auto shown = eye(double((sample * 60) % hz) / hz);
                if (sample > 0) {
                    peak = std::max(peak, length(shown - priorEye));
                    vertical = std::max(vertical, std::abs(shown.y - priorEye.y));
                }
                penetration = std::max(penetration, clearanceError(shown - Vec{0, .08F, 0}, .08F, .16F));
                priorEye = shown;
                ++sample;
            }
            endpoint = eye(1);
        }
        std::cout << "MOV60 " << (west ? "west" : east ? "east" : wall ? "wall" : low ? "vault" : correction ? "corrected" : "climb")
            << " hz=" << hz << " peak_mm=" << peak*1000 << " dy_mm=" << vertical*1000
            << " cut_mm=" << cut*1000 << " error_mm=" << error*1000 << " penetration_mm=" << penetration*1000
            << " entry_dv=" << entry << " exit_dv=" << exit << " shots=" << shots
            << " end=" << local.position.x << "," << local.position.y << "," << local.position.z << '\n';
        ok &= error == 0 && penetration < .002F && cut < .0001F && shots == 2 &&
            local.mode == Mode::Grounded && !local.holoStep.active && slides == 1 && lifts == throws &&
            catches == unsigned(!wall) && jumps == unsigned(wall || console) && throws == unsigned(wall) &&
            landings == (wall ? 2U : 1U) && slope == wall && hard == (!low && !console) && roof == console &&
            entry < (console ? 4.F : 1.F) && exit < .1F && peak * hz < (wall || console ? 14.2F : 13.1F);
    }
    return ok;
}
} // namespace locomotion_replay
