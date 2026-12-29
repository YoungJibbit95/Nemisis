#pragma once
#include "nemisis/net/FacilityMatch.hpp"
#include <span>

namespace nemisis::net {
struct MatchInput;

class MatchBots final {
  public:
    MatchBots(const MatchArena& arena, const MatchFrame& frame, BotDifficulty difficulty = BotDifficulty::Normal,
              unsigned roundSeed = 0);
    ~MatchBots();
    [[nodiscard]] std::size_t navigationBytes() const;
    // Fill only the seats controlled by this host. Human commands, including
    // an empty loading or recovery command, must survive the simulation tick.
    void fillInputs(std::span<MatchInput> inputs, std::uint16_t humanSeats);
    player::PlayerInputCommand botInput(unsigned slot, std::uint16_t humanSeats = 0);

  private:
    struct Navigation;
    struct Perception {
        novacore::math::Vec3 visibleTorso;
        bool tracking;
        bool pressured;
    };
    Perception observe(unsigned slot, unsigned lifeSeed, novacore::math::Vec3 origin, novacore::math::Vec3 forward);
    void updateFlank(unsigned slot, bool plan, bool supported, float range);
    struct Bot {
        std::uint32_t confirmed = 0, pressureUntil = 0, settleUntil = 0;
        novacore::math::Vec3 searchOffset{};
        float previousHealth = 0, searchSide = 0;
        int target = -1;
        unsigned goal = 0;
        std::uint32_t seen = 0, acquired = 0, life = 0, targetLife = 0, previousInput = 0;
        std::uint32_t nextBurst = 0, burstUntil = 0, nextCover = 0, coverUntil = 0;
        std::uint32_t nextRoute = 0;
        std::uint32_t nextManeuver = 0, commitUntil = 0, nextStrafe = 0, strafeUntil = 0;
        std::uint32_t reloadBy = 0, flankUntil = 0, nextFlank = 0;
        novacore::math::Vec3 observed{}, observedStep{}, lastSeen{}, aimPoint{};
        novacore::math::Vec3 wish{}, committed{}, cover{}, flank{};
        bool remembers = false;
        float side = 0;
        unsigned blockedTicks = 0;
        unsigned partner = maxMatchPlayers;
        std::uint32_t partnerLife = 0, nextWing = 0;
        bool wing = false;
        novacore::math::Vec3 wingThreat{};
    };
    const MatchArena& arena_;
    const MatchFrame& frame_;
    const BotDifficulty difficulty_;
    const unsigned roundSeed_;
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
