#pragma once

#include "nemisis/player/PlayerAnimation.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::player {

[[nodiscard]] inline float traversalResponse(float dt) {
    return 1.0F - std::exp(-20.0F * dt);
}

[[nodiscard]] inline float airborneCarryTarget(const CharacterAnimationFrame& frame) {
    return frame.jumpAlpha - 0.6F * frame.fallAlpha;
}

// Keep the first contact marker and the boot plant immediate. Transfer
// the load to the upper body as the outgoing flight pose releases.
// A shouldered rifle keeps the chest steadier while the legs absorb it.
[[nodiscard]] inline float landingCompression(const CharacterAnimationFrame& frame) {
    return std::clamp(frame.landAlpha, 0.0F, 1.0F) *
        (1.0F - 0.5F * std::clamp(frame.airborneAlpha, 0.0F, 1.0F)) *
        (1.0F - 0.35F * std::clamp(frame.adsAlpha, 0.0F, 1.0F));
}

// Only an already solved brace can withdraw. A partial aim can bring the
// hand home sooner, but releasing aim cannot send it back to a lost panel.
inline constexpr float kWallWithdrawalSeconds = 0.12F;

[[nodiscard]] inline float advanceWallWithdrawal(float elapsed, float dt, const CharacterAnimationFrame& frame,
                                                  bool firingHand) {
    // The trigger hand must be on its socket on the shot tick. A returning
    // support hand can still follow the moving fore-end through recoil.
    if ((firingHand && frame.fireAlpha > 0.001F) ||
        std::max({frame.reloadAlpha, frame.equipLowerAlpha,
                  frame.mantleAlpha, frame.slideAlpha, frame.platformThrowAlpha}) > 0.001F) {
        return kWallWithdrawalSeconds;
    }
    return std::max(elapsed + dt, frame.adsAlpha * kWallWithdrawalSeconds);
}

[[nodiscard]] inline float remainingWallBraceWeight(float elapsed) {
    const float t = std::clamp(elapsed / kWallWithdrawalSeconds, 0.0F, 1.0F);
    // Accelerate and brake over the end intervals. A constant middle
    // velocity limits travel when several ticks reach the screen together.
    constexpr float ramp = 0.18F;
    constexpr float speed = 1.0F / (1.0F - ramp);
    const float end = std::min(t, 1.0F - t);
    const float distance = speed * (end < ramp ? end * end / (2.0F * ramp) : end - 0.5F * ramp);
    return t < 0.5F ? 1.0F - distance : distance;
}

} // namespace nemisis::player
