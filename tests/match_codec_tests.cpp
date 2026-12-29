#include "../game/src/net/FacilityMatchCodec.hpp"
#include "../game/src/net/MatchCommandQueue.hpp"
#include "../game/src/net/MatchLobby.hpp"
#include "../game/src/net/MatchRematch.hpp"
#include "../game/src/net/MatchSeries.hpp"
#include "../game/src/net/LobbyPresence.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <limits>

namespace {
bool checkLobby() {
    using namespace nemisis::net;
    using namespace std::chrono_literals;
    LobbyCountdown timer;
    auto offer = encodeRematch(RematchKind::Offer, {37, 89, 15});
    const auto decoded = decodeRematch(RematchKind::Offer, offer);
    if (!decoded || decoded->token != 37 || decoded->next != 89 || decoded->sequence != 15 ||
        decodeRematch(RematchKind::Choice, offer) ||
        decodeRematch(RematchKind::Offer, encodeRematch(RematchKind::Offer, {37, 37, 2})) ||
        decodeRematch(RematchKind::Choice, encodeRematch(RematchKind::Choice, {37, 0, 3}))) return false;
    offer.pop_back();
    if (decodeRematch(RematchKind::Offer, offer)) return false;
    const auto advance = encodeRematch(RematchKind::Next, {37, 89, 3});
    if (!decodeRematch(RematchKind::Next, advance) || decodeRematch(RematchKind::Choice, advance) ||
        decodeRematch(RematchKind::Next, encodeRematch(RematchKind::Next, {37, 89, 2}))) return false;
    SeriesUpdate update{37, 9, {1, 2, {MatchMap::Nysa, MatchMode::TeamDeathmatch, 2, 11, 300}, 2, 2, 1, 1}};
    auto encoded = encodeSeries(update);
    const auto series = decodeSeries(encoded);
    if (encoded.size() != seriesSize || !series || series->token != 37 || series->sequence != 9 ||
        series->series.next.map != MatchMap::Nysa || series->series.next.durationTicks != 300 ||
        series->series.nextVotes != 1 || !series->series.roomForAll()) return false;
    encoded.pop_back();
    if (decodeSeries(encoded)) return false;
    update.series.replayVotes = 2;
    if (decodeSeries(encodeSeries(update))) return false;
    update.series.humans = 5;
    if (update.series.roomForAll()) return false;
    update.series.next.teamSize = 3;
    if (decodeSeries(encodeSeries(update))) return false;
    update.series.next.teamSize = 2;
    update.series.nextBots = 4;
    if (decodeSeries(encodeSeries(update))) return false;
    const std::chrono::steady_clock::time_point t{};
    if (timer.update(t, 5, 3, 0, 0).start || timer.update(t + 6s, 5, 3, 0, 0).start) return false;
    if (timer.update(t + 7s, 5, 3, 1, 1).secondsToFill != 5 ||
        timer.update(t + 11999ms, 5, 3, 1, 1).secondsToFill != 1) return false;
    // A second human negotiating map readiness cancels the elapsed countdown.
    if (timer.update(t + 12s, 5, 3, 2, 1).start ||
        timer.update(t + 20s, 5, 3, 2, 2).secondsToFill != 5 ||
        !timer.update(t + 25s, 5, 3, 2, 2).start) return false;
    if (timer.update(t + 26s, 0, 3, 2, 2).start || !timer.update(t + 26s, 0, 3, 3, 3).start) return false;
    for (const bool lore : {true, false}) {
        auto leave = encodeMatchLeave(99, lore);
        if (decodeMatchLeave(leave, lore) != 99 || decodeMatchLeave(leave, !lore) ||
            decodeMatchLeave(encodeMatchAccept(99, lore), lore) || decodeMatchAccept(leave, lore)) return false;
        leave.push_back(1);
        if (decodeMatchLeave(leave, lore)) return false;
        for (auto reason : {JoinDecline::Full, JoinDecline::Playing, JoinDecline::Finished}) {
            auto bytes = encodeJoinDecline(reason, 99, lore);
            if (decodeJoinDecline(bytes, 99, lore) != reason || decodeJoinDecline(bytes, 98, lore) ||
                decodeJoinDecline(bytes, 99, !lore) || decodeMatchChallenge(bytes, lore) ||
                bytes.size() > encodeMatchAccept(99, lore).size()) return false;
            bytes.push_back(1);
            if (decodeJoinDecline(bytes, 99, lore)) return false;
            bytes.resize(12);
            if (decodeJoinDecline(bytes, 99, lore)) return false;
        }
    }
    const MatchPopulation loading{2, 1, 2};
    auto packet = encodeRoster({37, 8, loading});
    const auto roster = decodeRoster(packet);
    if (packet.size() != rosterSize || !roster || roster->token != 37 || roster->sequence != 8 ||
        roster->count != loading || decodeRoster(encodeRoster({37, 9, {1, 2, 0}})) ||
        decodeRoster(encodeRoster({37, 9, {2, 2, maxMatchPlayers}}))) return false;
    packet.pop_back();
    return !decodeRoster(packet);
}

bool queueBoundaries() {
    using namespace nemisis;
    constexpr std::uint64_t token = 37;
    net::MatchCommandQueue queue;
    net::MatchInput first{}, second{}, outside{};
    first.command.tick = 1;
    first.command.move.x = 2.F;
    second.command.tick = 2;
    second.command.fireHeld = true;
    second.observedTick = 7;
    outside.command.tick = 121;
    const auto packet = net::decodeMatchCommands(net::encodeMatchCommands(0, token, {second, outside}));
    if (!packet) return false;
    queue.receive(0, packet->inputs);
    if (queue.takeNext(0).command.tick) return false;
    auto duplicate = second;
    duplicate.command.fireHeld = false;
    duplicate.observedTick = 9;
    const std::array repair{first, duplicate};
    queue.receive(0, repair);
    const auto one = queue.takeNext(0);
    queue.receive(1, repair);
    const auto two = queue.takeNext(1);
    queue.receive(2, repair);
    return one.command.tick == 1 && one.command.move.x == 1.F && two.command.tick == 2 &&
        two.command.fireHeld && two.observedTick == 7 && !queue.takeNext(0).command.tick &&
        !queue.takeNext(1).command.tick &&
        !queue.takeNext(120).command.tick;
}
} // namespace

int main() {
    if (!checkLobby()) { std::cerr << "Lobby countdown or session decline failed\n"; return 17; }
    if (!queueBoundaries()) { std::cerr << "Server command-window arbitration failed\n"; return 16; }

    using namespace nemisis::net;
    MatchFrame frame{};
    frame.rules.mode = MatchMode::TeamDeathmatch;
    frame.rules.teamSize = 6;
    frame.tick = 42;
    frame.phase = MatchPhase::Playing;
    frame.teamScores = {7, 5};
    for (unsigned i = 0; i < maxMatchPlayers; ++i) {
        auto &p = frame.players[i];
        p.weapon.weaponId = i % 2 ? "sidearm_01" : "ar_01";
        p.holstered.weaponId = i % 2 ? "ar_01" : "sidearm_01";
        p.weapon.ammoInMagazine = static_cast<std::uint16_t>(i + 1);
        p.holstered.ammoInMagazine = static_cast<std::uint16_t>(i + 2);
        p.movement.position.x = static_cast<float>(i);
        p.movement.velocity = {1.5F, -2.0F, 3.25F};
        p.movement.mode = nemisis::movement::MovementMode::Sliding;
        p.view.pitchDegrees = -13;
        p.weapon.shotIndex = 16000;
        p.acknowledged = i + 20;
    }
    const auto bytes = encodeMatch(frame, 3, 123);
    const auto decoded = decodeMatch(bytes);
    if (!decoded || bytes.size() > 1200 || bytes.front() != 7 || decoded->token != 123 ||
        decoded->frame.layoutFingerprint != 0 ||
        decoded->frame.teamScores != frame.teamScores)
        return 1;
    for (unsigned i = 0; i < maxMatchPlayers; ++i) {
        const auto &a = frame.players[i];
        const auto &b = decoded->frame.players[i];
        if (a.weapon.weaponId != b.weapon.weaponId || a.weapon.ammoInMagazine != b.weapon.ammoInMagazine ||
            a.holstered.ammoInMagazine != b.holstered.ammoInMagazine || a.acknowledged != b.acknowledged ||
            a.movement.position.x != b.movement.position.x ||
            a.movement.velocity.y != b.movement.velocity.y || a.movement.mode != b.movement.mode ||
            a.view.pitchDegrees != b.view.pitchDegrees || a.weapon.shotIndex != b.weapon.shotIndex)
            return 2;
    }
    // A client observing either hand must recover a reload even after missing
    // the start packet. A new snapshot is self-contained, including a cancel.
    for (unsigned actor : {0U, 1U}) {
        auto sample = frame;
        auto& weapon = sample.players[actor].weapon;
        for (int step = 0; step <= 104; ++step) {
            weapon.reloading = step <= 100 || step == 102 || step == 104;
            weapon.reloadProgress = step <= 100 ? step * .01F : step == 101 ? 1.F : weapon.reloading ? .59F : 0.F;
            const auto packet = encodeMatch(sample, 3, 123);
            const auto observed = decodeMatch(packet);
            if (!observed || packet.size() != bytes.size()) return 101;
            const auto& remote = observed->frame.players[actor].weapon;
            if (remote.weaponId != weapon.weaponId || remote.reloading != weapon.reloading ||
                std::abs(remote.reloadProgress - weapon.reloadProgress) > .00401F ||
                remote.ammoInMagazine != weapon.ammoInMagazine) return 102;
        }
        sample.players[actor].health.eliminated = true;
        sample.players[actor].health.health = 0.F;
        const auto dead = decodeMatch(encodeMatch(sample, 3, 123));
        if (!dead || dead->frame.players[actor].weapon.reloading) return 104;
    }
    for (bool loreVersion : {true, false}) {
        auto legacy = encodeMatchJoin(loreVersion);
        legacy[0] = loreVersion ? 6 : 5;
        if (isMatchJoin(legacy, loreVersion)) return 103;
    }
    // Last tick of a one-hour round exercises every counter's longest legal encoding.
    auto largest = frame;
    for (auto &p : largest.players) {
        p.hits = p.spawnTick = p.weapon.shotIndex = 216000;
        p.acknowledged = 216000;
    }
    const auto maximum = encodeMatch(largest, 0, 456);
    const auto worst = decodeMatch(maximum);
    if (!worst || maximum.size() > 1200 || worst->frame.players[11].hits != 216000 ||
        worst->frame.players[11].acknowledged != 216000)
        return 8;
    auto bad = bytes;
    bad[0] ^= 1;
    if (decodeMatch(bad))
        return 3;
    bad = bytes;
    bad.pop_back();
    if (decodeMatch(bad))
        return 4;
    frame.players[0].health.health = std::numeric_limits<float>::quiet_NaN();
    if (decodeMatch(encodeMatch(frame, 3, 123)))
        return 5;
    frame.players[0].health.health = frame.players[0].health.maxHealth;
    frame.players[3].weapon.reloadTimeRemaining = std::numeric_limits<float>::infinity();
    if (decodeMatch(encodeMatch(frame, 3, 123)))
        return 9;
    frame.players[3].weapon.reloadTimeRemaining = 0.0F;
    frame.phase = MatchPhase::Finished;
    frame.interrupted = true;
    const auto interrupted = decodeMatch(encodeMatch(frame, 3, 123));
    if (!interrupted || !interrupted->frame.interrupted)
        return 10;
    MatchInput input{};
    input.command.tick = 12;
    input.command.fireHeld = true;
    input.observedTick = 8;
    const auto command = decodeMatchCommands(encodeMatchCommands(3, 123, {input}));
    if (!command || command->token != 123 || command->inputs[0].observedTick != 8 ||
        !command->inputs[0].command.fireHeld)
        return 6;
    if (!isMatchJoin(encodeMatchJoin()) || decodeMatchChallenge(encodeMatchAccept(123)) ||
        decodeMatchAccept(encodeMatchAccept(123)) != 123)
        return 7;
    if (decodeMatchReady(encodeMatchReady(123)) != 123 ||
        decodeMatchAccept(encodeMatchReady(123)) || decodeMatchReady(encodeMatchReady(0)))
        return 11;
    auto lore = frame;
    lore.rules.map = MatchMap::Helion;
    lore.rules.mode = MatchMode::TeamDeathmatch;
    lore.rules.teamSize = 2;
    lore.layoutFingerprint = 0x0123456789ABCDEFULL;
    const auto loreBytes = encodeMatch(lore, 3, 123);
    const auto loreSnapshot = decodeMatch(loreBytes);
    if (!loreSnapshot || loreBytes.front() != 8 || loreSnapshot->slot != 3 ||
        loreSnapshot->frame.rules.map != lore.rules.map || loreSnapshot->frame.rules.mode != lore.rules.mode ||
        loreSnapshot->frame.rules.teamSize != lore.rules.teamSize ||
        loreSnapshot->frame.layoutFingerprint != lore.layoutFingerprint ||
        loreSnapshot->frame.teamScores != lore.teamScores)
        return 12;
    for (unsigned i = 0; i < 2 * lore.rules.teamSize; ++i) {
        const auto& player = loreSnapshot->frame.players[i];
        if (player.acknowledged != lore.players[i].acknowledged ||
            player.movement.position.x != lore.players[i].movement.position.x)
            return 13;
    }
    const auto loreReady = encodeMatchReady(123, lore.layoutFingerprint);
    lore.rules.teamSize = 6;
    const auto fullLore = encodeMatch(lore, 11, 123);
    const auto squad = decodeMatch(fullLore);
    if (fullLore.size() > 1200 || !squad || squad->frame.rules.teamSize != 6 || squad->slot != 11 ||
        squad->frame.layoutFingerprint != lore.layoutFingerprint) return 15;
    if (decodeMatchReady(loreReady, lore.layoutFingerprint) != 123 ||
        decodeMatchReady(loreReady, lore.layoutFingerprint ^ 1) ||
        decodeMatchReady(loreReady) || decodeMatchReady(encodeMatchReady(123), lore.layoutFingerprint))
        return 14;
    auto aurelia = lore;
    aurelia.rules.map = MatchMap::Aurelia;
    aurelia.rules.teamSize = 2;
    const auto cityBytes = encodeMatch(aurelia, 3, 123);
    const auto city = decodeMatch(cityBytes);
    if (!city || cityBytes[0] != 8 || city->frame.rules.map != MatchMap::Aurelia ||
        city->frame.layoutFingerprint != aurelia.layoutFingerprint || city->slot != 3 ||
        !encodeMatch(aurelia, 4, 123).empty())
        return 17;
    aurelia.layoutFingerprint = 0;
    if (!encodeMatch(aurelia, 0, 123).empty())
        return 18;
    aurelia.layoutFingerprint = 17;
    aurelia.rules.teamSize = 3;
    if (!encodeMatch(aurelia, 0, 123).empty())
        return 19;
    std::cout << "Match codec bytes: " << bytes.size() << '\n';
    return 0;
}
