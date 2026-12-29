#pragma once

#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerComponents.hpp"
#include "nemisis/weapons/WeaponTypes.hpp"

#include "novacore/math/Types.hpp"
#include "novacore/animation/AnimationTypes.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace nemisis::player {

enum class FirstPersonRigJoint : std::uint8_t {
    Root,
    Pelvis,
    Spine,
    Chest,
    Neck,
    Head,
    RightClavicle,
    RightUpperArm,
    RightForearm,
    RightHand,
    LeftClavicle,
    LeftUpperArm,
    LeftForearm,
    LeftHand,
    WeaponRoot,
    Muzzle,
    Count
};

inline constexpr std::size_t kFirstPersonRigJointCount =
    static_cast<std::size_t>(FirstPersonRigJoint::Count);

enum class FirstPersonRigSocket : std::uint8_t {
    Camera,
    BodyRoot,
    WeaponRoot,
    Muzzle,
    EjectionPort,
    RightGrip,
    LeftGrip,
    RightHand,
    LeftHand,
    SupportElbow,
    Count
};

inline constexpr std::size_t kFirstPersonRigSocketCount =
    static_cast<std::size_t>(FirstPersonRigSocket::Count);

struct FirstPersonRigMountDesc final {
    // Camera-relative artistic offsets: +X right, +Y up, +Z ahead.
    novacore::math::Vec3 hipOffset{};
    novacore::math::Vec3 adsOffset{};
    novacore::math::Vec3 scale{1.0F, 1.0F, 1.0F};
    float yawCorrectionDegrees = 0.0F;
    float pitchCorrectionDegrees = 0.0F;
    float rollCorrectionDegrees = 0.0F;
    float recoilYawScale = 0.50F;
    float recoilPitchScale = 0.38F;
    float reloadPitchDegrees = 8.0F;
    float reloadRollDegrees = 8.0F;
};

struct FirstPersonRigSocketLayout final {
    // Actual canonical asset coordinates; +X is not camera-right. Transform
    // these with the proper mesh instance rotation, never the camera basis.
    novacore::math::Vec3 muzzle{0.0F, 0.028F, 0.78F};
    novacore::math::Vec3 ejectionPort{0.105F, 0.052F, 0.34F};
    novacore::math::Vec3 rightGrip{0.060F, -0.030F, 0.145F};
    novacore::math::Vec3 leftGrip{-0.090F, -0.055F, 0.380F};
};

struct FirstPersonRigInput final {
    novacore::math::Vec3 cameraPosition{};
    PlayerViewComponent view{};
    CharacterAnimationFrame animation{};
    weapons::WeaponRuntimeState weapon{};
    weapons::WeaponClass weaponClass = weapons::WeaponClass::AssaultRifle;
    movement::MovementMode movementMode = movement::MovementMode::Grounded;
    novacore::math::Vec3 headBobOffset{};
    novacore::math::Vec3 weaponSwayOffset{};
    FirstPersonRigMountDesc weaponMount{};
    FirstPersonRigMountDesc armsMount{};
    FirstPersonRigMountDesc bodyMount{};
    FirstPersonRigSocketLayout weaponSockets{};
    float cameraRollDegrees = 0.0F;
    float adsAlpha = 0.0F;
    float speed01 = 0.0F;
    float mantleProgress01 = 0.0F;
    bool hasWallRunContact = false;
    bool hasAnimationFrame = false;
};

struct FirstPersonJointPose final {
    FirstPersonRigJoint joint = FirstPersonRigJoint::Root;
    FirstPersonRigJoint parent = FirstPersonRigJoint::Count;
    novacore::math::Vec3 localPosition{};
    novacore::math::Vec3 worldPosition{};
    float yawDegrees = 0.0F;
    float pitchDegrees = 0.0F;
    float rollDegrees = 0.0F;
};

struct FirstPersonRigSocketPose final {
    FirstPersonRigSocket socket = FirstPersonRigSocket::Camera;
    FirstPersonRigJoint joint = FirstPersonRigJoint::Root;
    novacore::math::Vec3 localPosition{};
    novacore::math::Vec3 worldPosition{};
    float yawDegrees = 0.0F;
    float pitchDegrees = 0.0F;
    float rollDegrees = 0.0F;
    bool valid = false;
};

struct FirstPersonRigAttachment final {
    novacore::math::Vec3 position{};
    novacore::math::Vec3 scale{1.0F, 1.0F, 1.0F};
    float yawDegrees = 0.0F;
    float pitchDegrees = 0.0F;
    float rollDegrees = 0.0F;
    float alpha = 1.0F;
    bool visible = true;
};

struct FirstPersonRigFrame final {
    std::array<FirstPersonJointPose, kFirstPersonRigJointCount> joints{};
    std::array<FirstPersonRigSocketPose, kFirstPersonRigSocketCount> sockets{};
    FirstPersonRigAttachment weapon{};
    FirstPersonRigAttachment arms{};
    FirstPersonRigAttachment body{};
    FirstPersonRigAttachment rightHand{};
    FirstPersonRigAttachment leftHand{};
    FirstPersonRigAttachment supportElbow{};
    FirstPersonRigAttachment muzzle{};
    float lookDownBodyAlpha = 0.0F;
    float reloadArc = 0.0F;
    float wallRunRollDegrees = 0.0F;
    // The resource is split once. A seated magazine uses the exact receiver mount.
    std::optional<FirstPersonRigAttachment> magazine;
    std::optional<FirstPersonRigAttachment> trigger;

    [[nodiscard]] FirstPersonRigAttachment magazineMount() const {
        return magazine ? *magazine : weapon;
    }
};

[[nodiscard]] std::string_view firstPersonRigJointName(FirstPersonRigJoint joint);
[[nodiscard]] std::string_view firstPersonRigSocketName(FirstPersonRigSocket socket);

[[nodiscard]] const FirstPersonJointPose& firstPersonRigJoint(
    const FirstPersonRigFrame& frame,
    FirstPersonRigJoint joint);

[[nodiscard]] const FirstPersonRigSocketPose& firstPersonRigSocket(
    const FirstPersonRigFrame& frame,
    FirstPersonRigSocket socket);

[[nodiscard]] FirstPersonRigFrame evaluateFirstPersonRig(const FirstPersonRigInput& input);

// Matches RenderMesh3D's T * Ry * Rx * Rz * S instance convention.
[[nodiscard]] novacore::animation::Mat4 firstPersonAttachmentMatrix(const FirstPersonRigAttachment& attachment);

} // namespace nemisis::player
