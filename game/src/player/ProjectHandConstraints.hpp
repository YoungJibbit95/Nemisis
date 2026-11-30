#pragma once

#include "nemisis/player/PlayerHandConstraints.hpp"

namespace nemisis::player::detail {

[[nodiscard]] bool buildProjectHandConstraintRig(const novacore::animation::Skeleton& skeleton,
                                                 PlayerHandConstraintRig& rig);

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
