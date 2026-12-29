#pragma once

#include "novacore/net/BitStream.hpp"
#include "nemisis/net/FacilityMatch.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace nemisis::net {

// Independent of the gameplay snapshot version. Older clients ignore this datagram.
struct LobbyPresence {
    std::uint64_t token{};
    std::uint64_t sequence{};
    std::uint16_t slots{};
};

inline constexpr std::uint32_t lobbyPresenceVersion = 0x4c425901U;
inline constexpr std::size_t lobbyPresenceSize = 22;

inline std::vector<std::uint8_t> encodeLobbyPresence(LobbyPresence presence) {
    novacore::net::PacketWriter writer;
    writer.writeU32(lobbyPresenceVersion);
    writer.writeU64(presence.token);
    writer.writeU64(presence.sequence);
    writer.writeU16(presence.slots);
    return writer.finish();
}

inline std::optional<LobbyPresence> decodeLobbyPresence(const std::vector<std::uint8_t>& bytes) {
    novacore::net::PacketReader reader(bytes);
    LobbyPresence presence;
    std::uint32_t version{};
    if (!reader.readU32(version) || version != lobbyPresenceVersion ||
        !reader.readU64(presence.token) || !presence.token ||
        !reader.readU64(presence.sequence) || !presence.sequence ||
        !reader.readU16(presence.slots) || !presence.slots || !reader.consumed()) return {};
    return presence;
}

// Optional, sequenced independently of gameplay snapshots. Never infer a
// human from movement or command acknowledgements (bots use both).
struct RosterUpdate {
    std::uint64_t token{}, sequence{};
    MatchPopulation count{};
};
inline constexpr std::uint32_t rosterVersion = 0x4c425902U;
inline constexpr std::size_t rosterSize = 23;

inline std::vector<std::uint8_t> encodeRoster(RosterUpdate update) {
    novacore::net::PacketWriter writer;
    writer.writeU32(rosterVersion);
    writer.writeU64(update.token);
    writer.writeU64(update.sequence);
    writer.writeU8(update.count.humans);
    writer.writeU8(update.count.ready);
    writer.writeU8(update.count.bots);
    return writer.finish();
}

inline std::optional<RosterUpdate> decodeRoster(const std::vector<std::uint8_t>& bytes) {
    novacore::net::PacketReader reader(bytes);
    RosterUpdate update;
    std::uint32_t version{};
    std::uint8_t humans{}, ready{}, bots{};
    if (!reader.readU32(version) || version != rosterVersion ||
        !reader.readU64(update.token) || !update.token ||
        !reader.readU64(update.sequence) || !update.sequence ||
        !reader.readU8(humans) || !humans || !reader.readU8(ready) || ready > humans ||
        !reader.readU8(bots) || humans + bots > maxMatchPlayers || !reader.consumed()) return {};
    update.count = {humans, ready, bots};
    return update;
}

} // namespace nemisis::net
