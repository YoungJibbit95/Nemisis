#pragma once
#include "nemisis/net/FacilityMatch.hpp"
#include <optional>
#include <vector>
namespace nemisis::net {
void sanitizeMatchCommand(player::PlayerInputCommand &command);
struct MatchInput {
    player::PlayerInputCommand command;
    std::uint32_t observedTick = 0;
};
struct MatchCommandMessage {
    unsigned slot = 0;
    std::uint64_t token = 0;
    std::vector<MatchInput> inputs;
};
struct MatchMessage {
    unsigned slot = 0;
    std::uint64_t token = 0;
    MatchFrame frame;
};
std::vector<std::uint8_t> encodeMatchJoin(bool lore = false);
bool isMatchJoin(const std::vector<std::uint8_t> &, bool lore = false);
std::vector<std::uint8_t> encodeMatchChallenge(std::uint64_t token, bool lore = false);
std::optional<std::uint64_t> decodeMatchChallenge(const std::vector<std::uint8_t> &, bool lore = false);
std::vector<std::uint8_t> encodeMatchAccept(std::uint64_t token, bool lore = false);
std::optional<std::uint64_t> decodeMatchAccept(const std::vector<std::uint8_t> &, bool lore = false);
std::vector<std::uint8_t> encodeMatchLeave(std::uint64_t token, bool lore);
std::optional<std::uint64_t> decodeMatchLeave(const std::vector<std::uint8_t>&, bool lore);
std::vector<std::uint8_t> encodeMatchReady(std::uint64_t token, std::uint64_t fingerprint = 0);
std::optional<std::uint64_t> decodeMatchReady(const std::vector<std::uint8_t> &,
                                              std::uint64_t expectedFingerprint = 0);
std::vector<std::uint8_t> encodeMatchCommands(unsigned slot, std::uint64_t token,
                                              const std::vector<MatchInput> &inputs, bool lore = false);
std::optional<MatchCommandMessage> decodeMatchCommands(const std::vector<std::uint8_t> &, bool lore = false);
std::vector<std::uint8_t> encodeMatch(const MatchFrame &frame, unsigned slot, std::uint64_t token);
std::optional<MatchMessage> decodeMatch(const std::vector<std::uint8_t> &bytes);
} // namespace nemisis::net
