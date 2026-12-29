#pragma once

#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/movement/HoloStepCue.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::net {

// Only continuous root transforms are buffered. Life, equipment and shot events
// still use the latest authority, and each body and its weapon share one root.
class RemoteMatchPlayback final {
public:
    struct Root {
        novacore::math::Vec3 position{};
        float yaw = 0;
        float crouch = 0;
        std::uint32_t spawn = 0;
        bool eliminated = false;
    };

    void advance(const MatchFrame& frame, float elapsedSeconds) {
        bool cut = false;
        if (!ready_ || frame.tick != newestTick_) {
            oldest_ = newest_;
            oldestTick_ = newestTick_;
            newestTick_ = frame.tick;
            for (unsigned i = 0; i < 2 * frame.rules.teamSize; ++i) {
                const auto& p = frame.players[i];
                newest_[i] = {p.movement.position, p.view.yawDegrees, p.movement.crouchFraction,
                              p.spawnTick, p.health.eliminated};
            }
            // A long stall, round change or new connection starts at authority.
            if (!ready_ || newestTick_ < oldestTick_ || newestTick_ - oldestTick_ > maxRewindTicks) {
                oldestTick_ = newestTick_;
                cursor_ = newestTick_;
                cut = true;
            }
            ready_ = true;
        }
        const auto elapsed = std::isfinite(elapsedSeconds) ? std::max(0.0F, elapsedSeconds) : 0.0F;
        cursor_ = std::clamp(cursor_ + elapsed * 60.0, static_cast<double>(oldestTick_),
                             static_cast<double>(newestTick_));
        // A held datagram can freeze the observed root. Let the active
        // light expire, without advancing shot time or ageing a later throw.
        for (unsigned i = 0; i < 2 * frame.rules.teamSize; ++i) {
            const auto& player = frame.players[i];
            const auto& cue = player.movement.tech;
            auto& step = steps_[i];
            if (frame.phase != MatchPhase::Playing || player.health.eliminated || !(cue.energyPlatformSeconds > 0.F)) {
                step = {};
                continue;
            }
            // Contact restarts the timer. Index both phases by the same
            // crossing tick so losing the transition never restarts it.
            const auto age = static_cast<unsigned>(std::lround(
                (movement::kEnergyPlatformCueSeconds - cue.energyPlatformSeconds) * 60.F));
            const auto contact = frame.tick + (cue.energyPlatformInFlight ? movement::kStepFlightTicks - 1 : 0) - age;
            if (cut || !step.active || step.spawn != player.spawnTick || step.contact != contact) {
                const bool newLife = oldest_[i].spawn != player.spawnTick || oldest_[i].eliminated;
                step = {newLife ? double(frame.tick) : cursor_, contact, player.spawnTick, true};
            } else {
                step.tick = std::max(cursor_, step.tick + elapsed * 60.);
            }
        }
    }

    [[nodiscard]] float stepOffsetSeconds(unsigned slot) const {
        return steps_[slot].active ? static_cast<float>((steps_[slot].tick - newestTick_) / 60.) : 0.F;
    }

    [[nodiscard]] Root sample(unsigned slot) const {
        const auto& a = oldest_[slot];
        auto b = newest_[slot];
        if (oldestTick_ == newestTick_ || a.spawn != b.spawn || a.eliminated || b.eliminated) return b;
        const float t = static_cast<float>((cursor_ - oldestTick_) / (newestTick_ - oldestTick_));
        b.position = a.position + (b.position - a.position) * t;
        b.yaw = a.yaw + std::remainder(b.yaw - a.yaw, 360.0F) * t;
        b.crouch = std::lerp(a.crouch, b.crouch, t);
        return b;
    }

    [[nodiscard]] std::optional<std::uint32_t> observedTick() const {
        if (!ready_) return std::nullopt;
        return static_cast<std::uint32_t>(std::round(cursor_));
    }

private:
    struct StepClock {
        double tick = 0;
        std::uint32_t contact = 0, spawn = 0;
        bool active = false;
    };
    std::array<StepClock, maxMatchPlayers> steps_{};
    std::array<Root, maxMatchPlayers> oldest_{}, newest_{};
    std::uint32_t oldestTick_ = 0, newestTick_ = 0;
    double cursor_ = 0;
    bool ready_ = false;
};
} // namespace nemisis::net
