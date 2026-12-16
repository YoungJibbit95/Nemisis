#pragma once

#include "novacore/net/BitStream.hpp"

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

} // namespace nemisis::net
