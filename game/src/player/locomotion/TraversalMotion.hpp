#pragma once

#include "CombatCarry.hpp"
#include "nemisis/player/PlayerAnimation.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player {

// Ledge contacts are expressed relative to the feet in the yaw frame.
// Undo the presented root's pitch and roll for both links of the chain.
struct LedgeSpace {
    using Vec = novacore::math::Vec3;
    Vec origin;
    float cp, sp, cr, sr;

    explicit LedgeSpace(const CharacterAnimationFrame& frame) {
        const float root = projectRootWeight(frame);
        origin = frame.thirdPersonBodyOffset * root;
        const float rad = -root * (std::numbers::pi_v<float> / 180.F);
        const float pitch = rad * frame.thirdPersonBodyPitchDegrees;
        const float roll = rad * (frame.thirdPersonBodyRollDegrees - .18F * frame.ledge.roll);
        cp = std::cos(pitch);
        sp = std::sin(pitch);
        cr = std::cos(roll);
        sr = std::sin(roll);
    }

    [[nodiscard]] Vec direction(Vec v) const {
        const float y = cp * v.y - sp * v.z;
        return {cr * v.x - sr * y, sr * v.x + cr * y, sp * v.y + cp * v.z};
    }

    [[nodiscard]] Vec point(Vec v) const { return direction(v - origin); }
};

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

inline constexpr float kPlatformCastSeconds = 0.36F;

[[nodiscard]] inline float platformCastPhase(float normalizedTime) {
    // The projected step crosses the boots after about four fixed ticks.
    const auto smooth = [](float t) {
        t = std::clamp(t, 0.F, 1.F);
        return t * t * (3.F - 2.F * t);
    };
    constexpr float strike = 4.F / (60.F * kPlatformCastSeconds);
    return .48F * smooth(normalizedTime / strike) + .52F * smooth((normalizedTime - strike) / (1.F - strike));
}

// During a live step the left hand is already in flight. Add the kick at
// the firing grip without reversing both the gesture and its clearance roll.
[[nodiscard]] inline bool liveRifleCast(const CharacterAnimationFrame& frame) {
    return frame.simulationTick && frame.platformThrowAlpha > 0.F && frame.energyPlatformAlpha > 0.F;
}

[[nodiscard]] inline float rifleCastWeight(const CharacterAnimationFrame& frame,
                                            const weapons::WeaponRuntimeState& weapon) {
    // A buffered ground jump can cancel a platform while the body finishes
    // the gesture. Once a shot put the hand back on the rifle, do not cast
    // again as recoil fades. Compare both clocks in the same gesture phase.
    if (frame.platformThrowAlpha > 0.F && frame.simulationTick && frame.energyPlatformAlpha <= 0.F &&
        weapon.shotIndex != 0 && weapon.timeSinceLastShotSeconds < kPlatformCastSeconds &&
        platformCastPhase(weapon.timeSinceLastShotSeconds / kPlatformCastSeconds) + 1.e-5F < frame.platformThrowPhase) {
        return 0.F;
    }
    return frame.platformThrowAlpha;
}

// Only an already solved brace can withdraw. Keep one playback clock in
// the animator even if the equipped grip changes during the return.
inline constexpr float kWallWithdrawalSeconds = 0.12F;
inline constexpr float kRifleSupportReturnSeconds = 0.15F;
enum class WallHand { Trigger, Support, RifleSupport };

// A rifle reload first turns the receiver toward the support hand. The
// hand can finish a previous contact until it actually leaves the fore-end.
[[nodiscard]] inline bool beforeSupportExchange(const CharacterAnimationFrame& frame) {
    return frame.upperBodyClip == CharacterAnimationClip::Reload &&
           frame.reloadActionTime < kSupportLeavesGrip;
}

[[nodiscard]] inline float advanceWallWithdrawal(float elapsed, float dt, const CharacterAnimationFrame& frame,
                                                  WallHand hand) {
    // The trigger hand must be on its socket on the shot tick. A returning
    // support hand can still follow the moving fore-end through recoil.
    const bool returningToRifle = hand == WallHand::RifleSupport && beforeSupportExchange(frame);
    if ((hand == WallHand::Trigger && frame.fireAlpha > 0.001F) ||
        (!returningToRifle && frame.reloadAlpha > .001F) ||
        std::max({frame.equipLowerAlpha,
                  frame.mantleAlpha, frame.slideAlpha, frame.platformThrowAlpha}) > 0.001F) {
        return kWallWithdrawalSeconds;
    }
    // The fast upper-body ADS layer can finish before the weapon has
    // travelled two thirds of the way. Let the support palm cross to the
    // fore-end in nine fixed ticks, independent of aim taps and recoil.
    if (hand == WallHand::RifleSupport) {
        return elapsed + dt * (kWallWithdrawalSeconds / kRifleSupportReturnSeconds);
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
