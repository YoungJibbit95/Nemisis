#include "MatchSimulation.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "FacilityMatchCodec.hpp"
#include "MatchCommandQueue.hpp"
#include "LobbyPresence.hpp"
#include "PrivateMatch.hpp"
#include "nemisis/net/LocalServers.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <map>
#include <random>
#include <stdexcept>
#include <thread>

namespace nemisis::net {
void printMatchResult(const MatchFrame& frame) {
    std::cout << "MATCH_RESULT " << frame.tick << ' ' << frame.remaining;
    const auto players = std::span(frame.players).first(2 * frame.rules.teamSize);
    for (const auto& p : players)
        std::cout << ' ' << p.score << ' ' << p.health.health << ' ' << p.weapon.ammoInMagazine
            << ' ' << p.hits << ' ' << p.acknowledged << ' ' << p.movement.position.x
            << ' ' << p.movement.position.y << ' ' << p.movement.position.z;
    for (const auto& p : players)
        std::cout << ' ' << p.weapon.weaponId << ' ' << p.holstered.ammoInMagazine;
    std::cout << std::endl;
}

namespace {
using Clock = std::chrono::steady_clock;
using Endpoint = novacore::net::DatagramEndpoint;
using Socket = novacore::net::DatagramSocket;
using namespace std::chrono_literals;
constexpr auto stepTime = std::chrono::nanoseconds(1'000'000'000 / 60);

const char* modeName(MatchMode mode) { return mode == MatchMode::Duel ? "duel" : "tdm"; }

struct Challenge {
    Endpoint endpoint{};
    std::uint64_t token = 0;
    Clock::time_point expires{};
};

struct Peer {
    Endpoint endpoint{};
    std::uint64_t token = 0;
    Clock::time_point lastSeen{};
    MatchCommandQueue inputs;
    unsigned firstAckSamples = 0;
    unsigned shotsFired = 0;
    unsigned profileShots = 0, profileHits = 0;
    bool ready = false;
};

struct RoundStats {
    std::array<unsigned, 1000> histogram{};
    std::uint64_t totalUs = 0, snapshotBytes = 0;
    unsigned ticks = 0, maxUs = 0, overBudget = 0, datagrams = 0;
    std::size_t maxDatagram = 0;

    void record(Clock::duration work) {
        const auto us = static_cast<unsigned>(std::chrono::duration_cast<std::chrono::microseconds>(work).count());
        ++ticks;
        totalUs += us;
        maxUs = std::max(maxUs, us);
        if (work > stepTime) ++overBudget;
        ++histogram[std::min<std::size_t>(us / 100, histogram.size() - 1)];
    }
    unsigned percentile(unsigned percent) const {
        unsigned cumulative = 0;
        for (unsigned i = 0; i < histogram.size(); ++i) {
            cumulative += histogram[i];
            if (cumulative * 100 >= ticks * percent)
                return i == histogram.size() - 1 ? maxUs : (i + 1) * 100;
        }
        return maxUs;
    }
    void print() const {
        std::cout << "MATCH_STATS ticks=" << ticks << " avg_us=" << totalUs / std::max(1U, ticks)
            << " p50_us=" << percentile(50) << " p95_us=" << percentile(95) << " p99_us=" << percentile(99)
            << " max_us=" << maxUs << " over_budget=" << overBudget
            << " snapshot_bytes=" << snapshotBytes << " datagrams=" << datagrams
            << " max_datagram=" << maxDatagram << std::endl;
    }
};

class HostedRound {
public:
    HostedRound(Socket& socket, MatchArena& arena, const MatchRules& rules, bool diagnostic,
                unsigned bots, BotDifficulty difficulty, local::Advertisement& listing, const std::string& id)
        : socket_(socket), arena_(arena), peers_(rules.teamSize * 2), diagnostic_(diagnostic),
          humanCount_(rules.teamSize * 2 - bots), listing_(listing), id_(id) {
        arena_.clearRewindHistory();
        frame_.rules = rules;
        frame_.layoutFingerprint = arena_.layoutFingerprint();
        frame_.remaining = rules.durationTicks;
        arena_.startRoster(frame_);
        if (bots) bots_ = std::make_unique<MatchBots>(arena_, frame_, difficulty);
    }

    void run() {
        std::cout << "MATCH_ROUND " << matchMapName(frame_.rules.map) << ' ' << modeName(frame_.rules.mode)
            << ' ' << frame_.rules.teamSize << std::endl;
        auto next = Clock::now();
        unsigned pulses = 0, terminalTicks = 0;
        for (;;) {
            const auto start = Clock::now();
            for (unsigned budget = 0; budget < 128; ++budget) {
                const auto packet = socket_.receive();
                if (!packet) break;
                receive(packet->source, packet->bytes, start);
            }
            for (auto& peer : peers_) {
                if (!peer.token || start - peer.lastSeen < 8s) continue;
                if (frame_.phase == MatchPhase::Waiting) peer = {};
                else if (frame_.phase == MatchPhase::Playing) {
                    frame_.interrupted = true;
                    frame_.phase = MatchPhase::Finished;
                    std::cout << "MATCH_DISCONNECT slot=" << (&peer - peers_.data()) << std::endl;
                }
            }
            if (frame_.phase == MatchPhase::Waiting &&
                std::ranges::all_of(std::span(peers_).first(humanCount_), [](const Peer& peer) { return peer.token != 0 && peer.ready; })) {
                frame_.phase = MatchPhase::Playing;
                if (diagnostic_) std::cout << "MATCH_ROSTER team0=" << peers_.size() / 2 << " team1=" << peers_.size() / 2
                    << " ready=" << peers_.size() << std::endl;
            }

            if (!id_.empty() && (pulses % 30 == 0 || lastPhase_ != frame_.phase)) {
                lastPhase_ = frame_.phase;
                const auto& r = frame_.rules;
                const auto humans = std::ranges::count_if(peers_, [](const Peer& p) { return p.token != 0; });
                const auto state = frame_.phase == MatchPhase::Waiting ? "waiting" :
                    frame_.phase == MatchPhase::Playing ? "playing" : "finished";
                if (!listing_.update({id_, std::string(matchMapName(r.map)), modeName(r.mode), state,
                        socket_.port(), r.teamSize, r.scoreLimit, r.durationTicks / 60,
                        static_cast<unsigned>(peers_.size()) - humanCount_, static_cast<unsigned>(humans),
                        (frame_.remaining + 59) / 60})) return;
            }
            const bool simulated = frame_.phase == MatchPhase::Playing;
            if (simulated) simulate();
            const unsigned interval = frame_.phase == MatchPhase::Waiting ? 15U :
                frame_.phase == MatchPhase::Finished ? 4U : 2U;
            if (pulses % interval == 0 || (simulated && frame_.tick <= 4) ||
                (frame_.phase == MatchPhase::Finished && terminalTicks == 0)) broadcast(simulated);
            if (simulated) stats_.record(Clock::now() - start);
            if (frame_.phase == MatchPhase::Finished && ++terminalTicks == 40) break;
            ++pulses;
            next += stepTime;
            if (next < start - stepTime * 4) next = start;
            std::this_thread::sleep_until(next);
        }
        printMatchResult(frame_);
        if (diagnostic_) {
            for (unsigned slot = 0; slot < peers_.size(); ++slot)
                std::cout << "MATCH_COMBAT_SLOT slot=" << slot << " shots=" << peers_[slot].shotsFired
                          << " hits=" << frame_.players[slot].hits << '\n';
            for (unsigned slot = 0; slot < peers_.size(); ++slot)
                std::cout << "MATCH_WINDOW_COMBAT slot=" << slot << " shots=" << peers_[slot].profileShots
                          << " hits=" << peers_[slot].profileHits << '\n';
        }
        stats_.print();
    }

private:
    void receive(Endpoint source, const std::vector<std::uint8_t>& bytes, Clock::time_point now) {
        auto peer = std::ranges::find(peers_, source, &Peer::endpoint);
        if (peer == peers_.end()) {
            if (frame_.phase == MatchPhase::Waiting) handshake(source, bytes, now);
            return;
        }
        if (frame_.phase == MatchPhase::Waiting) {
            if (peer->token && decodeMatchLeave(bytes, frame_.layoutFingerprint != 0) == peer->token) {
                *peer = {};
                return;
            }
            if (decodeMatchReady(bytes, frame_.layoutFingerprint) == peer->token) {
                peer->lastSeen = now;
                peer->ready = true;
            } else if (decodeMatchAccept(bytes, frame_.layoutFingerprint != 0) == peer->token) peer->lastSeen = now;
            else if (isMatchJoin(bytes, frame_.layoutFingerprint != 0)) socket_.send(source, encodeMatchChallenge(peer->token, frame_.layoutFingerprint != 0));
            return;
        }
        if (frame_.phase != MatchPhase::Playing) return;
        const auto packet = decodeMatchCommands(bytes, frame_.layoutFingerprint != 0);
        const auto slot = static_cast<unsigned>(peer - peers_.begin());
        if (!packet || packet->slot != slot || packet->token != peer->token) return;
        peer->lastSeen = now;
        const auto ack = frame_.players[slot].acknowledged;
        peer->inputs.receive(ack, packet->inputs);
    }

    void handshake(Endpoint source, const std::vector<std::uint8_t>& bytes, Clock::time_point now) {
        auto challenge = std::ranges::find(challenges_, source, &Challenge::endpoint);
        if (isMatchJoin(bytes, frame_.layoutFingerprint != 0)) {
            if (challenge == challenges_.end() || challenge->expires <= now) {
                challenge = std::ranges::find_if(challenges_, [now](const Challenge& c) { return c.expires <= now; });
                if (challenge == challenges_.end()) return;
                const auto token = (std::uint64_t{entropy_()} << 32) | entropy_();
                *challenge = {source, token ? token : 1, now + 3s};
            }
            socket_.send(source, encodeMatchChallenge(challenge->token, frame_.layoutFingerprint != 0));
            return;
        }
        if (challenge == challenges_.end() || challenge->expires <= now ||
            decodeMatchAccept(bytes, frame_.layoutFingerprint != 0) != challenge->token) return;
        const auto vacant = std::ranges::find(peers_, std::uint64_t{0}, &Peer::token);
        if (vacant == peers_.end() || vacant - peers_.begin() >= humanCount_) return;
        vacant->endpoint = source;
        vacant->token = challenge->token;
        vacant->lastSeen = now;
        *challenge = {};
    }

    void simulate() {
        std::array<MatchInput, maxMatchPlayers> inputs{};
        for (unsigned i = 0; i < peers_.size(); ++i) {
            if (i < humanCount_) {
                inputs[i] = peers_[i].inputs.takeNext(frame_.players[i].acknowledged);
            } else {
                // Bots occupy the trailing seats and never acquire network tokens.
                auto command = bots_->botInput(i);
                sanitizeMatchCommand(command);
                command.tick = frame_.tick + 1;
                inputs[i] = {command, frame_.tick};
            }
        }
        const auto events = advanceMatch(arena_, frame_, std::span(inputs).first(peers_.size()));
        if (!diagnostic_) return;
        for (unsigned i = 0; i < peers_.size(); ++i) {
            const auto& actor = frame_.players[i];
            if (peers_.size() == 2 && events.respawned[i])
                std::cout << "MATCH_LIFE actor=" << i << " tick=" << frame_.tick << " dead=0\n";
            if (peers_.size() == 2 && events.scored[i])
                std::cout << "MATCH_LIFE actor=" << 1 - i << " tick=" << frame_.tick << " dead=1\n";
            if (actor.acknowledged == 1 && peers_[i].firstAckSamples < 8) {
                ++peers_[i].firstAckSamples;
                std::cout << "MATCH_AUTH slot=" << i << " ack=1 z=" << actor.movement.position.z << " server=" << frame_.tick << std::endl;
            }
            if (!events.fired[i]) continue;
            ++peers_[i].shotsFired;
            if (frame_.tick >= 120 && frame_.tick < 480) {
                ++peers_[i].profileShots;
                peers_[i].profileHits += events.hits[i];
            }
        }
    }

    void broadcast(bool measure) {
        std::uint16_t admitted = 0;
        if (frame_.phase == MatchPhase::Waiting) {
            static_assert(maxMatchPlayers <= 16);
            ++presenceSequence_;
            for (unsigned i = 0; i < peers_.size(); ++i)
                if (i >= humanCount_ || peers_[i].token) admitted |= static_cast<std::uint16_t>(1U << i);
        }
        for (unsigned i = 0; i < peers_.size(); ++i) {
            if (!peers_[i].token) continue;
            const auto bytes = encodeMatch(frame_, i, peers_[i].token);
            socket_.send(peers_[i].endpoint, bytes);
            if (admitted)
                socket_.send(peers_[i].endpoint, encodeLobbyPresence({peers_[i].token, presenceSequence_, admitted}));
            if (measure) {
                stats_.snapshotBytes += bytes.size();
                ++stats_.datagrams;
                stats_.maxDatagram = std::max(stats_.maxDatagram, bytes.size());
            }
        }
    }

    Socket& socket_;
    MatchArena& arena_;
    std::vector<Peer> peers_;
    MatchFrame frame_;
    std::array<Challenge, 64> challenges_{};
    std::random_device entropy_;
    std::uint64_t presenceSequence_ = 0;
    RoundStats stats_;
    bool diagnostic_;
    unsigned humanCount_;
    local::Advertisement& listing_;
    const std::string& id_;
    MatchPhase lastPhase_ = MatchPhase::Waiting;
    std::unique_ptr<MatchBots> bots_;
};
}

int runFacilityMatchServer(Endpoint bind, std::span<const MatchRules> rotation, bool singleRound, unsigned bots,
                           BotDifficulty difficulty) {
    const bool loopback = bind == Endpoint::loopback(bind.port);
    if (bots && !bind.address) throw std::invalid_argument("Bots require a specific IPv4 interface");
    if (rotation.empty()) throw std::invalid_argument("Empty match rotation");
    std::map<MatchMap, MatchArena> arenas;
    for (const auto& rules : rotation) {
        if (!validMatchRules(rules)) throw std::invalid_argument("Invalid match rules");
        if (bots >= 2 * rules.teamSize) throw std::invalid_argument("Reserve at least one human seat per round");
        const auto entry = arenas.try_emplace(rules.map, rules.map).first;
        if (!entry->second.supports(rules))
            throw std::invalid_argument("Unsupported mode or team size for " + std::string(matchMapName(rules.map)));
    }
    Socket socket(bind);
    std::string id;
    if (loopback && !singleRound) {
        std::random_device random;
        for (int i = 0; i < 32; ++i) id += "0123456789abcdef"[random() % 16];
    }
    local::Advertisement listing(id);
    std::cout << "MATCH_LISTEN " << socket.port() << std::endl;
    do {
        for (const auto& rules : rotation) {
            HostedRound(socket, arenas.at(rules.map), rules, singleRound, bots, difficulty, listing, id).run();
            if (singleRound || listing.stopped) return 0;
        }
    } while (true);
}

int runFacilityMatchProbe(Endpoint remote) {
    FacilityMatchClient client(remote);
    auto next = Clock::now();
    const auto deadline = next + 45s;
    bool tracedPrediction = false, tracedAck = false, wasEliminated = false, sawRespawn = false;
    std::uint16_t observedMembers = 0;
    while (Clock::now() < deadline) {
        player::PlayerInputCommand command{};
        if (!tracedPrediction) command.move.y = 1;
        const auto& previous = client.authoritative();
        if (previous.phase == MatchPhase::Playing && previous.rules.mode == MatchMode::TeamDeathmatch) {
            const auto route = (previous.tick / 20 + client.slot()) % 4;
            command.move.x = route < 2 ? 0.6F : -0.6F;
            command.move.y = route % 2 ? 0.4F : -0.4F;
            command.adsHeld = true;
            command.fireHeld = (previous.tick + client.slot()) % 12 < 8;
            command.reloadPressed = client.predicted().weapon.ammoInMagazine == 0;
        } else if (previous.phase == MatchPhase::Playing && client.slot() == 0) {
            command.adsHeld = true;
            const auto& frame = client.authoritative();
            command.switchWeaponSidearmPressed = frame.players[0].score >= 1;
            command.fireHeld = !frame.players[1].health.eliminated;
            command.reloadPressed = client.predicted().weapon.ammoInMagazine == 0;
        }
        // Hold additional inputs until the first acknowledgement is applied.
        client.tick(tracedPrediction && !tracedAck ? std::nullopt : std::optional{command});
        const auto& frame = client.authoritative();
        if (frame.phase == MatchPhase::Waiting) {
            const auto admitted = client.lobbyMembers();
            if (admitted != observedMembers) {
                observedMembers = admitted;
                std::cout << "MATCH_LOBBY slot=" << client.slot() << " members=" << admitted << std::endl;
            }
            client.confirmMapReady();
        }
        if (frame.phase != MatchPhase::Waiting && !tracedPrediction) {
            std::cout << "MATCH_RULES " << matchMapName(frame.rules.map) << ' ' << modeName(frame.rules.mode)
                << ' ' << frame.rules.teamSize << "\nMATCH_SLOT " << client.slot()
                << "\nMATCH_PREDICT slot=" << client.slot() << " input=1 z=" << client.predicted().movement.position.z << std::endl;
            tracedPrediction = true;
        }
        const auto& self = frame.players[client.slot()];
        // A probe can skip snapshots. Record the observed tick and the host's
        // spawn tick separately so both clients can identify the same life.
        const auto& target = frame.players[1];
        if (wasEliminated != target.health.eliminated) {
            wasEliminated = target.health.eliminated;
            if (frame.rules.mode == MatchMode::Duel) {
                std::cout << "MATCH_OBSERVED_LIFE actor=1 tick=" << frame.tick
                          << " spawn_tick=" << target.spawnTick << " dead=" << target.health.eliminated
                          << " hp=" << target.health.health << " score=" << frame.players[0].score
                          << " remaining=" << frame.remaining << '\n';
            }
            if (!wasEliminated && !sawRespawn) {
                sawRespawn = true;
                std::cout << "MATCH_RESPAWN slot=1" << std::endl;
            }
        }
        if (self.acknowledged && !tracedAck) {
            std::cout << "MATCH_RECONCILE slot=" << client.slot() << " ack=" << self.acknowledged << " z=" << self.movement.position.z << " server=" << frame.tick << std::endl;
            tracedAck = true;
        }
        if (frame.phase == MatchPhase::Finished) {
            printMatchResult(frame);
            return tracedPrediction && self.acknowledged ? 0 : 3;
        }
        next += stepTime;
        std::this_thread::sleep_until(next);
    }
    throw std::runtime_error("Scripted match did not complete");
}
}
