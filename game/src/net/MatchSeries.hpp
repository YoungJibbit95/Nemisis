#pragma once

#include "nemisis/net/FacilityMatch.hpp"
#include "novacore/net/BitStream.hpp"
#include <vector>

namespace nemisis::net {

// Separate from gameplay snapshots. Both tallies belong to the same roster
// revision, so reordering or a late vote cannot combine two different quorums.
struct SeriesUpdate {
    std::uint64_t token{}, sequence{};
    MatchSeries series{};
};
inline constexpr std::uint32_t seriesVersion = 0x4c425907U;
inline constexpr std::size_t seriesSize = 37;

inline std::vector<std::uint8_t> encodeSeries(const SeriesUpdate& update) {
    novacore::net::PacketWriter writer;
    const auto& s = update.series;
    writer.writeU32(seriesVersion);
    writer.writeU64(update.token);
    writer.writeU64(update.sequence);
    writer.writeU8(s.index);
    writer.writeU8(s.count);
    writer.writeU8(static_cast<std::uint8_t>(s.next.map));
    writer.writeU8(static_cast<std::uint8_t>(s.next.mode));
    writer.writeU8(s.next.teamSize);
    writer.writeU32(s.next.scoreLimit);
    writer.writeU32(s.next.durationTicks);
    writer.writeU8(s.nextBots);
    writer.writeU8(s.humans);
    writer.writeU8(s.replayVotes);
    writer.writeU8(s.nextVotes);
    return writer.finish();
}

inline std::optional<SeriesUpdate> decodeSeries(const std::vector<std::uint8_t>& bytes) {
    novacore::net::PacketReader reader(bytes);
    SeriesUpdate update;
    std::uint32_t version{};
    std::uint8_t index{}, count{}, map{}, mode{}, team{}, bots{}, humans{}, replay{}, advance{};
    auto& next = update.series.next;
    if (!reader.readU32(version) || version != seriesVersion ||
        !reader.readU64(update.token) || !update.token || !reader.readU64(update.sequence) || !update.sequence ||
        !reader.readU8(index) || !reader.readU8(count) || count < 2 || count > 64 || !index || index > count ||
        !reader.readU8(map) || !reader.readU8(mode) || !reader.readU8(team) ||
        !reader.readU32(next.scoreLimit) || !reader.readU32(next.durationTicks) ||
        !reader.readU8(bots) || bots >= 2 * team ||
        !reader.readU8(humans) || !humans || humans > maxMatchPlayers ||
        !reader.readU8(replay) || !reader.readU8(advance) || replay + advance > humans || !reader.consumed()) return {};
    next.map = static_cast<MatchMap>(map);
    next.mode = static_cast<MatchMode>(mode);
    next.teamSize = team;
    if (!validMatchRules(next)) return {};
    update.series.index = index;
    update.series.count = count;
    update.series.nextBots = bots;
    update.series.humans = humans;
    update.series.replayVotes = replay;
    update.series.nextVotes = advance;
    return update;
}

} // namespace nemisis::net
