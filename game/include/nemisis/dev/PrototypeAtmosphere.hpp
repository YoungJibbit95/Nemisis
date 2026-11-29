#pragma once

#include "novacore/math/Types.hpp"

#include <array>
#include <cmath>
#include <string_view>

namespace nemisis::dev {

// Scenic traffic stays beyond the traversable volume. Time follows the render
// interpolation clock so neither simulation state nor collision depends on it.
struct PrototypeAtmospherePose final {
    novacore::math::Vec3 position{};
    float yaw{}, pitch{}, roll{}, skyYaw{};
};

inline PrototypeAtmospherePose prototypeAtmosphere(std::string_view slug, float seconds) {
    struct Path {
        std::string_view slug;
        novacore::math::Vec3 center;
        float radiusX, radiusZ, rise, period, phase, bank;
    };
    static constexpr std::array<Path, 7> paths{{
        {"helion", {0, 21, 45}, 54, 19, 2, 115, -.3F, 2},
        {"kairon", {2, 24, 11}, 33, 17, 1.8F, 97, 1.6F, 1},
        {"orison", {0, 18, 35}, 51, 31, 3, 76, .32F, 8},
        {"nysa", {8, 36, 61}, 47, 14, 2.8F, 88, .30F, 6},
        {"khepra", {0, 26, 28}, 69, 32, 4, 121, .55F, 2},
        {"boreas", {-6, 20, 21}, 31, 13, 1.6F, 148, -.4F, 3},
        {"umbra", {1, 28, 38}, 47, 23, 4.1F, 102, 1.1F, 17},
    }};
    for (const auto& path : paths) {
        if (path.slug != slug) continue;
        constexpr float tau = 6.283185307F;
        constexpr float degrees = 360.F / tau;
        const float angle = path.phase + std::fmod(seconds, path.period) * tau / path.period;
        const float x = std::sin(angle);
        const float z = std::cos(angle);
        PrototypeAtmospherePose pose{};
        pose.position = path.center + novacore::math::Vec3{
            path.radiusX * x, path.rise * std::sin(2.F * angle), path.radiusZ * z};
        pose.yaw = std::atan2(path.radiusX * z, -path.radiusZ * x) * degrees;
        pose.roll = path.bank * std::sin(angle + .6F);
        pose.pitch = 2.3F * std::cos(2.F * angle);
        // Celestial parallax only. Terrestrial skylines stay fixed to the map.
        if (slug == "umbra" || slug == "helion") pose.skyYaw = .5F * std::sin(angle);
        return pose;
    }
    return {};
}

// Two small escorts break formation on different periods, then cross the
// corvette's wake. Keep all three in the distant sky above the playable roof.
inline PrototypeAtmospherePose nysaEscort(float seconds, unsigned index) {
    const float side = index == 0 ? -1.F : 1.F;
    const float speed = index == 0 ? .129F : .115F;
    const float a = seconds * speed + (index == 0 ? .04F : .71F);
    const float x = std::sin(a), z = std::cos(a);
    const float climb = side * 3.7F * std::sin(2.F * a);
    return {{9.F + 46.F * x, 36.F + side * 4.7F + climb, 60.F + 17.F * z},
        std::atan2(46.F * z, -17.F * x) * 57.29578F,
        std::atan2(side * 7.4F * std::cos(2.F*a), std::hypot(46.F*z,17.F*x)) * 57.29578F,
        side * 21.F * std::sin(a + .9F), 0};
}

} // namespace nemisis::dev

