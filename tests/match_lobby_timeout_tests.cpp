#include "nemisis/net/FacilityMatch.hpp"
#include "../game/src/net/FacilityMatchCodec.hpp"
#include "../game/src/net/LobbyPresence.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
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
    if (client.lobbyMembers()) throw std::runtime_error("Legacy host roster");
    host.send(peer, encodeLobbyPresence({token, 2, 1}));
    host.send(peer, encodeLobbyPresence({token, 1, 3}));
    host.send(peer, encodeLobbyPresence({token + 1, 3, 3}));
    host.send(peer, encodeMatch(frame, 0, token));
    waitFor([&] { return client.lobbyMembers() != 0; });
    if (client.lobbyMembers() != 1) throw std::runtime_error("Reordered or other-session lobby update");
    host.send(peer, encodeLobbyPresence({token, 3, 3}));
    waitFor([&] { return client.lobbyMembers() == 3; });
    frame.phase = MatchPhase::Playing;
    host.send(peer, encodeMatch(frame, 0, token));
    waitFor([&] { return client.authoritative().phase == MatchPhase::Playing; });
    if (client.lobbyMembers()) throw std::runtime_error("Lobby stayed active during play");
}
}

int main() {
    checkPresenceOrdering();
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
