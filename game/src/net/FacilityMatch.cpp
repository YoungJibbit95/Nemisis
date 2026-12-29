#include "MatchSimulation.hpp"
#include "MatchAudit.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "FacilityMatchCodec.hpp"
#include "MatchCommandQueue.hpp"
#include "MatchLobby.hpp"
#include "MatchRematch.hpp"
#include "MatchSeries.hpp"
#include "MatchSeat.hpp"
#include "LobbyPresence.hpp"
#include "PrivateMatch.hpp"
#include "nemisis/net/LocalServers.hpp"
#include "nemisis/net/ServerStatus.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <map>
#include <mutex>
#include <optional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <syncstream>
#include <thread>
#include <utility>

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
    SeatKeys keys{};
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
    bool leaving = false;
    bool supportsRematch = false;
    bool advance = false;
    std::uint64_t offeredToken = 0, choice = 0;
    SeatKeys keys{};
    std::uint64_t committedAttempt{};
    // The old credential is valid only for proving a fresh return path
    // for this attempt. It can never authorize input, votes or LEAVE.
    std::uint64_t awaitingReceipt{};
    struct {
        Endpoint endpoint{};
        std::uint64_t nonce{}, token{};
        Clock::time_point expires{};
    } recovery;
};

// Only the reservation crosses the round boundary. In particular no pending
// command, READY, acknowledgement, bot state or rewind sample can survive.
struct Reservation {
    unsigned slot;
    Endpoint endpoint;
    std::uint64_t token;
    SeatKeys keys;
};

// Keep seats (and therefore teams) across a replay. On a smaller map only
// move out-of-range seats, preferring vacancies of the same team.
void fitRoster(std::vector<Reservation>& seats, unsigned capacity) {
    std::array<bool, maxMatchPlayers> used{};
    for (const auto& seat : seats)
        if (seat.slot < capacity) used[seat.slot] = true;
    for (auto& seat : seats) {
        if (seat.slot < capacity) continue;
        unsigned slot = seat.slot % 2;
        while (slot < capacity && used[slot]) slot += 2;
        if (slot >= capacity) slot = static_cast<unsigned>(std::ranges::find(used, false) - used.begin());
        seat.slot = slot;
        used[slot] = true;
    }
}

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

// A local .live file is a discovery hint. Publish only the latest state
// without waiting for a slow filesystem on the UDP or simulation thread.
// One writer spans all rounds, so an old write cannot overtake a new one.
class HostListing {
    local::Advertisement file_;
    std::mutex mutex_;
    std::condition_variable_any wake_;
    std::optional<local::Listing> pending_;
    std::atomic_bool stopped_{false}, publishing_{false};
    std::jthread writer_; // Joined before the advertisement removes its files.
public:
    explicit HostListing(const std::string& id) : file_(id) {
        if (id.empty()) return;
        writer_ = std::jthread([this](std::stop_token stop) {
            std::unique_lock lock(mutex_);
            while (wake_.wait(lock, stop, [this] { return pending_.has_value(); })) {
                if (stop.stop_requested()) return;
                auto next = std::exchange(pending_, std::nullopt);
                lock.unlock();
                if (!file_.update(*next)) {
                    stopped_ = true;
                    return;
                }
                lock.lock();
                if (!pending_) publishing_ = false;
            }
        });
    }

    void publish(local::Listing state) {
        {
            std::lock_guard lock(mutex_);
            publishing_ = true;
            pending_ = std::move(state);
        }
        wake_.notify_one();
    }
    bool stopped() const { return stopped_.load(); }
    bool publishing() const { return publishing_.load(); }
};

// Queries can arrive while a map or roster change is being published.
// Carry them across ticks and round changes, always using the current
// round's nonce. A stalled disk must not stall discovery indefinitely.
struct StatusQueries {
    struct Query { Endpoint target; std::uint64_t id; bool wantsRound; };
    std::array<Query, 16> requests{};
    unsigned count = 0;
    Clock::time_point deadline{};

    void add(Endpoint source, std::uint64_t id, bool wantsRound, Clock::time_point now) {
        if (!count) deadline = now + 150ms;
        if (count < requests.size()) requests[count++] = {source, id, wantsRound};
    }

    void send(Socket& socket, const ServerStatus& status, std::uint64_t round) {
        for (const auto& q : std::span(requests).first(count))
            socket.send(q.target, encodeStatusReply(q.id, status, q.wantsRound ? round : 0));
        count = 0;
    }
};

class HostedRound {
public:
    HostedRound(Socket& socket, MatchArena& arena, const MatchRules& rules, bool diagnostic,
                unsigned bots, BotDifficulty difficulty, unsigned fillAfter, unsigned roundSeed,
                HostListing& listing, const std::string& id, MatchSeries schedule, bool crossing)
        : socket_(socket), arena_(arena), peers_(rules.teamSize * 2), diagnostic_(diagnostic),
          crossing_(crossing),
          humanSeats_(rules.teamSize * 2 - bots), difficulty_(difficulty), fillAfter_(fillAfter),
          listing_(listing), id_(id), series_(schedule), run_(roundSeed + 1) {
        arena_.clearRewindHistory();
        frame_.rules = rules;
        frame_.layoutFingerprint = arena_.layoutFingerprint();
        frame_.remaining = rules.durationTicks;
        arena_.startRoster(frame_);
        if (crossing_) audit::startCrossing(frame_);
        if (bots || fillAfter_ || series_.count)
            bots_ = std::make_unique<MatchBots>(arena_, frame_, difficulty, roundSeed);
    }

    [[nodiscard]] bool advanceRequested() const { return advance_; }

    std::vector<Reservation> run(std::span<const Reservation> reservations, StatusQueries& queries) {
        bool continuing = series_.count && !reservations.empty();
        for (const auto& seat : reservations) {
            auto& peer = peers_[seat.slot];
            peer.endpoint = seat.endpoint;
            peer.token = seat.token;
            peer.keys = seat.keys;
            peer.lastSeen = Clock::now();
            peer.supportsRematch = true;
        }
        std::cout << "MATCH_ROUND " << matchMapName(frame_.rules.map) << ' ' << modeName(frame_.rules.mode)
            << ' ' << frame_.rules.teamSize << std::endl;
        if (feedback_)
            std::osyncstream(std::cout) << "MATCH_ADMISSION 1 " << socket_.port() << ' ' << round_ << std::endl;
        if (series_.count && feedback_) {
            std::osyncstream line(std::cout);
            line << "MATCH_SERIES 1 " << socket_.port() << ' ' << run_ << ' ' << series_.index << ' ' << series_.count;
            const auto describe = [&](const MatchRules& r, unsigned bots) {
                line << ' ' << matchMapName(r.map) << ' ' << modeName(r.mode) << ' ' << r.teamSize
                    << ' ' << r.scoreLimit << ' ' << r.durationTicks / 60 << ' ' << bots;
            };
            describe(frame_.rules, static_cast<unsigned>(peers_.size()) - humanSeats_);
            describe(series_.next, series_.nextBots);
            line << std::endl;
        }
        auto next = Clock::now();
        std::ostringstream trace;
        unsigned pulses = 0, terminalTicks = 0;
        for (;;) {
            if (listing_.stopped()) return {};
            const auto start = Clock::now();
            // Report the roster after this tick's joins, departures and
            // countdown have settled. Status queries never reach handshake().
            for (unsigned budget = 0; budget < 128; ++budget) {
                const auto packet = socket_.receive();
                if (!packet) break;
                if (const auto id = decodeStatusQuery(packet->bytes)) {
                    queries.add(packet->source, *id, packet->bytes.size() == roundBytes, start);
                    continue;
                }
                receive(packet->source, packet->bytes, start);
            }
            unsigned humans = 0, ready = 0, replayVotes = 0, nextVotes = 0;
            bool lost = false, rematch = false;
            for (unsigned slot = 0; slot < peers_.size(); ++slot) {
                auto& peer = peers_[slot];
                if (!peer.token) continue;
                if (peer.leaving || start - peer.lastSeen >= 8s) {
                    if (frame_.phase == MatchPhase::Playing) {
                        lost = true;
                        // A cancelled load left no live actor for the returning bot.
                        if (!peer.ready) frame_.players[slot].respawn = 1;
                        std::cout << "MATCH_DISCONNECT slot=" << slot << std::endl;
                    }
                    peer = {}; // Drop queued input and the old endpoint before handing off the seat.
                    continue;
                }
                ++humans;
                if (frame_.phase != MatchPhase::Finished) ready += peer.ready;
                else if (peer.choice & 1U) {
                    if (peer.advance) ++nextVotes;
                    else ++replayVotes;
                }
                rematch |= peer.supportsRematch;
            }
            if (!humans) continuing = false;
            // A carried party may be smaller than the next map's initial
            // minimum. Keep its missing seats replaceable, honoring timed fill.
            if (lost && (!humans || (!continuing && !fillAfter_ && humans < humanSeats_))) {
                frame_.interrupted = true;
                frame_.phase = MatchPhase::Finished;
                ready = 0;
            }
            rematch = rematch && !diagnostic_ && frame_.phase == MatchPhase::Finished;
            if (rematch) ready = std::max(replayVotes, nextVotes);
            // A live guest can replace a fixed bot. Retain every consenting
            // human, including those in higher slots, above the usual minimum.
            const auto occupiedSeats = std::max(humanSeats_, humans);
            const auto minimum = continuing && !fillAfter_ ? humans : occupiedSeats;
            const auto decision = frame_.phase == MatchPhase::Waiting
                ? countdown_.update(start, fillAfter_, minimum, humans, ready) : LobbyDecision{};
            if (decision.start) {
                frame_.phase = MatchPhase::Playing;
                if (diagnostic_) std::cout << "MATCH_ROSTER team0=" << peers_.size() / 2 << " team1=" << peers_.size() / 2
                    << " ready=" << peers_.size() << std::endl;
            }

            if (pulses % 30 == 0 || lastPhase_ != frame_.phase || lastHumans_ != humans ||
                lastReady_ != ready || lastRematch_ != rematch ||
                series_.nextVotes != nextVotes || series_.replayVotes != replayVotes) {
                series_.humans = humans;
                series_.nextVotes = nextVotes;
                series_.replayVotes = replayVotes;
                lastRematch_ = rematch;
                lastPhase_ = frame_.phase;
                lastHumans_ = humans;
                lastReady_ = ready;
                const auto& r = frame_.rules;
                const auto state = frame_.phase == MatchPhase::Waiting ? "waiting" :
                    frame_.phase == MatchPhase::Playing ? "playing" : rematch ? "rematch" : "finished";
                activeBots_ = static_cast<unsigned>(peers_.size()) -
                    (frame_.phase == MatchPhase::Playing || (series_.count && rematch) ? humans : occupiedSeats);
                ++rosterSequence_;
                if (rematch && !resultRoster_) resultRoster_ = rosterSequence_;
                for (const auto& peer : peers_) {
                    if (!peer.token) continue;
                    socket_.send(peer.endpoint, encodeRoster({peer.token, rosterSequence_, {humans, ready, activeBots_}}));
                    if (series_.count)
                        socket_.send(peer.endpoint, encodeSeries({peer.token, rosterSequence_, series_}));
                }
                if (feedback_) {
                    const auto level = difficulty_ == BotDifficulty::Hard ? "hard" :
                        difficulty_ == BotDifficulty::Easy ? "easy" : "normal";
                    // Version 2 explicitly allows taking a bot seat during play.
                    std::osyncstream(std::cout) << "MATCH_STATUS 2 " << socket_.port() << ' ' << state << ' '
                        << matchMapName(r.map) << ' ' << modeName(r.mode) << ' ' << r.teamSize << ' '
                        << humans << ' ' << ready << ' ' << activeBots_ << ' ' << (frame_.remaining + 59) / 60
                        << ' ' << frame_.teamScores[0] << ' ' << frame_.teamScores[1] << ' '
                        << decision.secondsToFill << ' ' << level << ' ' << r.scoreLimit << ' '
                        << (rematch ? peers_.size() - humans :
                            frame_.phase == MatchPhase::Playing ? activeBots_ : 0U) << std::endl;
                }
                if (!id_.empty()) listing_.publish({id_, std::string(matchMapName(r.map)), modeName(r.mode), state,
                        socket_.port(), r.teamSize, r.scoreLimit, r.durationTicks / 60,
                        activeBots_, humans, (frame_.remaining + 59) / 60, ready,
                        frame_.teamScores[0], frame_.teamScores[1], round_});
            }
            if (queries.count && (!listing_.publishing() || start >= queries.deadline)) {
                const auto phase = frame_.phase == MatchPhase::Waiting ? ServerPhase::Waiting :
                    frame_.phase == MatchPhase::Playing ? ServerPhase::Playing :
                    rematch ? ServerPhase::Rematch : ServerPhase::Finished;
                const auto& r = frame_.rules;
                const ServerStatus status{r.map, r.mode, r.teamSize, phase, humans, activeBots_, ready};
                queries.send(socket_, status, round_);
            }
            const bool simulated = frame_.phase == MatchPhase::Playing;
            if (simulated) simulate();
            const unsigned interval = frame_.phase == MatchPhase::Waiting ? 15U :
                frame_.phase == MatchPhase::Finished ? 4U : 2U;
            if (pulses % interval == 0 || (simulated && frame_.tick <= 4) ||
                (frame_.phase == MatchPhase::Finished && terminalTicks == 0)) broadcast(simulated);
            if (simulated) stats_.record(Clock::now() - start);
            if (simulated && diagnostic_ && (audit::enabled() || crossing_)) audit::state(trace, frame_);
            if (frame_.phase == MatchPhase::Finished) {
                if (++terminalTicks == 1) reportResult();
                if (rematch && humans && (humans == replayVotes ||
                        (series_.count && humans == nextVotes && series_.roomForAll()))) {
                    advance_ = humans == nextVotes;
                    std::vector<Reservation> nextRound;
                    for (unsigned i = 0; i < peers_.size(); ++i)
                        if (const auto& p = peers_[i]; p.token)
                            nextRound.push_back({i, p.endpoint, p.offeredToken, p.keys});
                    return nextRound;
                }
                // Older clients and diagnostics still get repeated final
                // snapshots, then the original host rotation continues.
                if (!rematch && terminalTicks >= 40) {
                    audit::flush(trace);
                    return {};
                }
            }
            ++pulses;
            next += stepTime;
            if (next < start - stepTime * 4) next = start;
            std::this_thread::sleep_until(next);
        }
    }

private:
    void reportResult() const {
        printMatchResult(frame_);
        if (crossing_) std::cout << "MATCH_STALE_BATCHES " << staleBatches_ << '\n';
        if (series_.count && feedback_)
            std::osyncstream(std::cout) << "MATCH_SERIES_RESULT 1 " << socket_.port() << ' ' << run_ << ' '
                << series_.index << ' ' << frame_.teamScores[0] << ' ' << frame_.teamScores[1] << ' '
                << (frame_.interrupted ? 1 : 0) << std::endl;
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

    void acknowledge(Peer& peer, Clock::time_point now) {
        peer.lastSeen = now;
        if (!peer.awaitingReceipt) return;
        peer.awaitingReceipt = 0;
        peer.recovery = {};
        std::cout << "MATCH_RESUME slot=" << (&peer - peers_.data()) << " tick=" << frame_.tick << std::endl;
    }

    void seatMessage(Endpoint source, SeatMessage msg, Clock::time_point now) {
        auto peer = std::ranges::find_if(peers_, [&](const Peer& p) { return p.keys.id == msg.id; });
        const auto owner = std::ranges::find(peers_, source, &Peer::endpoint);
        if (msg.kind == SeatKind::Join) {
            if (owner != peers_.end() || peer != peers_.end() || msg.token || !msg.proof) return;
            if (msg.nonce != round_) {
                socket_.send(source, encodeSeat({SeatKind::Changed, msg.id, msg.nonce}));
                return;
            }
            auto c = std::ranges::find(challenges_, source, &Challenge::endpoint);
            if (c == challenges_.end() || c->expires <= now) {
                c = std::ranges::find_if(challenges_, [now](const Challenge& x) { return x.expires <= now; });
                if (c == challenges_.end()) return;
                *c = {source, seatRandom(), now + 3s, {msg.id, msg.proof, seatRandom()}};
            }
            if (c->keys.id == msg.id && c->keys.client == msg.proof)
                socket_.send(source, encodeSeat({SeatKind::Admit, msg.id, round_, c->token, c->keys.host}));
            return;
        }
        if (peer == peers_.end() || peer->leaving || now - peer->lastSeen >= 8s ||
            source.address != peer->endpoint.address || (owner != peers_.end() && owner != peer)) return;
        // Never move a healthy connection to another source port.
        if (owner != peer && now - peer->lastSeen < 500ms) return;
        if (msg.kind == SeatKind::Ping && owner == peer && msg.token == peer->token && !msg.proof) {
            if (peer->awaitingReceipt) acknowledge(*peer, now);
            socket_.send(source, encodeSeat({SeatKind::Pong, msg.id, msg.nonce, peer->token}));
            return;
        }
        auto& pending = peer->recovery;
        if (msg.kind == SeatKind::Probe && !msg.token && !msg.proof) {
            if (msg.nonce == peer->committedAttempt && (!peer->awaitingReceipt || owner == peer)) return;
            if (pending.expires <= now || pending.endpoint != source || pending.nonce != msg.nonce)
                pending = {source, msg.nonce, seatRandom(), now + 1200ms};
            socket_.send(source, encodeSeat({SeatKind::Challenge, msg.id, msg.nonce, pending.token, peer->keys.host}));
            return;
        }
        if (msg.kind != SeatKind::Confirm || msg.proof != peer->keys.client ||
            source != pending.endpoint || pending.expires <= now ||
            msg.nonce != pending.token) return;
        if (pending.nonce == peer->committedAttempt) {
            // A second port change before the first snapshot. The challenge
            // proves this new path only. Keep the snapshot token stable so
            // even an in-flight snapshot from the previous path is usable.
            if (!peer->awaitingReceipt || msg.token != peer->awaitingReceipt) return;
        } else {
            if (msg.token != peer->token) return;
            peer->awaitingReceipt = peer->token;
            peer->token = pending.token;
            peer->committedAttempt = pending.nonce;
            peer->inputs = {};
        }
        // Stop accepting the old port immediately. Neither probes nor
        // confirmations extend the reservation without a snapshot receipt.
        peer->endpoint = source;
        pending = {};
    }

    void receive(Endpoint source, const std::vector<std::uint8_t>& bytes, Clock::time_point now) {
        if (const auto msg = decodeSeat(bytes)) return seatMessage(source, *msg, now);
        auto peer = std::ranges::find(peers_, source, &Peer::endpoint);
        if (peer == peers_.end()) {
            if (bytes.size() == 13) handshake(source, bytes, now);
            return;
        }
        if (peer->leaving || now - peer->lastSeen >= 8s) return;
        const bool lore = frame_.layoutFingerprint != 0;
        if (decodeMatchLeave(bytes, lore) == peer->token) {
            peer->leaving = true;
            return;
        }
        if (!diagnostic_ && bytes.size() == rematchSize) {
            auto vote = decodeRematch(RematchKind::Choice, bytes);
            const bool advance = !vote && series_.count;
            if (advance) vote = decodeRematch(RematchKind::Next, bytes);
            if (!vote || vote->token != peer->token) return;
            if (!vote->next) {
                // Allow a late capability notice in the final snapshot grace
                // period. It cannot change a choice or prolong a reservation.
                peer->supportsRematch = true;
            } else if (frame_.phase == MatchPhase::Finished &&
                       vote->next == peer->offeredToken && vote->sequence >= peer->choice) {
                if (vote->sequence > peer->choice) {
                    peer->advance = advance;
                    peer->choice = vote->sequence;
                }
                peer->supportsRematch = true;
                acknowledge(*peer, now);
            }
            return;
        }
        if (frame_.phase == MatchPhase::Finished) return;
        const auto slot = static_cast<unsigned>(peer - peers_.begin());
        if (frame_.phase == MatchPhase::Waiting || !peer->ready) {
            if (decodeMatchReady(bytes, frame_.layoutFingerprint) == peer->token) {
                acknowledge(*peer, now);
                peer->ready = true;
                // advanceMatch reserves a clear team spawn before movement,
                // retries crowded spawns and gives this life a fresh rewind id.
                if (frame_.phase == MatchPhase::Playing) frame_.players[slot].respawn = 1;
            } else if (decodeMatchAccept(bytes, lore) == peer->token) acknowledge(*peer, now);
            else if (!peer->keys.id && isMatchJoin(bytes, lore))
                socket_.send(source, encodeMatchChallenge(peer->token, lore));
            return;
        }
        const auto packet = decodeMatchCommands(bytes, lore);
        if (!packet || packet->slot != slot || packet->token != peer->token) return;
        acknowledge(*peer, now);
        const auto ack = frame_.players[slot].acknowledged;
        if (crossing_ && frame_.phase == MatchPhase::Playing && packet->inputs.back().command.tick < ack)
            ++staleBatches_;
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
            if (!challenge->keys.id)
                socket_.send(source, encodeMatchChallenge(challenge->token, frame_.layoutFingerprint != 0));
            return;
        }
        if (challenge == challenges_.end() || challenge->expires <= now ||
            decodeMatchAccept(bytes, frame_.layoutFingerprint != 0) != challenge->token) return;
        if (challenge->keys.id && std::ranges::any_of(peers_, [&](const Peer& p) {
                return p.keys.id == challenge->keys.id;
            })) return;
        const auto vacant = std::ranges::find(peers_, std::uint64_t{0}, &Peer::token);
        const bool ended = frame_.phase == MatchPhase::Finished && !lastRematch_;
        if (ended || vacant == peers_.end() ||
            (frame_.phase == MatchPhase::Waiting &&
                std::ranges::count_if(peers_, [](const Peer& p) { return p.token != 0; }) >= humanSeats_)) {
            const auto reason = ended ? JoinDecline::Finished : JoinDecline::Full;
            socket_.send(source, encodeJoinDecline(reason, challenge->token, frame_.layoutFingerprint != 0));
            *challenge = {};
            return;
        }
        vacant->endpoint = source;
        vacant->token = challenge->token;
        vacant->keys = challenge->keys;
        vacant->lastSeen = now;
        vacant->supportsRematch = frame_.phase == MatchPhase::Finished;
        if (frame_.phase == MatchPhase::Playing) {
            // ACCEPT owns the seat, READY owns the new life. The parked
            // actor cannot shoot, be hit or auto-respawn during map loading.
            auto& actor = frame_.players[vacant - peers_.begin()];
            actor.health.health = 0;
            actor.health.eliminated = true;
            actor.respawn = 0;
            actor.acknowledged = 0;
            actor.score = actor.hits = 0;
        }
        *challenge = {};
    }

    void simulate() {
        std::array<MatchInput, maxMatchPlayers> inputs{};
        std::uint16_t humanSeats = 0;
        for (unsigned i = 0; i < peers_.size(); ++i) {
            if (peers_[i].token) {
                humanSeats |= 1U << i;
                inputs[i] = peers_[i].inputs.takeNext(frame_.players[i].acknowledged);
            }
        }
        if (bots_) bots_->fillInputs(std::span(inputs).first(peers_.size()), humanSeats);
        if (crossing_ && humanSeats == 1) audit::steerAcross(frame_, inputs[1].command);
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
            if (crossing_) std::cout << "MATCH_SHOT " << i << ' ' << inputs[i].command.tick << ' '
                                     << inputs[i].observedTick << ' ' << frame_.tick << '\n';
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
            unsigned bots = activeBots_;
            for (unsigned i = static_cast<unsigned>(peers_.size()); i-- > 0;) {
                if (!peers_[i].token && !bots) continue;
                if (!peers_[i].token) --bots;
                admitted |= static_cast<std::uint16_t>(1U << i);
            }
        }
        for (unsigned i = 0; i < peers_.size(); ++i) {
            if (!peers_[i].token) continue;
            if (lastRematch_ && frame_.phase == MatchPhase::Finished) {
                auto& p = peers_[i];
                while (!p.offeredToken || p.offeredToken == p.token)
                    p.offeredToken = (std::uint64_t{entropy_()} << 32) | entropy_();
                socket_.send(p.endpoint, encodeRematch(RematchKind::Offer, {p.token, p.offeredToken, resultRoster_}));
            }
            const auto bytes = encodeMatch(frame_, i, peers_[i].token, !peers_[i].ready);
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
    const std::uint64_t round_ = seatRandom();
    std::array<Challenge, 64> challenges_{};
    std::random_device entropy_;
    std::uint64_t presenceSequence_ = 0;
    std::uint64_t rosterSequence_ = 0;
    std::uint64_t resultRoster_ = 0;
    bool lastRematch_ = false;
    RoundStats stats_;
    bool diagnostic_;
    const bool crossing_;
    unsigned staleBatches_ = 0;
    const unsigned humanSeats_;
    const BotDifficulty difficulty_;
    const unsigned fillAfter_;
    const bool feedback_ = matchFeedbackRequested();
    LobbyCountdown countdown_;
    unsigned activeBots_ = 0, lastHumans_ = 0, lastReady_ = 0;
    HostListing& listing_;
    const std::string& id_;
    MatchSeries series_;
    const unsigned run_;
    bool advance_ = false;
    MatchPhase lastPhase_ = MatchPhase::Waiting;
    std::unique_ptr<MatchBots> bots_;
};
}

int runFacilityMatchServer(Endpoint bind, std::span<const MatchRules> rotation, bool singleRound, unsigned bots,
                           BotDifficulty difficulty, unsigned fillAfterSeconds, std::span<const unsigned> seriesBots) {
    const bool loopback = bind == Endpoint::loopback(bind.port);
    if (fillAfterSeconds && (fillAfterSeconds < 5 || fillAfterSeconds > 120))
        throw std::invalid_argument("Bot fill requires a delay of 5 to 120 seconds");
    const bool series = !seriesBots.empty();
    if (series && (singleRound || bots || seriesBots.size() != rotation.size() ||
                   rotation.size() < 2 || rotation.size() > 64))
        throw std::invalid_argument("Invalid match series");
    if ((bots || fillAfterSeconds || series) && !bind.address)
        throw std::invalid_argument("Bots require a specific IPv4 interface");
    if (rotation.empty()) throw std::invalid_argument("Empty match rotation");
    std::map<MatchMap, MatchArena> arenas;
    const auto botCount = [&](std::size_t i) { return series ? seriesBots[i] : bots; };
    for (std::size_t i = 0; i < rotation.size(); ++i) {
        const auto& rules = rotation[i];
        if (!validMatchRules(rules)) throw std::invalid_argument("Invalid match rules");
        if (botCount(i) >= 2 * rules.teamSize) throw std::invalid_argument("Reserve at least one human seat per round");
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
    HostListing listing(id);
    StatusQueries queries;
    std::cout << "MATCH_LISTEN " << socket.port() << std::endl;
    unsigned roundSeed = 0;
    std::vector<Reservation> seats;
    std::size_t index = 0;
    for (;;) {
        const auto next = (index + 1) % rotation.size();
        const auto& rules = rotation[index];
        MatchSeries schedule;
        if (series)
            schedule = {static_cast<unsigned>(index + 1), static_cast<unsigned>(rotation.size()),
                        rotation[next], botCount(next)};
        const bool crossing = singleRound && loopback && bots == 1 && audit::mode() == audit::Mode::Crossing &&
                              audit::crossingRules(rules);
        HostedRound round(socket, arenas.at(rules.map), rules, singleRound, botCount(index), difficulty,
                          fillAfterSeconds, roundSeed++, listing, id, schedule, crossing);
        seats = round.run(seats, queries);
        if (singleRound || listing.stopped()) return 0;
        if (seats.empty() || round.advanceRequested()) {
            index = next;
            fitRoster(seats, 2 * rotation[index].teamSize);
        }
    }
}

int runFacilityMatchProbe(Endpoint remote) {
    FacilityMatchClient client(remote);
    auto next = Clock::now();
    const auto deadline = next + 45s;
    bool tracedPrediction = false, tracedAck = false, wasEliminated = false, sawRespawn = false;
    std::uint16_t observedMembers = 0;
    std::uint32_t tracedTick = 0;
    std::ostringstream trace;
    bool coldStart = remote == Endpoint::loopback(remote.port) && audit::mode() == audit::Mode::ColdStart;
    const bool crossing = remote == Endpoint::loopback(remote.port) && audit::mode() == audit::Mode::Crossing;
    audit::CrossingTrace crossingTrace(crossing ? &trace : nullptr);
    while (Clock::now() < deadline) {
        player::PlayerInputCommand command{};
        if (!tracedPrediction) command.move.y = 1;
        const auto& previous = client.authoritative();
        if (crossing && audit::crossingRules(previous.rules)) {
            command = previous.phase == MatchPhase::Playing ? audit::crossingInput(client, trace)
                                                            : player::PlayerInputCommand{};
        } else if (audit::enabled() && previous.phase == MatchPhase::Playing &&
            previous.rules.map == MatchMap::Aurelia && previous.rules.teamSize <= 2) {
            command = audit::marketInput(client);
        } else if (previous.phase == MatchPhase::Playing && previous.rules.mode == MatchMode::TeamDeathmatch) {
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
        if (audit::enabled() && previous.rules.map == MatchMap::OuterFacility &&
            previous.rules.mode == MatchMode::Duel && previous.tick < 36)
            command.move.y = 1.F;
        // Hold additional inputs until the first acknowledgement is applied.
        client.tick(tracedPrediction && !tracedAck ? std::nullopt : std::optional{command});
        const auto& frame = client.authoritative();
        if ((audit::enabled() || crossing) && frame.tick > tracedTick) {
            audit::state(trace, frame, &client);
            tracedTick = frame.tick;
        }
        if (frame.phase == MatchPhase::Waiting) {
            if (coldStart && client.negotiatedWorld()) {
                coldStart = false;
                std::cout << "MATCH_COLD_START delay_ms=9000" << std::endl;
                std::this_thread::sleep_for(9s); // Expire the original unready seat.
                next = Clock::now();
            }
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
            audit::flush(trace);
            printMatchResult(frame);
            return tracedPrediction && self.acknowledged ? 0 : 3;
        }
        next += stepTime;
        std::this_thread::sleep_until(next);
    }
    throw std::runtime_error("Scripted match did not complete");
}
}
