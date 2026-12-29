#include "FacilityMatchCodec.hpp"
#include "MatchAudit.hpp"
#include "MatchCommandQueue.hpp"
#include "MatchLobby.hpp"
#include "MatchRematch.hpp"
#include "MatchSeries.hpp"
#include "MatchSeat.hpp"
#include "nemisis/net/ServerStatusClient.hpp"
#include "LobbyPresence.hpp"
#include "PrivateMatch.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "novacore/net/LocalDatagram.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <iostream>
#include <syncstream>
#include <stdexcept>
#include <vector>
namespace nemisis::net {
namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
using Command = player::PlayerInputCommand;

} // namespace
struct FacilityMatchClient::Impl {
    explicit Impl(novacore::net::DatagramEndpoint endpoint)
        : remote(endpoint), socket(novacore::net::DatagramEndpoint::any(0)) {}
    novacore::net::DatagramEndpoint remote;
    novacore::net::DatagramSocket socket;
    std::unique_ptr<MatchArena> arena;
    unsigned slot = 0;
    MatchFrame frame{};
    MatchCommandHistory history;
    std::uint64_t token = 0;
    std::optional<ServerStatusClient> check;
    std::uint64_t round = 0;
    SeatKeys keys{};
    std::uint64_t ping{}, attempt{};
    // One recovery may span several challenge lifetimes and source ports.
    // Only a validated snapshot decides which proposal the host accepted.
    std::vector<std::uint64_t> proposals;
    bool proposed(std::uint64_t candidate) const {
        return attempt && std::ranges::find(proposals, candidate) != proposals.end();
    }
    void finishRecovery(Clock::time_point now) {
        attempt = ping = 0;
        proposals.clear();
        lastPong = now;
    }
    Clock::time_point lastPong{}, sentPing{}, lastProbe{};
    bool received = false;
    bool ready = false;
    bool sentReady = false;
    bool lore = false;
    Clock::time_point lastSeen = Clock::now();
    Clock::time_point lastPoll{};
    Clock::time_point lastRetry{};
    bool checkedPreviousBuild = false;
    Clock::time_point challengeTime{};
    LobbyPresence presence{};
    Clock::time_point presenceTime{};
    RosterUpdate roster{};
    Clock::time_point rosterTime{};
    std::optional<MatchPopulation> reportedPopulation;
    bool rematches = false;
    RematchMessage offer{};
    SeriesUpdate schedule{};
    bool advance = false;
    std::uint64_t choice = 0;
    void choose(bool readyNow, bool next) {
        // Odd revisions consent. Switching options is a single newer vote,
        // never a transient withdrawal followed by an unordered second vote.
        choice += (choice & 1U) == readyNow ? 2 : 1;
        advance = readyNow && next;
        lastChoice = {};
    }
    Clock::time_point lastChoice{}, resultTime{};
    const bool feedback = matchFeedbackRequested();
    std::string_view lastStatus;
    void startRecovery() {
        attempt = seatRandom();
        ping = 0;
        proposals.clear();
        lastProbe = {};
        reportedPopulation.reset();
        report("reconnecting");
    }
    void receiveSeat(const SeatMessage& msg, Clock::time_point now) {
        if (!keys.id || msg.id != keys.id) return;
        if (!received && !token && msg.nonce == round) {
            if (msg.kind == SeatKind::Changed) {
                report("changed");
                throw std::runtime_error("Server round changed during admission");
            }
            if (msg.kind == SeatKind::Admit && msg.token && msg.proof) {
                token = msg.token;
                keys.host = msg.proof;
                challengeTime = lastRetry = now;
                report("handshake");
                socket.send(remote, encodeMatchAccept(token, lore));
            }
        } else if (msg.kind == SeatKind::Pong && ping && msg.nonce == ping && msg.token == token) {
            ping = 0;
            lastPong = now;
        } else if (msg.kind == SeatKind::Challenge && attempt && msg.nonce == attempt &&
                   msg.proof == keys.host && msg.token && msg.token != token) {
            if (!proposed(msg.token)) {
                // At most fifty probes in ten seconds at the 200 ms cadence.
                if (proposals.size() >= 64) return;
                proposals.push_back(msg.token);
            }
            // Echo the fresh host challenge together with the original
            // credential. The server may already have committed our vote.
            const auto prove = [&](std::uint64_t current) {
                socket.send(remote, encodeSeat({SeatKind::Confirm, keys.id, msg.token, current, keys.client}));
            };
            prove(token);
            if (choice && offer.next) prove(offer.next);
        }
    }
    bool recover(Clock::time_point now) {
        if (!keys.host) return false;
        if (!attempt && ((received && (now - lastSeen >= 1200ms || now - lastPong >= 1600ms ||
                                       history.stalled())) ||
                         (!received && now - challengeTime >= 2800ms))) startRecovery();
        if (attempt) {
            if (now - lastSeen >= 10s) {
                report("lost");
                throw std::runtime_error("Could not resume the reserved match seat");
            }
            if (now - lastProbe >= 200ms) {
                socket.send(remote, encodeSeat({SeatKind::Probe, keys.id, attempt}));
                lastProbe = now;
            }
            // Until the host confirms by snapshot, do not replay old inputs,
            // clear a reservation, or turn a retry into a second JOIN.
            return true;
        }
        if (received && now - sentPing >= 400ms) {
            if (!ping) ping = seatRandom();
            socket.send(remote, encodeSeat({SeatKind::Ping, keys.id, ping, token}));
            sentPing = now;
        }
        return false;
    }
    void preflight(Clock::time_point now) {
        check->poll(std::span(&remote, 1), now, false);
        const auto* answer = check->find(remote);
        if (!answer) return;
        if (answer->incompatible) {
            report("incompatible");
            throw std::runtime_error("Server does not support this game version");
        }
        if (answer->timedOut) {
            report("timeout");
            throw std::runtime_error("No server status reply");
        }
        if (!answer->status) return;
        if (round && round != answer->round) {
            report("changed");
            throw std::runtime_error("The selected round is no longer available");
        }
        if (!answer->status->freeSeats()) {
            report(answer->status->phase == ServerPhase::Finished ? "expired" : "full");
            throw std::runtime_error("The selected round has no free seat");
        }
        round = answer->round;
        lore = matchUsesLayoutFingerprint(answer->status->map);
        keys = {seatRandom(), seatRandom(), 0};
        check.reset();
    }
    void report(std::string_view status) {
        if (status == lastStatus) return;
        lastStatus = status;
        if (feedback) reportMatchJoin(remote, status);
    }
};
FacilityMatchClient::FacilityMatchClient(std::uint16_t port)
    : FacilityMatchClient(*novacore::net::DatagramEndpoint::parse("127.0.0.1", port)) {}
FacilityMatchClient::FacilityMatchClient(novacore::net::DatagramEndpoint remote)
    : impl_(std::make_unique<Impl>(remote)) {}
FacilityMatchClient::FacilityMatchClient(const MatchRules& localRules)
    : local_(std::make_unique<PrivateMatch>(localRules)) {}
FacilityMatchClient::~FacilityMatchClient() {
    if (!impl_ || (impl_->frame.phase == MatchPhase::Finished && !impl_->rematches)) return;
    try {
        if (impl_->lastStatus == "rematch" || impl_->lastStatus == "ready" ||
            impl_->lastStatus == "playing" || impl_->lastStatus == "waiting" || impl_->lastStatus == "loading" ||
            impl_->lastStatus == "connecting" || impl_->lastStatus == "handshake" ||
            impl_->lastStatus == "reconnecting" || impl_->lastStatus == "retry")
            impl_->report("left");
        if (impl_->token) impl_->socket.send(impl_->remote, encodeMatchLeave(impl_->token, impl_->lore));
        for (auto proposed : impl_->proposals) {
            impl_->socket.send(impl_->remote, encodeMatchLeave(proposed, impl_->lore));
            if (impl_->choice) impl_->socket.send(impl_->remote, encodeMatchLeave(proposed, !impl_->lore));
        }
        // The last vote may already have committed the new lobby on the host.
        if (impl_->offer.next && impl_->choice) {
            impl_->socket.send(impl_->remote, encodeMatchLeave(impl_->offer.next, impl_->lore));
            if (impl_->schedule.token == impl_->token &&
                matchUsesLayoutFingerprint(impl_->schedule.series.next.map) != impl_->lore)
                impl_->socket.send(impl_->remote, encodeMatchLeave(impl_->offer.next, !impl_->lore));
        }
    } catch (const std::exception&) {
        // Best effort on shutdown. The host also expires silent peers.
    }
}
void FacilityMatchClient::verifyServer(std::uint64_t expectedRound) {
    if (!impl_ || impl_->lastPoll != Clock::time_point{}) return;
    impl_->check.emplace();
    impl_->round = expectedRound;
}
void FacilityMatchClient::enableRematch() {
    if (impl_) impl_->rematches = true;
}
bool FacilityMatchClient::rematchAvailable() const {
    return impl_ && impl_->rematches && impl_->frame.phase == MatchPhase::Finished &&
           impl_->offer.next && impl_->offer.token == impl_->token;
}
bool FacilityMatchClient::rematchReady() const {
    return rematchAvailable() && (impl_->choice & 1U) && !impl_->advance;
}
void FacilityMatchClient::setRematchReady(bool ready) {
    if (!rematchAvailable() || ready == rematchReady()) return;
    impl_->choose(ready, false);
}
std::optional<MatchSeries> FacilityMatchClient::series() const {
    if (!impl_ || !impl_->received || !impl_->token || impl_->schedule.token != impl_->token ||
        (rematchAvailable() && impl_->schedule.sequence < impl_->offer.sequence)) return {};
    return impl_->schedule.series;
}
bool FacilityMatchClient::nextRoundReady() const {
    return rematchAvailable() && impl_->advance;
}
void FacilityMatchClient::setNextRoundReady(bool ready) {
    const auto plan = series();
    if (!rematchAvailable() || !plan || (ready && !plan->roomForAll()) || ready == nextRoundReady()) return;
    impl_->choose(ready, true);
}
std::string_view FacilityMatchClient::connectionStatus() const {
    return impl_ ? impl_->lastStatus : std::string_view{};
}
std::optional<MatchPopulation> FacilityMatchClient::population() const {
    if (!impl_ || !impl_->received || !impl_->token || impl_->roster.token != impl_->token ||
        Clock::now() - impl_->rosterTime >= std::chrono::seconds(3)) return {};
    const auto count = impl_->roster.count;
    const unsigned capacity = 2 * impl_->frame.rules.teamSize;
    if ((impl_->frame.phase == MatchPhase::Finished &&
         (!rematchAvailable() || impl_->roster.sequence < impl_->offer.sequence)) ||
        count.humans + count.bots > capacity ||
        (impl_->frame.phase == MatchPhase::Playing && count.humans + count.bots != capacity)) return {};
    return count;
}
unsigned FacilityMatchClient::slot() const { return local_ ? 0U : impl_->slot; }
std::uint16_t FacilityMatchClient::lobbyMembers() const {
    if (authoritative().phase != MatchPhase::Waiting) return 0;
    if (local_) return 1;
    const auto& c = *impl_;
    if (!c.received || !c.token || c.presence.token != c.token ||
        Clock::now() - c.presenceTime >= std::chrono::seconds(3)) return 0;
    const unsigned validSlots = (1U << (2 * c.frame.rules.teamSize)) - 1U;
    if ((c.presence.slots & ~validSlots) || !(c.presence.slots & (1U << c.slot))) return 0;
    return c.presence.slots;
}
const MatchFrame &FacilityMatchClient::authoritative() const { return local_ ? local_->frame() : impl_->frame; }
std::size_t FacilityMatchClient::pendingInputs() const {
    return local_ ? 0 : impl_->history.size();
}
void FacilityMatchClient::useAuthoritativeInput(bool enabled) {
    if (!impl_ || impl_->frame.phase != MatchPhase::Waiting || !impl_->history.empty())
        throw std::logic_error("Authoritative input requires an idle remote lobby");
    impl_->history.useAuthoritativeInput(enabled);
}
const Duelist &FacilityMatchClient::predicted() const {
    return local_ ? local_->frame().players[0] : impl_->history.predicted();
}
const dev::GreyboxWorld *FacilityMatchClient::negotiatedWorld() const {
    if (local_) return &local_->world();
    return impl_->received && impl_->arena ? &impl_->arena->world() : nullptr;
}
void FacilityMatchClient::confirmMapReady() {
    if (local_) { local_->ready(); return; }
    if (impl_->received && impl_->frame.phase == MatchPhase::Waiting)
        impl_->ready = true;
}
void FacilityMatchClient::tick(std::optional<Command> command, std::optional<std::uint32_t> presentedTick,
        dev::GreyboxCollisionResult* predictedSweep) {
    if (predictedSweep) *predictedSweep = {};
    if (local_) {
        if (command) local_->tick(*command, presentedTick.value_or(local_->frame().tick), predictedSweep);
        return;
    }
    auto &c = *impl_;
    if (c.lastPoll == Clock::time_point{}) c.report("connecting");
    const auto pollTime = Clock::now();
    // A cold first present can outlast the host's eight-second seat lease
    // even after we have received the lobby map. A queued waiting snapshot
    // does not prove that the seat still exists. Local, single-round tools
    // can ask for a fresh challenge on the same socket before their first
    // READY. Interactive joins use verified rounds and seat recovery instead.
    if (c.received && c.frame.phase == MatchPhase::Waiting && !c.frame.tick &&
        !c.sentReady && !c.round && !c.rematches &&
        c.remote == novacore::net::DatagramEndpoint::loopback(c.remote.port) &&
        pollTime - c.lastPoll >= 3s) {
        c.received = c.ready = false;
        c.token = 0;
        c.roster = {};
        c.presence = {};
        c.reportedPopulation.reset();
        c.lastSeen = c.lastPoll;
        c.report("connecting");
    }
    // A synchronous first render can suspend lobby polling for longer than
    // the challenge lifetime. Give the next join a chance to reach the host.
    if (c.frame.phase == MatchPhase::Waiting && !c.received) {
        if (c.lastPoll == Clock::time_point{})
            c.lastSeen = pollTime;
        else if (pollTime - c.lastPoll >= std::chrono::seconds(3))
            c.lastSeen += pollTime - c.lastPoll;
    }
    c.lastPoll = pollTime;
    if (c.check) {
        c.preflight(pollTime);
        if (c.check) return;
    }
    const bool wasPlaying = c.frame.phase == MatchPhase::Playing;
    const auto observedTick = std::min(presentedTick.value_or(c.frame.tick), c.frame.tick);
    const bool wasFinished = c.frame.phase == MatchPhase::Finished;
    if (wasFinished && !c.rematches)
        return;
    std::optional<MatchMessage> newest;
    for (unsigned i = 0; i < 64; ++i) {
        auto packet = c.socket.receive();
        if (!packet)
            break;
        if (!(packet->source == c.remote))
            continue;
        if (const auto msg = decodeSeat(packet->bytes)) {
            c.receiveSeat(*msg, pollTime);
            continue;
        }
        if (!c.received && c.token && pollTime - c.challengeTime < std::chrono::seconds(3)) {
            if (const auto reason = decodeJoinDecline(packet->bytes, c.token, c.lore)) {
                if (*reason == JoinDecline::Full) {
                    c.report("full");
                    throw std::runtime_error("Match lobby is full");
                }
                if (*reason == JoinDecline::Playing) {
                    c.report("busy");
                    throw std::runtime_error("Match already in progress");
                }
                c.report("expired");
                throw std::runtime_error("Match round has ended");
            }
        }
        if (c.rematches && packet->bytes.size() == rematchSize) {
            const auto offer = decodeRematch(RematchKind::Offer, packet->bytes);
            if (offer && offer->token == c.token && !c.offer.next) {
                c.offer = *offer;
                c.lastChoice = {};
            }
            continue;
        }
        if (c.rematches && packet->bytes.size() == seriesSize) {
            if (const auto update = decodeSeries(packet->bytes); update && update->token == c.token &&
                (c.schedule.token != c.token || update->sequence > c.schedule.sequence))
                c.schedule = *update;
            continue;
        }
        if (packet->bytes.size() == rosterSize) {
            if (const auto update = decodeRoster(packet->bytes); update && update->token == c.token &&
                (c.roster.token != c.token || update->sequence > c.roster.sequence)) {
                c.roster = *update;
                c.rosterTime = pollTime;
            }
            continue;
        }
        if (!wasPlaying && packet->bytes.size() == lobbyPresenceSize) {
            if (const auto presence = decodeLobbyPresence(packet->bytes)) {
                if (presence->token == c.token && (c.presence.token != c.token ||
                                                   presence->sequence > c.presence.sequence)) {
                    c.presence = *presence;
                    c.presenceTime = pollTime;
                }
                continue;
            }
        }
        if (c.checkedPreviousBuild && !c.received && !c.token && isPreviousMatchChallenge(packet->bytes)) {
            c.report("incompatible");
            throw std::runtime_error("Server uses an older Nemisis build");
        }
        const auto classicChallenge = decodeMatchChallenge(packet->bytes);
        const auto loreChallenge = decodeMatchChallenge(packet->bytes, true);
        if (classicChallenge || loreChallenge) {
            if (!c.received && !c.round) {
                c.lore = loreChallenge.has_value();
                c.token = c.lore ? *loreChallenge : *classicChallenge;
                c.challengeTime = Clock::now();
                c.report("handshake");
                c.socket.send(c.remote, encodeMatchAccept(c.token, c.lore));
            }
            continue;
        }
        auto snapshot = decodeMatch(packet->bytes);
        if (!snapshot || !c.token) continue;
        const bool resumed = c.proposed(snapshot->token);
        if (c.attempt && !resumed && !(wasFinished && c.choice && snapshot->token == c.offer.next)) continue;
        // Only a voted offer can reset the monotonic tick filter. The new
        // host round stays in Waiting until this client confirms the world.
        // A withdrawal crossing the final server decision may arrive too late.
        if (wasFinished && c.choice && (snapshot->token == c.offer.next || resumed) &&
            (snapshot->slot == c.slot || c.schedule.token == c.token) &&
            snapshot->frame.phase == MatchPhase::Waiting && snapshot->frame.tick == 0) {
            c.token = snapshot->token;
            c.finishRecovery(pollTime);
            c.lore = snapshot->frame.layoutFingerprint != 0;
            c.offer = {};
            c.schedule = {};
            c.advance = false;
            c.choice = 0;
            c.lastChoice = c.resultTime = c.lastRetry = {};
            c.ready = false;
            c.history = {};
            c.presence = {};
            c.roster = {};
            c.reportedPopulation.reset();
            newest = std::move(snapshot);
            break;
        }
        if ((!resumed && snapshot->token != c.token) || (snapshot->frame.layoutFingerprint != 0) != c.lore ||
            (c.received && snapshot->slot != c.slot)) continue;
        // A playing tick is immutable for this seat. Copies cannot renew
        // liveness or replay inputs. Recovery and phase changes may reuse T.
        if (c.received && !resumed && wasPlaying && snapshot->frame.phase == MatchPhase::Playing &&
            snapshot->frame.tick <= c.frame.tick) {
            if (auto* trace = audit::CrossingTrace::sink)
                *trace << "MATCH_LATE " << snapshot->frame.tick << ' ' << c.frame.tick << '\n';
            continue;
        }
        if (c.received &&
            (snapshot->frame.tick < c.frame.tick ||
             (snapshot->frame.tick == c.frame.tick &&
              static_cast<unsigned>(snapshot->frame.phase) < static_cast<unsigned>(c.frame.phase))))
            continue;
        if (!newest || snapshot->frame.tick > newest->frame.tick ||
            (snapshot->frame.tick == newest->frame.tick &&
             static_cast<unsigned>(snapshot->frame.phase) > static_cast<unsigned>(newest->frame.phase)))
            newest = std::move(snapshot);
    }
    if (newest) {
        const auto map = newest->frame.rules.map;
        auto lastContact = pollTime;
        if (!c.arena || c.frame.rules.map != map) {
            try {
                if (map == MatchMap::Aurelia && newest->frame.phase == MatchPhase::Waiting) {
                    // Import may outlast the eight-second reservation. Only the
                    // polling thread touches the socket. ACCEPT retains a seat
                    // without declaring the map ready or submitting any input.
                    auto importing = std::async(std::launch::async, [map] {
                        return std::make_unique<MatchArena>(map);
                    });
                    const auto until = pollTime + 12s;
                    while (importing.wait_for(1s) == std::future_status::timeout && Clock::now() < until) {
                        c.socket.send(c.remote, encodeMatchAccept(newest->token, c.lore));
                        lastContact = Clock::now();
                    }
                    c.arena = importing.get();
                } else {
                    c.arena = std::make_unique<MatchArena>(map);
                }
            } catch (const std::exception&) {
                c.report("map-error");
                throw;
            }
        }
        if (c.arena->layoutFingerprint() != newest->frame.layoutFingerprint) {
            c.report("incompatible");
            throw std::runtime_error("Match layout mismatch: " + std::string(matchMapName(map)));
        }
        if (!c.arena->supports(newest->frame.rules)) {
            c.report("incompatible");
            throw std::runtime_error("Invalid match mode or team size: " + std::string(matchMapName(map)));
        }
        c.lastSeen = Clock::now();
        // A synchronous import is part of this poll. Only a pause after
        // validation can be a cold first present. Keep the existing retry
        // if polling stopped for the host's entire eight-second seat lease.
        if (!c.received || (wasFinished && newest->frame.phase == MatchPhase::Waiting)) {
            c.lastPong = c.lastSeen;
            if (c.lastSeen - lastContact < 8s) c.lastPoll = c.lastSeen;
        }
        if (c.proposed(newest->token)) {
            // Only a new authenticated snapshot may reset input numbering.
            // The voted offer remains valid across a transport change.
            if (c.offer.token == c.token) c.offer.token = newest->token;
            if (c.schedule.token == c.token) c.schedule.token = newest->token;
            c.token = newest->token;
            c.finishRecovery(c.lastSeen);
            c.roster = {};
            c.presence = {};
            c.lastRetry = c.lastChoice = {};
            c.history.resume(newest->frame.players[newest->slot]);
        }
        c.received = true;
        c.slot = newest->slot;
        c.frame = std::move(newest->frame);
        const auto before = c.history.predicted().movement.position;
        c.history.reconcile(*c.arena, c.frame.players[c.slot], c.frame.phase);
        if (auto* trace = audit::CrossingTrace::sink; trace && c.frame.phase != MatchPhase::Waiting) {
            const auto delta = c.history.predicted().movement.position - before;
            *trace << "MATCH_APPLY " << c.frame.tick << ' ' << c.history.size() << ' '
                   << novacore::math::length(delta) << '\n';
        }
        if (c.frame.phase == MatchPhase::Finished) {
            if (!wasPlaying && !c.rematches) {
                c.report("expired");
                throw std::runtime_error("Match ended while loading");
            }
            if (!c.rematches) {
                c.report(c.frame.interrupted ? "interrupted" : "finished");
                return;
            }
            if (!wasFinished) {
                c.resultTime = pollTime;
                c.reportedPopulation.reset();
            }
        } else {
            c.report(c.frame.phase == MatchPhase::Playing ? "playing" : c.frame.tick ? "loading" : "waiting");
        }
    }
    if (c.recover(pollTime)) return;
    if (c.rematches && c.received) {
        const bool finished = c.frame.phase == MatchPhase::Finished;
        if (finished && !rematchAvailable()) {
            if (pollTime - c.lastChoice >= std::chrono::milliseconds(200)) {
                c.socket.send(c.remote, encodeRematch(RematchKind::Choice, {c.token, 0, 0}));
                c.lastChoice = pollTime;
            }
            // Legacy or single-round server. Allow reordering of the offer
            // and result before reverting to a terminal result screen.
            if (pollTime - c.resultTime >= std::chrono::seconds(2)) {
                c.rematches = false;
                c.report(c.frame.interrupted ? "interrupted" : "finished");
            }
            return;
        }
        if (finished) c.report((c.choice & 1U) ? "ready" : "rematch");
        const auto period = std::chrono::milliseconds(finished ? 250 : 1000);
        if (c.lastChoice == Clock::time_point{} || pollTime - c.lastChoice >= period) {
            c.socket.send(c.remote, encodeRematch(c.advance ? RematchKind::Next : RematchKind::Choice,
                {c.token, finished ? c.offer.next : 0, c.choice}));
            c.lastChoice = pollTime;
        }
    }
    if (c.feedback) {
        if (const auto count = population(); count && count != c.reportedPopulation) {
            const auto& rules = c.frame.rules;
            c.reportedPopulation = count;
            std::osyncstream(std::cout) << "MATCH_PARTY 1 " << c.remote.address << ' ' << c.remote.port << ' '
                << matchMapName(rules.map) << ' ' << (rules.mode == MatchMode::Duel ? "duel" : "tdm")
                << ' ' << rules.teamSize << ' ' << count->humans << ' ' << count->ready << ' '
                << count->bots << std::endl;
        }
    }
    if (Clock::now() - c.lastSeen > std::chrono::seconds(10)) {
        c.report(c.received || c.presenceTime != Clock::time_point{} || c.rosterTime != Clock::time_point{} ?
                 "lost" : "timeout");
        throw std::runtime_error("Match server timed out");
    }
    if (c.frame.phase == MatchPhase::Finished) return;
    if (c.frame.phase == MatchPhase::Waiting) {
        const auto now = Clock::now();
        if (now - c.lastRetry >= std::chrono::milliseconds(250)) {
            if (c.token && (c.received || now - c.challengeTime < (c.round ? 2800ms : 2000ms))) {
                c.socket.send(c.remote, c.ready ? encodeMatchReady(c.token, c.frame.layoutFingerprint)
                                                : encodeMatchAccept(c.token, c.lore));
                c.sentReady |= c.ready;
            } else if (c.round) {
                c.socket.send(c.remote, encodeSeat({SeatKind::Join, c.keys.id, c.round, 0, c.keys.client}));
            } else {
                if (!c.received)
                    c.token = 0;
                c.socket.send(c.remote, encodeMatchJoin());
                c.socket.send(c.remote, encodeMatchJoin(true));
                if (!c.received && !c.checkedPreviousBuild && now - c.lastSeen >= std::chrono::seconds(1)) {
                    c.checkedPreviousBuild = true;
                    c.socket.send(c.remote, previousMatchJoin(false));
                    c.socket.send(c.remote, previousMatchJoin(true));
                }
            }
            c.lastRetry = now;
        }
        return;
    }
    if (command)
        c.history.predict(*c.arena, *command, wasPlaying ? observedTick : c.frame.tick, predictedSweep);
    if (!c.history.empty())
        c.socket.send(c.remote, encodeMatchCommands(c.slot, c.token, c.history.resendBatch(), c.lore));
}
} // namespace nemisis::net
