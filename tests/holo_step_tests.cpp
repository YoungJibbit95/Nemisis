#include "nemisis/dev/HoloStepPresentation.hpp"
#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/net/RemoteMatchPlayback.hpp"
#include "../game/src/net/FacilityMatchCodec.hpp"
#include "novacore/render/Renderer.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace nemisis;
using Vec = novacore::math::Vec3;
using Kind = dev::GreyboxPrimitiveKind;
using State = movement::PlayerMovementState;
constexpr float tick = 1.F / 60.F;

void check(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

State falling() {
    State m;
    m.position = {0,2,0};
    m.velocity = {0,-3,7};
    m.mode = movement::MovementMode::Airborne;
    m.groundJumpAvailable = false;
    m.airborneTimeSeconds = .3F;
    return m;
}

net::MatchFrame observed(const State& m, unsigned time) {
    net::MatchFrame f;
    f.tick = time;
    f.phase = net::MatchPhase::Playing;
    f.players[1].movement = m;
    const auto decoded = net::decodeMatch(net::encodeMatch(f, 0, 7));
    check(decoded.has_value(), "observer snapshot");
    return decoded->frame;
}

void route(Kind surface) {
    dev::GreyboxWorld world;
    world.authored = true;
    if (surface == Kind::Ramp)
        world.primitives.push_back({"grade", Kind::Ramp, {}, {8,2,8}, {}, true, dev::GreyboxRampDirection::PositiveZ});
    else world.primitives.push_back({"deck", Kind::Floor, {0,-.5F,0}, {8,.5F,8}, {}, true});
    if (surface == Kind::Wall)
        world.primitives.push_back({"wall", Kind::Wall, {.92F,3,0}, {.1F,3,8}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    auto m = falling();
    auto reference = m;
    net::RemoteMatchPlayback playback;
    playback.advance(observed(m, 100), 0);
    Vec contact{};
    int lifts = 0, impacts = 0;
    bool onStep = false;
    for (unsigned i = 1; i <= 25; ++i) {
        player::PlayerInputCommand command;
        command.doubleJumpPressed = i == 1;
        reference = motor.simulate(reference, command, tick);
        movement::stepFacilityMotor(m, motor, world, physics, command, {0,0,1}, tick);
        check((reference.position - m.position).lengthSquared() == 0 &&
              (reference.velocity - m.velocity).lengthSquared() == 0, "pose probe cannot change jump physics");
        lifts += m.velocity.y == motor.tuning().doubleJumpImpulse;
        auto packet = observed(m, 100 + i);
        const auto& remote = packet.players[1].movement.tech;
        const auto own = dev::sampleHoloStep(m.tech, 0);
        const auto other = dev::sampleHoloStep(remote, 0);
        if (i >= 24) {
            check(!own && !other, "both displays expire");
            continue;
        }
        check(own && other && own->flying == (i < 4) && own->flying == other->flying &&
            (own->center - other->center).lengthSquared() == 0, "identical emitter or contact endpoint");
        if (i == 4) contact = own->center;
        if (i >= 4) check((other->center - contact).lengthSquared() == 0, "world lock as owner moves");
        if (i <= 4) {
            for (float alpha : {0.F,.25F,.5F,.75F}) {
                const auto a = dev::sampleHoloStep(m.tech, (alpha - 1.F) * tick);
                const auto b = dev::sampleHoloStep(remote, (alpha - 1.F) * tick);
                check(a && b && a->flying && b->flying && (a->center - b->center).lengthSquared() < .006F * .006F,
                    "continuous approach to the crossing");
            }
        }
        if (i == 6) {
            // Lose every in-flight datagram. The first accepted sample
            // already describes a two-tick-old contact at authority.
            playback.advance(packet, 2 * tick);
            const auto flight = dev::sampleHoloStep(remote, playback.stepOffsetSeconds(1));
            check(flight && flight->flying && flight->center.y > contact.y, "recover the missed flight before impact");
            for (int j = 0; j < 104; ++j) {
                playback.advance(packet, tick * .25F);
                const auto shown = dev::sampleHoloStep(remote, playback.stepOffsetSeconds(1));
                const bool now = shown && !shown->flying;
                impacts += now && !onStep;
                if (now) check((shown->center - contact).lengthSquared() == 0, "replayed anchor");
                onStep = now;
            }
            check(impacts == 1 && !onStep && playback.observedTick() == 106, "one impact and expiry on a held snapshot");
            auto next = packet;
            next.tick = 108;
            auto& thrown = next.players[1].movement.tech;
            movement::triggerDoubleJumpPlatform(thrown, {2,3,4});
            thrown.energyPlatformPreviousCenter = {2,3.2F,4};
            playback.advance(next, tick * 2);
            const auto fresh = dev::sampleHoloStep(thrown, playback.stepOffsetSeconds(1));
            check(fresh && fresh->flying && fresh->center.x == 2, "a held snapshot cannot age the next throw");
        }
        if (i == 9) {
            const auto normal = other->normal;
            check((normal - own->normal).lengthSquared() < .0001F, "support orientation survives pose encoding");
            check(surface == Kind::Ramp ? normal.z < -.2F : normal.y == 1.F, "slope follows support, not nearby wall");
            novacore::render::RenderFrameInfo image;
            dev::appendHoloStep(image, remote, 0);
            check(image.worldBoxes.empty() && image.worldLines.size() == 30 && image.lightImpulses.size() == 7,
                "one faceted rim and lit core");
            for (const auto& line : image.worldLines) {
                for (auto v : {line.start - contact, line.end - contact})
                    check(std::abs(v.x*normal.x + v.y*normal.y + v.z*normal.z) < .0001F, "every panel lies in the support plane");
            }
            std::cout << "surface=" << int(surface) << " contact=" << contact.x << "," << contact.y << "," << contact.z
                      << " slope_z=" << normal.z << " replay_impacts=" << impacts << '\n';
        }
        if (i == 18) {
            novacore::render::RenderFrameInfo pieces;
            dev::appendHoloStep(pieces, remote, 0);
            check(pieces.worldLines.size() == 24 && (pieces.worldLines[0].start - contact).lengthSquared() > .25F,
                  "separated shards move beyond the supporting rim");
        }
    }
    check(lifts == 1 && impacts == 1, "one deployment per successful launch");
}

void cancelled() {
    const movement::MovementSystem motor;
    for (bool roof : {false,true}) {
        auto m = falling();
        if (roof) m.velocity.y = 5;
        dev::GreyboxWorld world;
        world.authored = true;
        world.primitives.push_back({"stop", roof ? Kind::Wall : Kind::Floor,
            {0, roof ? 3.89F : 1.9F, 0}, {3,.05F,3}, {}, true});
        const auto physics = dev::buildGreyboxPhysicsWorld(world);
        player::PlayerInputCommand cmd;
        cmd.doubleJumpPressed = true;
        const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0,0,1}, tick);
        check((roof ? hit.ceilingHit : hit.grounded) && !dev::sampleHoloStep(m.tech, 0) &&
            !dev::sampleHoloStep(observed(m, 2).players[1].movement.tech, 0), "ceiling or early ground cancels both views");
    }
}

void packetBudget() {
    net::MatchFrame frame;
    frame.rules.mode = net::MatchMode::TeamDeathmatch;
    frame.rules.map = net::MatchMap::Helion;
    frame.rules.teamSize = 6;
    frame.layoutFingerprint = 17;
    frame.phase = net::MatchPhase::Playing;
    frame.tick = 216000;
    for (unsigned i = 0; i < net::maxMatchPlayers; ++i) {
        auto& p = frame.players[i];
        p.weapon.weaponId = i % 2 ? "ar_01" : "sidearm_01";
        p.holstered.weaponId = i % 2 ? "sidearm_01" : "ar_01";
        p.hits = p.spawnTick = p.weapon.shotIndex = p.acknowledged = frame.tick;
        p.movement = falling();
        p.movement.position.x = 2.123F * i;
        auto& cue = p.movement.tech;
        cue.energyPlatformCenter = p.movement.position + Vec{.21F,.2F,.34F};
        cue.energyPlatformPreviousCenter = cue.energyPlatformCenter + Vec{0,.4F,0};
        cue.energyPlatformSeconds = movement::kEnergyPlatformCueSeconds;
        cue.energyPlatformInFlight = i % 2;
    }
    for (unsigned slot = 0; slot < net::maxMatchPlayers; ++slot) {
        auto bytes = net::encodeMatch(frame, slot, 7);
        const auto decoded = net::decodeMatch(bytes);
        check(bytes.size() <= 1200 && decoded && decoded->slot == slot, "all twelve active in a single packet");
        for (const auto& p : decoded->frame.players)
            check(p.movement.tech.energyPlatformSeconds > 0 && p.acknowledged == frame.tick, "preserve all poses and counters");
        if (slot == 0) std::cout << "players=12 active=12 bytes=" << bytes.size() << '\n';
        bytes.resize(bytes.size() - 9);
        check(!net::decodeMatch(bytes), "reject a truncated cue");
    }
    auto& p = frame.players[1];
    p.health.eliminated = true;
    p.health.health = 0;
    const auto dead = net::decodeMatch(net::encodeMatch(frame, 0, 7));
    check(dead && !dev::sampleHoloStep(dead->frame.players[1].movement.tech, 0), "frozen timer on death is invisible");
    net::RemoteMatchPlayback playback;
    playback.advance(frame, 0);
    frame.tick += 2;
    p = {};
    p.spawnTick = frame.tick;
    playback.advance(frame, tick);
    check(playback.stepOffsetSeconds(1) >= 0 && !dev::sampleHoloStep(p.movement.tech, 0), "no interpolation across lives");
}
} // namespace

int main() try {
    for (auto surface : {Kind::Floor, Kind::Ramp, Kind::Wall}) route(surface);
    cancelled();
    packetBudget();
    return 0;
} catch (const std::exception& e) {
    std::cerr << "HoloStep: " << e.what() << '\n';
    return 1;
}
