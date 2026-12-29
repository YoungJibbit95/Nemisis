#pragma once

#include "novacore/net/BitStream.hpp"
#include <optional>
#include <random>

namespace nemisis::net {

// Private, volatile capabilities. Only the round identifier is public.
// The selector is not a credential. Never persist these or log packets.
struct SeatKeys {
    std::uint64_t id{}, client{}, host{};
};
inline std::uint64_t seatRandom() {
    static thread_local std::random_device entropy;
    std::uint64_t n{};
    while (!n) n = (std::uint64_t{entropy()} << 32) | entropy();
    return n;
}

// JOIN and ADMIT bind to a round. A recovery first verifies the host
// secret, then proves possession of both the client secret and current
// round token on the return path. Confirm echoes the proposed token in
// nonce and carries the current token in token.
// Each challenge proposes a fresh snapshot / command token.
enum class SeatKind : std::uint32_t { Join, Admit, Changed, Probe, Challenge, Confirm, Ping, Pong };
struct SeatMessage {
    SeatKind kind;
    std::uint64_t id{}, nonce{}, token{}, proof{};
};
inline constexpr std::size_t seatBytes = 40;
inline constexpr std::uint32_t seatProtocol = 0x4C42590BU;
inline std::vector<std::uint8_t> encodeSeat(SeatMessage msg) {
    novacore::net::PacketWriter writer;
    writer.writeU32(seatProtocol);
    writer.writeU32(static_cast<std::uint32_t>(msg.kind));
    writer.writeU64(msg.id);
    writer.writeU64(msg.nonce);
    writer.writeU64(msg.token);
    writer.writeU64(msg.proof);
    return writer.finish();
}
inline std::optional<SeatMessage> decodeSeat(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() != seatBytes) return {};
    novacore::net::PacketReader reader(bytes);
    std::uint32_t type{}, code{};
    SeatMessage msg{};
    if (!reader.readU32(type) || type != seatProtocol || !reader.readU32(code) ||
        code > static_cast<unsigned>(SeatKind::Pong) ||
        !reader.readU64(msg.id) || !msg.id || !reader.readU64(msg.nonce) || !msg.nonce ||
        !reader.readU64(msg.token) || !reader.readU64(msg.proof)) return {};
    msg.kind = static_cast<SeatKind>(code);
    return msg;
}
} // namespace nemisis::net
