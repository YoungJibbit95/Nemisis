#pragma once

#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/net/LoreMatchLayout.hpp"
#include "nemisis/weapons/WeaponShot.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>

namespace nemisis::net {

enum class MatchMap : std::uint8_t { OuterFacility = 0, DevRange = 1, Helion = 2, Nysa = 3, Aurelia = 4 };
enum class MatchMode : std::uint8_t { Duel, TeamDeathmatch };
inline constexpr unsigned maxMatchPlayers = 12;
inline constexpr std::uint32_t maxRewindTicks = 12;
inline constexpr char kAureliaMatchMapPath[] = "configs/maps/aurelia-reference.world.json";

struct MatchRules {
    MatchMap map = MatchMap::OuterFacility;
    MatchMode mode = MatchMode::Duel;
    unsigned teamSize = 1;
    std::uint32_t scoreLimit = 10;
    std::uint32_t durationTicks = 3 * 60 * 60;
};

[[nodiscard]] bool validMatchRules(const MatchRules& rules, const LoreMatchLayout* layout = nullptr);
[[nodiscard]] std::string_view matchMapName(MatchMap map);
[[nodiscard]] std::optional<MatchMap> parseMatchMap(std::string_view slug);
[[nodiscard]] const dev::PrototypeMap* matchPrototype(MatchMap map);
[[nodiscard]] bool matchUsesLayoutFingerprint(MatchMap map);

// Some Studio builds extend authored worlds with oriented mesh colliders.
// Use the same optional geometry for shots, routes and layout agreement.
template<class World>
[[nodiscard]] std::span<const novacore::physics::StaticCollider> matchExtraColliders(const World& world) {
    // Prototype arenas use their own layout and authored cover only.
    if (!world.authored) return {};
    if constexpr (requires { world.studioColliders; }) return world.studioColliders;
    else return {};
}

struct Duelist;
struct MatchFrame;

class InvalidMatchSpawn final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class MatchArena final {
public:
    explicit MatchArena(MatchMap map);
    [[nodiscard]] bool supports(const MatchRules& rules) const;
    [[nodiscard]] std::uint64_t layoutFingerprint() const { return layoutFingerprint_; }
    [[nodiscard]] const dev::GreyboxWorld& world() const { return world_; }
    [[nodiscard]] float obstructionDistance(const weapons::ShotTraceResult& shot) const;
    void spawn(Duelist& actor, unsigned slot) const;
    void startRoster(MatchFrame& frame) const;
    [[nodiscard]] bool respawn(MatchFrame& frame, unsigned slot) const;
    std::optional<weapons::ShotTraceResult> simulate(Duelist& actor, const player::PlayerInputCommand& input,
        dev::GreyboxCollisionResult* movementSweep = nullptr) const;
    void record(const MatchFrame& frame);
    void clearRewindHistory();
    void resolveShot(MatchFrame& frame, unsigned shooter, const weapons::ShotTraceResult& shot,
                     std::uint32_t viewedTick);

private:
    [[nodiscard]] LoreDuelSpawn home(unsigned slot, MatchMode mode, unsigned teamSize = 1) const;
    [[nodiscard]] bool clearsSpawn(novacore::math::Vec3 feet) const;
    void resetLife(Duelist& actor, const LoreDuelSpawn& point) const;
    struct HitPose {
        novacore::math::Vec3 feet{};
        float yawDegrees = 0;
        float heightScale = 1;
        std::uint32_t spawnTick = 0;
        bool alive = false;
    };
    struct HistoryFrame {
        std::uint32_t tick = 0;
        std::array<HitPose, maxMatchPlayers> poses{};
        bool recorded = false;
    };
    // One confirmed impact per victim. Keep it across the 90-tick death
    // interval without extending the rewind window or the replicated frame.
    struct RecentImpact {
        novacore::math::Vec3 feet{};
        std::uint32_t tick = 0;
    };

    MatchMap map_;
    dev::GreyboxWorld world_;
    std::optional<LoreMatchLayout> layout_;
    std::uint64_t layoutFingerprint_ = 0;
    novacore::physics::PhysicsWorld collision_;
    movement::MovementSystem motor_;
    weapons::WeaponDefinition rifle_;
    weapons::WeaponDefinition sidearm_;
    std::array<HistoryFrame, maxRewindTicks + 1> history_{};
    std::array<RecentImpact, maxMatchPlayers> impacts_{};
};

} // namespace nemisis::net
