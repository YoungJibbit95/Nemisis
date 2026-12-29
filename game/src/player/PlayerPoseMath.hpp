#pragma once

#include "novacore/animation/AnimationTypes.hpp"

#include <cmath>
#include <optional>

namespace nemisis::player::pose_detail {

[[nodiscard]] inline float dot(novacore::math::Vec3 a, novacore::math::Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

[[nodiscard]] inline novacore::math::Vec3 cross(novacore::math::Vec3 a, novacore::math::Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

[[nodiscard]] inline novacore::math::Vec3 unit(novacore::math::Vec3 v) {
    const auto length = std::sqrt(v.lengthSquared());
    return length > 1e-6F ? v * (1.0F / length) : novacore::math::Vec3{};
}

using novacore::math::Vec3;

// Directions include the inverse scale of the authored frame. In particular,
// transposing the palm frame would move the wrist pivot on the split sleeve.
struct InverseBasis {
    Vec3 x, y, z;

    [[nodiscard]] static std::optional<InverseBasis> from(const novacore::animation::Mat4& frame) {
        using novacore::animation::transformDirection;
        const auto i = transformDirection(frame, {1, 0, 0});
        const auto j = transformDirection(frame, {0, 1, 0});
        const auto k = transformDirection(frame, {0, 0, 1});
        const auto a = cross(j, k);
        const float det = dot(i, a);
        if (!std::isfinite(det) || std::abs(det) <= 1.e-12F) return std::nullopt;
        const float inverse = 1.F / det;
        return InverseBasis{a * inverse, cross(k, i) * inverse, cross(i, j) * inverse};
    }

    [[nodiscard]] Vec3 operator()(Vec3 v) const {
        return {dot(v, x), dot(v, y), dot(v, z)};
    }
};

} // namespace nemisis::player::pose_detail
