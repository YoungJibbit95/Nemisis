#pragma once

#include "../game/src/net/MatchCommandQueue.hpp"
#include "../game/src/net/MatchSimulation.hpp"
#include "../game/src/net/MatchWeaponPresentation.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace nemisis::presentation_tests {

inline void checkPrivateWeaponPresentation(net::FacilityMatchClient& session) {
    session.confirmMapReady();
    game::MatchMuzzleFlash flash;
    dev::GreyboxCollisionResult sweep{};
    for (unsigned i = 1; i <= 6; ++i) {
        const auto old = session.predicted();
        player::PlayerInputCommand command{};
        command.tick = i;
        command.fireHeld = i <= 3;
        command.switchWeaponSidearmPressed = i == 3 || i == 6;
        command.switchWeaponPrimaryPressed = i == 5;
        command.reloadPressed = i >= 4;
        session.tick(command, {}, &sweep);
        const auto& actor = session.predicted();
        const auto cues = game::presentMatchWeapon(flash, old.weapon, actor.weapon, command,
            {sweep.swept, actor.spawnTick == old.spawnTick, !actor.health.eliminated});
        if (!sweep.swept || session.authoritative().tick != i || cues.fired != (i == 1 || i == 3) ||
            cues.startedReload != (i == 4 || i == 5) || flash.has_value() != (i <= 4))
            throw std::runtime_error("private shot, cooldown, switch, reload or resume");
        if (i == 3) {
            if (flash->first != "sidearm_01" || flash->second != 1)
                throw std::runtime_error("both private weapons must present their own first shot");
            session.tick(std::nullopt, {}, &sweep);
            if (sweep.swept || session.authoritative().tick != i)
                throw std::runtime_error("polling must not transfer a stale presentation step");
        }
    }
}

inline void checkWeaponPresentationReplay() {
    using namespace net;
    constexpr float dt = 1.F / 60.F;
    constexpr std::uint64_t token = 59;
    MatchArena arena(MatchMap::DevRange);
    MatchFrame frame{};
    frame.phase = MatchPhase::Playing;
    frame.rules.map = MatchMap::DevRange;
    auto& owner = frame.players[0];
    arena.spawn(owner, 0);
    arena.spawn(frame.players[1], 1);
    // Keep this a weapon timeline test. No opponent can enter the shot cone.
    owner.movement.position = {0, 0, -7};
    owner.view = {};
    frame.players[1].movement.position = {4.5F, 0, 7};
    MatchCommandHistory client;
    MatchCommandQueue queue;
    client.reconcile(arena, owner, frame.phase);
    game::MatchMuzzleFlash flash;
    unsigned submitted = 0, presented = 0, reloads = 0;
    unsigned falseShots = 0, lostShots = 0, falseReloads = 0, lostReloads = 0;
    std::array<std::uint32_t, 3> correctedIndices{};
    std::uint32_t observed = 0;
    const auto check = [&](bool ok, const char* reason) {
        if (ok) return;
        std::cerr << "PLAY33 input=" << submitted << " tick=" << frame.tick
                  << " ack=" << owner.acknowledged << " predicted=" << client.predicted().weapon.shotIndex
                  << " confirmed=" << owner.weapon.shotIndex << '\n';
        throw std::runtime_error(reason);
    };
    const auto receive = [&] {
        const auto packet = decodeMatchCommands(encodeMatchCommands(0, token, client.resendBatch()));
        check(packet && packet->slot == 0 && packet->token == token, "presentation command codec");
        queue.receive(owner.acknowledged, packet->inputs);
        queue.receive(owner.acknowledged, packet->inputs);
    };
    const auto advance = [&](unsigned expected, bool shot = false) {
        std::array<MatchInput, 2> seats{};
        seats[0] = queue.takeNext(owner.acknowledged);
        check(seats[0].command.tick == expected, "host gap or repeated command");
        const auto oldAck = owner.acknowledged;
        const auto events = advanceMatch(arena, frame, seats);
        check(owner.acknowledged == (expected ? expected : oldAck) &&
              events.fired[0] == shot && !events.hits[0], "host fire or acknowledgement changed");
    };
    const auto nearReloadEnd = [&](unsigned steps) {
        const float limit = steps * dt;
        for (unsigned n = 0; n < 150 && owner.weapon.reloadTimeRemaining > limit; ++n) advance(0);
        check(owner.weapon.reloading && owner.weapon.reloadTimeRemaining <= limit &&
              owner.weapon.reloadTimeRemaining > limit - dt, "reload boundary not reached");
    };
    const auto reconcile = [&] {
        const auto snapshot = decodeMatch(encodeMatch(frame, 0, token));
        check(snapshot && snapshot->token == token && snapshot->frame.players[0].acknowledged == owner.acknowledged,
              "presentation snapshot codec");
        observed = snapshot->frame.tick;
        // An identical accepted snapshot can arrive on the next poll.
        for (int copy = 0; copy != 2; ++copy)
            client.reconcile(arena, snapshot->frame.players[0], snapshot->frame.phase);
    };

    const auto submit = [&](unsigned sequence, bool snapshot = false) {
        ++submitted;
        check(sequence == submitted, "unexpected local command number");
        const auto old = client.predicted();
        if (snapshot) reconcile();
        player::PlayerInputCommand command{};
        command.tick = 1000 + sequence;
        command.fireHeld = sequence == 1 || sequence == 3 || sequence == 5 || sequence == 11 ||
            sequence == 13 || sequence == 17 || sequence == 18 || sequence == 22;
        command.reloadPressed = sequence == 2 || sequence == 4 || sequence == 19 || sequence == 20;
        command.reloadHeld = sequence == 21;
        command.switchWeaponSidearmPressed = sequence == 18 || sequence == 20;
        command.switchWeaponPrimaryPressed = sequence == 19 || sequence == 21;
        dev::GreyboxCollisionResult sweep{};
        const auto shot = client.predict(arena, command, observed, &sweep);
        const auto& actor = client.predicted();
        const auto& weapon = actor.weapon;
        const auto cues = game::presentMatchWeapon(flash, old.weapon, weapon, command,
            {sweep.swept, actor.spawnTick == old.spawnTick, !actor.health.eliminated});
        const bool realShot = sequence == 1 || sequence == 5 || sequence == 11 ||
            sequence == 17 || sequence == 18 || sequence == 22;
        check(sweep.swept && shot.has_value() == realShot && cues.fired == realShot,
              "only the newly simulated command may produce a local fire cue");
        check(cues.startedReload == (sequence == 2 || sequence == 19 || sequence == 20),
              "reload correction, resume or switch misclassified");
        // Evaluate the previous presentation rule on exactly the same states.
        // A missing event and a duplicate cancel out in the total cue count.
        const auto& priorWeapon = old.weapon.weaponId == weapon.weaponId ? old.weapon : old.holstered;
        const bool counterShot = weapon.shotIndex > priorWeapon.shotIndex;
        const bool counterReload = !old.weapon.reloading && weapon.reloading;
        if (counterShot && !shot) ++falseShots;
        if (!counterShot && shot) ++lostShots;
        if (counterReload && !cues.startedReload) ++falseReloads;
        if (!counterReload && cues.startedReload) ++lostReloads;
        if (sequence >= 11 && sequence <= 13) correctedIndices[sequence - 11] = weapon.shotIndex;
        if (cues.fired) {
            ++presented;
            check(flash && flash->first == weapon.weaponId && flash->second == weapon.shotIndex &&
                  shot->seed == sequence && shot->shotIndex == weapon.shotIndex,
                  "muzzle did not arm on the fresh command");
        }
        if (cues.startedReload) ++reloads;
        if (sequence == 11) check(weapon.shotIndex == 3, "missing original third shot");
        if (sequence == 12) {
            check(old.weapon.shotIndex == 3 && weapon.shotIndex == 2 && !old.weapon.reloading &&
                  weapon.reloading && !flash, "correction must invalidate the old marker without reload audio");
        }
        if (sequence == 13) {
            // Previous GameAppMatch fired again here: the active counter
            // rises 2 -> 3 under a held trigger, inside the 50 ms plume.
            check(old.weapon.shotIndex == 2 && weapon.shotIndex == 3 && command.fireHeld &&
                  weapon.timeSinceLastShotSeconds > 0.F && weapon.timeSinceLastShotSeconds < .050F &&
                  !shot && !flash, "a replayed third shot relit the predicted muzzle");
        }
        if (sequence == 20) check(old.weapon.reloading && weapon.reloading && cues.startedReload,
                                  "two different weapons can start reloading on consecutive steps");
        if (sequence == 22) check(actor.spawnTick != old.spawnTick && old.weapon.shotIndex > 1 &&
                                  weapon.shotIndex == 1 && cues.fired, "first shot after a skipped life was lost");
    };

    submit(1);
    receive();
    advance(1, true);
    submit(2);
    receive();
    advance(2);
    nearReloadEnd(2);
    submit(3, true); // Predicted one tick too early.
    submit(4);
    advance(0);      // The server finishes reload on 3, allowing a new reload on 4.
    receive();
    advance(3, true);
    advance(4);
    for (unsigned i = 5; i <= 11; ++i) submit(i);
    submit(12, true); // ACK 4 removes the predicted third shot.
    nearReloadEnd(7);
    receive();
    advance(5);
    submit(13, true); // ACK 5 restores shot 3 on replay of 11. Command 13 is blocked.
    receive();
    for (unsigned i = 6; i <= 13; ++i) advance(i, i == 11);
    for (unsigned i = 14; i <= 21; ++i) {
        submit(i, i == 14);
        receive();
        advance(i, i == 17 || i == 18);
    }
    check(owner.weapon.reloading && owner.holstered.reloading && owner.weapon.shotIndex == 4 &&
          owner.holstered.shotIndex == 1, "host weapon history changed");

    // Skip the eliminated snapshots. advanceMatch supplies the real respawn,
    // including reset counters, without presenting the old life's last cue.
    owner.health.health = 0.F;
    owner.health.eliminated = true;
    owner.respawn = 1;
    advance(0);
    submit(22, true);
    receive();
    advance(22, true);
    check(presented == 6 && reloads == 3 && owner.weapon.shotIndex == 1 && owner.hits == 0,
          "unexpected presentation or authority totals");
    check(falseShots == 1 && lostShots == 1 && falseReloads == 1 && lostReloads == 1,
          "the sequence no longer reproduces both old counter errors for fire and reload");

    // At a full prediction window the last shot is still frozen at age
    // zero. The rejected command cannot inherit a reused sweep or cue.
    MatchCommandHistory saturated;
    Duelist initial{};
    arena.spawn(initial, 0);
    // Align a normal jump with the last open command without hard-coding
    // a gravity constant. The following two attempts reuse the same state.
    // Use the range spawn. The firing fixture at z=-7 faces the
    // display wall in mantle range and cannot guarantee a vertical jump.
    initial.view = {180.F, 0.F};
    arena.simulate(initial, {});
    auto jumper = initial;
    unsigned flight = 0;
    do {
        player::PlayerInputCommand jump{};
        jump.jumpPressed = flight == 0;
        arena.simulate(jumper, jump);
        if (flight == 0) check(jumper.movement.mode == movement::MovementMode::Airborne &&
                              jumper.movement.velocity.y > 0.F, "standing jump failed to take off");
        ++flight;
    } while (!jumper.movement.landedThisTick && flight < matchInputWindow);
    check(flight > 1 && flight < matchInputWindow, "a standing jump must land inside the input window");
    saturated.reconcile(arena, initial, frame.phase);
    for (unsigned i = 1; i < matchInputWindow; ++i) {
        player::PlayerInputCommand input{};
        input.jumpPressed = i == matchInputWindow - flight + 1;
        saturated.predict(arena, input, frame.tick);
    }
    player::PlayerInputCommand held{};
    held.fireHeld = true;
    dev::GreyboxCollisionResult sweep{};
    game::MatchMuzzleFlash lastFlash;
    const auto atCapacity = [&] {
        const auto old = saturated.predicted().weapon;
        const auto shot = saturated.predict(arena, held, frame.tick, &sweep);
        const auto cues = game::presentMatchWeapon(lastFlash, old, saturated.predicted().weapon, held,
            {sweep.swept, true, true});
        check(cues.fired == shot.has_value(), "capacity boundary disagrees with fresh trace");
        return cues.fired;
    };
    check(atCapacity() && sweep.swept && lastFlash && saturated.predicted().movement.landedThisTick,
          "last admitted command lost the shot or landing");
    for (unsigned blocked = 0; blocked < 2; ++blocked) {
        check(!atCapacity() && !sweep.swept && !lastFlash && saturated.predicted().movement.landedThisTick &&
              saturated.predicted().weapon.timeSinceLastShotSeconds == 0.F,
              "full history repeated a frozen shot, flash or movement step");
    }
    arena.simulate(initial, {});
    initial.acknowledged = 1;
    saturated.reconcile(arena, initial, frame.phase);
    check(!atCapacity() && sweep.swept && !saturated.predicted().movement.landedThisTick && !lastFlash,
          "first fresh step after ACK inherited a replayed landing or shot");

    frame.phase = MatchPhase::Finished;
    frame.interrupted = true;
    const auto prior = client.predicted().weapon;
    reconcile();
    const auto terminal = game::presentMatchWeapon(flash, prior, client.predicted().weapon, held, {});
    check(!terminal.fired && !terminal.startedReload && !flash && client.empty(),
          "a terminal snapshot cannot repeat a zero-age shot");
    std::cout << "PLAY33 shot_index=" << correctedIndices[0] << ',' << correctedIndices[1] << ','
              << correctedIndices[2] << " fresh=" << presented << " reloads=" << reloads
              << " old_extra_shots=" << falseShots << " old_missing_shots=" << lostShots
              << " old_extra_reloads=" << falseReloads << " old_missing_reloads=" << lostReloads << '\n';
}

} // namespace nemisis::presentation_tests
