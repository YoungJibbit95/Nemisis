#pragma once

#include "nemisis/weapons/WeaponTypes.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player {

// Use the same authored instants for the magazine, support palm and shoulder.
// The magazine has returned before the shoulder starts to level the sights.
inline constexpr float kSupportLeavesGrip = .18F;
inline constexpr float kMagazineHeld = .35F;
inline constexpr float kMagazineClear = .50F;
inline constexpr float kMagazineAligned = .68F;
inline constexpr float kMagazineSeated = .79F;

[[nodiscard]] inline float advanceReloadExchange(float previous, const weapons::WeaponRuntimeState& weapon,
                                                  bool fired, float dt) {
    if (!weapon.reloading) {
        // A correction can skip the last few frames, and completion and
        // fire can legally share one command. Never replay a second arc.
        if (fired || weapon.reloadProgress >= 1.F) return 0.F;
        return std::max(0.F, previous - 12.F * dt);
    }
    const float progress = std::isfinite(weapon.reloadProgress) ? weapon.reloadProgress : 0.F;
    const float remaining = std::clamp((1.F - progress) / (1.F - kMagazineSeated), 0.F, 1.F);
    // Keep this linear. The consumer eases the final chest-space mount.
    return std::min(previous + 7.F * dt, remaining);
}

// A cancelled exchange fades at the actual interrupted phase.
// The blend is a weight, never a second magazine clock.
[[nodiscard]] inline float normalizedReloadArc(const weapons::WeaponRuntimeState& weapon,
                                               float retainedPhase, float exchange, bool hasStep) {
    // Static previews can supply the weapon without an animation step.
    const float progress = weapon.reloading || weapon.reloadProgress >= 1.F
        ? weapon.reloadProgress : retainedPhase;
    const float weight = weapon.reloading && !hasStep ? 1.F : exchange;
    if (!(progress > 0.F && progress < 1.F && weight > 0.F)) return 0.F;
    return std::sin(progress * std::numbers::pi_v<float>) * std::min(weight, 1.F);
}

[[nodiscard]] inline float supportExchangeWeight(float progress, float weight, bool rifle = true) {
    const auto ease = [](float t, float a, float b) {
        const float u = std::clamp((t - a) / (b - a), 0.F, 1.F);
        return u * u * (3.F - 2.F * u);
    };
    // The palm must already be closed when the magazine leaves the well.
    // Keep the glove on its socket until the insertion stroke finishes.
    return ease(progress, kSupportLeavesGrip, rifle ? kMagazineHeld : .38F) *
           (1.F - ease(progress, rifle ? kMagazineSeated : .66F, .94F)) * weight;
}

} // namespace nemisis::player
