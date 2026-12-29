#pragma once

#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/player/PlayerMotion.hpp"
#include "nemisis/player/PlayerComponents.hpp"
#include "nemisis/weapons/WeaponTypes.hpp"

#include "novacore/math/Types.hpp"

namespace nemisis::dev { struct GreyboxCollisionResult; }
namespace novacore::physics { class PhysicsWorld; }
namespace novacore::render { struct RenderCamera3D; }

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

// Local presentation only. A fixed tick always supplies a rig eye. Only
// the last tick of a render frame can also supply the animated socket.
class CameraTravel final {
public:
    void beginTick();
    void confirm(const dev::GreyboxCollisionResult& sweep, novacore::math::Vec3 previousFeet,
                 const movement::PlayerMovementState& movement, bool predicted = false);
    // Sample the lens at simulation rate. The returned rig still drives the
    // original weapon and animation poses, independent of user comfort.
    [[nodiscard]] CameraRigFrame updateRig(CameraRigState& state, const CameraRigInput& input,
        bool reducedMotion, const CameraRigTuning& tuning = {});
    [[nodiscard]] novacore::math::Vec3 renderOffset(const novacore::physics::PhysicsWorld& world,
        novacore::math::Vec3 feet, novacore::math::Vec3 eye, double alpha);
    void applyLens(novacore::render::RenderCamera3D& camera, PlayerViewComponent authored, double alpha) const;

private:
    struct Lens {
        float pitch = 0.F;
        float roll = 0.F;
        float fov = 74.F;
    };
    Lens previousLens_{}, lens_{};
    novacore::math::Vec3 eyeOffset_{};
    enum class WallPhase { Free, Approaching, Supported, Released };
    WallPhase wallPhase_ = WallPhase::Free;
    novacore::math::Vec3 supportNormal_{};
    float bankRate_ = 0.F;
    bool banking_ = false;
    float previousEyeHeight_ = 0.F;
    float slideFloor_ = 0.F;
    float slideRiseLimit_ = 0.F;
    bool leavingSlide_ = false;
    bool slideAim_ = false;
    float slideBrake_ = 0.F;
    bool reduced_ = false;
    [[nodiscard]] novacore::math::Vec3 stanceEye(novacore::math::Vec3 eye);
    enum class Phase { Cut, Recording, Confirmed, Rigged, Presented };
    Phase phase_ = Phase::Cut;
    novacore::math::Vec3 rigEye_{}, socketOffset_{};
    float rigYaw_ = 0.F;
    float socketYaw_ = 0.F;
    novacore::math::Vec3 feet_{}, from_{}, to_{}, correction_{};
    float height_ = 0.F;
    bool connect_ = false;
    bool mantling_ = false;
};

[[nodiscard]] CameraRigFrame updateCameraRig(
    CameraRigState& state,
    const CameraRigInput& input,
    const CameraRigTuning& tuning = {});

} // namespace nemisis::player
