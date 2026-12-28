#pragma once
#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "nemisis/player/PlayerComponents.hpp"
#include "nemisis/weapons/WeaponTypes.hpp"
#include "novacore/net/LocalDatagram.hpp"
#include <array>
#include <memory>
#include <optional>
#include <span>

namespace nemisis::net {
enum class MatchPhase : std::uint8_t { Waiting, Playing, Finished };
// Host policy only. The wire carries regular player poses and shot results.
enum class BotDifficulty : std::uint8_t { Easy, Normal, Hard };
struct Duelist {
    movement::PlayerMovementState movement{};
    player::PlayerViewComponent view{};
    weapons::WeaponRuntimeState weapon{};
    weapons::WeaponRuntimeState holstered{};
    player::PlayerHealthComponent health{};
    std::uint64_t acknowledged = 0;
    std::uint32_t score = 0;
    std::uint32_t respawn = 0;
    std::uint32_t hits = 0;
    std::uint32_t spawnTick = 0;
};
struct MatchFrame {
    MatchRules rules{};
    std::uint64_t layoutFingerprint = 0;
    std::array<Duelist, maxMatchPlayers> players{};
    std::array<std::uint32_t, 2> teamScores{};
    std::uint32_t tick = 0;
    std::uint32_t remaining = 3 * 60 * 60;
    MatchPhase phase = MatchPhase::Waiting;
    bool interrupted = false;
};
void printMatchResult(const MatchFrame& frame);
class PrivateMatch;
class FacilityMatchClient final {
public:
    explicit FacilityMatchClient(const MatchRules& localRules);
    explicit FacilityMatchClient(std::uint16_t port);
    explicit FacilityMatchClient(novacore::net::DatagramEndpoint remote);
    ~FacilityMatchClient();
    // For remote command producers that use only authoritative snapshots.
    // Configure in the lobby. Inputs and acknowledgements still use the normal queue.
    void useAuthoritativeInput(bool enabled);
    [[nodiscard]] std::size_t pendingInputs() const;
    // An empty input polls snapshots and resends pending commands without predicting a new tick.
    void tick(std::optional<player::PlayerInputCommand> command,
              std::optional<std::uint32_t> presentedTick = {}, dev::GreyboxCollisionResult* predictedSweep = nullptr);
    void confirmMapReady();
    [[nodiscard]] bool isPrivateMatch() const { return static_cast<bool>(local_); }
    [[nodiscard]] unsigned slot() const;
    // Bits identify admitted human slots during Waiting. Zero until a fresh roster is available.
    [[nodiscard]] std::uint16_t lobbyMembers() const;
    [[nodiscard]] const MatchFrame& authoritative() const;
    [[nodiscard]] const Duelist& predicted() const;
    [[nodiscard]] const dev::GreyboxWorld* negotiatedWorld() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::unique_ptr<PrivateMatch> local_;
};
int runFacilityMatchServer(novacore::net::DatagramEndpoint bind,
    std::span<const MatchRules> rotation, bool singleRound, unsigned bots = 0,
    BotDifficulty difficulty = BotDifficulty::Normal);
int runFacilityMatchProbe(novacore::net::DatagramEndpoint remote);
std::optional<int> runMatchCommandLine(int argc, char** argv, bool dedicated,
    std::string& joinHost, std::uint16_t& joinPort);
}
