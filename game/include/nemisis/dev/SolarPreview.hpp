#pragma once

#include "nemisis/dev/SurfaceWeather.hpp"
#include "novacore/render/DaylightWeather.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace nemisis::dev {

// Session-only presentation clock. The authoritative match never observes it.
class SolarPreview final {
public:
    enum Control { Mode, Time, Speed, Front, Blend, Pause, Restore, Surfaces, Count };
    using State = novacore::render::WeatherState;
    static constexpr std::array names{"Clear", "High cloud", "Mist", "Rain", "Snow", "After rain"};
    static constexpr std::array<State, names.size()> fronts{{
        {.09F, .08F, 0, 0, 0, .7F}, {.65F, .19F, 0, 0, 0, 1.2F},
        {.88F, .95F, 0, .18F, 0, .18F}, {.97F, .78F, 1, .95F, 0, 2.6F},
        {.98F, .69F, .75F, .04F, .94F, .55F}, {.48F, .3F, 0, .68F, 0, .85F}
    }};
    static constexpr std::array speeds{0, 60, 300, 1200, 3600};
    static constexpr std::array blends{0, 2, 8, 20, 40};

    void seek(int quarter) {
        ramp_ = 0;
        hour_ = .25 * std::clamp(quarter, 0, 95);
        enabled_ = cut_ = true;
    }

    // Cross the low-sun band continuously when entering dusk or returning
    // to clear daylight. A frozen clock still gives an instant reference.
    void preset(int index) {
        constexpr std::array weather{0, 2, 3, 4, 1, 0, 0};
        constexpr std::array hours{12., 7., 14., 11., 18.5, 0., 19.25};
        if (index < 0 || index >= static_cast<int>(hours.size())) return;
        const auto prior = sample();
        if (!paused_ && (index == 6 || (index == 0 && enabled_ && (hour_ > 18. || ramp_ > 0)))) {
            fromHour_ = enabled_ ? hour_ : 16.25;
            hour_ = fromHour_;
            targetHour_ = hours[index];
            // The Night preset is midnight. Reach dusk across midnight
            // without sweeping through sunrise and noon on the way.
            if (targetHour_ - fromHour_ > 12.) fromHour_ += 24.;
            ramp_ = 4.;
            cut_ |= !enabled_;
            enabled_ = true;
        } else {
            seek(static_cast<int>(hours[index] * 4));
        }
        front_ = weather[index];
        speed_ = 0;
        transition_ = {ramp_ > 0 ? prior.weather : fronts[front_], fronts[front_], seconds_, ramp_,
                       prior.sky.cloudSeconds};
    }

    void adjust(int row, int direction) {
        const auto step = [direction](int i, std::size_t count) {
            const int n = static_cast<int>(count);
            return (i + (direction > 0 ? 1 : n - 1)) % n;
        };
        switch (row) {
        case Mode: enabled_ = !enabled_; cut_ = true; break;
        case Time:
            ramp_ = 0;
            hour_ = std::fmod(hour_ + (direction > 0 ? .25 : 23.75), 24.);
            enabled_ = cut_ = true;
            break;
        case Speed:
            ramp_ = 0;
            speed_ = step(speed_, speeds.size());
            if (!enabled_) cut_ = true;
            enabled_ = true;
            break;
        case Front: {
            const auto prior = sample();
            front_ = step(front_, fronts.size());
            transition_ = {prior.weather, fronts[front_], seconds_, paused_ ? 0. : static_cast<double>(blends[blend_]),
                           prior.sky.cloudSeconds};
            if (!enabled_ || paused_ || !blends[blend_]) cut_ = true;
            enabled_ = true;
            break;
        }
        case Blend: blend_ = step(blend_, blends.size()); break;
        case Pause: paused_ = !paused_; break;
        case Restore: restore(); break;
        default: break;
        }
    }

    SurfaceLevels advance(double dt, SurfaceLevels config, SurfaceStatus status) {
        // Lack of receiving meshes must not turn off the sky.
        active_ = enabled_ && (status == SurfaceStatus::Live || status == SurfaceStatus::NoReceivers ||
                               status == SurfaceStatus::MaterialsOff);
        if (!active_) return config;
        if (!paused_ && std::isfinite(dt) && dt > 0) {
            seconds_ += dt;
            if (ramp_ > 0) {
                ramp_ = std::max(0., ramp_ - dt);
                const double t = 1. - ramp_ / 4.;
                hour_ = std::fmod(std::lerp(fromHour_, targetHour_, t * t * (3. - 2. * t)), 24.);
            } else if (speeds[speed_] != 0)
                hour_ = std::fmod(hour_ + dt * 24.0 / speeds[speed_], 24.0);
        }
        evaluated_ = sample();
        return {evaluated_.weather.wetness, evaluated_.weather.snow};
    }

    // Call once on a freshly extracted frame. Clear history on discrete
    // switches only. The normal clock runs without invalidating accumulation.
    void apply(novacore::render::RenderFrameInfo& frame) {
        if (active_) {
            std::erase_if(frame.worldMeshes, [](const auto& mesh) { return mesh.skyPanorama; });
            novacore::render::applyDaylightWeather(frame, evaluated_);
        }
        if (active_ != presented_ || (active_ && cut_)) frame.resetTemporalHistory = true;
        presented_ = active_;
        cut_ = false;
    }

    [[nodiscard]] bool enabled() const { return enabled_; }
    [[nodiscard]] float seconds() const { return static_cast<float>(std::fmod(seconds_, 120.)); }
    [[nodiscard]] bool paused() const { return paused_; }
    [[nodiscard]] bool active() const { return active_; }
    [[nodiscard]] int minutes() const { return static_cast<int>(hour_ * 60) % 1440; }
    [[nodiscard]] int speed() const { return speeds[speed_]; }
    [[nodiscard]] int blend() const { return blends[blend_]; }
    [[nodiscard]] const char* front() const { return names[front_]; }
    [[nodiscard]] const auto& current() const { return evaluated_; }
    void restore() {
        const bool previous = presented_;
        *this = {};
        presented_ = previous;
    }

private:
    [[nodiscard]] novacore::render::DaylightSample sample() const {
        return novacore::render::sampleDaylightWeather(
            {.startHour = hour_, .dayDurationSeconds = 0.0}, transition_, seconds_);
    }

    bool enabled_ = false, active_ = false, paused_ = false, presented_ = false, cut_ = false;
    double hour_ = 17.75, seconds_ = 0;
    double ramp_ = 0, fromHour_ = 0, targetHour_ = 0;
    int speed_ = 0, front_ = 0, blend_ = 2;
    novacore::render::WeatherTransition transition_{fronts.front(), fronts.front()};
    novacore::render::DaylightSample evaluated_{};
};

} // namespace nemisis::dev
