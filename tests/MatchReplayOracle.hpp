#pragma once

#include "../game/src/net/MatchSimulation.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "novacore/net/LocalDatagram.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <optional>
#include <thread>
#include <vector>

namespace nemisis::oracle {

// Use the network client, including its private pending list. The reference
// advances each decoded command once, never calling a second replay routine.
inline bool checkMatchReplay() {
    using namespace net;
    constexpr std::uint64_t token = 719;
    novacore::net::LocalDatagramSocket host;
    FacilityMatchClient client(host.port());
    unsigned submitted = 0;
    const auto fail = [&](const char* reason) {
        std::cerr << "Match replay: " << reason << " input=" << submitted << " server=" << client.authoritative().tick
                  << " ack=" << client.authoritative().players[0].acknowledged << '\n';
        return false;
    };

    // Wall time only bounds loopback delivery. Polling without input must
    // neither advance the gameplay clock nor allocate a command number.
    const auto poll = [&](auto ready) {
        using namespace std::chrono;
        const auto limit = steady_clock::now() + seconds(2);
        do {
            if (ready()) return true;
            client.tick(std::nullopt);
            if (ready()) return true;
            std::this_thread::sleep_for(milliseconds(1));
        } while (steady_clock::now() < limit);
        return false;
    };
    std::uint16_t peer = 0;
    if (!poll([&] {
        const auto request = host.receive();
        if (!request || !isMatchJoin(request->bytes)) return false;
        peer = request->sourcePort;
        return true;
    })) return fail("join");
    host.send(peer, encodeMatchChallenge(token));
    if (!poll([&] {
        const auto reply = host.receive();
        return reply && reply->sourcePort == peer && decodeMatchAccept(reply->bytes) == token;
    })) return fail("challenge");

    MatchFrame frame{};
    MatchArena arena(frame.rules.map);
    arena.spawn(frame.players[0], 0);
    arena.spawn(frame.players[1], 1);
    const auto& reference = frame.players[0];
    const auto rifleCapacity = reference.weapon.ammoInMagazine;
    const auto pistolCapacity = reference.holstered.ammoInMagazine;
    // At three metres, even the full hip cone lands inside the torso.
    frame.players[0].view.pitchDegrees = -10.0F;
    frame.players[1].movement.position.z = frame.players[0].movement.position.z + 3.0F;
    frame.phase = MatchPhase::Playing;
    const auto publish = [&](const MatchFrame& snapshot) {
        const auto bytes = encodeMatch(snapshot, 0, token);
        return poll([&] {
            if (client.authoritative().phase == snapshot.phase && client.authoritative().tick == snapshot.tick)
                return true;
            host.send(peer, bytes);
            return false;
        });
    };
    if (!publish(frame)) return fail("initial state");

    // Index zero is the host's missing-command sentinel. 3..14 will all
    // be outstanding together, beyond the eight-command resend capacity.
    std::array<MatchInput, 16> script{};
    for (unsigned i : {1U, 3U, 4U, 5U, 6U, 8U, 11U, 14U, 15U}) script[i].command.fireHeld = true;
    for (unsigned i : {2U, 6U, 15U}) script[i].command.reloadPressed = true;
    for (unsigned i : {3U, 4U, 7U, 9U, 10U, 14U}) script[i].command.adsHeld = true;
    // Command 10 deliberately sends both slot bits while already on primary.
    for (unsigned i : {4U, 8U, 10U, 11U, 14U}) script[i].command.switchWeaponSidearmPressed = true;
    for (unsigned i : {7U, 9U, 10U, 13U, 15U}) script[i].command.switchWeaponPrimaryPressed = true;
    script[7].command.jumpPressed = true;
    script[7].command.move = {1, 1};
    for (unsigned i = 1; i < script.size(); ++i) {
        script[i].command.tick = i;
        script[i].command.look.x = 0.125F; // reveals an omitted or duplicated step even during reload
    }

    // Compare the entire resend including the originally presented tick.
    // Only the newest command of each *new* submission advances the reference.
    const auto receive = [&](unsigned first, unsigned last, MatchInput* newest) {
        std::vector<MatchInput> expected{script[first]};
        const unsigned tail = std::min(7U, last - first);
        for (unsigned i = last + 1 - tail; i <= last; ++i) expected.push_back(script[i]);
        const auto bytes = encodeMatchCommands(0, token, expected);
        return poll([&] {
            const auto packet = host.receive();
            if (!packet || packet->sourcePort != peer || packet->bytes != bytes) return false;
            const auto decoded = decodeMatchCommands(packet->bytes);
            if (!decoded || decoded->inputs.size() != expected.size()) return false;
            if (newest) *newest = decoded->inputs.back();
            return true;
        });
    };
    const auto advance = [&](MatchInput input) {
        std::array<MatchInput, 2> seats{};
        seats[0] = input;
        return advanceMatch(arena, frame, seats);
    };
    const auto submit = [&](unsigned i, unsigned first) {
        submitted = i;
        const auto observed = client.authoritative().tick;
        script[i].observedTick = observed ? observed - 1 : 0;
        auto raw = script[i].command;
        raw.tick += 1000; // the client's transport sequence has its own origin
        client.tick(raw, script[i].observedTick);
        MatchInput decoded{};
        if (!receive(first, i, &decoded)) return false;
        const auto events = advance(decoded);
        const bool shot = i == 1 || i == 3 || i == 4;
        return frame.players[0].acknowledged == i && events.fired[0] == shot &&
               events.hits[0] == static_cast<unsigned>(shot);
    };
    if (!submit(1, 1) || !submit(2, 1)) return fail("first shot and reload");

    // Use real empty server ticks to approach the final reload boundary.
    // A single extra host tick changes command 3 from blocked to legal.
    constexpr float dt = 1.0F / 60.0F;
    const auto& rifle = frame.players[0].weapon;
    for (unsigned n = 0; n < 240 && rifle.reloadTimeRemaining > 2 * dt; ++n)
        if (advance({}).fired[0]) return fail("idle fire");
    if (!rifle.reloading || rifle.reloadTimeRemaining <= dt || rifle.reloadTimeRemaining > 2 * dt ||
        !publish(frame)) return fail("pre-completion snapshot");
    const auto beforeGap = frame;
    if (advance({}).fired[0] || frame.players[0].acknowledged != 2) return fail("gap");
    std::vector<MatchFrame> cuts(15);
    cuts[2] = frame;
    for (unsigned i = 3; i <= 14; ++i) {
        if (!submit(i, 3)) return fail("pending burst");
        cuts[i] = frame;
    }
    if (client.predicted().holstered.shotIndex != 1 || reference.holstered.shotIndex != 2 ||
        reference.weapon.weaponId != "sidearm_01" || reference.weapon.shotIndex != 1 || !reference.weapon.reloading ||
        reference.weapon.ammoInMagazine + 1 != pistolCapacity || reference.holstered.ammoInMagazine + 1 != rifleCapacity ||
        cuts[10].players[0].weapon.weaponId != "ar_01" || reference.hits != 3 ||
        cuts[10].players[0].holstered.reloadTimeRemaining != cuts[8].players[0].weapon.reloadTimeRemaining)
        return fail("expected correction, primary priority and frozen holstered reload");

    const auto sameWeapon = [](const weapons::WeaponRuntimeState& a, const weapons::WeaponRuntimeState& b) {
        return a.weaponId == b.weaponId && a.ammoInMagazine == b.ammoInMagazine &&
               a.shotIndex == b.shotIndex && a.burstShotCount == b.burstShotCount &&
               a.fireCooldownRemaining == b.fireCooldownRemaining && a.adsAlpha == b.adsAlpha &&
               a.reloading == b.reloading && a.reloadTimeRemaining == b.reloadTimeRemaining &&
               a.reloadProgress == b.reloadProgress && a.timeSinceLastShotSeconds == b.timeSinceLastShotSeconds &&
               a.recoilPitchOffsetDegrees == b.recoilPitchOffsetDegrees &&
               a.recoilYawOffsetDegrees == b.recoilYawOffsetDegrees;
    };
    const auto agrees = [&](const MatchFrame& snapshot) {
        const auto& confirmed = snapshot.players[0];
        const auto& predicted = client.predicted();
        const auto& received = client.authoritative().players[0];
        return client.authoritative().tick == snapshot.tick && predicted.acknowledged == confirmed.acknowledged &&
               received.acknowledged == confirmed.acknowledged && sameWeapon(received.weapon, confirmed.weapon) &&
               sameWeapon(received.holstered, confirmed.holstered) &&
               predicted.hits == confirmed.hits && predicted.score == confirmed.score &&
               client.authoritative().players[1].health.health == snapshot.players[1].health.health &&
               sameWeapon(predicted.weapon, reference.weapon) && sameWeapon(predicted.holstered, reference.holstered) &&
               predicted.view.yawDegrees == reference.view.yawDegrees &&
               predicted.view.pitchDegrees == reference.view.pitchDegrees &&
               predicted.movement.mode == reference.movement.mode &&
               (predicted.movement.position - reference.movement.position).lengthSquared() == 0 &&
               (predicted.movement.velocity - reference.movement.velocity).lengthSquared() == 0;
    };
    for (unsigned ack : {2U, 3U, 4U, 6U, 7U, 10U, 13U, 14U}) {
        const auto& cut = cuts[ack];
        if (!publish(cut) || !agrees(cut)) return fail("reconciliation");
        if (ack < 14 && !receive(ack + 1, 14, nullptr)) return fail("resend after prefix removal");
        host.send(peer, encodeMatch(cut, 0, token));
        client.tick(std::nullopt);
        if (!agrees(cut)) return fail("duplicate snapshot");
        host.send(peer, encodeMatch(beforeGap, 0, token));
        client.tick(std::nullopt);
        if (!agrees(cut)) return fail("stale snapshot");
    }
    // The first fresh packet after ACK 14 contains exactly command 15.
    if (!submit(15, 15) || !reference.weapon.reloading || !reference.holstered.reloading || !agrees(cuts[14]))
        return fail("new reload and blocked trigger after full acknowledgement");
    if (!publish(frame) || !agrees(frame)) return fail("final command acknowledgement");

    // An interrupted round can finish on the same host tick. An unconfirmed
    // swap must not be replayed over that terminal snapshot.
    player::PlayerInputCommand swap{};
    swap.switchWeaponSidearmPressed = true;
    client.tick(swap);
    if (client.predicted().weapon.weaponId != "sidearm_01") return fail("pending terminal swap");
    frame.phase = MatchPhase::Finished;
    frame.interrupted = true;
    if (!publish(frame) || !agrees(frame)) return fail("terminal snapshot replayed a pending swap");
    return true;
}

} // namespace nemisis::oracle
