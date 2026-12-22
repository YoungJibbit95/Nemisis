#include "nemisis/weapons/WeaponShot.hpp"
#include "MovementSpread.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace nemisis::weapons {

namespace {

constexpr float kPi = 3.14159265358979323846F;

[[nodiscard]] std::uint32_t hashString(const std::string& value) {
    std::uint32_t hash = 2166136261U;
    for (const char character : value) {
        hash ^= static_cast<std::uint8_t>(character);
        hash *= 16777619U;
    }
    return hash;
}

[[nodiscard]] std::uint32_t nextRandom(std::uint32_t& state) {
    state ^= state << 13U;
    state ^= state >> 17U;
    state ^= state << 5U;
    return state;
}

[[nodiscard]] float signedUnitRandom(std::uint32_t& state) {
    constexpr float scale = 1.0F / static_cast<float>(0x7fffffffU);
    const auto value = nextRandom(state) & 0x7fffffffU;
    return (static_cast<float>(value) * scale * 2.0F) - 1.0F;
}

[[nodiscard]] float degreesToRadians(float degrees) {
    return degrees * (kPi / 180.0F);
}

[[nodiscard]] novacore::math::Vec3 normalized(novacore::math::Vec3 value) {
    const float lengthSquared = value.lengthSquared();
    if (lengthSquared <= 0.000001F) {
        return novacore::math::Vec3{0.0F, 0.0F, 1.0F};
    }

    const float inverseLength = 1.0F / std::sqrt(lengthSquared);
    return value * inverseLength;
}

} // namespace

ShotTraceResult buildShotTrace(
    const WeaponDefinition& definition,
    const ShotTraceRequest& request) {
    const float adsAlpha = std::clamp(request.adsAlpha, 0.0F, 1.0F);
    const float baseSpreadDegrees =
        (definition.hipSpreadDegrees * (1.0F - adsAlpha)) +
        (definition.adsSpreadDegrees * adsAlpha);
    const float movementSpreadDegrees = movementSpread(definition, request.movementSpeed, adsAlpha,
        request.airborne, request.sprinting);
    const float spreadDegrees = std::max(0.0F, baseSpreadDegrees + movementSpreadDegrees);

    std::uint32_t randomState =
        request.seed ^
        (request.shotIndex * 0x9E3779B9U) ^
        hashString(definition.id);

    const float spreadYaw = signedUnitRandom(randomState) * spreadDegrees;
    const float spreadPitch = signedUnitRandom(randomState) * spreadDegrees;
    const auto offset = [&](std::optional<float> runtime, float perShot) {
        if (runtime && std::isfinite(*runtime)) return *runtime;
        return perShot * static_cast<float>(request.shotIndex);
    };
    const float recoilYaw = offset(request.recoilYawDegrees, definition.recoilYawPerShotDegrees);
    const float recoilPitch = offset(request.recoilPitchDegrees, definition.recoilPitchPerShotDegrees);

    const float yawRadians = degreesToRadians(spreadYaw + recoilYaw);
    const float pitchRadians = degreesToRadians(spreadPitch + recoilPitch);

    const auto forward = normalized(request.forward);
    const float horizontalLength = std::hypot(forward.x, forward.z);
    const auto yawAxis = horizontalLength > 0.000001F
        ? novacore::math::Vec3{forward.z / horizontalLength, 0.0F, -forward.x / horizontalLength}
        : novacore::math::Vec3{1.0F, 0.0F, 0.0F};
    const novacore::math::Vec3 pitchAxis{
        forward.y * yawAxis.z, forward.z * yawAxis.x - forward.x * yawAxis.z, -forward.y * yawAxis.x};
    const auto yawed = forward * std::cos(yawRadians) + yawAxis * std::sin(yawRadians);
    const auto direction = normalized(yawed * std::cos(pitchRadians) + pitchAxis * std::sin(pitchRadians));

    ShotTraceResult result{};
    result.origin = request.origin;
    result.direction = direction;
    result.rangeMeters = definition.maxRangeMeters;
    result.damage = definition.damage.closeDamage;
    result.spreadDegrees = spreadDegrees;
    result.recoilPitchDegrees = recoilPitch;
    result.recoilYawDegrees = recoilYaw;
    result.seed = request.seed;
    result.shotIndex = request.shotIndex;
    return result;
}

} // namespace nemisis::weapons
