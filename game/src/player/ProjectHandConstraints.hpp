#pragma once

#include "nemisis/player/PlayerHandConstraints.hpp"

namespace nemisis::player::detail {

[[nodiscard]] bool buildProjectHandConstraintRig(const novacore::animation::Skeleton& skeleton,
                                                 PlayerHandConstraintRig& rig);

// Replace only the released grip. The common trajectory runs before either
// two-bone solver so the same constraints and residual checks still apply.
bool traversalGrip(const HandIKArm& arm, std::size_t side, const novacore::animation::Skeleton& skeleton,
                   const novacore::animation::GlobalPose& base, const PlayerHandTargets& targets,
                   novacore::math::Vec3& position, novacore::math::Quat& rotation,
                   novacore::math::Vec3& pole, novacore::animation::LocalPose& local,
                   PlayerHandConstraintResult& result);

[[nodiscard]] PlayerHandConstraintResult
applyProjectHandConstraints(const PlayerHandConstraintRig& rig, const novacore::animation::Skeleton& skeleton,
                            const novacore::animation::LocalPose& local, const novacore::animation::GlobalPose& global,
                            const PlayerHandTargets& targets, novacore::animation::LocalPose& outLocal,
                            novacore::animation::GlobalPose& outGlobal,
                            const novacore::animation::GlobalPoseEvaluator* evaluator);

inline bool validateHandSkeleton(const novacore::animation::Skeleton& skeleton,
                                const novacore::animation::GlobalPoseEvaluator* evaluator) {
    return evaluator ? evaluator->matches(skeleton) : novacore::animation::validateSkeleton(skeleton).valid();
}

inline bool evaluateHandPose(const novacore::animation::Skeleton& skeleton,
                             const novacore::animation::GlobalPoseEvaluator* evaluator,
                             const novacore::animation::LocalPose& local, novacore::animation::GlobalPose& global) {
    return evaluator ? evaluator->evaluate(local, global) : novacore::animation::evaluateGlobalPose(skeleton, local, global);
}

} // namespace nemisis::player::detail
