#pragma once

#include "novacore/animation/Skeleton.hpp"

#include <array>
#include <cstddef>
#include <limits>
#include <optional>

namespace nemisis::player {

struct HandIKArm final {
    novacore::animation::JointIndex shoulder = novacore::animation::invalidJointIndex;
    novacore::animation::JointIndex elbow = novacore::animation::invalidJointIndex;
    novacore::animation::JointIndex wrist = novacore::animation::invalidJointIndex;
    std::size_t socketIndex = std::numeric_limits<std::size_t>::max();
    novacore::math::Vec3 poleParent{};
    novacore::math::Vec3 bendAxisMid{};
    struct FingerJoint {
        novacore::animation::JointIndex joint = novacore::animation::invalidJointIndex;
        novacore::math::Quat extended{};
    };
    std::array<FingerJoint, 15> openHand{};
};

struct PlayerHandConstraintRig final {
    // Right, then left. Calibrated against the selected authored hierarchy.
    std::array<HandIKArm, 2> arms{};
    bool valid = false;
};

struct SupportWall final {
    novacore::math::Vec3 center{};
    novacore::math::Vec3 halfExtents{};
    novacore::math::Vec3 normal{}; // Outward face normal toward the player.
    float weight = 0.0F;
};

// Shoulder-relative target for the short return to the grip. No collider
// or world-space contact survives the frame that generated it.
struct WallBracePose final {
    std::size_t side = 0;
    novacore::math::Vec3 offset{}, fingers{}, palm{}, bend{};
    float weight = 0.0F;
};

struct LedgeContact final {
    novacore::math::Vec3 wrist{}, fingers{}, palm{};
    float weight = 0.F;
};

struct PlayerHandTargets final {
    novacore::animation::Mat4 armsWorld{};
    novacore::animation::Mat4 rightGripWorld{};
    novacore::animation::Mat4 leftGripWorld{};
    std::optional<std::array<novacore::math::Vec3, 2>> elbowPolesModel{};
    bool projectRifleGrip = false;
    float projectSupportRelease = 0.0F;
    float slideAlpha = 0.0F;
    float platformThrowAlpha = 0.0F;
    float platformThrowPhase = 0.0F;
    std::optional<SupportWall> supportWall{};
    bool allowWallWithdrawal = true;
    std::optional<WallBracePose> withdrawal{};
    LedgeContact ledge{};
    float slideBank = 0.F;
    float slideLoad = 0.F;
};

enum class HandConstraintStatus { Disabled, Applied, Unreachable, Invalid };

struct PlayerHandConstraintResult final {
    HandConstraintStatus status = HandConstraintStatus::Disabled;
    std::array<bool, 2> reached{};
    std::array<float, 2> residualMeters{};
    std::array<float, 2> orientationResidualDegrees{
        std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::quiet_NaN()};
    std::array<unsigned, 2> iterations{};
    std::optional<WallBracePose> brace{};

    [[nodiscard]] bool applied() const {
        return status == HandConstraintStatus::Applied || status == HandConstraintStatus::Unreachable;
    }
};

[[nodiscard]] bool buildPlayerHandConstraintRig(
    const novacore::animation::Skeleton& skeleton,
    PlayerHandConstraintRig& outRig);

// NovaCore supplies one sampled base pose and performs final global evaluation.
// Only rotations change. Invalid input leaves both outputs at the base pose;
// unreachable targets retain a bounded pose and report the actual residual.
// The optional evaluator must be prepared for this same immutable skeleton.
[[nodiscard]] PlayerHandConstraintResult applyPlayerHandConstraints(
    const PlayerHandConstraintRig& rig,
    const novacore::animation::Skeleton& skeleton,
    const novacore::animation::LocalPose& baseLocal,
    const novacore::animation::GlobalPose& baseGlobal,
    const PlayerHandTargets& targets,
    novacore::animation::LocalPose& outLocal,
    novacore::animation::GlobalPose& outGlobal,
    const novacore::animation::GlobalPoseEvaluator* evaluator = nullptr);

} // namespace nemisis::player
