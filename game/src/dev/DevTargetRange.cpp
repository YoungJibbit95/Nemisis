#include "nemisis/dev/DevTargetRange.hpp"

#include "nemisis/dev/DevRangeSession.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace nemisis::dev {

namespace {

[[nodiscard]] float consume(float value, float deltaSeconds) {
    return std::max(0.0F, value - std::max(0.0F, deltaSeconds));
}

[[nodiscard]] float clamp01(float value) {
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] float approach(float current, float target, float rate, float deltaSeconds) {
    const float maxStep = std::max(0.0F, rate) * std::max(0.0F, deltaSeconds);
    if (current < target) {
        return std::min(target, current + maxStep);
    }
    return std::max(target, current - maxStep);
}

[[nodiscard]] float distance(novacore::math::Vec3 a, novacore::math::Vec3 b) {
    const auto delta = a - b;
    return std::sqrt(delta.lengthSquared());
}

[[nodiscard]] float lanePressureTarget(
    const DevTargetLane& lane,
    std::size_t laneIndex,
    std::size_t activeLaneIndex,
    novacore::math::Vec3 playerPosition) {
    if (lane.target.eliminated || lane.respawnSeconds > 0.0F) {
        return 0.0F;
    }

    const float rangePressure = clamp01((36.0F - distance(playerPosition, lane.target.position)) / 26.0F);
    const float activeBoost = laneIndex == activeLaneIndex ? 0.16F : 0.0F;
    const float woundedBoost = lane.target.maxHealth > 0.0F
        ? (1.0F - clamp01(lane.target.health / lane.target.maxHealth)) * 0.18F
        : 0.0F;
    return clamp01((clamp01(rangePressure + woundedBoost) * 0.84F) + activeBoost);
}

[[nodiscard]] DevTargetLane makeLane(
    std::string id,
    std::string displayName,
    novacore::math::Vec3 position,
    float maxHealth,
    float radiusMeters) {
    DevTargetLane lane{};
    lane.id = std::move(id);
    lane.displayName = std::move(displayName);
    lane.target.position = position;
    lane.target.maxHealth = maxHealth;
    lane.target.health = maxHealth;
    lane.target.radiusMeters = radiusMeters;
    return lane;
}

[[nodiscard]] std::size_t clampActiveIndex(const DevTargetRangeState& range) {
    if (range.lanes.empty()) {
        return 0U;
    }
    return std::min(range.activeLaneIndex, range.lanes.size() - 1U);
}

[[nodiscard]] std::optional<float> hitBoxDistance(
    const GreyboxPrimitive& box, const weapons::ShotTraceResult& shot) {
    // The visible range boxes use these same world-space centers and extents.
    float entry = 0.0F;
    float exit = shot.rangeMeters;
    const auto clipAxis = [&](float origin, float direction, float center, float halfSize) {
        const float local = origin - center;
        if (direction == 0.0F) {
            return std::abs(local) <= halfSize;
        }
        const float a = (-halfSize - local) / direction;
        const float b = (halfSize - local) / direction;
        entry = std::max(entry, std::min(a, b));
        exit = std::min(exit, std::max(a, b));
        return entry <= exit;
    };
    if (clipAxis(shot.origin.x, shot.direction.x, box.center.x, box.halfExtents.x) &&
        clipAxis(shot.origin.y, shot.direction.y, box.center.y, box.halfExtents.y) &&
        clipAxis(shot.origin.z, shot.direction.z, box.center.z, box.halfExtents.z)) {
        return entry;
    }
    return std::nullopt;
}

} // namespace

DevTargetRangeState makeDefaultDevTargetRange() {
    DevTargetRangeState range{};
    range.lanes.reserve(4U);
    range.lanes.push_back(makeLane(
        "left_15m",
        "LEFT 15M",
        {-5.5F, 1.45F, 15.0F},
        150.0F,
        0.72F));
    range.lanes.push_back(makeLane(
        "center_20m",
        "CENTER 20M",
        {0.0F, 1.65F, 18.0F},
        150.0F,
        0.85F));
    range.lanes.push_back(makeLane(
        "right_25m",
        "RIGHT 25M",
        {5.5F, 1.55F, 20.0F},
        150.0F,
        0.72F));
    range.lanes.push_back(makeLane(
        "upper_22m",
        "UPPER 22M",
        {0.0F, 2.60F, 16.5F},
        125.0F,
        0.58F));
    range.activeLaneIndex = 1U;
    return range;
}

DevTargetRangeState makeDevTargetRangeForDrillVariant(DevRangeDrillVariant variant) {
    switch (variant) {
    case DevRangeDrillVariant::RecoilControl: {
        DevTargetRangeState range{};
        range.lanes.reserve(3U);
        range.lanes.push_back(makeLane(
            "control_low_18m",
            "CONTROL LOW 18M",
            {-1.95F, 1.18F, 17.5F},
            225.0F,
            0.66F));
        range.lanes.push_back(makeLane(
            "control_center_20m",
            "CONTROL CENTER 20M",
            {0.0F, 1.62F, 18.75F},
            250.0F,
            0.70F));
        range.lanes.push_back(makeLane(
            "control_high_22m",
            "CONTROL HIGH 22M",
            {1.95F, 2.08F, 19.5F},
            225.0F,
            0.62F));
        range.activeLaneIndex = 1U;
        return range;
    }
    case DevRangeDrillVariant::SpeedClear: {
        DevTargetRangeState range{};
        range.lanes.reserve(5U);
        range.lanes.push_back(makeLane(
            "speed_left_close_12m",
            "SPEED L 12M",
            {-6.3F, 1.34F, 12.5F},
            95.0F,
            0.78F));
        range.lanes.push_back(makeLane(
            "speed_left_mid_16m",
            "SPEED LM 16M",
            {-3.0F, 1.55F, 15.75F},
            100.0F,
            0.74F));
        range.lanes.push_back(makeLane(
            "speed_center_18m",
            "SPEED C 18M",
            {0.0F, 1.62F, 17.75F},
            105.0F,
            0.76F));
        range.lanes.push_back(makeLane(
            "speed_right_mid_16m",
            "SPEED RM 16M",
            {3.0F, 1.55F, 15.75F},
            100.0F,
            0.74F));
        range.lanes.push_back(makeLane(
            "speed_right_close_12m",
            "SPEED R 12M",
            {6.3F, 1.34F, 12.5F},
            95.0F,
            0.78F));
        range.activeLaneIndex = 2U;
        return range;
    }
    case DevRangeDrillVariant::MovementLab:
        return {{}, 0, false};
    case DevRangeDrillVariant::Precision:
    case DevRangeDrillVariant::Count:
        break;
    }
    return makeDefaultDevTargetRange();
}

void ensureDevTargetRange(DevTargetRangeState& range) {
    if (range.lanes.empty()) {
        if (!range.useDefaultTargets) return;
        range = makeDefaultDevTargetRange();
        return;
    }
    range.activeLaneIndex = clampActiveIndex(range);
}

void resetDevTargetRange(DevTargetRangeState& range) {
    ensureDevTargetRange(range);
    for (auto& lane : range.lanes) {
        resetDebugTarget(lane.target);
        lane.respawnSeconds = 0.0F;
        lane.pressure01 = 0.0F;
        lane.threatSeconds = 0.0F;
        lane.pressureActive = false;
    }
    range.activeLaneIndex = clampActiveIndex(range);
}

void configureDevTargetRangeForDrillVariant(DevTargetRangeState& range, DevRangeDrillVariant variant) {
    range = makeDevTargetRangeForDrillVariant(variant);
}

const DevTargetLane* activeTargetLane(const DevTargetRangeState& range) {
    if (range.lanes.empty()) {
        return nullptr;
    }
    return &range.lanes[clampActiveIndex(range)];
}

DevTargetLane* activeTargetLane(DevTargetRangeState& range) {
    ensureDevTargetRange(range);
    if (range.lanes.empty()) {
        return nullptr;
    }
    return &range.lanes[clampActiveIndex(range)];
}

const DebugTargetState* activeTarget(const DevTargetRangeState& range) {
    const auto* lane = activeTargetLane(range);
    return lane == nullptr ? nullptr : &lane->target;
}

DevRangeShotContact traceDevRangeShot(const DevTargetRangeState& range,
    const weapons::ShotTraceResult& shot, std::span<const GreyboxPrimitive> geometry) {
    DevRangeShotContact contact{shot.rangeMeters, std::nullopt};
    float bestDistance = std::numeric_limits<float>::max();
    for (const auto& box : geometry) {
        if (!box.blocksMovement) {
            continue;
        }
        if (const auto distance = hitBoxDistance(box, shot); distance && *distance < bestDistance) {
            bestDistance = *distance;
            contact.distanceMeters = *distance;
        }
    }
    for (std::size_t index = 0; index < range.lanes.size(); ++index) {
        const auto& lane = range.lanes[index];
        const auto trace = traceShotToDebugTarget(lane.target, shot);
        if (!trace.hit || trace.distanceMeters >= bestDistance) {
            continue;
        }
        bestDistance = trace.distanceMeters;
        contact = {bestDistance, index, trace.zone};
    }
    return contact;
}

DevTargetRangeHitResult applyShotToDevTargetRange(DevTargetRangeState& range,
    const weapons::ShotTraceResult& shot, const DevRangeShotContact& contact) {
    DevTargetRangeHitResult result{};
    if (!contact.targetLane || *contact.targetLane >= range.lanes.size()) {
        return result;
    }
    const auto bestIndex = *contact.targetLane;
    auto& lane = range.lanes[bestIndex];
    result.targetHit = applyShotToDebugTarget(lane.target, shot);
    if (!result.targetHit.hit) {
        return result;
    }
    range.activeLaneIndex = bestIndex;
    result.hit = true;
    result.laneIndex = bestIndex;
    result.laneId = lane.id;
    result.laneName = lane.displayName;
    return result;
}

DevTargetRangeHitResult applyShotToDevTargetRange(DevTargetRangeState& range, const weapons::ShotTraceResult& shot) {
    ensureDevTargetRange(range);
    return applyShotToDevTargetRange(range, shot, traceDevRangeShot(range, shot, {}));
}

void beginTargetLaneRespawn(
    DevTargetRangeState& range,
    std::size_t laneIndex,
    float respawnDelaySeconds) {
    ensureDevTargetRange(range);
    if (laneIndex >= range.lanes.size()) {
        return;
    }
    range.lanes[laneIndex].respawnSeconds = std::max(0.0F, respawnDelaySeconds);
}

std::uint32_t tickDevTargetRangeRespawns(
    DevTargetRangeState& range,
    float deltaSeconds) {
    ensureDevTargetRange(range);

    std::uint32_t respawned = 0;
    for (auto& lane : range.lanes) {
        if (lane.respawnSeconds <= 0.0F) {
            continue;
        }

        lane.respawnSeconds = consume(lane.respawnSeconds, deltaSeconds);
        if (lane.respawnSeconds <= 0.0F) {
            resetDebugTarget(lane.target);
            ++respawned;
        }
    }
    return respawned;
}

float nextTargetRespawnSeconds(const DevTargetRangeState& range) {
    float next = 0.0F;
    for (const auto& lane : range.lanes) {
        if (lane.respawnSeconds <= 0.0F) {
            continue;
        }
        next = next <= 0.0F ? lane.respawnSeconds : std::min(next, lane.respawnSeconds);
    }
    return next;
}

std::size_t totalTargetCount(const DevTargetRangeState& range) {
    return range.lanes.size();
}

std::size_t aliveTargetCount(const DevTargetRangeState& range) {
    return static_cast<std::size_t>(std::count_if(
        range.lanes.begin(),
        range.lanes.end(),
        [](const DevTargetLane& lane) {
            return !lane.target.eliminated;
        }));
}

std::size_t eliminatedTargetCount(const DevTargetRangeState& range) {
    return totalTargetCount(range) - aliveTargetCount(range);
}

void updateDevTargetRangePressure(
    DevTargetRangeState& range,
    novacore::math::Vec3 playerPosition,
    float deltaSeconds) {
    ensureDevTargetRange(range);

    const float dt = std::clamp(deltaSeconds, 0.0F, 0.25F);
    const auto activeIndex = clampActiveIndex(range);
    for (std::size_t index = 0; index < range.lanes.size(); ++index) {
        auto& lane = range.lanes[index];
        const float target = lanePressureTarget(lane, index, activeIndex, playerPosition);
        const bool activeLane = index == activeIndex;
        const float riseRate = activeLane ? 3.7F : 2.15F;
        const float rate = target > lane.pressure01 ? riseRate : 1.65F;
        lane.pressure01 = approach(lane.pressure01, target, rate, dt);
        lane.pressureActive = lane.pressure01 > 0.08F;
        lane.threatSeconds = lane.pressureActive
            ? lane.threatSeconds + dt
            : consume(lane.threatSeconds, dt * 2.0F);
    }
}

DevTargetLanePressureSample strongestDevTargetRangePressure(const DevTargetRangeState& range) {
    DevTargetLanePressureSample sample{};
    float bestPressure = 0.0F;
    for (std::size_t index = 0; index < range.lanes.size(); ++index) {
        const auto& lane = range.lanes[index];
        if (!lane.pressureActive || lane.pressure01 <= bestPressure) {
            continue;
        }
        bestPressure = lane.pressure01;
        sample.active = true;
        sample.laneIndex = index;
        sample.laneId = lane.id;
        sample.laneName = lane.displayName;
        sample.targetPosition = lane.target.position;
        sample.pressure01 = lane.pressure01;
        sample.threatSeconds = lane.threatSeconds;
    }

    if (sample.active) {
        const float lethalBand = clamp01((sample.pressure01 - 0.60F) / 0.40F);
        sample.damagePerSecond = lethalBand * (8.0F + (sample.threatSeconds * 2.25F));
    }
    return sample;
}

} // namespace nemisis::dev
