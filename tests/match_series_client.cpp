// Two independent processes use the real join path, map barrier and input stream.
#include "nemisis/net/FacilityMatch.hpp"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <future>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <thread>

namespace {
using namespace nemisis;
using namespace net;
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

void check(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

void checkSpawn(const MatchFrame& frame) {
    check(!frame.tick && !frame.interrupted && !frame.teamScores[0] && !frame.teamScores[1] &&
          frame.remaining == frame.rules.durationTicks, "Previous game survived map barrier");
    for (unsigned i = 0; i < frame.rules.teamSize * 2; ++i) {
        const auto& p = frame.players[i];
        check(!p.acknowledged && !p.score && !p.hits && !p.respawn && !p.spawnTick &&
              p.health.health == p.health.maxHealth && !p.health.eliminated, "Dirty spawn");
        for (unsigned j = 0; j < i; ++j)
            check(novacore::math::length(p.movement.position - frame.players[j].movement.position) > 1,
                  "Overlapping spawn");
    }
}

void play(std::uint16_t port) {
    FacilityMatchClient client(port);
    client.verifyServer();
    client.enableRematch();
    auto next = Clock::now();
    const auto deadline = next + 48s;
    Clock::time_point result{};
    unsigned run = 0, slot = maxMatchPlayers;
    std::uint64_t aurelia{}, nysa{};
    bool waiting = false, moved = false, split = false;
    novacore::math::Vec3 spawn{};
    while (Clock::now() < deadline) {
        player::PlayerInputCommand command{};
        if (client.authoritative().phase == MatchPhase::Playing) {
            const auto& before = client.authoritative();
            if (run == 1) {
                if (before.tick < 20) command.move.y = .6F;
                const auto& target = before.players[1 - slot];
                const auto& self = client.predicted();
                const auto d = target.movement.position - self.movement.position;
                const auto yaw = std::atan2(d.x, d.z) * (180 / std::numbers::pi_v<float>);
                command.look.x = std::remainder(self.view.yawDegrees - yaw, 360.F) * .45F;
                command.look.y = (-1.6F - self.view.pitchDegrees) * .45F;
                command.adsHeld = true;
                command.fireHeld = !slot && before.tick > 38 && !target.health.eliminated;
            } else {
                command.move.x = before.tick % 120 < 60 ? 0.6F : -0.6F;
                command.fireHeld = true;
            }
        }
        client.tick(command);
        const auto& frame = client.authoritative();
        const auto series = client.series();
        if (client.negotiatedWorld() && frame.phase == MatchPhase::Waiting && !waiting) {
            waiting = true;
            moved = false;
            result = {};
            ++run;
            if (run == 1) slot = client.slot();
            check(client.slot() == slot && !client.rematchReady() && !client.nextRoundReady(), "Stale vote or slot");
            checkSpawn(frame);
            spawn = frame.players[slot].movement.position;
            const auto& rules = frame.rules;
            const bool first = run == 1 || run == 4;
            check(rules.map == (first ? MatchMap::Aurelia : MatchMap::Nysa) &&
                  rules.mode == (first ? MatchMode::Duel : MatchMode::TeamDeathmatch) &&
                  rules.teamSize == (first ? 1U : 2U) && rules.scoreLimit == (first ? 7U : 11U) &&
                  rules.durationTicks == (first ? 240U : 300U), "Wrong map, mode or limits");
            auto& fingerprint = first ? aurelia : nysa;
            if (!fingerprint) fingerprint = frame.layoutFingerprint;
            check(fingerprint && fingerprint == frame.layoutFingerprint && aurelia != nysa, "World identity mismatch");
            std::cout << "RESET run=" << run << " slot=" << slot << " map=" << matchMapName(rules.map)
                      << " world=" << fingerprint << " ticks=" << frame.remaining << " score=0:0" << std::endl;
        }
        if (waiting && series) {
            const bool first = run == 1 || run == 4;
            check(series->count == 2 && series->index == (first ? 1U : 2U) &&
                  series->next.map == (first ? MatchMap::Nysa : MatchMap::Aurelia) &&
                  series->next.scoreLimit == (first ? 11U : 7U) && series->nextBots == (first ? 2U : 0U),
                  "Incorrect next-round preview");
            client.confirmMapReady();
        }
        if (frame.phase == MatchPhase::Playing) {
            waiting = false;
            const auto& p = frame.players[slot];
            const auto count = client.population();
            if (!moved && p.acknowledged && count && novacore::math::length(p.movement.position - spawn) > .25F) {
                moved = true;
                check(count->humans == (run == 4 ? 1U : 2U) &&
                      count->bots == frame.rules.teamSize * 2 - count->humans, "Wrong party after switch");
                std::cout << "PLAY run=" << run << " slot=" << slot << " humans=" << count->humans
                          << " bots=" << count->bots << " ack=" << p.acknowledged << std::endl;
            }
            if (run == 4 && moved && frame.tick > 70) return;
        } else if (client.rematchAvailable() && series) {
            check(moved && !frame.interrupted && !frame.remaining, "Stopped before completing the game");
            if (result == Clock::time_point{}) {
                result = Clock::now();
                std::cout << "RESULT run=" << run << " blue=" << frame.teamScores[0] << " red=" << frame.teamScores[1]
                          << std::endl;
            }
            const auto elapsed = Clock::now() - result;
            if (run == 1) {
                if (!slot) client.setNextRoundReady(true);
                else if (elapsed < 1400ms) client.setRematchReady(true);
                else client.setNextRoundReady(true);
                if (!split && series->nextVotes == 1 && series->replayVotes == 1) {
                    split = true;
                    std::cout << "SPLIT held" << std::endl;
                }
            } else if (run == 2) {
                check(split, "Conflicting votes skipped the result screen");
                if (elapsed >= 1100ms) client.setRematchReady(true);
            } else if (run == 3) {
                if (slot) {
                    std::cout << "DROP without LEAVE" << std::endl;
                    std::_Exit(0);
                }
                client.setNextRoundReady(true);
            }
        }
        next += 16667us;
        std::this_thread::sleep_until(next);
    }
    throw std::runtime_error("Series timeout");
}

// Three simultaneous clients cannot transfer into a duel. Once slot zero
// leaves, slot two should keep its team on the new, fingerprinted map.
void smallerMap(std::uint16_t port) {
    std::array<std::unique_ptr<FacilityMatchClient>, 3> party;
    for (auto& p : party) {
        p = std::make_unique<FacilityMatchClient>(port);
        p->enableRematch();
    }
    bool reduced = false, loading = false;
    const auto deadline = Clock::now() + 24s;
    while (Clock::now() < deadline) {
        unsigned blocked = 0, transferred = 0;
        for (auto& p : party) {
            if (!p) continue;
            p->tick(player::PlayerInputCommand{});
            const auto& f = p->authoritative();
            if (!p->negotiatedWorld()) continue;
            if (f.rules.map == MatchMap::Aurelia) {
                check(reduced && f.layoutFingerprint && p->slot() < 2, "Invalid compacted seat");
                if (f.phase == MatchPhase::Waiting) {
                    checkSpawn(f);
                    ++transferred;
                    if (loading) p->confirmMapReady();
                } else if (loading && f.phase == MatchPhase::Playing && f.players[0].acknowledged &&
                           p->population() == MatchPopulation{1, 1, 1}) {
                    std::cout << "PASS smaller map, slot 2 -> 0, disconnect during load" << std::endl;
                    return;
                }
            } else if (f.phase == MatchPhase::Waiting) {
                p->confirmMapReady();
            } else if (const auto series = p->series(); p->rematchAvailable() && series) {
                p->setNextRoundReady(true);
                if (!series->roomForAll()) {
                    check(!p->nextRoundReady(), "Overbooked the duel");
                    ++blocked;
                } else check(reduced, "Party not accounted for");
            }
        }
        if (blocked == 3 && !reduced) {
            for (auto& p : party) if (p->slot() == 0) p.reset();
            reduced = true;
            // Both seats start their lease together. Real clients import
            // independently, so one synchronous import must not stall the other.
            std::atomic<unsigned> arrived{};
            std::array<std::future<void>, 2> imports;
            unsigned index = 0;
            for (auto& p : party) if (p) {
                imports.at(index++) = std::async(std::launch::async, [peer = p.get(), deadline, &arrived] {
                    const auto previous = peer->slot();
                    bool imported = false;
                    while (Clock::now() < deadline) {
                        peer->tick(player::PlayerInputCommand{});
                        if (peer->negotiatedWorld() && peer->authoritative().rules.map == MatchMap::Aurelia) {
                            check(peer->authoritative().phase == MatchPhase::Waiting, "Skipped map barrier");
                            check(peer->slot() == previous % 2, "Compacted seat changed teams");
                            // Keep polling a fast seat until the other has loaded.
                            if (!imported) {
                                ++arrived;
                                imported = true;
                            }
                            if (arrived == 2) return;
                        }
                        if (const auto plan = peer->series(); peer->rematchAvailable() && plan) {
                            peer->setNextRoundReady(true);
                            if (!plan->roomForAll()) check(!peer->nextRoundReady(), "Overbooked the duel");
                        }
                        std::this_thread::sleep_for(16ms);
                    }
                    throw std::runtime_error("Smaller map import timeout");
                });
            }
            for (auto& job : imports) job.get();
        }
        if (transferred == 2 && !loading) {
            for (auto& p : party) if (p && p->slot() == 1) p.reset();
            loading = true;
        }
        std::this_thread::sleep_for(16ms);
    }
    throw std::runtime_error("Smaller map timeout");
}
}

int main(int argc, char** argv) try {
    std::string host;
    std::uint16_t port{};
    const bool smaller = argc == 3 && std::string_view(argv[2]) == "--smaller-map";
    check((argc == 2 || smaller) && std::string_view(argv[1]).starts_with("--join=127.0.0.1:") &&
          !runMatchCommandLine(2, argv, false, host, port) && port, "Expected loopback --join");
    if (smaller) smallerMap(port);
    else play(port);
} catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
