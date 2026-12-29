#pragma once

#include "novacore/render/Renderer.hpp"

#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/net/MatchRules.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <optional>
#include <string_view>

namespace nemisis::render {

inline unsigned grassMotionMode() {
    static const unsigned mode = [] {
#if defined(_MSC_VER)
        std::size_t length{};
        if (getenv_s(&length, nullptr, 0, "NOVACORE_GRASS_MOTION") || length != 2) return 2U;
        char value[2]{};
        if (getenv_s(&length, value, sizeof(value), "NOVACORE_GRASS_MOTION")) return 2U;
        const std::string_view option(value);
#else
        const char* value = std::getenv("NOVACORE_GRASS_MOTION");
        const std::string_view option = value ? value : "";
#endif
        return option == "0" ? 0U : option == "1" ? 1U : 2U;
    }();
    return mode;
}

// One bounded, world-space sweep per player. Lag follows the rendered soles,
// never the eye, facing direction or a predicted path through a wall.
class GrassMotion final {
    using Vec3 = novacore::math::Vec3;
    using Motion = novacore::render::RenderGrassMotion;
    struct Track {
        Vec3 last{}, authority{}, tail{};
        float pressure{}, radius{}, release{};
        std::uint32_t spawn{};
        bool valid{}, seen{}, waitForRoot{};
    };
    std::array<Track, 1 + net::maxMatchPlayers> tracks_{};
    Vec3 eye_{};
    double previous_ = -1;
    float dt_{}, phase_{};
    unsigned mode_{};

public:
    void reset() { *this = {}; }

    void begin(double seconds, Vec3 eye, unsigned mode) {
        if (!std::isfinite(seconds) || seconds < 0 || !std::isfinite(eye.lengthSquared()) || !mode) {
            reset();
            return;
        }
        const double elapsed = seconds - previous_;
        if (previous_ < 0 || elapsed < 0 || elapsed > .20 || mode_ != mode ||
            (eye - eye_).lengthSquared() > 16.F) reset();
        dt_ = previous_ < 0 ? 0.F : static_cast<float>(elapsed);
        phase_ = static_cast<float>(std::fmod(seconds, 20.0 * std::numbers::pi));
        previous_ = seconds;
        mode_ = mode;
        eye_ = eye;
        for (auto& t : tracks_) t.seen = false;
    }

    void observe(unsigned slot, Vec3 feet, movement::MovementMode stance, std::uint32_t spawn,
                 std::optional<Vec3> authoritative = {}) {
        if (mode_ < 2 || slot >= tracks_.size()) return;
        auto& t = tracks_[slot];
        const Vec3 raw = authoritative.value_or(feet);
        const bool sliding = stance == movement::MovementMode::Sliding;
        if ((!sliding && stance != movement::MovementMode::Grounded) ||
            !((feet - eye_).lengthSquared() < 144.F) || !std::isfinite(raw.lengthSquared())) {
            t = {};
            return;
        }
        const auto step = feet - t.last;
        const float allowed = .42F + 19.F * dt_;
        // The authoritative endpoint can jump before playback interpolates
        // the new root. Suppress the intervening segment, including repeated
        // samples of a rewound or stale datagram.
        const float playbackGap = (raw - feet).lengthSquared();
        const bool cut = playbackGap > 4.F || (t.valid && (raw - t.authority).lengthSquared() > 4.F);
        if ((cut || t.waitForRoot) && playbackGap > .04F) {
            t = {.seen=true, .waitForRoot=true};
            return;
        }
        if (!t.valid || t.spawn != spawn || step.lengthSquared() > allowed * allowed ||
            std::abs(step.y) > .40F || cut) {
            t = {.last=feet, .authority=raw, .tail=feet, .spawn=spawn, .valid=true, .seen=true};
            return;
        }
        t.seen = true;
        t.authority = raw;
        if (dt_ <= 0.F) return;
        t.last = feet;
        const float travel = std::sqrt(step.x*step.x + step.z*step.z);
        // A 60 Hz root may repeat over several presents. Use the actual
        // interval between moving samples when estimating walking speed.
        const float interval = dt_ + std::min(t.release, .03F);
        const float speed = travel / interval;
        if (speed > .12F) {
            const float run = std::clamp(speed / 7.5F, 0.F, 1.F);
            const float pressure = sliding ? 1.F : .36F + .48F * run;
            t.radius = sliding ? .64F : .37F + .12F * run;
            const float age = std::clamp((t.release - .03F) / .33F, 0.F, 1.F);
            t.pressure *= 1.F - age*age*(3.F - 2.F*age);
            t.pressure += (pressure - t.pressure) * (1.F - std::exp(-interval * 36.F));
            const Vec3 lag = (feet - t.tail) * std::exp(-interval * (sliding ? 6.F : 9.F));
            t.tail = feet - lag * (1.55F / std::sqrt(std::max(1.55F*1.55F, lag.lengthSquared())));
            t.release = 0.F;
        } else {
            // Hold the final footprint in place while the grass recovers.
            // Never stamp stationary feet or drag the tail through the eye.
            t.release += dt_;
            if (t.release >= .36F) {
                t.pressure = 0.F;
                t.tail = feet;
            }
        }
    }

    [[nodiscard]] Motion finish() {
        Motion out{};
        if (!mode_) return out;
        out.wind = {.175F, .082F};
        out.seconds = phase_;
        std::array<float, 8> priorities{};
        for (auto& t : tracks_) {
            if (!t.seen) t = {};
            if (!(t.pressure > 0.F)) continue;
            const float dist2 = (t.last-eye_).lengthSquared();
            const float near = std::clamp((144.F - dist2) / 80.F, 0.F, 1.F);
            const float age = std::clamp(t.release / .36F, 0.F, 1.F);
            const float gain = t.pressure * near * (1.F - age*age*(3.F - 2.F*age));
            if (!(gain > .001F)) continue;
            // Preserve the local contact, then retain the closest actors.
            const float key = &t == tracks_.data() ? -1.F : dist2;
            std::size_t i = out.count;
            while (i && priorities[i-1] > key) {
                if (i < out.contacts.size()) {
                    priorities[i] = priorities[i-1];
                    out.contacts[i] = out.contacts[i-1];
                }
                --i;
            }
            if (i == out.contacts.size()) continue;
            priorities[i] = key;
            out.contacts[i] = {t.last, t.tail, t.radius, gain};
            if (out.count < out.contacts.size()) ++out.count;
        }
        return out;
    }
};

} // namespace nemisis::render
#endif
