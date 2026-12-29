#pragma once

#include "nemisis/net/MatchRules.hpp"
#include "novacore/net/BitStream.hpp"

namespace nemisis::net {

// An optional, read-only exchange on the game's UDP port. The equal-size
// query and reply never create challenges, seats or session tokens.
enum class ServerPhase : std::uint8_t { Waiting, Playing, Rematch, Finished };
struct ServerStatus {
    MatchMap map{};
    MatchMode mode{};
    unsigned team{};
    ServerPhase phase{};
    unsigned humans{}, bots{}, ready{};

    unsigned freeSeats() const {
        if (phase == ServerPhase::Finished) return 0;
        // Fixed bots reserve their seats only until the initial start.
        return 2 * team - humans - (phase == ServerPhase::Waiting ? bots : 0U);
    }
};

inline constexpr std::size_t statusBytes = 20;
inline constexpr std::uint32_t statusQuery = 0x4C425905U, statusReply = 0x4C425906U;
// Keep the short read-only ping for older address books. A join also
// requires the exact snapshot format and the current host round.
inline constexpr std::uint32_t roundQuery = 0x4C425909U, roundReply = 0x4C42590AU;
inline constexpr std::size_t roundBytes = 32;
inline constexpr std::uint32_t matchProtocol(bool authored) {
    return authored ? 0x4d415408U : 0x4d415407U;
}
struct RoundStatus {
    ServerStatus status;
    std::uint32_t protocol{};
    std::uint64_t round{};
    bool compatible() const { return protocol == matchProtocol(status.map >= MatchMap::Helion); }
};

inline std::vector<std::uint8_t> encodeStatusQuery(std::uint64_t id, bool extended = false) {
    novacore::net::PacketWriter writer;
    writer.writeU32(extended ? roundQuery : statusQuery);
    writer.writeU64(id);
    writer.writeU64(0);
    if (extended) {
        writer.writeU32(0);
        writer.writeU64(0);
    }
    return writer.finish();
}

inline std::optional<std::uint64_t> decodeStatusQuery(const std::vector<std::uint8_t>& bytes) {
    const bool extended = bytes.size() == roundBytes;
    if (!extended && bytes.size() != statusBytes) return {};
    novacore::net::PacketReader reader(bytes);
    std::uint32_t type{};
    std::uint64_t id{}, padding{};
    if (!reader.readU32(type) || type != (extended ? roundQuery : statusQuery) || !reader.readU64(id) || !id ||
        !reader.readU64(padding) || padding) return {};
    if (extended && (!reader.readU32(type) || type || !reader.readU64(padding) || padding)) return {};
    return id;
}

inline std::vector<std::uint8_t> encodeStatusReply(std::uint64_t id, const ServerStatus& info,
                                                   std::uint64_t round = 0) {
    novacore::net::PacketWriter writer;
    writer.writeU32(round ? roundReply : statusReply);
    writer.writeU64(id);
    writer.writeU8(static_cast<std::uint8_t>(info.map));
    writer.writeU8(static_cast<std::uint8_t>(info.mode));
    writer.writeU8(static_cast<std::uint8_t>(info.team));
    writer.writeU8(static_cast<std::uint8_t>(info.phase));
    writer.writeU8(static_cast<std::uint8_t>(info.humans));
    writer.writeU8(static_cast<std::uint8_t>(info.bots));
    writer.writeU8(static_cast<std::uint8_t>(info.ready));
    writer.writeU8(static_cast<std::uint8_t>(info.freeSeats()));
    if (round) {
        writer.writeU32(matchProtocol(info.map >= MatchMap::Helion));
        writer.writeU64(round);
    }
    return writer.finish();
}

inline std::optional<RoundStatus> decodeRoundReply(const std::vector<std::uint8_t>& bytes,
                                                  std::uint64_t expectedId) {
    const bool extended = bytes.size() == roundBytes;
    if ((!extended && bytes.size() != statusBytes) || !expectedId) return {};
    novacore::net::PacketReader reader(bytes);
    std::uint32_t type{};
    std::uint64_t id{};
    std::uint8_t map{}, mode{}, team{}, phase{}, humans{}, bots{}, ready{}, free{};
    if (!reader.readU32(type) || type != (extended ? roundReply : statusReply) ||
        !reader.readU64(id) || id != expectedId ||
        !reader.readU8(map) || !reader.readU8(mode) || !reader.readU8(team) || !reader.readU8(phase) ||
        !reader.readU8(humans) || !reader.readU8(bots) || !reader.readU8(ready) || !reader.readU8(free)) return {};
    const ServerStatus info{static_cast<MatchMap>(map), static_cast<MatchMode>(mode), team,
                            static_cast<ServerPhase>(phase), humans, bots, ready};
    if (info.map > MatchMap::Aurelia || info.mode > MatchMode::TeamDeathmatch ||
        info.phase > ServerPhase::Finished || !team || team > maxMatchPlayers / 2 ||
        (info.mode == MatchMode::Duel && team != 1) || humans + bots > 2 * team ||
        ready > humans || free != info.freeSeats() ||
        (info.phase == ServerPhase::Playing && humans + bots != 2 * team)) return {};
    RoundStatus result{info};
    if (extended && (!reader.readU32(result.protocol) || !reader.readU64(result.round) || !result.round)) return {};
    return result;
}

inline std::optional<ServerStatus> decodeStatusReply(const std::vector<std::uint8_t>& bytes,
                                                     std::uint64_t expectedId) {
    const auto reply = decodeRoundReply(bytes, expectedId);
    if (!reply || reply->round) return {};
    return reply->status;
}
} // namespace nemisis::net
