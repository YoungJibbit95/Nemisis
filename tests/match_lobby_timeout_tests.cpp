#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/net/ServerStatus.hpp"
#include "../game/src/net/FacilityMatchCodec.hpp"
#include "../game/src/net/LobbyPresence.hpp"
#include "../game/src/net/MatchRematch.hpp"
#include "MatchReplayOracle.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
void checkAdmission(std::string_view expected) {
    using namespace nemisis::net;
    using namespace novacore::net;
    using namespace std::chrono_literals;
    DatagramSocket server(DatagramEndpoint::any(0));
    FacilityMatchClient client(server.port());
    client.verifyServer(0xffffffffffffffffULL);
    const auto end = std::chrono::steady_clock::now() + 2s;
    while (std::chrono::steady_clock::now() < end) {
        try {
            client.tick(std::nullopt);
        } catch (const std::runtime_error&) {
            if (client.connectionStatus() == expected && !client.negotiatedWorld() && !server.receive()) return;
            throw;
        }
        while (const auto q = server.receive()) {
            const auto id = decodeStatusQuery(q->bytes);
            if (!id) throw std::runtime_error("Admission sent a JOIN before verifying the round");
            const ServerStatus lobby{MatchMap::Nysa, MatchMode::TeamDeathmatch, 2, ServerPhase::Waiting,
                                     expected == "full" ? 2U : 0U, 2, 0};
            auto answer = encodeStatusReply(*id, lobby, expected == "changed" ? 1 : 0xffffffffffffffffULL);
            if (expected == "incompatible") answer[20] = 6;
            server.send(q->source, answer);
        }
        std::this_thread::sleep_for(2ms);
    }
    throw std::runtime_error("Preflight did not explain rejected admission");
}
void checkPreviousServer() {
    using namespace nemisis::net;
    using namespace novacore::net;
    using namespace std::chrono_literals;
    DatagramSocket host(DatagramEndpoint::any(0));
    FacilityMatchClient client(host.port());
    const auto deadline = std::chrono::steady_clock::now() + 4s;
    bool answered = false;
    while (std::chrono::steady_clock::now() < deadline) {
        try {
            client.tick(std::nullopt);
        } catch (const std::runtime_error&) {
            if (answered && client.connectionStatus() == "incompatible" && !client.negotiatedWorld()) return;
            throw;
        }
        while (const auto packet = host.receive()) {
            if (packet->bytes != previousMatchJoin(true)) continue;
            auto challenge = encodeMatchChallenge(42, true);
            challenge[0] = 6;
            answered = true;
            host.send(packet->source, challenge);
        }
        std::this_thread::sleep_for(3ms);
    }
    throw std::runtime_error("Previous server was not identified before timeout");
}
void checkPresenceOrdering() {
    using namespace nemisis::net;
    using namespace novacore::net;
    DatagramSocket host(DatagramEndpoint::any(0));
    FacilityMatchClient client(host.port());
    const auto waitFor = [&](auto condition) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        do {
            client.tick(std::nullopt);
            if (condition()) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        } while (std::chrono::steady_clock::now() < deadline);
        throw std::runtime_error("Loopback presence fixture timed out");
    };
    std::optional<Datagram> join;
    waitFor([&] { join = host.receive(); return join.has_value(); });
    if (client.lobbyMembers()) throw std::runtime_error("Unnegotiated roster");
    const auto peer = join->source;
    constexpr std::uint64_t token = 123;
    host.send(peer, encodeMatchChallenge(token));
    waitFor([&] {
        const auto response = host.receive();
        return response && decodeMatchAccept(response->bytes) == token;
    });
    MatchFrame frame;
    MatchArena arena(frame.rules.map);
    arena.spawn(frame.players[0], 0);
    arena.spawn(frame.players[1], 1);
    host.send(peer, encodeMatch(frame, 0, token));
    waitFor([&] { return client.negotiatedWorld() != nullptr; });
    if (client.lobbyMembers() || client.population()) throw std::runtime_error("Legacy host roster");
    host.send(peer, encodeRoster({token, 2, {1, 1, 1}}));
    host.send(peer, encodeRoster({token, 1, {1, 0, 0}}));
    host.send(peer, encodeRoster({token + 1, 3, {2, 1, 0}}));
    host.send(peer, encodeLobbyPresence({token, 2, 1}));
    host.send(peer, encodeLobbyPresence({token, 1, 3}));
    host.send(peer, encodeLobbyPresence({token + 1, 3, 3}));
    host.send(peer, encodeMatch(frame, 0, token));
    waitFor([&] { return client.lobbyMembers() != 0; });
    if (client.lobbyMembers() != 1) throw std::runtime_error("Reordered or other-session lobby update");
    if (client.population() != MatchPopulation{1, 1, 1}) throw std::runtime_error("Reordered or foreign roster");
    host.send(peer, encodeLobbyPresence({token, 3, 3}));
    waitFor([&] { return client.lobbyMembers() == 3; });
    frame.phase = MatchPhase::Playing;
    frame.tick = 120;
    host.send(peer, encodeRoster({token, 3, {2, 1, 0}}));
    host.send(peer, encodeMatch(frame, 0, token, true));
    waitFor([&] { return client.authoritative().tick == 120; });
    if (client.authoritative().phase != MatchPhase::Waiting || client.population() != MatchPopulation{2, 1, 0})
        throw std::runtime_error("Playing snapshot bypassed load gate");
    client.confirmMapReady();
    ++frame.tick;
    host.send(peer, encodeMatch(frame, 0, token));
    waitFor([&] { return client.authoritative().phase == MatchPhase::Playing; });
    if (client.lobbyMembers()) throw std::runtime_error("Lobby stayed active during play");
    client.enableRematch();
    frame.phase = MatchPhase::Finished;
    ++frame.tick;
    frame.teamScores[0] = 4;
    constexpr auto next = token + 7;
    host.send(peer, encodeRematch(RematchKind::Offer, {token + 1, next, 4}));
    host.send(peer, encodeMatch(frame, 0, token));
    waitFor([&] { return client.authoritative().phase == MatchPhase::Finished; });
    if (client.rematchAvailable() || client.population()) throw std::runtime_error("Stale result roster");
    host.send(peer, encodeRematch(RematchKind::Offer, {token, next, 4}));
    waitFor([&] { return client.rematchAvailable(); });
    client.confirmMapReady();
    if (client.rematchReady() || client.population()) throw std::runtime_error("Map ready counted as a vote");
    MatchFrame fresh;
    arena.startRoster(fresh);
    host.send(peer, encodeMatch(fresh, 0, next));
    host.send(peer, encodeRoster({token, 4, {2, 0, 0}}));
    waitFor([&] { return client.population() == MatchPopulation{2, 0, 0}; });
    if (client.authoritative().teamScores[0] != 4) throw std::runtime_error("Restart without consent");
    client.setRematchReady(true);
    host.send(peer, encodeMatch(fresh, 1, next));
    host.send(peer, encodeMatch(fresh, 0, token));
    host.send(peer, encodeRoster({token, 5, {2, 1, 0}}));
    waitFor([&] { return client.population() == MatchPopulation{2, 1, 0}; });
    if (!client.rematchReady() || client.slot() != 0) throw std::runtime_error("Wrong seat or stale reset");
    host.send(peer, encodeMatch(fresh, 0, next));
    waitFor([&] { return client.authoritative().phase == MatchPhase::Waiting; });
    host.send(peer, encodeMatch(frame, 0, token));
    host.send(peer, encodeMatch(fresh, 1, next));
    host.send(peer, encodeRoster({token, 10, {2, 2, 0}}));
    host.send(peer, encodeRoster({next, 1, {2, 0, 0}}));
    waitFor([&] { return client.population() == MatchPopulation{2, 0, 0}; });
    if (client.slot() != 0) throw std::runtime_error("Late snapshot replaced reserved rematch seat");
    if (client.authoritative().tick || client.rematchAvailable() || client.rematchReady())
        throw std::runtime_error("Late result restored previous round");
}
}

int main() {
    if (!nemisis::oracle::checkMatchReplay()) return 4;
    checkPresenceOrdering();
    checkPreviousServer();
    checkAdmission("incompatible");
    checkAdmission("changed");
    checkAdmission("full");
    using namespace std::chrono_literals;
    using Clock = std::chrono::steady_clock;
    const auto bind = novacore::net::DatagramEndpoint::any(0);
    novacore::net::DatagramSocket silent(bind), stalledPeer(bind), deferredPeer(bind);
    nemisis::net::FacilityMatchClient regular(silent.port()), stalled(stalledPeer.port()), deferred(deferredPeer.port());
    const auto start = Clock::now();
    stalled.tick(std::nullopt);
    while (stalledPeer.receive()) {}
    bool timedOut = false;
    while (Clock::now() - start < 12s) {
        try {
            regular.tick(std::nullopt);
        } catch (const std::runtime_error& error) {
            if (std::string_view(error.what()) != "Match server timed out" || Clock::now() - start < 10s)
                return 1;
            timedOut = true;
            break;
        }
        std::this_thread::sleep_for(20ms);
    }
    if (!timedOut) return 2;
    // Both connections get to send a JOIN after a cold synchronous start.
    // Their peers still need to complete the normal challenge and snapshot path.
    stalled.tick(std::nullopt);
    deferred.tick(std::nullopt);
    if (!stalledPeer.receive() || !deferredPeer.receive()) return 3;
    std::cout << "Silent active lobby timed out; deferred and stalled polls both resumed\n";
}
