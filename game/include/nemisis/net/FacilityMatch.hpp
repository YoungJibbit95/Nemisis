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
#include <string_view>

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
struct MatchPopulation {
    unsigned humans{}, ready{}, bots{};
    bool operator==(const MatchPopulation&) const = default;
};
struct MatchSeries {
    unsigned index{}, count{}; // One-based position in the host's cyclic schedule.
    MatchRules next{};
    unsigned nextBots{}, humans{}, replayVotes{}, nextVotes{};
    [[nodiscard]] bool roomForAll() const { return humans <= 2 * next.teamSize; }
};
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
    // Interactive joins verify the current wire version and round before
    // acquiring a seat. A zero round requests the current host round.
    void verifyServer(std::uint64_t expectedRound = 0);
    // Opt in for interactive hosted matches. Single-round probes stay terminal.
    void enableRematch();
    [[nodiscard]] bool rematchAvailable() const;
    [[nodiscard]] bool rematchReady() const;
    void setRematchReady(bool ready);
    [[nodiscard]] std::optional<MatchSeries> series() const;
    [[nodiscard]] bool nextRoundReady() const;
    void setNextRoundReady(bool ready);
    [[nodiscard]] bool isPrivateMatch() const { return static_cast<bool>(local_); }
    [[nodiscard]] unsigned slot() const;
    // Bits identify occupied seats during Waiting. Zero until a fresh roster is available.
    [[nodiscard]] std::uint16_t lobbyMembers() const;
    [[nodiscard]] std::optional<MatchPopulation> population() const;
    [[nodiscard]] std::string_view connectionStatus() const;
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
    BotDifficulty difficulty = BotDifficulty::Normal, unsigned fillAfterSeconds = 0,
    std::span<const unsigned> seriesBots = {});
int runFacilityMatchProbe(novacore::net::DatagramEndpoint remote);
std::optional<int> runMatchCommandLine(int argc, char** argv, bool dedicated,
    std::string& joinHost, std::uint16_t& joinPort, std::uint64_t* joinRound = nullptr);
}
