#pragma once

#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/player/PlayerMotion.hpp"
#include "nemisis/weapons/WeaponTypes.hpp"

#include "novacore/math/Types.hpp"

#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace nemisis::player {

// A gait cycle contains one left and one right foot contact.
[[nodiscard]] inline float gaitRadiansPerSecond(float speed, movement::MovementMode mode) {
    return 2.2F + 8.8F * std::clamp(speed / 9.0F, 0.0F, 1.0F)
        + (mode == movement::MovementMode::Sliding ? 2.0F : 0.0F)
        + (mode == movement::MovementMode::WallRunning ? 2.8F : 0.0F);
}

[[nodiscard]] constexpr float projectRifleAimWeight(float adsAlpha) {
    if (!(adsAlpha > .001F)) {
        return 0.0F;
    }
    return adsAlpha >= .999F ? 1.0F : adsAlpha;
}

enum class CharacterAnimationClip {
    Idle,
    Walk,
    Sprint,
    Slide,
    Airborne,
    WallRun,
    Mantle,
    Reload,
    Ads,
    Fire,
    Crouch,
    Jump,
    Fall,
    Land
};

enum class CharacterClipPhase {
    Enter,
    Loop,
    Exit
};

enum class CharacterAnimationEvent {
    FootstepLeft,
    FootstepRight,
    JumpStart,
    Apex,
    Land,
    SlideStart,
    WallRunStart,
    WallRunEnd,
    MantleReach,
    MantlePull,
    MantleComplete,
    AdsEnter,
    AdsExit,
    Fire,
    ReloadStart,
    ReloadInsert,
    ReloadComplete
};

enum class CharacterBone : std::uint8_t {
    Root,
    Pelvis,
    SpineLower,
    SpineUpper,
    Chest,
    Neck,
    Head,
    ClavicleLeft,
    UpperArmLeft,
    ForearmLeft,
    HandLeft,
    ClavicleRight,
    UpperArmRight,
    ForearmRight,
    HandRight,
    ThighLeft,
    CalfLeft,
    FootLeft,
    ThighRight,
    CalfRight,
    FootRight,
    Count,
    Invalid = 0xFFU
};

enum class CharacterSocket : std::uint8_t {
    Camera,
    WeaponGrip,
    SupportHand,
    Muzzle,
    FootLeft,
    FootRight,
    Count
};

enum class CharacterPoseLayer : std::uint8_t {
    Base,
    UpperBody,
    Arms,
    FullBody
};

inline constexpr std::size_t kCharacterBoneCount = static_cast<std::size_t>(CharacterBone::Count);
inline constexpr std::size_t kCharacterSocketCount = static_cast<std::size_t>(CharacterSocket::Count);
inline constexpr std::size_t kMaxCharacterAnimationEvents = 16U;
inline constexpr std::size_t kMaxCharacterAdditiveLayers = 3U;

struct CharacterPoseTransform final {
    novacore::math::Vec3 translation{};
    novacore::math::Quat rotation{};
    novacore::math::Vec3 scale{1.0F, 1.0F, 1.0F};
};

struct CharacterBonePose final {
    CharacterBone bone = CharacterBone::Root;
    CharacterBone parent = CharacterBone::Invalid;
    CharacterPoseTransform local{};
};

struct CharacterSocketPose final {
    CharacterSocket socket = CharacterSocket::Camera;
    CharacterBone parentBone = CharacterBone::Head;
    CharacterPoseTransform local{};
};

struct CharacterSkeletonPose final {
    std::array<CharacterBonePose, kCharacterBoneCount> bones{};
    std::array<CharacterSocketPose, kCharacterSocketCount> sockets{};
};

struct CharacterAnimationEventMarker final {
    CharacterAnimationEvent event = CharacterAnimationEvent::FootstepLeft;
    float normalizedTime = 0.0F;
    float weight = 1.0F;
    std::uint64_t simulationTick = 0U;
};

struct CharacterAdditiveLayer final {
    CharacterAnimationClip clip = CharacterAnimationClip::Idle;
    CharacterPoseLayer layer = CharacterPoseLayer::UpperBody;
    float weight = 0.0F;
    float normalizedTime = 0.0F;
};

struct CharacterAnimationInput final {
    novacore::math::Vec3 velocity{};
    movement::MovementMode movementMode = movement::MovementMode::Grounded;
    movement::MovementTechState movementTech{};
    weapons::WeaponRuntimeState weapon{};
    float speed01 = 0.0F;
    float cameraRollDegrees = 0.0F;
    float mantleProgress01 = 0.0F;
    float fixedDeltaSeconds = 1.0F / 60.0F;
    bool hasWallRunContact = false;
    bool adsHeld = false;
    bool sprintHeld = false;
    bool tacticalSprintHeld = false;
    bool crouchHeld = false;

    // World-space orientation inputs used to resolve local locomotion direction.
    novacore::math::Vec3 facingForward{0.0F, 0.0F, 1.0F};
    novacore::math::Vec3 facingRight{1.0F, 0.0F, 0.0F};
    float turnDeltaDegrees = 0.0F;
    float aimPitchDegrees = 0.0F;
    float aimYawDegrees = 0.0F;
    bool weaponFired = false;
    // Match observers receive an absolute shot age in the weapon sample.
    // A pose may be skipped even though the shot was already observed.
    bool useObservedShotAge = false;
    // Vertical speed immediately before confirmed support. Zero means no
    // contact this tick, negative selects inference for previews/observers.
    float landingSpeed = -1.0F;
};

// Normalized presentation weights from confirmed fire events, shared by both rigs.
struct RifleShot final {
    float trigger = 0.F;
    float squeeze = 0.F;
    float shoulder = 0.F;
    float rebound = 0.F;
    float burst = 0.F;
};

// Unweighted slide sample. Both rigs apply slideAlpha once at the pose.
struct SlideLoad final {
    float speed = 0.F;  // Planar metres per second.
    float drift = 0.F;  // Lateral travel and steering are positive to player right.
    float turn = 0.F;
    float impact = 0.F;
    float settle = 0.F; // Compression to glide.
    float exit = 0.F;   // Glide to stand or jump.
};

struct CharacterAnimationState final {
    float locomotionPhase = 0.0F;
    float idleBreathPhase = 0.0F;
    float upperBodyBlend = 0.0F;
    float fireKickSeconds = 0.0F;
    float reloadBlend = 0.0F;
    float reloadActionTime = 0.0F;
    float equipLower = 0.0F;
    float sprintCarry = 0.0F;
    float breachCarryAlpha = 0.0F;
    float breachCarryHoldSeconds = 0.0F;
    float adsBlend = 0.0F;
    float wallRunBlend = 0.0F;
    float wallSide = 0.0F;
    float throwSeconds = 0.0F;
    bool wasThrowing = false;
    float variationPhase = 0.0F;
    float mantleBlend = 0.0F;
    float slideBlend = 0.0F;
    float airborneBlend = 0.0F;
    float airborneCarry = 0.0F;
    std::string previousWeaponId;
    movement::MovementMode previousMode = movement::MovementMode::Grounded;

    CharacterAnimationClip locomotionClip = CharacterAnimationClip::Idle;
    CharacterAnimationClip previousLocomotionClip = CharacterAnimationClip::Idle;
    CharacterAnimationClip upperBodyClip = CharacterAnimationClip::Idle;
    CharacterAnimationClip previousUpperBodyClip = CharacterAnimationClip::Idle;
    float locomotionClipSeconds = 0.0F;
    float upperBodyClipSeconds = 0.0F;
    float locomotionTransitionAlpha = 1.0F;
    float upperBodyTransitionAlpha = 1.0F;
    float landSeconds = 0.0F;
    float landBlend = 0.0F;
    float landStrength = 1.0F;
    float crouchBlend = 0.0F;
    float turnLean = 0.0F;
    float previousVerticalVelocity = 0.0F;
    float previousMantleProgress01 = 0.0F;
    float previousReloadProgress01 = 0.0F;
    bool previousReloading = false;
    bool previousAdsActive = false;
    CarryState carry{};
    std::uint64_t simulationTick = 0U;
    std::array<CharacterAnimationEventMarker, kMaxCharacterAnimationEvents> events{};
    std::size_t eventCount = 0U;
    // Positive once the rifle is being brought back to both hands in this slide.
    float slideGripProgress = 0.0F;
    float slideSupportAlpha = 0.0F;
    float slideReachProgress = 0.F;
    float slideReachSeconds = .1F;
    float wallReachProgress = 1.0F;
    // Camera bob continues through flight and idle. Foot contacts do not.
    float bobPhase = 0.F;
    StepMotion step{};
    LedgePose ledge{};
    float ledgeRelease = 0.F;
    movement::MantleCandidate observedLedge{};
    novacore::math::Vec3 observedEntry{};
    novacore::math::Vec3 previousTravel{};
    float stopImpulse = 0.F;
    float stopSide = 0.F;
    // Load carried into the latest shot. The sight has a shorter recovery.
    RifleShot shotStart{};
    float shotRemaining = 0.F;
    SlideLoad slideLoad{};
    float slideSeconds = 0.F;
    float slideSteering = 0.F;
    float contactImpact = 0.F;
    float observedFallAcceleration = 0.F;
    // Local presentation only. A draw can skip tick one after a respawn.
    std::uint32_t poseGeneration = 0;
};

struct CharacterAnimationFrame final {
    CharacterAnimationClip locomotionClip = CharacterAnimationClip::Idle;
    CharacterAnimationClip upperBodyClip = CharacterAnimationClip::Idle;
    CharacterAnimationClip previousLocomotionClip = CharacterAnimationClip::Idle;
    CharacterAnimationClip previousUpperBodyClip = CharacterAnimationClip::Idle;

    float locomotionAlpha = 0.0F;
    float upperBodyAlpha = 0.0F;
    float gaitPhase = 0.0F;
    float stride01 = 0.0F;
    float idleBreath01 = 0.0F;
    float adsAlpha = 0.0F;
    float reloadAlpha = 0.0F;
    float reloadActionTime = 0.0F;
    float equipLowerAlpha = 0.0F;
    float sprintCarryAlpha = 0.0F;
    float breachCarryAlpha = 0.0F;
    float fireAlpha = 0.0F;
    float slideAlpha = 0.0F;
    float airborneAlpha = 0.0F;
    float wallRunAlpha = 0.0F;
    float mantleAlpha = 0.0F;
    float energyPlatformAlpha = 0.0F;
    // A single hand gesture spans the short flight and follow-through.
    float platformThrowAlpha = 0.0F;
    float platformThrowPhase = 0.0F;
    float variationPhase = 0.0F;
    float gravityBootAlpha = 0.0F;
    float mantleReachAlpha = 0.0F;
    float wallRunLean = 0.0F;
    float locomotionNormalizedTime = 0.0F;
    float upperBodyNormalizedTime = 0.0F;
    float locomotionTransitionAlpha = 1.0F;
    float upperBodyTransitionAlpha = 1.0F;
    float locomotionForward = 0.0F;
    float locomotionRight = 0.0F;
    float movementAngleDegrees = 0.0F;
    float turnLean = 0.0F;
    float jumpAlpha = 0.0F;
    float fallAlpha = 0.0F;
    // Signed equipment response. The jump and fall markers above remain instantaneous.
    float airborneCarry = 0.0F;
    float landAlpha = 0.0F;
    float crouchAlpha = 0.0F;

    CharacterClipPhase locomotionPhase = CharacterClipPhase::Loop;
    CharacterClipPhase upperBodyPhase = CharacterClipPhase::Loop;
    std::array<CharacterAdditiveLayer, kMaxCharacterAdditiveLayers> additiveLayers{};
    std::size_t additiveLayerCount = 0U;
    std::array<CharacterAnimationEventMarker, kMaxCharacterAnimationEvents> events{};
    std::size_t eventCount = 0U;
    std::uint64_t simulationTick = 0U;
    CharacterSkeletonPose pose{};

    novacore::math::Vec3 firstPersonWeaponOffset{};
    novacore::math::Vec3 firstPersonArmsOffset{};
    novacore::math::Vec3 firstPersonBodyOffset{};
    novacore::math::Vec3 rightHandLocalOffset{};
    novacore::math::Vec3 leftHandLocalOffset{};
    novacore::math::Vec3 supportElbowLocalOffset{};
    novacore::math::Vec3 thirdPersonBodyOffset{};

    float firstPersonWeaponYawAddDegrees = 0.0F;
    float firstPersonWeaponPitchAddDegrees = 0.0F;
    float firstPersonWeaponRollAddDegrees = 0.0F;
    float firstPersonArmsYawAddDegrees = 0.0F;
    float firstPersonArmsPitchAddDegrees = 0.0F;
    float firstPersonArmsRollAddDegrees = 0.0F;
    float firstPersonBodyPitchDegrees = 0.0F;
    float firstPersonBodyRollDegrees = 0.0F;
    float thirdPersonBodyPitchDegrees = 0.0F;
    float thirdPersonBodyRollDegrees = 0.0F;
    CarryPose carry{};
    float slideGripAlpha = 0.0F;
    float slideSupportAlpha = 0.0F;
    float wallReachAlpha = 1.0F;
    float bobPhase = 0.F;
    StepMotion step{};
    LedgePose ledge{};
    RifleShot rifleShot{};
    SlideLoad slideLoad{};
    std::uint32_t poseGeneration = 0;

    [[nodiscard]] float swayPhase() const { return simulationTick ? bobPhase : gaitPhase; }

    [[nodiscard]] float shoulderLoad() const {
        return step.loadedSide + step.support *
            (.38F * step.drive + .56F * slideAlpha + .42F * step.plant + .24F * crouchAlpha);
    }
};

// Shared between root placement and the model-space pitch correction.
// Animated traversal already moves the spine and pelvis.
[[nodiscard]] inline float projectRootWeight(const CharacterAnimationFrame& pose) {
    return 1.0F - std::clamp(std::max({pose.slideAlpha, pose.airborneAlpha, pose.wallRunAlpha, pose.landAlpha}),
                             0.0F, 1.0F);
}

struct ProjectWeaponMotion final {
    // Weapon-local metres and rotation offsets from the current hip/ADS mount.
    novacore::math::Vec3 position{};
    float pitchDegrees = 0.0F;
    float yawDegrees = 0.0F;
    float rollDegrees = 0.0F;
    // The firing hand stays on its contact. The support palm returns to its contact at the end.
    novacore::math::Vec3 supportTravel{};
    float supportReloadAlpha = 0.0F;
    float magazineExtractionAlpha = 0.0F;
    float magazineSweep = 0.F;
    float magazineFeed = 0.F;
};

[[nodiscard]] ProjectWeaponMotion projectShotMotion(weapons::WeaponClass weaponClass, float ads, float shot);

[[nodiscard]] ProjectWeaponMotion evaluateProjectWeaponMotion(
    const CharacterAnimationFrame& frame,
    const weapons::WeaponRuntimeState& weapon,
    weapons::WeaponClass weaponClass,
    float ads,
    float shotCue);

[[nodiscard]] float projectWeaponChestFollowWeight(
    const CharacterAnimationFrame& frame, float ads, float viewPitchDegrees, bool cameraMountedWeapon = false);

void resetCharacterAnimation(CharacterAnimationState& state);

// Record one confirmed remote rifle marker, even if its pose is culled.
void recordObservedRifleShot(CharacterAnimationState& state, float secondsSincePreviousShot);

[[nodiscard]] CharacterAnimationFrame updateCharacterAnimation(
    CharacterAnimationState& state,
    const CharacterAnimationInput& input);

[[nodiscard]] CharacterAnimationFrame updateCharacterAnimation(
    CharacterAnimationState& state, const CharacterAnimationInput& input,
    const movement::PlayerMovementState& motion, const movement::MovementTuning& tuning);

[[nodiscard]] CharacterAnimationFrame evaluateCharacterAnimation(
    const CharacterAnimationState& state,
    const CharacterAnimationInput& input);

[[nodiscard]] std::string_view characterAnimationClipName(CharacterAnimationClip clip);

[[nodiscard]] std::string_view characterAnimationEventName(CharacterAnimationEvent event);

[[nodiscard]] std::string_view characterBoneName(CharacterBone bone);

[[nodiscard]] std::string_view characterSocketName(CharacterSocket socket);

[[nodiscard]] const CharacterBonePose* findCharacterBonePose(
    const CharacterSkeletonPose& pose,
    CharacterBone bone);

[[nodiscard]] const CharacterSocketPose* findCharacterSocketPose(
    const CharacterSkeletonPose& pose,
    CharacterSocket socket);

[[nodiscard]] bool hasCharacterAnimationEvent(
    const CharacterAnimationFrame& frame,
    CharacterAnimationEvent event);

} // namespace nemisis::player
