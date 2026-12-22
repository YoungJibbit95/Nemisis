#pragma once

#include "nemisis/dev/GreyboxWorld.hpp"

#include <cmath>
#include <numbers>

namespace nemisis::dev {

// Studio boxes use Cover so their tops can still support feet and mantles.
// Classify only the face under the capsule, without changing the solid's kind.
[[nodiscard]] inline bool canRunAlongFace(
    GreyboxPrimitiveKind kind, novacore::math::Vec3 center, novacore::math::Vec3 half,
    novacore::math::Vec3 normal, float feetY, float yawDegrees = 0.F) {
    if (kind == GreyboxPrimitiveKind::WallRunPanel) return true;
    if (kind != GreyboxPrimitiveKind::Wall && kind != GreyboxPrimitiveKind::Cover) return false;

    // Require a two-metre-high solid, support at hip level and 2.4 m of usable
    // wall along the tangent. The short end of a long wall is not a runway.
    if (half.y < 1.F || std::abs(feetY + .9F - center.y) > half.y) return false;
    if (yawDegrees != 0.F) {
        const float angle = yawDegrees * (std::numbers::pi_v<float> / 180.F);
        const float c = std::cos(angle), s = std::sin(angle);
        normal = {c * normal.x - s * normal.z, normal.y, s * normal.x + c * normal.z};
    }
    return (std::abs(normal.x) >= .98F && half.z >= 1.2F) ||
           (std::abs(normal.z) >= .98F && half.x >= 1.2F);
}

} // namespace nemisis::dev
