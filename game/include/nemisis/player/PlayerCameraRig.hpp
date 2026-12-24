#pragma once

#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/player/PlayerMotion.hpp"
#include "nemisis/player/PlayerComponents.hpp"
#include "nemisis/weapons/WeaponTypes.hpp"

#include "novacore/math/Types.hpp"

namespace nemisis::dev { struct GreyboxCollisionResult; }

namespace nemisis::player {

struct CameraRigTuning final {
    float eyeHeight = 1.65F;
    float crouchEyeHeight = 1.18F;
    float positionSharpness = 18.0F;
    float viewSharpness = 24.0F;
    float fovSharpness = 10.0F;
    float baseVerticalFovDegrees = 74.0F;
    float sprintFovKickDegrees = 5.0F;
    float tacticalSprintFovKickDegrees = 7.0F;
    float slideFovKickDegrees = 6.5F;
    float dashFovKickDegrees = 4.0F;
    float wallRunFovKickDegrees = 8.0F;
    float airborneFovKickDegrees = 1.25F;
    float recoilPitchVisualScale = 0.72F;
    float recoilYawVisualScale = 0.55F;
    float velocitySwayDegrees = 0.45F;
    float weaponSwayScale = 0.035F;
    float lookSwayHorizontalScale = 0.0018F;
    float lookSwayVerticalScale = 0.0014F;
    float maxLookSwayMeters = 0.060F;
    float lookVelocitySharpness = 20.0F;
    float landingKickMeters = 0.065F;
    float landingKickRecovery = 15.0F;
    float bobWalkAmplitude = 0.035F;
    float bobSprintAmplitude = 0.060F;
    float slideRollDegrees = -4.5F;
    float dashRollDegrees = 2.5F;
    float wallRunRollDegrees = 16.0F;
    float airTravelMeters = 0.016F;
    float maxVisualPitchDegrees = 89.0F;
};

struct CameraRigInput final {
    novacore::math::Vec3 playerPosition{};
    novacore::math::Vec3 playerVelocity{};
    movement::MovementMode movementMode = movement::MovementMode::Grounded;
    PlayerViewComponent authoredView{};
    weapons::WeaponRuntimeState weapon{};
    bool adsHeld = false;
    bool sprintHeld = false;
    bool tacticalSprintHeld = false;
    float crouchFraction = 0.0F;
    float fixedDeltaSeconds = 1.0F / 60.0F;
    float visualMotionScale = 1.0F;
    novacore::math::Vec3 wallRunNormal{};
    // Negative only for previews without a motor. Zero means no landing.
    float landingSpeed = -1.0F;
};

struct CameraRigFrame final {
    novacore::math::Vec3 position{};
    PlayerViewComponent view{};
    novacore::math::Vec3 headBobOffset{};
    novacore::math::Vec3 weaponSwayOffset{};
    float rollDegrees = 0.0F;
    float verticalFovDegrees = 74.0F;
    float speed01 = 0.0F;
    float adsAlpha = 0.0F;
};

struct CameraRigState final {
    bool initialized = false;
    novacore::math::Vec3 position{};
    PlayerViewComponent view{};
    novacore::math::Vec3 headBobOffset{};
    novacore::math::Vec3 weaponSwayOffset{};
    float bobPhase = 0.0F;
    float rollDegrees = 0.0F;
    float verticalFovDegrees = 74.0F;
    float speed01 = 0.0F;
    float adsAlpha = 0.0F;
    float lookYawVelocity = 0.0F;
    float lookPitchVelocity = 0.0F;
    float landingKick = 0.0F;
    float landingKickVelocity = 0.0F;
    float landingEyeOffset = 0.0F;
    float airEyeOffset = 0.0F;
    float previousVerticalVelocity = 0.0F;
    movement::MovementMode previousMovementMode = movement::MovementMode::Grounded;
    PlayerViewComponent previousAuthoredView{};
    VelocityResponse inertia{};
    float contactRollDegrees = 0.F;
    float loadRollDegrees = 0.F;
};

void resetCameraRig(CameraRigState& state);

[[nodiscard]] novacore::math::Vec3 gameplayEyePosition(novacore::math::Vec3 feet,
    movement::MovementMode mode, float crouchFraction, const CameraRigTuning& tuning = {});

[[nodiscard]] float cameraRigHorizontalSpeed(novacore::math::Vec3 velocity);

// Only a straight, unchanged-stance segment that the character motor swept can be replayed for rendering.
[[nodiscard]] novacore::math::Vec3 confirmedCameraTravel(const dev::GreyboxCollisionResult& collision,
    novacore::math::Vec3 previousFeet, const movement::PlayerMovementState& movement, float previousCrouchFraction);
[[nodiscard]] novacore::math::Vec3 cameraTravelRenderOffset(novacore::math::Vec3 travel, double tickAlpha);

[[nodiscard]] CameraRigFrame updateCameraRig(
    CameraRigState& state,
    const CameraRigInput& input,
    const CameraRigTuning& tuning = {});

} // namespace nemisis::player
