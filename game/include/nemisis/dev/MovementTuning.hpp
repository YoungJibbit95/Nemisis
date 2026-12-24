#pragma once

#include "nemisis/movement/MovementTuning.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace nemisis::dev {

// Only the local fixed tick reads this overlay. Untouched fields follow config reloads.
class MovementPreview final {
    using Tuning = movement::MovementTuning;
public:
    struct Slider {
        const char* name;
        float Tuning::* field;
        float low, high, step;
    };
    static constexpr std::array sliders{
        Slider{"Gravity (m/s2)", &Tuning::gravity, -36, -10, .5F},
        Slider{"Jump (m/s)", &Tuning::jumpVelocity, 4, 10, .05F},
        Slider{"Double jump (m/s)", &Tuning::doubleJumpImpulse, 4, 10, .05F},
        Slider{"Ground accel", &Tuning::groundAcceleration, 15, 80, 1},
        Slider{"Ground friction", &Tuning::groundFriction, 2, 16, .25F},
        Slider{"Air accel", &Tuning::airAcceleration, 4, 36, .5F},
        Slider{"Slide friction", &Tuning::slideFriction, 2, 14, .25F}
    };
    static constexpr int count = static_cast<int>(sliders.size());

    void setSource(const Tuning* config) {
        enabled_ = config != nullptr;
        if (config) base_ = *config;
        else reset();
    }
    bool enabled() const { return enabled_; }
    void reset() { overrides_ = {}; }
    bool edited(int i) const { return overrides_[i].has_value(); }
    float value(int i) const { return overrides_[i].value_or(base_.*sliders[i].field); }
    float fraction(int i, float value) const {
        const auto& s = sliders[i];
        return std::clamp((value - s.low) / (s.high - s.low), 0.F, 1.F);
    }
    float marker(int i) const { return fraction(i, base_.*sliders[i].field); }
    void setFraction(int i, float position) {
        if (!enabled_ || !std::isfinite(position)) return;
        const auto& s = sliders[i];
        const float span = s.high - s.low;
        const float steps = std::round(std::clamp(position, 0.F, 1.F) * span / s.step);
        overrides_[i] = std::clamp(s.low + s.step * steps, s.low, s.high);
    }
    void nudge(int i, int direction) {
        setFraction(i, fraction(i, value(i) + direction * sliders[i].step));
    }
    Tuning apply(Tuning tuning) const {
        for (int i = 0; i < count; ++i)
            if (edited(i)) tuning.*sliders[i].field = *overrides_[i];
        return tuning;
    }
private:
    Tuning base_{};
    bool enabled_ = false;
    std::array<std::optional<float>, count> overrides_{};
};
} // namespace nemisis::dev
