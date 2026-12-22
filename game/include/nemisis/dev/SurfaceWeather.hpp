#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace nemisis::dev {

struct SurfaceLevels {
    float rainFilm = 0;
    float snowCover = 0;
};

enum class SurfaceLayer { Rain, Snow };
enum class SurfaceStatus { LocalMapRequired, Match, EffectsOff, MaterialsOff, NoReceivers, Live };

[[nodiscard]] constexpr SurfaceStatus surfaceStatus(bool authoredWorldVisible, bool match,
                                                    bool effectsAllowed, bool hasReceivers) {
    if (match) return SurfaceStatus::Match;
    if (!authoredWorldVisible) return SurfaceStatus::LocalMapRequired;
    if (!effectsAllowed) return SurfaceStatus::EffectsOff;
    return hasReceivers ? SurfaceStatus::Live : SurfaceStatus::NoReceivers;
}

// Config is authoritative until a particular channel is edited. These overrides
// have the same lifetime as the rest of the developer console, never the profile.
class SurfaceWeather final {
public:
    [[nodiscard]] float target(SurfaceLayer layer) const { return channel(layer).target(); }
    [[nodiscard]] float current(SurfaceLayer layer) const { return static_cast<float>(channel(layer).level); }
    [[nodiscard]] bool overridden(SurfaceLayer layer) const { return channel(layer).manual.has_value(); }
    [[nodiscard]] SurfaceStatus status() const { return status_; }

    void set(SurfaceLayer layer, float value) { channels_[index(layer)].manual = bounded(value); }
    void step(SurfaceLayer layer, int direction) {
        // Integer percentages avoid a residual film after consecutive decrements.
        const int percent = static_cast<int>(std::lround(100.F * target(layer)));
        set(layer, (percent + (direction > 0 ? 5 : -5)) / 100.F);
    }
    void dry() { for (auto& c : channels_) c.manual = 0.F; }
    void followConfig() { for (auto& c : channels_) c.manual.reset(); }

    [[nodiscard]] SurfaceLevels advance(double seconds, SurfaceLevels config, SurfaceStatus status) {
        status_ = status;
        channels_[0].configured = bounded(config.rainFilm);
        channels_[1].configured = bounded(config.snowCover);
        const bool active = status == SurfaceStatus::Live;
        const double dt = std::isfinite(seconds) && seconds > 0 ? seconds : 0;
        for (auto& c : channels_) {
            // A disallowed frame must never inherit the last visible sample.
            if (!active) c.snap(0);
            else if (!started_) c.snap(c.target()); // Preserve authored first-frame captures.
            else c.advance(dt);
        }
        started_ |= active;
        return {current(SurfaceLayer::Rain), current(SurfaceLayer::Snow)};
    }

private:
    struct Channel {
        float configured = 0;
        std::optional<float> manual;
        double level = 0, driver = 0;
        float destination = 0;
        static constexpr double duration = .75;
        double elapsed = duration;

        [[nodiscard]] float target() const { return manual.value_or(configured); }
        void snap(float value) {
            driver = level = destination = value;
            elapsed = duration;
        }
        void advance(double dt) {
            if (destination != target()) {
                destination = target();
                elapsed = 0;
            }
            if (elapsed >= duration) return;
            elapsed += dt;
            if (elapsed + 1e-9 >= duration) {
                snap(destination);
                return;
            }
            // Exact solution of two cascaded low-pass stages. Keep both states
            // across a drag, so frequent edits never restart a slow ease-in.
            const double t = dt * 18.0;
            const double decay = std::exp(-t);
            level = std::clamp(destination + decay * (level - destination + t * (driver - destination)), 0., 1.);
            driver = destination + decay * (driver - destination);
        }
    };
    static float bounded(float v) { return std::isfinite(v) ? std::clamp(v, 0.F, 1.F) : 0.F; }
    static constexpr unsigned index(SurfaceLayer layer) { return layer == SurfaceLayer::Rain ? 0 : 1; }
    [[nodiscard]] const Channel& channel(SurfaceLayer layer) const { return channels_[index(layer)]; }
    std::array<Channel, 2> channels_{};
    SurfaceStatus status_ = SurfaceStatus::LocalMapRequired;
    bool started_ = false;
};

} // namespace nemisis::dev
