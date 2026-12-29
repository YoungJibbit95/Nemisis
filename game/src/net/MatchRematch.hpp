#pragma once

#include "novacore/net/BitStream.hpp"
#include <cstdint>
#include <optional>
#include <vector>

namespace nemisis::net {

// Separate from the normal gameplay stream. An offer is bound both to the
// current connection and to the seat's new, independently issued round token.
struct RematchMessage {
    std::uint64_t token{}, next{}, sequence{};
};
enum class RematchKind : std::uint32_t { Offer = 0x4c425903U, Choice = 0x4c425904U, Next = 0x4c425908U };
inline constexpr std::size_t rematchSize = 28;

inline std::vector<std::uint8_t> encodeRematch(RematchKind kind, RematchMessage message) {
    novacore::net::PacketWriter writer;
    writer.writeU32(static_cast<std::uint32_t>(kind));
    writer.writeU64(message.token);
    writer.writeU64(message.next);
    writer.writeU64(message.sequence);
    return writer.finish();
}

inline std::optional<RematchMessage> decodeRematch(RematchKind kind, const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() != rematchSize) return {};
    novacore::net::PacketReader reader(bytes);
    RematchMessage message;
    std::uint32_t version{};
    if (!reader.readU32(version) || version != static_cast<std::uint32_t>(kind) ||
        !reader.readU64(message.token) || !message.token ||
        !reader.readU64(message.next) || message.next == message.token ||
        !reader.readU64(message.sequence) || !reader.consumed()) return {};
    // An offer carries the first roster sequence for the decision screen.
    // Choice 0/0 announces support before the round ends. Afterwards, even
    // revisions wait or withdraw and odd revisions consent to this offer.
    if (kind == RematchKind::Offer && (!message.next || !message.sequence)) return {};
    if (kind == RematchKind::Next && (!message.next || !(message.sequence & 1U))) return {};
    if (!message.next && message.sequence) return {};
    return message;
}

} // namespace nemisis::net
