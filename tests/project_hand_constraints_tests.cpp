#include "nemisis/player/PlayerHandConstraints.hpp"
#include "novacore/assets/GltfAnimationBridge.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace novacore;
using namespace nemisis::player;
void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}
bool equal(math::Vec3 a, math::Vec3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
bool equal(math::Quat a, math::Quat b) { return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w; }
float dot(math::Vec3 a, math::Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
math::Vec3 unit(math::Vec3 v) { return v * (1.0F / std::sqrt(v.lengthSquared())); }
math::Vec3 cross(math::Vec3 a, math::Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

// Deliberately author a rigid target using an orthogonal basis. This defines a
// target; it does not repeat the adapter's polar decomposition implementation.
animation::Mat4 rigidTarget(const animation::Mat4& palm, math::Vec3 offset) {
    const auto x = unit(animation::transformDirection(palm, {1, 0, 0}));
    const auto initialY = animation::transformDirection(palm, {0, 1, 0});
    const auto y = unit(initialY - x * dot(x, initialY));
    const auto z = cross(x, y);
    animation::Mat4 target;
    const std::array axes{x, y, z};
    for (std::size_t c = 0; c < 3; ++c) {
        target.at(0, c) = axes[c].x;
        target.at(1, c) = axes[c].y;
        target.at(2, c) = axes[c].z;
    }
    const auto p = animation::matrixTranslation(palm) + offset;
    target.at(0, 3) = p.x;
    target.at(1, 3) = p.y;
    target.at(2, 3) = p.z;
    return target;
}

void preserved(const animation::LocalPose& before, const animation::LocalPose& after,
               const PlayerHandConstraintRig& rig, bool allRotations = false) {
    require(before.joints.size() == after.joints.size(), "all weighted/helper joints retained");
    for (std::size_t j = 0; j < before.joints.size(); ++j) {
        require(equal(before.joints[j].translation, after.joints[j].translation) &&
                    equal(before.joints[j].scale, after.joints[j].scale),
                "all authored translations/scales retained exactly");
        bool selected = false;
        for (const auto& arm : rig.arms) {
            selected = selected || j == arm.shoulder || j == arm.elbow || j == arm.wrist;
        }
        if (!selected || allRotations) {
            require(equal(before.joints[j].rotation, after.joints[j].rotation),
                    "intermediate/finger/non-selected rotations retained exactly");
        }
    }
}

// For a positive affine A, polar(A)=R iff R^T A is symmetric positive definite.
// This independently checks rigid palm orientation without copying the solver.
void orientation(const animation::Mat4& actual, const animation::Mat4& desired) {
    float metric[3][3]{};
    for (std::size_t r = 0; r < 3; ++r) {
        for (std::size_t c = 0; c < 3; ++c) {
            for (std::size_t k = 0; k < 3; ++k) {
                metric[r][c] += desired.at(k, r) * actual.at(k, c);
            }
        }
    }
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            require(std::abs(metric[r][c] - metric[c][r]) < 0.0001F,
                    "actual palm rigid orientation matches the authored target");
        }
    }
    require(metric[0][0] > 0 && metric[0][0] * metric[1][1] - metric[0][1] * metric[1][0] > 0,
            "palm orientation does not reflect or collapse the real affine frame");
}

void rifleForearmAndDigits(const animation::Skeleton& skeleton, const PlayerHandConstraintRig& rig,
                          const animation::GlobalPoseEvaluator& evaluator) {
    constexpr float rad = 0.01745329252F;
    const auto around = [](math::Vec3 axis, float angle) {
        const auto s = std::sin(angle * .5F);
        return math::Quat{axis.x*s,axis.y*s,axis.z*s,std::cos(angle*.5F)};
    };
    const auto deltaDegrees = [=](math::Quat a, math::Quat b) {
        const auto q = animation::multiply(animation::conjugate(a), b);
        return 2.F * std::atan2(std::sqrt(q.x*q.x + q.y*q.y + q.z*q.z),std::abs(q.w)) / rad;
    };
    auto base = animation::makeBindPose(skeleton);
    const auto& left = rig.arms[1];
    const auto distal = skeleton.joints[left.wrist].parent;
    const auto first = animation::findJoint(skeleton,"DEF-f_pinky.01.L").value();
    const auto second = animation::findJoint(skeleton,"DEF-f_pinky.02.L").value();
    const auto last = animation::findJoint(skeleton,"DEF-f_pinky.03.L").value();
    // Left M4 ready curl from the cook: almost all flexion on the first joint.
    base.joints[first].rotation = animation::multiply(base.joints[first].rotation,
        around(unit({.99955F,0,.03007F}),100.F*rad));
    for (const auto& arm : rig.arms) {
        base.joints[arm.elbow].rotation = animation::multiply(base.joints[arm.elbow].rotation,
            around(arm.bendAxisMid,-.65F));
    }
    animation::GlobalPose global;
    require(evaluator.evaluate(base,global), "bent five-joint Project arms evaluate");
    PlayerHandTargets targets;
    targets.projectRifleGrip = true;
    animation::Mat4 right, leftPalm;
    require(animation::evaluateSocket(skeleton,global,rig.arms[0].socketIndex,right) &&
            animation::evaluateSocket(skeleton,global,left.socketIndex,leftPalm),"Project grip frames evaluate");
    targets.rightGripWorld = rigidTarget(right,{});
    const auto wrist = animation::matrixTranslation(global.joints[left.wrist]);
    const auto axis = unit(wrist - animation::matrixTranslation(global.joints[distal]));
    const auto fingerPoint = [&](const animation::GlobalPose& pose) {
        return animation::transformPoint(pose.joints[last], {0,.014F,0});
    };
    animation::LocalPose previous, solved;
    animation::GlobalPose final;
    for (const float twist : {-179.F,179.F}) {
        const auto rotation = around(axis,twist*rad);
        const auto aboutWrist = animation::matrixFromTransform(
            {wrist - animation::rotate(rotation,wrist),rotation,{1,1,1}});
        targets.leftGripWorld = rigidTarget(animation::multiply(aboutWrist,leftPalm),{});
        const auto result = applyPlayerHandConstraints(rig,skeleton,base,global,targets,solved,final,&evaluator);
        require(result.reached[0] && result.reached[1] && result.residualMeters[1] < .001F &&
                result.orientationResidualDegrees[1] < .5F, "rolled Project grips retain position and orientation");
        const auto wristAxis = unit(base.joints[left.wrist].translation);
        const auto d = animation::multiply(solved.joints[left.wrist].rotation,
                                           animation::conjugate(skeleton.joints[left.wrist].bindLocal.rotation));
        const auto roll = 2.F*std::atan2(dot({d.x,d.y,d.z},wristAxis),d.w);
        std::cout << "Project rolled wrist=" << std::remainder(roll,6.2831853F)/rad
                  << " distal=" << deltaDegrees(base.joints[distal].rotation,solved.joints[distal].rotation) << '\n';
        require(std::abs(std::remainder(roll,6.2831853F)) < 12.F*rad &&
                deltaDegrees(base.joints[distal].rotation,solved.joints[distal].rotation) > 40.F,
                "arm roll is carried by weighted forearm, not concentrated in the wrist");
        require(deltaDegrees(base.joints[second].rotation,solved.joints[second].rotation) > 14.F &&
                deltaDegrees(base.joints[last].rotation,solved.joints[last].rotation) > 7.F,
                "closed little finger curls its middle and distal phalanges");
        if (!previous.joints.empty()) {
            for (const auto joint : {static_cast<int>(left.elbow),distal,static_cast<int>(left.wrist)})
                require(deltaDegrees(previous.joints[joint].rotation,solved.joints[joint].rotation) < 4.F,
                        "whole Project forearm remains continuous across a half turn");
        }
        previous = solved;
    }
    const auto correctedTip = fingerPoint(final);
    targets.projectSupportRelease = .5F;
    require(applyPlayerHandConstraints(rig,skeleton,base,global,targets,solved,final,&evaluator).applied() &&
            deltaDegrees(base.joints[second].rotation,solved.joints[second].rotation) > 7.F &&
            deltaDegrees(base.joints[second].rotation,solved.joints[second].rotation) < 8.F,
            "support fingers continuously release the ready grip on approach");
    targets.projectSupportRelease = 1.F;
    require(applyPlayerHandConstraints(rig,skeleton,base,global,targets,solved,final,&evaluator).applied(), "magazine pose is reachable");
    std::cout << "Project grip tip shift m=" << std::sqrt((fingerPoint(final)-correctedTip).lengthSquared()) << '\n';
    require(
            deltaDegrees(base.joints[second].rotation,solved.joints[second].rotation) < .01F &&
            std::sqrt((fingerPoint(final)-correctedTip).lengthSquared()) < .004F,
            "magazine pose is restored and grip correction keeps fingertip within four millimetres");
}
} // namespace

int main() {
    try {
        assets::GltfMeshData mesh;
        require(assets::loadGltfMeshData(
                    std::filesystem::path(NEMISIS_PROJECT_FPS_CANDIDATE_ROOT) / "arms_palm_proposal.glb", mesh)
                    .ok(),
                "real Project palm candidate imports");
        assets::GltfAnimationAsset asset;
        require(assets::buildGltfAnimationAsset(*mesh.animationData, 0, asset).ok(),
                "real Project animation bridge succeeds");
        PlayerHandConstraintRig rig;
        require(buildPlayerHandConstraintRig(asset.skeleton, rig), "actual weighted five-segment chains calibrate");
        animation::GlobalPoseEvaluator evaluator;
        require(evaluator.prepare(asset.skeleton).valid(), "Project hierarchy prepares for repeated evaluation");
        rifleForearmAndDigits(asset.skeleton, rig, evaluator);
        auto broken = asset.skeleton;
        const auto intermediate = animation::findJoint(broken, "DEF-forearm.R.001");
        require(intermediate.has_value(), "weighted intermediate is present");
        broken.joints[*intermediate].parent = static_cast<int>(rig.arms[0].shoulder);
        PlayerHandConstraintRig invalidRig;
        require(!buildPlayerHandConstraintRig(broken, invalidRig) && !invalidRig.valid,
                "unexpected intermediate ancestry rejects instead of flattening the chain");
        std::size_t cases = 0;
        float largestResidual = 0;
        for (int clip = -1; clip < static_cast<int>(asset.clips.size()); ++clip) {
            if (clip >= 0 && asset.clips[clip].duration <= 0) {
                continue;
            }
            for (float phase : {0.13F, 0.73F}) {
                animation::LocalPose base;
                if (clip < 0) {
                    base = animation::makeBindPose(asset.skeleton);
                } else {
                    require(animation::sampleClip(asset.clips[clip], asset.skeleton, asset.clips[clip].duration * phase,
                                                  animation::WrapMode::Clamp, base),
                            "authored clip samples without dropping scale channels");
                }
                animation::GlobalPose global;
                require(evaluator.evaluate(base, global),
                        "complete sampled hierarchy evaluates");
                for (const auto model :
                     {animation::Transform{},
                      animation::Transform{
                          {3, -0.2F, 5}, animation::normalize({0.07F, 0.31F, -0.03F, 0.93F}), {1, 1, 1}},
                      animation::Transform{
                          {-2, 0.4F, 1}, animation::normalize({-0.04F, 0.2F, 0.08F, 0.97F}), {1.1F, 0.9F, 1.05F}}}) {
                    PlayerHandTargets targets;
                    targets.armsWorld = animation::matrixFromTransform(model);
                    std::array<animation::Mat4, 2> modelTargets;
                    for (std::size_t side = 0; side < 2; ++side) {
                        animation::Mat4 palm;
                        require(animation::evaluateSocket(asset.skeleton, global, rig.arms[side].socketIndex, palm),
                                "actual palm socket evaluates");
                        const auto shoulder = animation::matrixTranslation(global.joints[rig.arms[side].shoulder]);
                        const auto inward = unit(shoulder - animation::matrixTranslation(palm)) * 0.02F;
                        modelTargets[side] = rigidTarget(palm, inward);
                    }
                    targets.rightGripWorld = rigidTarget(animation::multiply(targets.armsWorld, modelTargets[0]), {});
                    targets.leftGripWorld = rigidTarget(animation::multiply(targets.armsWorld, modelTargets[1]), {});
                    animation::LocalPose solved;
                    animation::GlobalPose final;
                    const auto result =
                        applyPlayerHandConstraints(rig, asset.skeleton, base, global, targets, solved, final, &evaluator);
                    require(result.status == HandConstraintStatus::Applied && result.reached[0] && result.reached[1],
                            "both real Project palms reach the authored rigid targets");
                    if (cases == 0) {
                        animation::LocalPose legacyLocal;
                        animation::GlobalPose legacyGlobal;
                        const auto legacy = applyPlayerHandConstraints(rig, asset.skeleton, base, global, targets,
                                                                       legacyLocal, legacyGlobal);
                        require(legacy.applied() && legacy.residualMeters == result.residualMeters &&
                                    legacyGlobal.joints.size() == final.joints.size(),
                                "prepared and validating Project hand constraints agree");
                        for (std::size_t joint = 0; joint < final.joints.size(); ++joint) {
                            require(legacyGlobal.joints[joint].values == final.joints[joint].values,
                                    "prepared Project hand constraints preserve all final joint matrices");
                        }
                    }
                    preserved(base, solved, rig);
                    for (std::size_t side = 0; side < 2; ++side) {
                        animation::Mat4 palm;
                        require(animation::evaluateSocket(asset.skeleton, final, rig.arms[side].socketIndex, palm),
                                "constrained actual palm evaluates");
                        const auto actual =
                            animation::transformPoint(targets.armsWorld, animation::matrixTranslation(palm));
                        const auto expected =
                            animation::matrixTranslation(side == 0 ? targets.rightGripWorld : targets.leftGripWorld);
                        const auto residual = std::sqrt((actual - expected).lengthSquared());
                        require(residual <= 0.001F && std::abs(residual - result.residualMeters[side]) < 0.000001F,
                                "independent world-space actual socket residual stays "
                                "within one millimetre");
                        largestResidual = std::max(largestResidual, residual);
                        orientation(animation::multiply(targets.armsWorld, palm),
                                    side == 0 ? targets.rightGripWorld : targets.leftGripWorld);
                        require(result.orientationResidualDegrees[side] <= 0.5F && result.iterations[side] >= 1 &&
                                    result.iterations[side] <= 4,
                                "actual orientation and bounded ozz iteration budget reported");
                    }
                    assets::GltfMeshData before, after;
                    require(assets::skinGltfMesh(mesh, asset, global, before).ok() &&
                                assets::skinGltfMesh(mesh, asset, final, after).ok(),
                            "final full-affine pose skins actual Project geometry");
                    float drift = 0;
                    for (std::size_t p = 0; p < before.primitives.size(); ++p) {
                        require(before.primitives[p].joints == after.primitives[p].joints &&
                                    before.primitives[p].weights == after.primitives[p].weights,
                                "skin palette/weights remain unchanged");
                        for (std::size_t v = 0; v < before.primitives[p].positions.size(); ++v) {
                            drift = std::max(
                                drift,
                                (before.primitives[p].positions[v] - after.primitives[p].positions[v]).lengthSquared());
                        }
                    }
                    require(drift > 0.00000001F, "actual weighted vertices deform, not only debug sockets");
                    auto invalidTargets = targets;
                    invalidTargets.rightGripWorld.at(0, 0) = std::numeric_limits<float>::quiet_NaN();
                    auto aliasLocal = base;
                    auto aliasGlobal = global;
                    require(applyPlayerHandConstraints(rig, asset.skeleton, aliasLocal, aliasGlobal, invalidTargets,
                                                       aliasLocal, aliasGlobal, &evaluator)
                                    .status == HandConstraintStatus::Invalid,
                            "invalid affine data rejects transactionally even with "
                            "aliased outputs");
                    preserved(base, aliasLocal, rig, true);
                    auto unreachable = targets;
                    unreachable.rightGripWorld.at(0, 3) += 20;
                    const auto failed =
                        applyPlayerHandConstraints(rig, asset.skeleton, base, global, unreachable, solved, final);
                    require(failed.status == HandConstraintStatus::Unreachable && !failed.reached[0] &&
                                failed.residualMeters[0] > 10,
                            "real unreachable goal reports its actual large residual");
                    preserved(base, solved, rig);
                    ++cases;
                }
            }
        }
        std::cout << "Project affine ozz cases=" << cases << " max_world_residual_m=" << largestResidual
                  << "; physical weapon contact/artist acceptance remains separate\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
