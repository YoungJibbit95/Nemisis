#pragma once

#include "nemisis/player/PlayerMotion.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player::motion {

inline void advanceVelocity(VelocityResponse& history, novacore::math::Vec3 velocity,
                            float rate, float seconds) {
    if (!(seconds > 0.F) || !std::isfinite(seconds)) return;
    if (!std::isfinite(velocity.x) || !std::isfinite(velocity.y) || !std::isfinite(velocity.z)) {
        history = {};
        return;
    }
    if (!history.initialized) {
        history = {velocity, {}, {}, true};
        return;
    }
    // Closed-form response to a piecewise constant velocity. A velocity
    // change dv produces dv * (e * t / 2)^2 * exp(-t), t = elapsed * rate.
    // Zero initial slope lets the hands finish the incoming pose. The
    // peak at t=2 survives subdivision without per-frame multipliers.
    const float t = std::min(rate * seconds, 64.F);
    const float decay = std::exp(-t);
    const auto delta = velocity - history.tracked;
    history.tracked = velocity - delta * decay;
    constexpr float scale = .25F * std::numbers::e_v<float> * std::numbers::e_v<float>;
    history.pulse = (history.pulse + (history.slope * 2.F + delta * t) * (scale * t)) * decay;
    history.slope = (history.slope + delta * t) * decay;
}

[[nodiscard]] inline float freeCarry(float ads) {
    const float a = std::clamp(ads, 0.F, 1.F);
    return (1.F - a) * (1.F - a) * (1.F + 2.F * a);
}

} // namespace nemisis::player::motion
