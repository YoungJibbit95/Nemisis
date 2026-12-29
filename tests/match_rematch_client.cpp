// Loopback-only player for hosted_rematch.py. Use the same CLI, map barrier,
// simulation, prediction and result decisions as the graphical client.
#include "nemisis/net/FacilityMatch.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
using namespace nemisis;
using namespace net;
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void verifyNewRound(const MatchFrame& frame, unsigned round, unsigned slot) {
    require(!frame.tick && frame.remaining == frame.rules.durationTicks && !frame.interrupted &&
            !frame.teamScores[0] && !frame.teamScores[1], "Score or timer survived the rematch");
    for (unsigned i = 0; i < 2; ++i) {
        const auto& p = frame.players[i];
        require(!p.acknowledged && !p.score && !p.hits && !p.respawn && !p.spawnTick &&
                p.health.health == p.health.maxHealth && !p.health.eliminated, "Dirty spawn");
    }
    const auto distance = novacore::math::length(frame.players[0].movement.position -
                                                frame.players[1].movement.position);
    require(distance > 1, "Overlapping spawn");
    std::cout << "RESET round=" << round << " slot=" << slot << " timer=" << frame.remaining
              << " score=0:0 ack=0 gap=" << distance << std::endl;
}

void play(novacore::net::DatagramEndpoint server) {
    auto connect = [&] {
        auto client = std::make_unique<FacilityMatchClient>(server);
        client->enableRematch();
        return client;
    };
    auto client = connect();
    const auto deadline = Clock::now() + 42s;
    auto next = Clock::now();
    Clock::time_point resultTime{};
    unsigned round = 1, slot = 2, stage = 0;
    bool rejoined = false, started = false, reset = false;
    std::array<std::uint32_t, 2> finalScore{};
    while (Clock::now() < deadline) {
        const auto& before = client->authoritative();
        player::PlayerInputCommand command{};
        if (before.phase == MatchPhase::Playing && !slot && round < 3) {
            command.adsHeld = true;
            command.fireHeld = before.tick > 45 && !before.players[1].health.eliminated;
            command.reloadPressed = !client->predicted().weapon.ammoInMagazine;
        }
        client->tick(command);
        const auto& frame = client->authoritative();
        if (client->negotiatedWorld()) {
            if (slot == 2) slot = client->slot();
            require(slot == client->slot() && frame.rules.mode == MatchMode::Duel &&
                    frame.rules.map == MatchMap::OuterFacility, "Changed team or rules");
        }
        const auto count = client->population();
        if (frame.phase == MatchPhase::Waiting && client->negotiatedWorld()) {
            if (resultTime != Clock::time_point{}) {
                require(!rejoined && !client->rematchAvailable() && !client->rematchReady(), "Stale decision");
                ++round;
                verifyNewRound(frame, round, slot);
                resultTime = {};
                started = false;
                reset = true;
                stage = 0;
            }
            client->confirmMapReady();
        } else if (frame.phase == MatchPhase::Playing) {
            if (!started) {
                require(round == 1 || reset, "Skipped map barrier");
                std::cout << "PLAY round=" << round << " slot=" << slot << " tick=" << frame.tick << std::endl;
                started = true;
                reset = false;
            }
            if (round == 3 && count == MatchPopulation{1, 1, 1}) {
                std::cout << "REFILL slot=0 bots=1" << std::endl;
                return;
            }
        } else if (client->rematchAvailable()) {
            if (resultTime == Clock::time_point{}) {
                require(started && frame.players[slot].acknowledged && frame.teamScores[0],
                        "Expected an acknowledged, scored round");
                resultTime = Clock::now();
                finalScore = frame.teamScores;
                std::cout << "RESULT round=" << round << " slot=" << slot << " tick=" << frame.tick
                          << " score=" << finalScore[0] << ':' << finalScore[1] << std::endl;
            }
            require(frame.teamScores == finalScore, "Result changed during vote");
            const auto elapsed = Clock::now() - resultTime;
            if (round == 1) {
                // Vote, withdraw and vote again while the other player keeps
                // the result open. Idempotent calls also exercise retransmits.
                // Keep the result longer than the eight second silence limit.
                client->setRematchReady(slot ? elapsed >= 8600ms :
                    (elapsed >= 600ms && elapsed < 3000ms) || elapsed >= 5500ms);
            } else if (slot == 1) {
                if (!rejoined && elapsed >= 1300ms) {
                    client.reset();
                    std::this_thread::sleep_for(2100ms);
                    client = connect();
                    rejoined = true;
                    next = Clock::now();
                } else if (rejoined && count == MatchPopulation{2, 0, 0} && elapsed >= 5100ms) {
                    std::cout << "REJOIN same result slot=1" << std::endl;
                    return;
                }
            } else if (count) {
                if (!stage && *count == MatchPopulation{1, 0, 1}) stage = 1;
                if (stage == 1 && *count == MatchPopulation{2, 0, 0}) stage = 2;
                if (stage == 2 && *count == MatchPopulation{1, 0, 1}) client->setRematchReady(true);
            }
        }
        next += 16667us;
        std::this_thread::sleep_until(next);
    }
    throw std::runtime_error("Rematch timeout");
}
}

int main(int argc, char** argv) try {
    std::string host;
    std::uint16_t port{};
    require(argc == 2 && std::string_view(argv[1]).starts_with("--join=127.0.0.1:") &&
            !runMatchCommandLine(argc, argv, false, host, port) && port, "Expected loopback --join");
    play(novacore::net::DatagramEndpoint::loopback(port));
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
