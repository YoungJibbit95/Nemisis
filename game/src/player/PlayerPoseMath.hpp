#pragma once

#include "novacore/animation/AnimationTypes.hpp"

#include <cmath>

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

} // namespace nemisis::player::pose_detail
