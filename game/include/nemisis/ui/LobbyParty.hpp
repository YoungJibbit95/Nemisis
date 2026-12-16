#pragma once

#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/ui/LobbyStage.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace nemisis::ui {

// Non-owning views sampled on the render thread, valid for one stage submission.
class LobbyParty final {
public:
    explicit LobbyParty(std::string_view localItem) { seats_[0] = {"pilot_vanguard", localItem}; }

    void seatPeers(const net::MatchFrame& match, unsigned local, std::uint16_t connected) {
        size_ = 1;
        if (match.phase != net::MatchPhase::Waiting || local >= match.players.size() ||
            !(connected & (1U << local))) return;
        // Team slots alternate. Prefer squad mates, then fill open seats in stable slot order.
        for (const auto team : {local % 2, (local + 1) % 2}) {
            for (auto i = team; i < match.players.size() && i < 2U * match.rules.teamSize &&
                 size_ < seats_.size(); i += 2) {
                if (i == local || !(connected & (1U << i))) continue;
                seats_[size_++] = {"pilot_vanguard", match.players[i].weapon.weaponId};
            }
        }
    }

    [[nodiscard]] std::span<const LobbyStageMember> members() const { return {seats_.data(), size_}; }

private:
    std::array<LobbyStageMember, 4> seats_{};
    std::size_t size_ = 1;
};

} // namespace nemisis::ui
