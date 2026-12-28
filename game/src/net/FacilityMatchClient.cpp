#include "FacilityMatchCodec.hpp"
#include "MatchCommandQueue.hpp"
#include "LobbyPresence.hpp"
#include "PrivateMatch.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "novacore/net/LocalDatagram.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <cmath>
#include <stdexcept>
namespace nemisis::net {
namespace {
using Clock = std::chrono::steady_clock;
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
    bool received = false;
    bool ready = false;
    bool lore = false;
    Clock::time_point lastSeen = Clock::now();
    Clock::time_point lastPoll{};
    Clock::time_point lastRetry{};
    Clock::time_point challengeTime{};
    LobbyPresence presence{};
    Clock::time_point presenceTime{};
};
FacilityMatchClient::FacilityMatchClient(std::uint16_t port)
    : FacilityMatchClient(*novacore::net::DatagramEndpoint::parse("127.0.0.1", port)) {}
FacilityMatchClient::FacilityMatchClient(novacore::net::DatagramEndpoint remote)
    : impl_(std::make_unique<Impl>(remote)) {}
FacilityMatchClient::FacilityMatchClient(const MatchRules& localRules)
    : local_(std::make_unique<PrivateMatch>(localRules)) {}
FacilityMatchClient::~FacilityMatchClient() {
    // A profile may reject the advertised rules before sending ready. A
    // dropped datagram still falls back to the server's ordinary timeout.
    if (!impl_ || !impl_->token || impl_->frame.phase != MatchPhase::Waiting) return;
    try {
        impl_->socket.send(impl_->remote, encodeMatchLeave(impl_->token, impl_->lore));
        if (const auto* feedback = std::getenv("NEMISIS_MATCH_FEEDBACK");
            feedback && std::string_view(feedback) == "1") {
            std::cout << "MATCH_JOIN 1 " << impl_->remote.address << ' ' << impl_->remote.port << " left" << std::endl;
        }
    } catch (...) {
        // Cleanup must not mask a connection or profile-selection error.
    }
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
    const auto pollTime = Clock::now();
    // A synchronous first render can suspend lobby polling for longer than
    // the challenge lifetime. Give the next join a chance to reach the host.
    if (c.frame.phase == MatchPhase::Waiting && !c.received) {
        if (c.lastPoll == Clock::time_point{})
            c.lastSeen = pollTime;
        else if (pollTime - c.lastPoll >= std::chrono::seconds(3))
            c.lastSeen += pollTime - c.lastPoll;
    }
    c.lastPoll = pollTime;
    const bool wasPlaying = c.frame.phase == MatchPhase::Playing;
    const auto observedTick = std::min(presentedTick.value_or(c.frame.tick), c.frame.tick);
    if (c.frame.phase == MatchPhase::Finished)
        return;
    std::optional<MatchMessage> newest;
    for (unsigned i = 0; i < 64; ++i) {
        auto packet = c.socket.receive();
        if (!packet)
            break;
        if (!(packet->source == c.remote))
            continue;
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
        const auto classicChallenge = decodeMatchChallenge(packet->bytes);
        const auto loreChallenge = decodeMatchChallenge(packet->bytes, true);
        if (classicChallenge || loreChallenge) {
            if (!c.received) {
                c.lore = loreChallenge.has_value();
                c.token = c.lore ? *loreChallenge : *classicChallenge;
                c.challengeTime = Clock::now();
                c.socket.send(c.remote, encodeMatchAccept(c.token, c.lore));
            }
            continue;
        }
        auto snapshot = decodeMatch(packet->bytes);
        if (!snapshot || !c.token || snapshot->token != c.token ||
            (snapshot->frame.layoutFingerprint != 0) != c.lore)
            continue;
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
        if (!c.arena || c.frame.rules.map != map)
            c.arena = std::make_unique<MatchArena>(map);
        if (c.arena->layoutFingerprint() != newest->frame.layoutFingerprint)
            throw std::runtime_error("Match layout mismatch: " + std::string(matchMapName(map)));
        if (!c.arena->supports(newest->frame.rules))
            throw std::runtime_error("Invalid match mode or team size: " + std::string(matchMapName(map)));
        c.lastSeen = Clock::now();
        c.received = true;
        c.slot = newest->slot;
        c.frame = std::move(newest->frame);
        c.history.reconcile(*c.arena, c.frame.players[c.slot], c.frame.phase);
        if (c.frame.phase == MatchPhase::Finished) return;
    }
    // Consume queued playing snapshots before considering a fresh lobby handshake.
    if (!newest && c.received && c.frame.phase == MatchPhase::Waiting &&
        Clock::now() - c.lastSeen > std::chrono::seconds(3)) {
        c.received = false;
        c.ready = false;
        c.token = 0;
        c.lastRetry = {};
        c.lastSeen = Clock::now();
    }
    if (Clock::now() - c.lastSeen > std::chrono::seconds(10))
        throw std::runtime_error("Match server timed out");
    if (c.frame.phase == MatchPhase::Waiting) {
        const auto now = Clock::now();
        if (now - c.lastRetry >= std::chrono::milliseconds(250)) {
            if (c.token && (c.received || now - c.challengeTime < std::chrono::seconds(2)))
                c.socket.send(c.remote, c.ready ? encodeMatchReady(c.token, c.frame.layoutFingerprint)
                                                : encodeMatchAccept(c.token, c.lore));
            else {
                if (!c.received)
                    c.token = 0;
                c.socket.send(c.remote, encodeMatchJoin());
                c.socket.send(c.remote, encodeMatchJoin(true));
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
