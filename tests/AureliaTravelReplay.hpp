#pragma once

#include "../game/src/net/MatchCommandQueue.hpp"
#include "../game/src/net/MatchSimulation.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "novacore/render/CameraProjection.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace aurelia_travel {

using namespace nemisis;
using namespace nemisis::net;
using Vec = novacore::math::Vec3;
using Mode = movement::MovementMode;
constexpr float dt = 1.F / 60;
constexpr unsigned ticks = 136;

struct Line {
    const char* name;
    Vec start;
    float yaw;
    bool offsetSocket = false;
};

inline player::PlayerInputCommand command(unsigned tick) {
    player::PlayerInputCommand cmd;
    cmd.tick = tick;
    cmd.sprintHeld = tick < 27;
    cmd.move.y = cmd.sprintHeld ? 1.F : 0.F;
    cmd.crouchHeld = cmd.slideHeld = tick >= 27 && tick < 40;
    cmd.slidePressed = tick == 27;
    cmd.adsHeld = tick >= 29 && tick <= 74;
    cmd.jumpPressed = cmd.doubleJumpPressed = tick == 40 || tick == 50;
    cmd.fireHeld = tick == 34 || tick == 47 || tick == 65;
    // Cross the yaw seam in both directions. Turn while aiming and
    // again between the release of the platform and the boot crossing.
    if (tick == 27 || tick == 51) cmd.look = {-167, 21};
    if (tick == 32 || tick == 56) cmd.look = {167, -21};
    if (tick == 39) cmd.look = {151, -18};
    if (tick == 43) cmd.look = {-151, 18};
    return cmd;
}

struct Camera {
    player::CameraTravel path;
    player::CameraRigState state;
    player::CameraRigFrame pose;
    Vec socket{};

    void advance(const dev::GreyboxCollisionResult& sweep, Vec prior, const Duelist& actor,
                 const player::PlayerInputCommand& cmd, bool offsetSocket) {
        const auto& m = actor.movement;
        path.beginTick();
        path.confirm(sweep, prior, m, true);
        pose = path.updateRig(state,
                              {m.position, m.velocity, m.mode, actor.view, actor.weapon, cmd.adsHeld, cmd.sprintHeld,
                               false, m.crouchFraction, dt, .65F, m.wallRunNormal,
                               m.landedThisTick ? m.lastLandingSpeed : 0.F},
                              false);
        socket = pose.position;
        // A fixed local socket offset follows the body through yaw wraps.
        if (offsetSocket) {
            const auto view = player::viewVectors(actor.view);
            socket = socket + view.horizontalForward * .033F + view.horizontalRight * .023F;
            socket.y -= .02F;
        }
    }

    auto render(const novacore::physics::PhysicsWorld& world, const Duelist& actor, double alpha) {
        novacore::render::RenderCamera3D result;
        result.position = socket + path.renderOffset(world, actor.movement.position, socket, alpha);
        // Apply pending mouse displacement to a copy, after travel.
        auto look = actor.view;
        auto camera = pose.view;
        const novacore::math::Vec2 pending{alpha < .5 ? 41.F : -35.F, -3.F};
        player::applyLook(look, pending);
        player::applyLook(camera, {pending.x, look.pitchDegrees - actor.view.pitchDegrees});
        result.yawDegrees = camera.yawDegrees;
        result.pitchDegrees = camera.pitchDegrees;
        path.applyLens(result, look, alpha);
        return result;
    }
};

// Integer time base shared by 60, 120, 165 and 240 Hz. Include a 36.7 ms
// frame across the first delayed acknowledgement and a three-tick burst.
struct Clock {
    unsigned now = 44, index = 0;
    unsigned rate;
    void next() {
        constexpr unsigned intervals[]{22, 44, 11, 16, 97, 11, 16, 22, 11, 11, 16, 56, 11, 16};
        now += rate ? 2640 / rate : intervals[index++ % std::size(intervals)];
    }
};

inline bool replay(MatchArena& arena, const novacore::physics::PhysicsWorld& world, Line line, unsigned rate,
                   std::vector<std::vector<std::uint8_t>>& packets) {
    arena.clearRewindHistory();
    MatchFrame frame;
    frame.rules.map = MatchMap::Aurelia;
    frame.phase = MatchPhase::Playing;
    frame.layoutFingerprint = arena.layoutFingerprint();
    auto& host = frame.players[0];
    arena.spawn(host, 0);
    arena.spawn(frame.players[1], 1);
    host.movement.position = line.start;
    host.view = {line.yaw, 0};
    // Start the predictor 12 cm ahead. At slide entry replay the four
    // pending commands after tick 22. The server never moves to compensate.
    auto initial = host;
    initial.movement.position = initial.movement.position + player::viewVectors(host.view).horizontalForward * .12F;
    MatchCommandHistory history;
    history.resume(initial);
    MatchCommandQueue server;
    std::vector<std::uint8_t> delayed;
    Clock clock{.rate = rate};
    Camera dense, displayed, authority;
    float lastResidual = 0.F, correctionStep = 0.F;
    Vec lastEye{};
    unsigned slides = 0, jumps = 0, throws = 0, steps = 0, landings = 0, shots = 0, skipped = 0;
    float correction = 0, peak = 0, eyeError = 0, lensError = 0, aimError = 0, ownerError = 0;
    bool ok = true;
    const auto length = [](Vec v) { return std::sqrt(v.lengthSquared()); };
    for (unsigned tick = 1; tick <= ticks; ++tick) {
        const auto prior = history.predicted().movement.position;
        const auto previous = history.predicted().movement.mode;
        const bool inFlight = history.predicted().movement.holoStep.active;
        if (tick >= 27 && (tick - 27) % 6 == 0) {
            const auto update = decodeMatch(delayed);
            if (!update || update->frame.players[0].acknowledged != tick - 5) return false;
            history.reconcile(arena, update->frame.players[0], frame.phase);
            if (tick == 27) correction = length(history.predicted().movement.position - prior);
        }
        const auto cmd = command(tick);
        dev::GreyboxCollisionResult sweep;
        const auto shot = history.predict(arena, cmd, tick - 1, &sweep);
        const auto batch = decodeMatchCommands(encodeMatchCommands(0, 1, history.resendBatch(), true), true);
        if (!batch) return false;
        server.receive(host.acknowledged, batch->inputs);
        std::array<MatchInput, 2> inputs{};
        inputs[0] = server.takeNext(host.acknowledged);
        if (inputs[0].command.tick != tick) return false;
        if (shot) {
            auto copy = host;
            const auto fired = arena.simulate(copy, inputs[0].command);
            if (!fired || length(fired->origin - shot->origin) || length(fired->direction - shot->direction) ||
                fired->seed != shot->seed || fired->shotIndex != shot->shotIndex)
                return false;
            ++shots;
        }
        dev::GreyboxCollisionResult authoritative;
        const auto previousHost = host.movement.position;
        const auto result = advanceMatch(arena, frame, inputs, &authoritative);
        if (result.fired[0] != shot.has_value()) return false;
        auto packet = encodeMatch(frame, 0, 1);
        if (packet.empty()) return false;
        if (tick >= 22 && (tick - 22) % 6 == 0) delayed = packet;
        if (rate == 60)
            packets.push_back(packet);
        else if (packet != packets.at(tick - 1))
            return false;
        const auto& actor = history.predicted();
        const auto& m = actor.movement;
        if (tick >= 27) {
            auto copy = frame;
            copy.players[0].movement = m;
            ownerError = std::max(ownerError, length(m.position - host.movement.position));
            if (encodeMatch(copy, 0, 1) != packet || actor.view.yawDegrees != host.view.yawDegrees ||
                actor.view.pitchDegrees != host.view.pitchDegrees || actor.weapon.shotIndex != host.weapon.shotIndex ||
                actor.weapon.ammoInMagazine != host.weapon.ammoInMagazine ||
                actor.weapon.adsAlpha != host.weapon.adsAlpha)
                return false;
        }
        slides += m.mode == Mode::Sliding && previous != Mode::Sliding;
        jumps += m.mode == Mode::Airborne && previous == Mode::Sliding;
        throws += m.tech.doubleJumpPlatformThrown;
        steps += inFlight && !m.holoStep.active && m.tech.energyPlatformSeconds > 0.F;
        landings += m.landedThisTick;
        if (tick == 27) ok &= m.mode == Mode::Sliding;
        if (tick == 40) ok &= m.mode == Mode::Airborne && m.velocity.y > 0.F;
        if (tick == 50) ok &= m.tech.doubleJumpPlatformThrown && actor.weapon.adsAlpha > .99F;
        dense.advance(sweep, prior, actor, cmd, line.offsetSocket);
        displayed.advance(sweep, prior, actor, cmd, line.offsetSocket);
        authority.advance(authoritative, previousHost, host, cmd, line.offsetSocket);
        // Oracle publishes every simulated eye, including ticks that
        // normally do not get an animated socket during a slow frame.
        (void)dense.render(world, actor, 1.);
        if (clock.now / 44 > tick) ++skipped;
        while (clock.now / 44 == tick) {
            const double alpha = double(clock.now % 44) / 44;
            const auto ref = dense.render(world, actor, alpha);
            const auto eye = displayed.render(world, actor, alpha);
            const auto serverEye = authority.render(world, host, alpha);
            // The identical presentation path without prediction error
            // removes ordinary travel from the correction measurement.
            const float residual = length(eye.position - serverEye.position);
            if (tick >= 27) correctionStep = std::max(correctionStep, std::abs(residual - lastResidual));
            lastResidual = residual;
            if (tick > 1) peak = std::max(peak, length(eye.position - lastEye));
            lastEye = eye.position;
            eyeError = std::max(eyeError, length(eye.position - ref.position));
            lensError = std::max({lensError, std::abs(eye.rollDegrees - ref.rollDegrees),
                                  std::abs(eye.verticalFovDegrees - ref.verticalFovDegrees)});
            if (tick >= 27 && !landings) {
                auto expected = displayed.pose.view;
                player::applyLook(expected, {alpha < .5 ? 41.F : -35.F, -3.F});
                aimError = std::max({aimError, std::abs(eye.pitchDegrees - expected.pitchDegrees),
                                     std::abs(eye.yawDegrees - expected.yawDegrees)});
            }
            clock.next();
        }
    }
    std::cout << "AURELIA " << line.name << " hz=" << rate << " skipped=" << skipped
              << " correction_mm=" << correction * 1000 << " correction_step_mm=" << 1000 * correctionStep
              << " peak_mm=" << peak * 1000 << " eye_error_mm=" << eyeError * 1000 << " lens_deg=" << lensError
              << " aim_deg=" << aimError << " owner_mm=" << ownerError * 1000 << " shots=" << shots
              << " slide=" << slides << " jump=" << jumps << " throw=" << throws << " step=" << steps
              << " land=" << landings << " end=" << host.movement.position.x << ',' << host.movement.position.y << ','
              << host.movement.position.z << '\n';
    return ok && correction > .119F && correction < .121F && ownerError == 0.F && shots == 3 && slides == 1 &&
           jumps == 1 && throws == 1 && steps == 1 && landings == 1 && correctionStep < .09F && lastResidual < .0001F &&
           (rate || skipped >= 8) && eyeError < .00002F && lensError < .0001F && aimError == 0.F;
}

inline bool run(MatchArena& arena, const novacore::physics::PhysicsWorld& world) {
    bool ok = true;
    for (const Line line : {Line{"Loggia", {8.9F, 0, -9.75F}, 90}, Line{"Fioraio", {-30, 0, -6.5F}, -90, true},
                            Line{"Lungolago", {-80, 0, -50}, 0}}) {
        std::vector<std::vector<std::uint8_t>> packets;
        // Zero selects the changing render intervals.
        for (unsigned hz : {60, 120, 165, 240, 30, 0}) {
            if (!replay(arena, world, line, hz, packets)) {
                std::cerr << "Aurelia movement mismatch on " << line.name << " at " << hz << " Hz\n";
                ok = false;
                if (packets.size() != ticks) break;
            }
        }
    }
    return ok;
}
} // namespace aurelia_travel
