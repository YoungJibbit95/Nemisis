#pragma once

#include "nemisis/dev/DebugTarget.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"

#include "novacore/math/Types.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <cstdint>
#include <string>
#include <vector>

namespace nemisis::dev {

enum class DevRangeDrillVariant : std::uint8_t;

struct DevTargetLane final {
    std::string id;
    std::string displayName;
    DebugTargetState target{};
    float respawnSeconds = 0.0F;
    float pressure01 = 0.0F;
    float threatSeconds = 0.0F;
    bool pressureActive = false;
};

struct DevTargetRangeState final {
    std::vector<DevTargetLane> lanes;
    std::size_t activeLaneIndex = 0;
    bool useDefaultTargets = true;
};

struct DevTargetLanePressureSample final {
    bool active = false;
    std::size_t laneIndex = 0;
    std::string laneId;
    std::string laneName;
    novacore::math::Vec3 targetPosition{};
    float pressure01 = 0.0F;
    float threatSeconds = 0.0F;
    float damagePerSecond = 0.0F;
};

struct DevTargetRangeHitResult final {
    bool hit = false;
    std::size_t laneIndex = 0;
    std::string laneId;
    std::string laneName;
    DebugTargetHitResult targetHit{};
};

struct DevRangeShotContact final {
    float distanceMeters = 0.0F;
    std::optional<std::size_t> targetLane;
    player::DamageZone zone = player::DamageZone::Body;
};

[[nodiscard]] DevRangeShotContact traceDevRangeShot(
    const DevTargetRangeState& range, const weapons::ShotTraceResult& shot,
    std::span<const GreyboxPrimitive> geometry);

[[nodiscard]] DevTargetRangeState makeDefaultDevTargetRange();
[[nodiscard]] DevTargetRangeState makeDevTargetRangeForDrillVariant(DevRangeDrillVariant variant);

void ensureDevTargetRange(DevTargetRangeState& range);
void resetDevTargetRange(DevTargetRangeState& range);
void configureDevTargetRangeForDrillVariant(DevTargetRangeState& range, DevRangeDrillVariant variant);

[[nodiscard]] const DevTargetLane* activeTargetLane(const DevTargetRangeState& range);
[[nodiscard]] DevTargetLane* activeTargetLane(DevTargetRangeState& range);
[[nodiscard]] const DebugTargetState* activeTarget(const DevTargetRangeState& range);

[[nodiscard]] DevTargetRangeHitResult applyShotToDevTargetRange(
    DevTargetRangeState& range,
    const weapons::ShotTraceResult& shot);

[[nodiscard]] DevTargetRangeHitResult applyShotToDevTargetRange(
    DevTargetRangeState& range, const weapons::ShotTraceResult& shot, const DevRangeShotContact& contact);

void beginTargetLaneRespawn(
    DevTargetRangeState& range,
    std::size_t laneIndex,
    float respawnDelaySeconds);

[[nodiscard]] std::uint32_t tickDevTargetRangeRespawns(
    DevTargetRangeState& range,
    float deltaSeconds);

[[nodiscard]] float nextTargetRespawnSeconds(const DevTargetRangeState& range);
[[nodiscard]] std::size_t totalTargetCount(const DevTargetRangeState& range);
[[nodiscard]] std::size_t aliveTargetCount(const DevTargetRangeState& range);
[[nodiscard]] std::size_t eliminatedTargetCount(const DevTargetRangeState& range);
void updateDevTargetRangePressure(
    DevTargetRangeState& range,
    novacore::math::Vec3 playerPosition,
    float deltaSeconds);
[[nodiscard]] DevTargetLanePressureSample strongestDevTargetRangePressure(const DevTargetRangeState& range);

} // namespace nemisis::dev
