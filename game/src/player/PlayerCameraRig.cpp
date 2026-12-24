#include "nemisis/player/PlayerCameraRig.hpp"
#include "locomotion/VelocityResponse.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player {

namespace {

constexpr float kPi = 3.14159265358979323846F;
constexpr float kCrouchedStrideScale = 0.55F;

[[nodiscard]] float clamp01(float value) {
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] float wrapDegrees(float value) {
    while (value >= 180.0F) {
        value -= 360.0F;
    }
    while (value < -180.0F) {
        value += 360.0F;
    }
    return value;
}

[[nodiscard]] float shortestAngleDelta(float from, float to) {
    return wrapDegrees(to - from);
}

[[nodiscard]] float smoothFactor(float sharpness, float dt) {
    if (sharpness <= 0.0F) {
        return 1.0F;
    }
    return 1.0F - std::exp(-sharpness * std::max(0.0F, dt));
}

[[nodiscard]] float lerp(float a, float b, float t) {
    return a + ((b - a) * t);
}

[[nodiscard]] novacore::math::Vec3 lerpVec3(novacore::math::Vec3 a, novacore::math::Vec3 b, float t) {
    return novacore::math::Vec3{
        lerp(a.x, b.x, t),
        lerp(a.y, b.y, t),
        lerp(a.z, b.z, t),
    };
}

[[nodiscard]] bool isSliding(movement::MovementMode mode) {
    return mode == movement::MovementMode::Sliding;
}

[[nodiscard]] bool isDashing(movement::MovementMode mode) {
    return mode == movement::MovementMode::Dashing;
}

[[nodiscard]] bool isAirborne(movement::MovementMode mode) {
    return mode == movement::MovementMode::Airborne;
}

[[nodiscard]] bool isWallRunning(movement::MovementMode mode) {
    return mode == movement::MovementMode::WallRunning;
}

[[nodiscard]] float movementSpeed01(const CameraRigInput& input) {
    constexpr float kFastReferenceSpeed = 8.6F;
    return clamp01(cameraRigHorizontalSpeed(input.playerVelocity) / kFastReferenceSpeed);
}

[[nodiscard]] float targetFov(const CameraRigInput& input, const CameraRigTuning& tuning,
                              float speed01, float standingFraction) {
    // A held sprint key survives takeoff and sliding. Select a single
    // envelope per mode so that a faster stance never doubles the kick.
    const float sprint = input.tacticalSprintHeld ? tuning.tacticalSprintFovKickDegrees :
        (input.sprintHeld ? tuning.sprintFovKickDegrees : 0.0F);
    const float pace = speed01 * (2.0F - speed01);
    float kick = sprint * pace * standingFraction;
    if (isSliding(input.movementMode)) {
        kick = tuning.slideFovKickDegrees * pace;
    } else if (isDashing(input.movementMode)) {
        kick = tuning.dashFovKickDegrees;
    } else if (isWallRunning(input.movementMode)) {
        kick = tuning.wallRunFovKickDegrees * pace;
    } else if (isAirborne(input.movementMode)) {
        kick = tuning.airborneFovKickDegrees + 0.55F * sprint * pace;
    }
    // A fully aimed view has one magnification at every movement speed.
    return lerp(tuning.baseVerticalFovDegrees + kick, tuning.baseVerticalFovDegrees * 0.82F,
                clamp01(input.weapon.adsAlpha));
}

[[nodiscard]] float lateralVelocity(const CameraRigInput& input) {
    const auto right = viewVectors(input.authoredView).horizontalRight;
    return input.playerVelocity.x * right.x + input.playerVelocity.z * right.z;
}

[[nodiscard]] float targetRoll(const CameraRigInput& input, const CameraRigTuning& tuning, float motionScale) {
    float target = 0.0F;
    if (isSliding(input.movementMode)) {
        target += tuning.slideRollDegrees;
    }
    if (isDashing(input.movementMode)) {
        const float direction = lateralVelocity(input) >= 0.0F ? 1.0F : -1.0F;
        target += tuning.dashRollDegrees * direction;
    }
    if (isWallRunning(input.movementMode)) {
        const auto right = viewVectors(input.authoredView).horizontalRight;
        const float contactSide = -(input.wallRunNormal.x * right.x + input.wallRunNormal.z * right.z);
        const float direction = std::abs(contactSide) > 0.05F ? std::copysign(1.0F, contactSide)
                                                              : std::copysign(1.0F, lateralVelocity(input));
        // Camera up tilts opposite camera right on a positive roll. Bank away
        // from the panel. Keep the sustained bank legible at normal shake
        // settings while still fading smoothly to zero for reduced motion.
        const float reduced = 1.0F - clamp01(motionScale);
        return tuning.wallRunRollDegrees * direction * (1.0F - reduced * reduced * reduced);
    }
    const float strafeSway = std::clamp(lateralVelocity(input) * 0.10F, -1.0F, 1.0F);
    target += strafeSway * tuning.velocitySwayDegrees;
    return target * motionScale;
}

[[nodiscard]] novacore::math::Vec3 targetHeadBob(
    const CameraRigInput& input,
    const CameraRigTuning& tuning,
    float speed01,
    float phase,
    float standingFraction) {
    if (input.movementMode != movement::MovementMode::Grounded || speed01 <= 0.02F) {
        return {};
    }

    const bool sprinting = input.sprintHeld || input.tacticalSprintHeld;
    const float gaitAmplitude = sprinting
        ? std::lerp(tuning.bobWalkAmplitude, tuning.bobSprintAmplitude, standingFraction)
        : tuning.bobWalkAmplitude;
    const float amplitude = gaitAmplitude * std::lerp(kCrouchedStrideScale, 1.0F, standingFraction)
        * speed01 * (1.0F - 0.65F * clamp01(input.weapon.adsAlpha));
    const float stride = std::sin(phase);
    auto bob = viewVectors(input.authoredView).horizontalRight * (stride * amplitude * 0.38F);
    bob.y = stride * stride * amplitude;
    return bob;
}

[[nodiscard]] novacore::math::Vec3 targetWeaponSway(
    const CameraRigInput& input,
    const CameraRigTuning& tuning,
    float speed01,
    float lookYawVelocity,
    float lookPitchVelocity,
    float landingKick) {
    const float adsDamp = 1.0F - (std::clamp(input.weapon.adsAlpha, 0.0F, 1.0F) * 0.68F);
    const float lookX = std::clamp(
        lookYawVelocity * tuning.lookSwayHorizontalScale,
        -tuning.maxLookSwayMeters,
        tuning.maxLookSwayMeters);
    const float lookY = std::clamp(
        lookPitchVelocity * tuning.lookSwayVerticalScale,
        -tuning.maxLookSwayMeters,
        tuning.maxLookSwayMeters);
    return novacore::math::Vec3{
        (std::clamp(-lateralVelocity(input) * tuning.weaponSwayScale, -0.09F, 0.09F) + lookX) * adsDamp,
        ((isSliding(input.movementMode) ? -0.05F : 0.0F) -
            (speed01 * 0.025F) + lookY - landingKick) * adsDamp,
        std::clamp(-cameraRigHorizontalSpeed(input.playerVelocity) * 0.004F, -0.05F, 0.0F) * adsDamp,
    };
}

[[nodiscard]] PlayerViewComponent targetVisualView(
    const CameraRigInput& input,
    const CameraRigTuning& tuning,
    novacore::math::Vec3 headBob,
    float motionScale) {
    PlayerViewComponent view = input.authoredView;
    view.pitchDegrees = std::clamp(
        view.pitchDegrees +
            (input.weapon.recoilPitchOffsetDegrees * tuning.recoilPitchVisualScale * motionScale) +
            (headBob.y * 14.0F),
        -tuning.maxVisualPitchDegrees,
        tuning.maxVisualPitchDegrees);
    view.yawDegrees = wrapDegrees(
        view.yawDegrees +
        (input.weapon.recoilYawOffsetDegrees * tuning.recoilYawVisualScale +
         std::clamp(lateralVelocity(input) * 0.018F, -0.22F, 0.22F)) * motionScale);
    return view;
}

} // namespace

novacore::math::Vec3 gameplayEyePosition(novacore::math::Vec3 feet,
    movement::MovementMode mode, float crouchFraction, const CameraRigTuning& tuning) {
    const float fraction = isSliding(mode) ? 1.0F : std::clamp(crouchFraction, 0.0F, 1.0F);
    feet.y += std::lerp(tuning.eyeHeight, tuning.crouchEyeHeight, fraction);
    return feet;
}

void resetCameraRig(CameraRigState& state) {
    state = CameraRigState{};
}

float cameraRigHorizontalSpeed(novacore::math::Vec3 velocity) {
    return std::sqrt((velocity.x * velocity.x) + (velocity.z * velocity.z));
}

novacore::math::Vec3 confirmedCameraTravel(const dev::GreyboxCollisionResult& collision,
    novacore::math::Vec3 previousFeet, const movement::PlayerMovementState& movement, float previousCrouchFraction) {
    if (!collision.swept || collision.sweepHit || collision.blocked || collision.stepped ||
        collision.onRamp || collision.ceilingHit || movement.landedThisTick ||
        movement.crouchFraction != previousCrouchFraction) {
        return {};
    }
    const auto travel = movement.position - previousFeet;
    const bool flatSupportTravel = collision.grounded && travel.y == 0.0F &&
        (movement.mode == movement::MovementMode::Grounded || isSliding(movement.mode));
    const bool clearFlightTravel = !collision.grounded && isAirborne(movement.mode) &&
        (movement.position - collision.position).lengthSquared() == 0.0F;
    if (!flatSupportTravel && !clearFlightTravel) {
        return {};
    }

    constexpr float contactToleranceSquared = 0.000001F;
    constexpr float maxTravelSquared = 0.5F * 0.5F;
    // A depenetrated start, ground snap, large warp, or corrected end must use the latest pose.
    if (!(travel.lengthSquared() <= maxTravelSquared &&
        (previousFeet - collision.sweepStartPosition).lengthSquared() <= contactToleranceSquared &&
        (travel - collision.requestedDisplacement).lengthSquared() <= contactToleranceSquared)) {
        return {};
    }
    return travel;
}

novacore::math::Vec3 cameraTravelRenderOffset(novacore::math::Vec3 travel, double tickAlpha) {
    if (!std::isfinite(tickAlpha)) {
        return {};
    }
    return travel * static_cast<float>(std::clamp(tickAlpha, 0.0, 1.0) - 1.0);
}

CameraRigFrame updateCameraRig(
    CameraRigState& state,
    const CameraRigInput& input,
    const CameraRigTuning& tuning) {
    const float dt = std::max(0.0F, input.fixedDeltaSeconds);
    const float motionScale = std::clamp(input.visualMotionScale, 0.0F, 2.0F);
    const float speed01 = movementSpeed01(input);
    // The sprint request can stay held while the motor keeps the capsule
    // lowered under a ceiling. Blend the grounded cues through that stance.
    const float standingFraction = input.movementMode == movement::MovementMode::Grounded
        ? 1.0F - clamp01(input.crouchFraction) : 1.0F;
    const bool previewLanding = state.initialized &&
        state.previousMovementMode == movement::MovementMode::Airborne &&
        (input.movementMode == movement::MovementMode::Grounded || isSliding(input.movementMode));
    // The held weight responds on contact. The eyes sample the previous
    // compression so the first landing frame follows the solved eye height.
    const float landingEyeOffset = state.landingKick * motionScale *
        std::lerp(0.28F, 0.07F, clamp01(input.weapon.adsAlpha));
    const float recovery = std::max(1.0F, tuning.landingKickRecovery);
    const float impact = input.landingSpeed >= 0.0F ? input.landingSpeed :
        (previewLanding ? -state.previousVerticalVelocity : 0.0F);
    if (impact > 0.0F) {
        const float impactSpeed = clamp01(impact / 12.0F);
        const float peak = tuning.landingKickMeters * impactSpeed;
        const float impulseVelocity = std::numbers::e_v<float> * recovery * (peak - state.landingKick);
        state.landingKickVelocity = std::max(state.landingKickVelocity, impulseVelocity);
    }
    // Exact integration of a critically damped spring. For an isolated
    // landing the compression peaks at 1 / recovery seconds and releases
    // without oscillating.
    const float spring = state.landingKickVelocity + recovery * state.landingKick;
    const float decay = std::exp(-recovery * dt);
    state.landingKick = (state.landingKick + spring * dt) * decay;
    state.landingKickVelocity = (state.landingKickVelocity - recovery * spring * dt) * decay;

    if (state.initialized && dt > 0.00001F) {
        const float targetYawVelocity = shortestAngleDelta(state.previousAuthoredView.yawDegrees, input.authoredView.yawDegrees) / dt;
        const float targetPitchVelocity = (input.authoredView.pitchDegrees - state.previousAuthoredView.pitchDegrees) / dt;
        const float velocityT = smoothFactor(tuning.lookVelocitySharpness, dt);
        state.lookYawVelocity = lerp(state.lookYawVelocity, targetYawVelocity, velocityT);
        state.lookPitchVelocity = lerp(state.lookPitchVelocity, targetPitchVelocity, velocityT);
    }
    const float strideRate = gaitRadiansPerSecond(cameraRigHorizontalSpeed(input.playerVelocity), input.movementMode);
    state.bobPhase = std::fmod(state.bobPhase + strideRate * dt, 2.0F * kPi);

    const auto targetBob = targetHeadBob(input, tuning, speed01, state.bobPhase, standingFraction) * motionScale;
    const auto targetSway = targetWeaponSway(
        input,
        tuning,
        speed01,
        state.lookYawVelocity,
        state.lookPitchVelocity,
        state.landingKick * motionScale);
    const auto eyePosition = gameplayEyePosition(input.playerPosition, input.movementMode, input.crouchFraction, tuning);
    const auto targetPosition = eyePosition + targetBob;
    const auto targetView = targetVisualView(input, tuning, targetBob, motionScale);
    const float desiredFov = targetFov(input, tuning, speed01, standingFraction);
    const float desiredRoll = targetRoll(input, tuning, motionScale);

    if (!state.initialized) {
        state.initialized = true;
        state.position = targetPosition;
        state.view = targetView;
        state.headBobOffset = targetBob;
        state.weaponSwayOffset = targetSway;
        state.rollDegrees = desiredRoll;
        state.verticalFovDegrees = desiredFov;
        state.speed01 = speed01;
        state.adsAlpha = input.weapon.adsAlpha;
    } else {
        const float positionT = smoothFactor(tuning.positionSharpness, dt);
        const float viewT = smoothFactor(tuning.viewSharpness, dt);
        const float fovT = smoothFactor(tuning.fovSharpness, dt);
        state.headBobOffset = lerpVec3(state.headBobOffset, targetBob, positionT);
        auto position = eyePosition + state.headBobOffset;
        // Keep the height filter for steps and stance changes. Takeoff, flight and
        // the first contact tick take the solved base height immediately.
        if (!isAirborne(input.movementMode) && !isAirborne(state.previousMovementMode)) {
            position.y = lerp(state.position.y + state.landingEyeOffset - state.airEyeOffset, targetPosition.y, positionT);
        }
        state.position = position;
        state.weaponSwayOffset = lerpVec3(state.weaponSwayOffset, targetSway, positionT);
        // Apply look on this tick. Only the added recoil and movement offsets ease.
        const float previousYawOffset = shortestAngleDelta(state.previousAuthoredView.yawDegrees, state.view.yawDegrees);
        const float targetYawOffset = shortestAngleDelta(input.authoredView.yawDegrees, targetView.yawDegrees);
        state.view.yawDegrees = wrapDegrees(input.authoredView.yawDegrees + lerp(previousYawOffset, targetYawOffset, viewT));
        const float pitchOffset = lerp(state.view.pitchDegrees - state.previousAuthoredView.pitchDegrees,
            targetView.pitchDegrees - input.authoredView.pitchDegrees, viewT);
        state.view.pitchDegrees = std::clamp(input.authoredView.pitchDegrees + pitchOffset,
            -tuning.maxVisualPitchDegrees, tuning.maxVisualPitchDegrees);
        state.rollDegrees = lerp(state.rollDegrees - state.loadRollDegrees, desiredRoll, viewT);
        state.verticalFovDegrees = lerp(state.verticalFovDegrees, desiredFov, fovT);
        state.speed01 = lerp(state.speed01, speed01, positionT);
        state.adsAlpha = lerp(state.adsAlpha, input.weapon.adsAlpha, fovT);
    }
    // The eye lags acceleration, floats through the apex and leads the
    // descending body slightly. This never contributes to the next step filter.
    const float vertical = std::tanh(input.playerVelocity.y / 5.0F);
    const float targetAir = isAirborne(input.movementMode) && state.previousMovementMode != movement::MovementMode::Mantling
        ? -vertical * tuning.airTravelMeters * motionScale * (1.0F - clamp01(input.weapon.adsAlpha)) : 0.0F;
    state.airEyeOffset = motionScale > 0.0F && state.previousMovementMode != movement::MovementMode::Mantling
        ? lerp(state.airEyeOffset, targetAir, smoothFactor(15.0F, dt)) : 0.0F;
    if (!isAirborne(input.movementMode)) state.airEyeOffset = 0.0F;
    state.position.y += state.airEyeOffset - landingEyeOffset;
    state.landingEyeOffset = landingEyeOffset;
    // A small lateral shoulder reaction, independent of the sustained
    // traversal bank. Remove last tick's contribution before filtering so
    // it never feeds back into the camera or leaves a tail at full ADS.
    motion::advanceVelocity(state.inertia, input.playerVelocity, 24.F, dt);
    const auto right = viewVectors(input.authoredView).horizontalRight;
    const auto pulse = state.inertia.pulse;
    const float sideways = pulse.x * right.x + pulse.z * right.z;
    const float contactSide = -(input.wallRunNormal.x * right.x + input.wallRunNormal.z * right.z);
    const float plant = isWallRunning(input.movementMode)
        ? .13F * contactSide * std::cos(2.F * state.bobPhase)
        : (input.movementMode == movement::MovementMode::Grounded
            ? .10F * standingFraction * std::cos(state.bobPhase) : 0.F);
    state.contactRollDegrees = lerp(state.contactRollDegrees, plant * speed01, smoothFactor(20.F, dt));
    state.loadRollDegrees = (.32F * std::tanh(sideways / 5.F) + state.contactRollDegrees) *
        std::min(1.F, motionScale) * motion::freeCarry(input.weapon.adsAlpha);
    state.rollDegrees += state.loadRollDegrees;
    state.previousAuthoredView = input.authoredView;
    state.previousMovementMode = input.movementMode;
    state.previousVerticalVelocity = input.playerVelocity.y;

    return CameraRigFrame{
        state.position,
        state.view,
        state.headBobOffset,
        state.weaponSwayOffset,
        state.rollDegrees,
        state.verticalFovDegrees,
        state.speed01,
        state.adsAlpha,
    };
}

} // namespace nemisis::player
