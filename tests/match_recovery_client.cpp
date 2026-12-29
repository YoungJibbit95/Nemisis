// CPU driver for the interactive client. It accepts the same destination
// and 64-bit round pin as main.cpp and never contacts a non-loopback host.
#include "nemisis/net/FacilityMatch.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

using namespace std::chrono_literals;

int main(int argc, char** argv) try {
    using namespace nemisis;
    using namespace net;
    using Clock = std::chrono::steady_clock;
    std::string host;
    std::uint16_t port{};
    std::uint64_t round{};
    if (const auto code = runMatchCommandLine(argc, argv, false, host, port, &round)) return *code;
    if (host != "127.0.0.1" || !port) return 2;
    FacilityMatchClient client(port);
    client.verifyServer(round);
    client.enableRematch();
    auto next = Clock::now();
    const auto deadline = next + 50s;
    std::optional<unsigned> seat;
    unsigned completed{}, lastTick{};
    std::uint64_t lastAck{};
    bool playing = false, recovering = false;
    while (Clock::now() < deadline) {
        player::PlayerInputCommand command{};
        command.move.x = (client.authoritative().tick / 50) % 2 ? .6F : -.6F;
        command.move.y = .3F;
        command.fireHeld = true;
        try {
            client.tick(command);
        } catch (const std::runtime_error& e) {
            std::cout << "END " << client.connectionStatus() << " " << e.what() << std::endl;
            return 3;
        }
        if (client.connectionStatus() == "reconnecting") {
            recovering = true;
        } else if (client.negotiatedWorld()) {
            const auto& f = client.authoritative();
            if (!seat) seat = client.slot();
            if (client.slot() != *seat) throw std::runtime_error("Seat changed");
            const auto& actor = f.players[*seat];
            if (recovering) {
                std::cout << "RECOVERED " << matchMapName(f.rules.map) << ' ' << *seat << ' '
                          << f.tick << ' ' << actor.acknowledged << std::endl;
                recovering = false;
            }
            if (f.phase == MatchPhase::Waiting) {
                if (f.tick == 0 && (actor.acknowledged || actor.score || f.teamScores[0] || f.teamScores[1]))
                    throw std::runtime_error("Stale actor in lobby");
                if (f.tick == 0) {
                    for (unsigned j = 0; j < f.rules.teamSize * 2; ++j)
                        if (j != *seat && novacore::math::length(actor.movement.position -
                                f.players[j].movement.position) < 1.F)
                            throw std::runtime_error("Overlapping spawn");
                }
                client.confirmMapReady();
            } else if (f.phase == MatchPhase::Playing) {
                if (f.tick < lastTick || actor.acknowledged < lastAck)
                    throw std::runtime_error("Stale snapshot");
                if (!playing || f.tick / 30 != lastTick / 30) {
                    std::cout << "ACTIVE " << matchMapName(f.rules.map) << ' ' << *seat << ' ' << f.tick << ' '
                              << actor.acknowledged << ' ' << actor.movement.position.x << ' '
                              << actor.movement.position.z << ' ' << actor.weapon.shotIndex << std::endl;
                }
                playing = true;
                lastTick = f.tick;
                lastAck = actor.acknowledged;
            } else if (client.rematchAvailable() && client.series() && playing) {
                std::cout << "RESULT " << matchMapName(f.rules.map) << ' ' << *seat << ' ' << f.tick << ' '
                          << f.teamScores[0] << ' ' << f.teamScores[1] << std::endl;
                if (++completed == 2) return 0;
                client.setNextRoundReady(true);
                lastTick = lastAck = 0;
                playing = false;
            }
        }
        next += 16666666ns;
        std::this_thread::sleep_until(next);
    }
    throw std::runtime_error("No completion");
} catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
