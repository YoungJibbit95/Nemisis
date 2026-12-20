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
    return 1.0F - t * t * (3.0F - 2.0F * t);
}

} // namespace nemisis::player
