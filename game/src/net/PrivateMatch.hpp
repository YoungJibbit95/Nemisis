#pragma once
#include "nemisis/net/FacilityMatch.hpp"

namespace nemisis::net {
class MatchBots final {
  public:
    MatchBots(const MatchArena& arena, const MatchFrame& frame, BotDifficulty difficulty = BotDifficulty::Normal);
    ~MatchBots();
    player::PlayerInputCommand botInput(unsigned slot);

  private:
    struct Navigation;
    struct Bot {
        int target = -1;
        unsigned goal = 0;
        std::uint32_t seen = 0, acquired = 0, life = 0, targetLife = 0;
        std::uint32_t nextManeuver = 0, commitUntil = 0, nextStrafe = 0, strafeUntil = 0;
        novacore::math::Vec3 lastSeen{}, wish{}, committed{};
        float side = 0;
        unsigned blockedTicks = 0;
    };
    const MatchArena& arena_;
    const MatchFrame& frame_;
    const BotDifficulty difficulty_;
    std::unique_ptr<Navigation> nav_;
    std::array<Bot, maxMatchPlayers> bots_{};
};

class PrivateMatch final {
  public:
    explicit PrivateMatch(const MatchRules& rules);
    ~PrivateMatch();
    const MatchFrame& frame() const {
        return frame_;
    }
    const dev::GreyboxWorld& world() const {
        return arena_.world();
    }
    void ready();
    void tick(player::PlayerInputCommand input, std::uint32_t viewedTick, dev::GreyboxCollisionResult* sweep);

  private:
    MatchArena arena_;
    MatchFrame frame_;
    std::unique_ptr<MatchBots> bots_;
};
} // namespace nemisis::net
