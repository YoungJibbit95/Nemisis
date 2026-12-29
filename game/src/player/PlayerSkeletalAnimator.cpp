#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "nemisis/player/VesperCellPose.hpp"
#include "FirstPersonElbow.hpp"
#include "PlayerPoseMath.hpp"
#include "locomotion/AnatomicalMotion.hpp"
#include "locomotion/CombatCarry.hpp"
#include "locomotion/SlideTorso.hpp"
#include "locomotion/TriggerContact.hpp"
#include "locomotion/TraversalMotion.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <initializer_list>
#include <string>
#include <tuple>

namespace nemisis::player {

namespace {

[[nodiscard]] std::string lowercase(std::string_view value) {
    std::string result(value);
    std::ranges::transform(result, result.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return result;
}

[[nodiscard]] bool containsHint(std::string_view name, std::string_view hint) {
    return lowercase(name).find(lowercase(hint)) != std::string::npos;
}

using pose_detail::cross;
using pose_detail::dot;
using pose_detail::unit;

#if defined(NEMISIS_ENABLE_HAND_IK)
// The two Project sleeves have nonuniform scale. Compare rigid rotations,
// not the lengths or shear of the three palm axes.
using PalmBasis = std::array<novacore::math::Vec3, 3>;
[[nodiscard]] bool palmBasis(const novacore::animation::Mat4& m, PalmBasis& basis) {
    auto& [x, y, z] = basis;
    for (int i = 0; i < 3; ++i) basis[i] = {m.at(0, i), m.at(1, i), m.at(2, i)};
    for (int pass = 0; pass < 12; ++pass) {
        const auto det = dot(x, cross(y, z));
        if (!(det > 0.F) || !std::isfinite(det)) return false;
        const PalmBasis cofactor{cross(y, z), cross(z, x), cross(x, y)};
        const auto norm = [](const PalmBasis& b) {
            return dot(b[0], b[0]) + dot(b[1], b[1]) + dot(b[2], b[2]);
        };
        const auto scale = std::sqrt(std::sqrt(norm(cofactor) / norm(basis)) / det);
        float error = 0.F;
        for (int i = 0; i < 3; ++i) {
            const auto next = basis[i] * (.5F * scale) + cofactor[i] * (.5F / (det * scale));
            if (!novacore::animation::isFinite(next)) return false;
            error = std::max(error, (next - basis[i]).lengthSquared());
            basis[i] = next;
        }
        if (error < 1.e-12F) return true;
    }
    return false;
}

[[nodiscard]] bool measureStudioPalm(const novacore::animation::Mat4& palm,
                                     const PlayerHandTargets& targets, std::size_t side,
                                     PlayerHandConstraintResult& result) {
    using namespace novacore::animation;
    const auto& goal = side == 0 ? targets.rightGripWorld : targets.leftGripWorld;
    PalmBasis actual, desired;
    if (!palmBasis(multiply(targets.armsWorld, palm), actual) || !palmBasis(goal, desired)) return false;
    float trace = 0.F;
    novacore::math::Vec3 skew{};
    for (int i = 0; i < 3; ++i) {
        trace += dot(actual[i], desired[i]);
        skew = skew + cross(actual[i], desired[i]);
    }
    const auto offset = transformPoint(targets.armsWorld, matrixTranslation(palm)) - matrixTranslation(goal);
    result.residualMeters[side] = std::sqrt(offset.lengthSquared());
    result.orientationResidualDegrees[side] = std::atan2(std::sqrt(skew.lengthSquared()), trace - 1.F) * 57.29578F;
    if (!std::isfinite(result.residualMeters[side])) return false;
    result.reached[side] = result.residualMeters[side] <= .001F && result.orientationResidualDegrees[side] <= .5F;
    return true;
}
#endif

// The older walk/run clips key the clavicles in bind pose. At the end of
// a stride that puts a full shoulder swing into the short fade to armed idle.
// Carry some of the weight of the rifle throughout the stride. Both ends of
// the swing come from this operator's own shoulder keys.
[[nodiscard]] novacore::math::Quat rifleShoulder(
    const novacore::animation::Joint& joint, novacore::math::Quat idle,
    novacore::math::Quat sampled, const CharacterAnimationFrame& frame, bool support) {
    using namespace novacore::animation;
    const float brace = std::max(frame.wallRunAlpha, frame.slideAlpha);
    // Let the shoulder lead the magazine reach, then release it slowly while
    // the support palm closes. Reload alpha alone rises in just eight ticks.
    const float exchange = std::min({pose_detail::elbowEase(frame.reloadActionTime / .18F),
                                     pose_detail::elbowEase((1.F - frame.reloadActionTime) / .24F),
                                     frame.reloadAlpha});
    const float load = support ? .30F + .49F * brace - .29F * exchange
        : .30F + .10F * frame.adsAlpha + .14F * brace + .06F * frame.reloadAlpha;
    auto carry = slerp(joint.bindLocal.rotation, idle, std::clamp(load, 0.F, 1.F));
    // Turn in the parent's frame. The trigger shoulder takes another 2.75
    // degrees under a full landing load. Keep the clavicle length unchanged.
    const float halfAngle = support ? .34F * exchange : -.245F - .024F * landingCompression(frame);
    carry = multiply({0, 0, std::sin(halfAngle), std::cos(halfAngle)}, carry);
    return slerp(carry, sampled, .17F);
}

[[nodiscard]] bool applyProjectRifleAim(
    const novacore::animation::Skeleton& skeleton,
    const novacore::animation::GlobalPose& sampled,
    const std::array<novacore::animation::JointIndex, 2>& chest,
    ProjectRifleAim aim,
    novacore::animation::LocalPose& pose) {
    using namespace novacore::animation;
    Mat4 mount;
    if (!evaluateSocket(skeleton, sampled, "socket_rifle_ready", mount)) {
        return false;
    }
    const auto hipForward = unit(transformDirection(mount, {0, 0, 1}));
    if (hipForward.lengthSquared() < .99F) {
        return false;
    }
    constexpr float radiansPerDegree = 3.14159265358979323846F / 180.F;
    const float pitch = aim.modelPitchDegrees * radiansPerDegree;
    const float yaw = aim.modelYawDegrees * radiansPerDegree;
    const novacore::math::Vec3 aimForward{
        std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
    auto axis = cross(hipForward, aimForward);
    float rotationW = 1.0F + dot(hipForward, aimForward);
    if (rotationW <= 1e-5F) {
        const novacore::math::Vec3 reference = std::abs(hipForward.y) < .9F
            ? novacore::math::Vec3{0, 1, 0} : novacore::math::Vec3{1, 0, 0};
        axis = unit(reference - hipForward * dot(reference, hipForward));
        rotationW = 0.0F;
    }
    const auto correction = slerp({}, normalize({axis.x, axis.y, axis.z, rotationW}), aim.weight);
    const novacore::math::Vec3 modelAxis{correction.x, correction.y, correction.z};
    for (auto joint : chest) {
        const auto parent = skeleton.joints[joint].parent;
        if (parent < 0) {
            return false;
        }
        const auto& frame = sampled.joints[static_cast<std::size_t>(parent)];
        const auto x = unit(transformDirection(frame, {1, 0, 0}));
        const auto z = unit(cross(x, transformDirection(frame, {0, 1, 0})));
        if (z.lengthSquared() < .99F) {
            return false;
        }
        const auto y = cross(z, x);
        const novacore::math::Quat parentCorrection{dot(modelAxis, x), dot(modelAxis, y), dot(modelAxis, z), correction.w};
        pose.joints[joint].rotation = normalize(multiply(parentCorrection, pose.joints[joint].rotation));
    }
    return true;
}

[[nodiscard]] float transitionDuration(CharacterAnimationClip clip) {
    switch (clip) {
    case CharacterAnimationClip::Jump:
    case CharacterAnimationClip::Fall:
    case CharacterAnimationClip::Land:
    case CharacterAnimationClip::Slide:
    case CharacterAnimationClip::WallRun:
    case CharacterAnimationClip::Mantle:
        return 0.08F;
    case CharacterAnimationClip::Sprint:
        return 0.12F;
    case CharacterAnimationClip::Idle:
    case CharacterAnimationClip::Walk:
    case CharacterAnimationClip::Airborne:
    case CharacterAnimationClip::Crouch:
        return 0.16F;
    case CharacterAnimationClip::Reload:
    case CharacterAnimationClip::Ads:
    case CharacterAnimationClip::Fire:
        return 0.10F;
    }
    return 0.14F;
}

bool mergeCompanion(novacore::assets::GltfAnimationData& shared, const novacore::assets::GltfAnimationData& part) {
    using namespace novacore::assets;
    // Candidate subsets retain original source node indices. Reject unrelated
    // assets rather than mapping a different hierarchy by coincidental names.
    const auto vec = [](auto v) { return std::tuple{v.x, v.y, v.z}; };
    const auto quat = [](auto q) { return std::tuple{q.x, q.y, q.z, q.w}; };
    for (const auto& node : part.nodes) {
        const auto found = std::ranges::find(shared.nodes, node.nodeIndex, &GltfNodeData::nodeIndex);
        if (found == shared.nodes.end()) {
            return false;
        }
        const auto& a = found->localTransform;
        const auto& b = node.localTransform;
        if (found->name != node.name || found->parentNodeIndex != node.parentNodeIndex ||
            a.usesMatrix != b.usesMatrix || vec(a.translation) != vec(b.translation) ||
            quat(a.rotation) != quat(b.rotation) || vec(a.scale) != vec(b.scale) ||
            a.matrix.values != b.matrix.values) {
            return false;
        }
    }
    for (const auto& joint : part.skins[0].joints) {
        auto& joints = shared.skins[0].joints;
        const auto found = std::ranges::find(joints, joint.nodeIndex, &GltfJointData::nodeIndex);
        if (found == joints.end()) {
            joints.push_back(joint);
        } else if (found->inverseBindMatrix.values != joint.inverseBindMatrix.values) {
            return false;
        }
    }
    if (part.animations.size() != shared.animations.size()) {
        return false;
    }
    for (const auto& clip : part.animations) {
        const auto found = std::ranges::find(shared.animations, clip.name, &GltfAnimationClipData::name);
        if (found == shared.animations.end() || found->durationSeconds != clip.durationSeconds) {
            return false;
        }
        for (const auto& channel : clip.channels) {
            const auto old = std::ranges::find_if(found->channels, [&](const auto& c) {
                return c.targetNodeIndex == channel.targetNodeIndex && c.targetPath == channel.targetPath;
            });
            if (old == found->channels.end()) {
                found->channels.push_back(channel);
                continue;
            }
            if (old->interpolation != channel.interpolation ||
                !std::ranges::equal(old->vectorKeyframes, channel.vectorKeyframes,
                                    [&](const auto& a, const auto& b) {
                                        return a.timeSeconds == b.timeSeconds && vec(a.value) == vec(b.value) &&
                                               vec(a.inTangent) == vec(b.inTangent) &&
                                               vec(a.outTangent) == vec(b.outTangent);
                                    }) ||
                !std::ranges::equal(
                    old->rotationKeyframes, channel.rotationKeyframes, [&](const auto& a, const auto& b) {
                        return a.timeSeconds == b.timeSeconds && quat(a.value) == quat(b.value) &&
                               quat(a.inTangent) == quat(b.inTangent) && quat(a.outTangent) == quat(b.outTangent);
                    })) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

bool PlayerSkeletalAnimator::initialize(const novacore::assets::GltfMeshData& meshData,
                                        const novacore::assets::GltfMeshData* companion) {
    return initializeShared(std::make_shared<novacore::assets::GltfMeshData>(meshData), SkinningOutput::Vertices, companion);
}

bool PlayerSkeletalAnimator::initializeShared(std::shared_ptr<const novacore::assets::GltfMeshData> source,
                                              SkinningOutput initialOutput,
                                              const novacore::assets::GltfMeshData* companion) {
    reset();
    if (!source) return false;
    sourceMesh_ = std::move(source);
    const auto& meshData = *sourceMesh_;

    novacore::assets::GltfAnimationData imported{};
    if (meshData.animationData != nullptr) {
        imported = *meshData.animationData;
    } else {
        const auto load = novacore::assets::loadGltfAnimationData(meshData.path, imported);
        if (!load.ok()) {
            errors_ = load.errors;
            return false;
        }
    }
    if (imported.skins.empty()) {
        errors_.push_back("Character mesh has no glTF skin");
        return false;
    }

    if (companion != nullptr) {
        if (!companion->animationData || companion->animationData->skins.size() != 1 || imported.skins.size() != 1 ||
            !novacore::assets::buildGltfAnimationAsset(imported, 0U, primarySkinAsset_).ok() ||
            !novacore::assets::buildGltfAnimationAsset(*companion->animationData, 0U, companionSkinAsset_).ok() ||
            !mergeCompanion(imported, *companion->animationData)) {
            errors_.push_back("Companion must share source hierarchy, inverse binds and clip keys");
            return false;
        }
        primarySkinAsset_.clips.clear();
        companionSkinAsset_.clips.clear();
        companionSource_ = *companion;
        hasCompanion_ = true;
    }
    const auto bridge = novacore::assets::buildGltfAnimationAsset(imported, 0U, animationAsset_);
    warnings_ = bridge.warnings;
    errors_ = bridge.errors;
    if (!bridge.ok()) {
        return false;
    }
    if (hasCompanion_) {
        const auto map = [&](const auto& part, auto& result) {
            for (const auto node : part.jointNodeIndices) {
                const auto found = std::ranges::find(animationAsset_.jointNodeIndices, node);
                if (found == animationAsset_.jointNodeIndices.end()) {
                    return false;
                }
                result.push_back(static_cast<std::size_t>(found - animationAsset_.jointNodeIndices.begin()));
            }
            return true;
        };
        if (!map(primarySkinAsset_, primaryPoseMap_) || !map(companionSkinAsset_, companionPoseMap_)) {
            errors_.push_back("Companion palette cannot map to the common pose");
            return false;
        }
    }

    const auto skeletonValidation = runtime_.setImmutableSkeleton(animationAsset_.skeleton);
    if (!skeletonValidation.valid()) {
        for (const auto& issue : skeletonValidation.issues) {
            if (issue.severity == novacore::animation::ValidationSeverity::Error) {
                errors_.push_back(issue.path + ": " + issue.message);
            }
        }
        return false;
    }

    landClip_ = animationAsset_.findClip(meshData.path.stem().string() + "_land");
    gloveCarryClip_ = animationAsset_.findClip("chr_a1_fp_arms_01_sprint");
    gloveReloadClip_ = animationAsset_.findClip("chr_a1_fp_arms_01_reload");
    if (landClip_ == nullptr) {
        landClip_ = animationAsset_.findClip("land");
    }
    readyClip_ = findClipByHints({"developer rifle ready idle"});
    armedIdleClip_ = readyClip_ != nullptr ? findClipByHints({"project m4 armed idle"}) : nullptr;
    readyWalkClip_ = readyClip_ != nullptr ? findClipByHints({"developer rifle ready walk composition"}) : nullptr;
    readyRunClip_ = readyClip_ != nullptr ? findClipByHints({"developer rifle ready run composition"}) : nullptr;
    sidearmGripClip_ = findClipByHints({"project glock grip"});
    if (readyClip_ != nullptr) {
        // Rigify stores the head/shoulder controls and weighted jacket chest
        // on separate branches. Move both while keeping the pelvis/legs in gait.
        const auto control = novacore::animation::findJoint(animationAsset_.skeleton, "spine_fk.003");
        const auto deform = novacore::animation::findJoint(animationAsset_.skeleton, "DEF-spine.003");
        if (!control || !deform) {
            errors_.push_back("Project M4 ADS requires both authored chest branches");
            return false;
        }
        projectAimChest_ = {*control, *deform};
    }
    if (!startIdlePlayback()) return false;

    if (!bindObserverGait()) {
        errors_.push_back("A1 observer gait requires the authored pelvis, spine and leg hierarchy");
        return false;
    }
    if (!bindTraversalRig()) {
        errors_.push_back("Traversal poses require the authored pelvis, torso and leg chains");
        return false;
    }

    const auto upperRoot =
        std::ranges::find_if(animationAsset_.skeleton.joints, [](const novacore::animation::Joint& joint) {
            const auto name = lowercase(joint.name);
            return name.find("chest") != std::string::npos || name.find("spine_02") != std::string::npos ||
                   name.find("spine2") != std::string::npos || name == "spine";
        });
    if (upperRoot != animationAsset_.skeleton.joints.end()) {
        const auto jointIndex = static_cast<novacore::animation::JointIndex>(
            std::distance(animationAsset_.skeleton.joints.begin(), upperRoot));
        upperBodyMask_ = novacore::animation::makeDescendantMask(animationAsset_.skeleton, jointIndex);
        upperBodyMaskReady_ = novacore::animation::validateLayerMask(upperBodyMask_, animationAsset_.skeleton).valid();
    } else if (gloveReloadClip_) {
        const auto hand = novacore::animation::findJoint(animationAsset_.skeleton, "hand.L");
        if (!hand) {
            errors_.push_back("The authored A1 reload needs its left hand and finger chain");
            return false;
        }
        upperBodyMask_ = novacore::animation::makeDescendantMask(animationAsset_.skeleton, *hand);
        upperBodyMask_.weights[*hand] = 0.0F;
        upperBodyMaskReady_ = true;
    }
    if (!skinMeshes(runtime_.globalPose(), initialOutput)) {
        return false;
    }

#if defined(NEMISIS_ENABLE_HAND_IK)
    if (!buildPlayerHandConstraintRig(animationAsset_.skeleton, handRig_) && readyClip_ != nullptr) {
        errors_.push_back("Developer Rifle Ready requires the actual Project palm sockets and deform chains");
        return false;
    }
#endif
    stats_.jointCount = animationAsset_.skeleton.joints.size();
    stats_.socketCount = animationAsset_.skeleton.sockets.size();
    stats_.clipCount = animationAsset_.clips.size();
    stats_.skinnedPrimitiveCount =
        std::ranges::count_if(meshData.primitives, [](const novacore::assets::GltfPrimitiveData& primitive) {
            return primitive.skinIndex >= 0;
        });
    stats_.skinnedVertexCount = 0;
    for (const auto& primitive : meshData.primitives) {
        if (primitive.skinIndex >= 0) {
            stats_.skinnedVertexCount += primitive.positions.size();
        }
    }
    stats_.currentClip = activeClip_->name;
    stats_.initialized = true;
    stats_.poseReady = true;
    return true;
}

bool PlayerSkeletalAnimator::startIdlePlayback() {
    activeClip_ = selectClip(CharacterAnimationClip::Idle);
    if (activeClip_ == nullptr && !animationAsset_.clips.empty()) {
        activeClip_ = &animationAsset_.clips.front();
    }
    if (activeClip_ == nullptr || !runtime_.play(*activeClip_, novacore::animation::WrapMode::Loop).valid()) {
        errors_.push_back("Character skin has no playable animation clip");
        return false;
    }
    if (!runtime_.update(0.0F)) {
        errors_.push_back("Initial character animation pose evaluation failed");
        return false;
    }
    rifleIdleCarryWeight_ = activeClip_ == armedIdleClip_ ? 1.0F : 0.0F;
    return true;
}

void PlayerSkeletalAnimator::reset() {
    studioTake_ = {};
    studioFrame_ = false;
    sourceMesh_ = {};
    skinnedMesh_ = {};
    animationAsset_ = {};
    primarySkinAsset_ = {};
    companionSkinAsset_ = {};
    companionSource_ = {};
    companionSkinned_ = {};
    primaryPoseMap_.clear();
    companionPoseMap_.clear();
    partPose_ = {};
    primaryPalette_.clear();
    companionPalette_.clear();
    cpuVerticesCurrent_ = false;
    hasCompanion_ = false;
    samplePending_ = false;
    runtime_ = {};
    handRig_ = {};
    poseGeneration_ = 0;
    clearPoseHistory();
    constrainedLocal_ = {};
    constrainedGlobal_ = {};
    constrainedPoseReady_ = false;
    observerLegs_ = {};
    observerPelvis_.reset();
    observerSpine_ = {};
    traversalRig_ = {};
    activeClip_ = nullptr;
    landClip_ = nullptr;
    gloveCarryClip_ = nullptr;
    gloveReloadClip_ = nullptr;
    readyClip_ = nullptr;
    armedIdleClip_ = nullptr;
    readyWalkClip_ = nullptr;
    readyRunClip_ = nullptr;
    sidearmGripClip_ = nullptr;
    upperBodyMask_ = {};
    upperBodyMaskReady_ = false;
    stats_ = {};
    warnings_.clear();
    errors_.clear();
}

void PlayerSkeletalAnimator::clearPoseHistory() {
    previousGripPoles_.reset();
    sampledGrip_ = PlayerGripPose::Standard;
    sampledShot_ = {};
    sampledAds_ = 0.F;
    gripDelta_ = 0.F;
    lastBrace_.reset();
    withdrawalAge_ = 0.F;
    previousObserverOrigin_.reset();
    observerTravel_ = {};
    observerGaitPhase_ = 0.F;
    observerGaitWeight_ = 0.F;
    supportHistory_ = {};
    traversalRise_ = traversalFall_ = traversalStrafe_ = 0.F;
    equippedGripAnchor_.reset();
    equippedGripDisplacement_ = {};
    gripFadeRemaining_ = 0.F;
    rifleIdleCarryWeight_ = 0.F;
}

bool PlayerSkeletalAnimator::update(const CharacterAnimationFrame& frame, float deltaSeconds,
                                    const PlayerHandTargets* handTargets) {
    return samplePose(frame, deltaSeconds) && skinPose(handTargets);
}

bool PlayerSkeletalAnimator::applyVesperCup(const novacore::assets::GltfMeshData& equipment,
                                           float reloadTime,float weight) {
    using namespace novacore;
    if (!equipment.animationData || weight<=0.F) return true;
    const auto& clips=equipment.animationData->animations;
    const auto clip=std::ranges::find(clips,"vesper_field_finger_cup",&assets::GltfAnimationClipData::name);
    if (clip==clips.end()) return true;
    if (!samplePending_ || clip->channels.size()!=2) return false;
    if (!constrainedPoseReady_) constrainedLocal_=runtime_.localPose();
    for (const auto& channel:clip->channels) {
        if (channel.targetNodeIndex>=equipment.nodes.size() || channel.rotationKeyframes.empty()) return false;
        const auto& control=equipment.nodes[channel.targetNodeIndex].name;
        const char* bone=control=="VesperIndexCup"?"index.01.L":control=="VesperLittleCup"?"little.01.L":nullptr;
        if (!bone) return false;
        const auto joint=animation::findJoint(animationAsset_.skeleton,bone);
        if (!joint) return false;
        const auto delta=sampleVesperKeys(channel.rotationKeyframes,reloadTime*clip->durationSeconds,animation::slerp);
        auto& q=constrainedLocal_.joints[*joint].rotation;
        q=animation::multiply(q,animation::slerp({},delta,weight));
    }
    constrainedPoseReady_=runtime_.evaluatePose(constrainedLocal_,constrainedGlobal_);
    return constrainedPoseReady_;
}

bool PlayerSkeletalAnimator::samplePose(const CharacterAnimationFrame& frame, float deltaSeconds,
                                       ProjectRifleAim aim, PlayerGripPose grip,
                                       std::optional<ObserverGaitRoot> observerRoot) {
    if (!stats_.initialized || samplePending_) {
        return false;
    }
    stats_.poseReady = false;
    // Drop a malformed presentation sample before it can poison phase and
    // inertia history on later, otherwise valid frames.
    for (const float v : {deltaSeconds, aim.weight, aim.modelPitchDegrees, aim.modelYawDegrees,
                          frame.stride01, frame.gaitPhase, frame.variationPhase, frame.locomotionForward,
                          frame.locomotionRight, frame.crouchAlpha, frame.adsAlpha, frame.fireAlpha,
                          frame.slideAlpha, frame.wallRunAlpha, frame.wallRunLean, frame.landAlpha,
                          frame.airborneAlpha, frame.platformThrowAlpha, frame.idleBreath01, frame.mantleAlpha,
                          frame.ledge.edge.x, frame.ledge.edge.y, frame.ledge.edge.z,
                          frame.ledge.forward.x, frame.ledge.forward.z, frame.ledge.phase, frame.ledge.roll,
                          frame.ledge.weight, frame.ledge.brace, frame.ledge.clearance,
                          frame.step.drive, frame.step.speed, frame.step.braking, frame.step.impulse,
                          frame.step.heading.x, frame.step.heading.z, frame.step.support,
                          frame.step.loadedSide, frame.step.lead, frame.step.plant}) {
        if (!std::isfinite(v)) {
            ++stats_.failedFrameCount;
            return false;
        }
    }

    // A cut restarts playback without rebinding the rig. The old crossfade
    // can otherwise move the new eye and both hands for several draws.
    if (poseGeneration_ != frame.poseGeneration) {
        if (stats_.sampledFrameCount != 0) {
            clearPoseHistory();
            runtime_.clearLayer(0U);
            if (!startIdlePlayback()) {
                ++stats_.failedFrameCount;
                return false;
            }
        }
        poseGeneration_ = frame.poseGeneration;
    }
    if (sampledGrip_ != grip || !(deltaSeconds > 0.F && deltaSeconds < .1F)) previousGripPoles_.reset();
    sampledGrip_ = grip;
    sampledShot_ = grip == PlayerGripPose::RifleSupport ? frame.rifleShot : RifleShot{};
    sampledAds_ = frame.adsAlpha;
    gripDelta_ = deltaSeconds;
    const auto* requestedClip = selectClip(frame.locomotionClip);
    // NovaCore deliberately rejects overlapping fades. Finish the short active
    // fade, then consume the latest gameplay request on a subsequent tick.
    if (requestedClip != nullptr && requestedClip != activeClip_ && !runtime_.transitioning()) {
        // A previous crossfade can consume part of the short landing cue.
        const float start = requestedClip == landClip_
            ? std::max(0.0F, std::clamp(frame.locomotionNormalizedTime, 0.0F, 1.0F) * landClip_->duration -
                                 std::max(0.0F, deltaSeconds))
            : 0.0F;
        if (!activateClip(*requestedClip, transitionDuration(frame.locomotionClip), start)) {
            ++stats_.failedFrameCount;
            stats_.poseReady = false;
            return false;
        }
    }

    const float playbackScale = frame.locomotionClip == CharacterAnimationClip::Sprint
                                    ? std::clamp(0.85F + frame.stride01 * 0.55F, 0.85F, 1.40F)
                                    : std::clamp(0.75F + frame.stride01 * 0.45F, 0.75F, 1.20F);

    const auto* upperClip = selectClip(frame.upperBodyClip);
    const float upperWeight = std::clamp(frame.upperBodyAlpha, 0.0F, 1.0F);
    const bool gloveReload = gloveReloadClip_ && upperClip == gloveReloadClip_;
    if (readyClip_ == nullptr && upperBodyMaskReady_ && (!gloveReloadClip_ || gloveReload) &&
        upperClip != nullptr && upperWeight > 0.001F &&
        upperClip != activeClip_) {
        const auto layerValidation =
            runtime_.setLayer(0U, novacore::animation::AnimationLayerDesc{
                                      upperClip,
                                      upperBodyMask_,
                                      std::clamp(gloveReload ? frame.reloadActionTime : frame.upperBodyNormalizedTime,
                                                 0.0F, 1.0F) * upperClip->duration,
                                      gloveReload ? 0.0F : 1.0F,
                                      upperWeight,
                                      frame.upperBodyClip == CharacterAnimationClip::Reload ||
                                              frame.upperBodyClip == CharacterAnimationClip::Fire
                                          ? novacore::animation::WrapMode::Clamp
                                          : novacore::animation::WrapMode::Loop,
                                  });
        if (!layerValidation.valid()) {
            errors_.push_back("Upper-body animation layer validation failed");
            ++stats_.failedFrameCount;
            stats_.poseReady = false;
            return false;
        }
        stats_.upperBodyClip = upperClip->name;
        stats_.upperBodyWeight = upperWeight;
    } else {
        runtime_.clearLayer(0U);
        stats_.upperBodyClip.clear();
        stats_.upperBodyWeight = 0.0F;
    }
    const float dt = std::max(0.0F, deltaSeconds);
    if (lastBrace_) {
        const auto hand = lastBrace_->side == 0 ? WallHand::Trigger :
            grip == PlayerGripPose::RifleSupport ? WallHand::RifleSupport : WallHand::Support;
        withdrawalAge_ = advanceWallWithdrawal(withdrawalAge_, dt, frame, hand);
        if (withdrawalAge_ >= kWallWithdrawalSeconds) {
            lastBrace_.reset();
        }
    }
    const float playbackDelta = activeClip_ == landClip_ ? dt : dt * playbackScale;
    if (!runtime_.update(playbackDelta)) {
        errors_.push_back("Animation runtime update failed: " + std::string(runtime_.lastError()));
        ++stats_.failedFrameCount;
        stats_.poseReady = false;
        return false;
    }

    if (equippedGripAnchor_) {
        novacore::animation::Mat4 grip;
        if (runtime_.socketTransform("socket_hand_r", grip)) {
            equippedGripDisplacement_ = novacore::animation::matrixTranslation(grip) - *equippedGripAnchor_;
        }
    } else if (gripFadeRemaining_ > 0.0F) {
        const float remaining = std::max(0.0F, gripFadeRemaining_ - playbackDelta);
        equippedGripDisplacement_ = equippedGripDisplacement_ * (remaining / gripFadeRemaining_);
        gripFadeRemaining_ = remaining;
    }
    // Keep the mobile carry while the sampled base pose is still crossfading.
    // Ease into the readable idle position after the authored idle has settled.
    const float idleCarryTarget = activeClip_ == armedIdleClip_ && !runtime_.transitioning() ? 1.0F : 0.0F;
    const float carryStep = dt * 12.0F;
    rifleIdleCarryWeight_ += std::clamp(idleCarryTarget - rifleIdleCarryWeight_, -carryStep, carryStep);

    ++stats_.sampledFrameCount;
    constrainedPoseReady_ = false;
    const auto load = pose_detail::sampleLoad(frame);
    if (!sampleObserverGait(frame, dt, observerRoot)) {
        errors_.push_back("A1 observer gait pose could not be evaluated");
        ++stats_.failedFrameCount;
        stats_.poseReady = false;
        return false;
    }
    if (readyClip_ != nullptr && activeClip_ != readyClip_ && activeClip_ != armedIdleClip_ &&
        activeClip_ != readyWalkClip_ && activeClip_ != readyRunClip_) {
        if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
        // Offline-authored rotation mask, including the actual arm helper
        // ancestors. Keep every base translation and animated scale intact.
        for (const auto& track : readyClip_->tracks) {
            if (!track.rotation.keys.empty()) {
                constrainedLocal_.joints[track.joint].rotation = track.rotation.keys.front().value;
            }
        }
        if (!runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_)) {
            ++stats_.failedFrameCount;
            stats_.poseReady = false;
            return false;
        }
        constrainedPoseReady_ = true;
        stats_.upperBodyClip = readyClip_->name;
        stats_.upperBodyWeight = 1;
    }
    const bool rifleGrip = grip == PlayerGripPose::RifleSupport;
    // A released support hand can carry a reload blend without owning
    // an exchange track. Only a live or retained action has a clip phase.
    const bool hasExchangePhase = frame.upperBodyClip == CharacterAnimationClip::Reload ||
                                  frame.reloadActionTime > 0.F;
    const auto* rifleExchange = rifleGrip && hasExchangePhase && frame.reloadAlpha > 0.F
        ? animationAsset_.findClip("Project M4 Exchange Grip") : nullptr;
    const auto* gripClip = grip == PlayerGripPose::Sidearm ? sidearmGripClip_ :
        rifleGrip ? armedIdleClip_ : nullptr;
    const bool overlayGrip = gripClip != activeClip_ || runtime_.transitioning();
    if (gripClip != nullptr && (rifleGrip || overlayGrip)) {
        if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
        for (const auto& track : gripClip->tracks) {
            if (rifleGrip) {
                const auto& joint = animationAsset_.skeleton.joints[track.joint];
                const auto& name = joint.name;
                if ((name == "ORG-shoulder.R" || name == "ORG-shoulder.L") && !track.rotation.keys.empty()) {
                    auto& q = constrainedLocal_.joints[track.joint].rotation;
                    const bool support = name.ends_with(".L");
                    q = rifleShoulder(joint, track.rotation.keys.front().value, q, frame, support);
                    q = novacore::animation::multiply(pose_detail::clavicleSwing(
                        frame, load, aim.modelPitchDegrees, support, !hasCompanion_), q);
                    continue;
                }
                // The exchange clip is a delta from armed idle. The older
                // walk/run fingers have a different curl and thumb opposition.
                // Keep both hands on the same base even at the first and last
                // sample of a moving reload, before adding the support delta.
                const bool finger = name.starts_with("DEF-f_") || name.starts_with("DEF-thumb");
                const bool freeSupport = !rifleExchange && name.ends_with(".L") && frame.reloadAlpha > 0.F;
                if (!overlayGrip || !finger || freeSupport) continue;
            }
            if (!track.rotation.keys.empty()) {
                constrainedLocal_.joints[track.joint].rotation = track.rotation.keys.front().value;
            }
        }
        if (!runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_)) {
            ++stats_.failedFrameCount;
            stats_.poseReady = false;
            return false;
        }
        constrainedPoseReady_ = true;
    }
    if (grip == PlayerGripPose::Vesper || (rifleGrip && frame.reloadAlpha > 0.F)) {
        using namespace novacore::animation;
        const bool field = grip == PlayerGripPose::Vesper;
        const auto* grasp = field ? animationAsset_.findClip("vesper_field_grasp") : nullptr;
        const auto* exchange = field ? animationAsset_.findClip("vesper_field_exchange") : rifleExchange;
        if (grasp || exchange) {
            if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
            // Fingers and palm must follow the same part while the shoulder
            // settles. A cancelled exchange releases at its retained phase.
            const bool exchanging = frame.upperBodyClip == CharacterAnimationClip::Reload;
            const float release = field
                ? vesperCellContactWeight(frame.reloadActionTime, exchanging ? 1.F : frame.reloadAlpha)
                : supportExchangeWeight(frame.reloadActionTime,
                    exchanging ? 1.F : frame.reloadAlpha * (1.F - frame.fireAlpha));
            const auto applyGrip = [&](const AnimationClip* clip, bool working) {
                if (!clip) return;
                for (const auto& track : clip->tracks) {
                    if (track.rotation.keys.empty()) continue;
                    const auto& joint = animationAsset_.skeleton.joints[track.joint];
                    const float weight = working ? release : joint.name.ends_with(".L") ? 1.F-release : 1.F;
                    const auto delta = multiply(conjugate(joint.bindLocal.rotation),track.rotation.keys.front().value);
                    auto& rotation = constrainedLocal_.joints[track.joint].rotation;
                    rotation = multiply(rotation, slerp({},delta,weight));
                }
            };
            applyGrip(grasp,false);
            applyGrip(exchange,true);
            if (!runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_)) {
                ++stats_.failedFrameCount;
                stats_.poseReady = false;
                return false;
            }
            constrainedPoseReady_ = true;
        }
    }
    // Resolve Project ankles against the final pelvis, after traversal
    // has moved both torso branches. The following aim only turns the chest.
    if (!sampleTraversalPose(frame, dt) || !sampleProjectGait(frame, load)) {
        errors_.push_back("Traversal skeletal pose could not be evaluated");
        ++stats_.failedFrameCount;
        stats_.poseReady = false;
        return false;
    }
    aim.weight = projectRifleAimWeight(aim.weight);
    if (readyClip_ != nullptr && aim.weight > 0.0F) {
        const auto& sampled = constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose();
        if (!constrainedPoseReady_) {
            constrainedLocal_ = runtime_.localPose();
        }
        if (!applyProjectRifleAim(animationAsset_.skeleton, sampled, projectAimChest_, aim, constrainedLocal_) ||
            !runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_)) {
            errors_.push_back("Project M4 ADS chest pose could not be evaluated");
            ++stats_.failedFrameCount;
            stats_.poseReady = false;
            return false;
        }
        constrainedPoseReady_ = true;
    }
    // Load the weighted chest and clavicles on the aimed pose. Eye and
    // rifle mount stay available to the presentation before hand IK.
    if (frame.slideAlpha > .001F && readyClip_ && constrainedPoseReady_ && handRig_.valid &&
        pose_detail::applySlideTorso(animationAsset_.skeleton, handRig_, constrainedLocal_, frame) &&
        !runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_)) {
        errors_.push_back("Slide torso pose could not be evaluated");
        ++stats_.failedFrameCount;
        stats_.poseReady = false;
        return false;
    }
    studioFrame_ = false;
    stats_.currentClip = activeClip_ != nullptr ? activeClip_->name : std::string{};
    samplePending_ = true;
    stats_.poseReady = true;
    return true;
}

void PlayerSkeletalAnimator::abortSample() noexcept {
    if (!samplePending_) return;
    samplePending_ = false;
    stats_.poseReady = false;
    constrainedPoseReady_ = false;
    studioFrame_ = false;
    previousGripPoles_.reset();
    supportHistory_ = {};
    lastBrace_.reset();
}

void PlayerSkeletalAnimator::previewStudioTake(float deltaSeconds) {
    if (!samplePending_ || !hasCompanion_ || !readyClip_ ||
        !studioTake_.advance(deltaSeconds, primarySkinAsset_.skeleton, animationAsset_.skeleton,
                             primaryPoseMap_, animationAsset_.clips)) return;
    if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
    studioTake_.apply(constrainedLocal_);
    studioFrame_ = constrainedPoseReady_ = runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_);
}

bool PlayerSkeletalAnimator::skinPose(const PlayerHandTargets* handTargets, SkinningOutput output) {
    if (!stats_.initialized || !samplePending_) {
        return false;
    }
    samplePending_ = false;
    stats_.poseReady = false;
    stats_.handConstraints = {};
    // Remote Project operators use the same rig and weapon markers but
    // submit their grip targets directly, without the local pre-fit call.
    std::optional<PlayerHandTargets> fitted;
    if (handTargets && !handTargets->elbowPolesModel &&
        (handTargets->projectRifleGrip || sampledGrip_ == PlayerGripPose::Sidearm) &&
        !hasCompanion_ && readyClip_ && traversalRig_.legLength > 0.F && handRig_.valid) {
        fitted = *handTargets;
        const auto& pose = constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose();
        fitted->elbowPolesModel = pose_detail::fittedElbows(skeleton(), pose, handRig_, *fitted,
                                                           previousGripPoles_, gripDelta_);
        handTargets = &*fitted;
    }
    previousGripPoles_.reset();
    if (!handTargets) lastBrace_.reset();
    if (handTargets != nullptr) {
#if defined(NEMISIS_ENABLE_HAND_IK)
        // Ease the last real brace into the current grip, even if a jump or
        // panel edge removes contact in one tick. Solve afresh in the moving
        // shoulder frame so the arm cannot stay pinned to a vanished wall.
        if (!handTargets->allowWallWithdrawal ||
            (handTargets->projectRifleGrip && lastBrace_ && lastBrace_->side == 0) ||
            handTargets->projectSupportRelease > .001F || handTargets->slideAlpha > 0.F ||
            handTargets->platformThrowAlpha > 0.F) {
            lastBrace_.reset();
        }
        std::optional<PlayerHandTargets> returning;
        if (lastBrace_) {
            returning = *handTargets;
            returning->withdrawal = *lastBrace_;
            returning->withdrawal->weight *= remainingWallBraceWeight(withdrawalAge_);
            handTargets = &*returning;
        }
        stats_.handConstraints = applyPlayerHandConstraints(
            handRig_, animationAsset_.skeleton, constrainedPoseReady_ ? constrainedLocal_ : runtime_.localPose(),
            constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose(), *handTargets, constrainedLocal_,
            constrainedGlobal_, runtime_.globalPoseEvaluator());
        // Use the solved wrist as the finger reference. The Studio take
        // still owns explicitly keyed fingers on the final local pose.
        if (handTargets->projectRifleGrip && stats_.handConstraints.applied() &&
            (sampledShot_.trigger > 0.F || sampledShot_.squeeze > 0.F) &&
            pose_detail::applyTriggerContact(handRig_, constrainedLocal_, sampledShot_.trigger, sampledShot_.squeeze) &&
            !studioFrame_ && !runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_)) {
            stats_.handConstraints.status = HandConstraintStatus::Invalid;
        }
        if (studioFrame_ && stats_.handConstraints.applied()) {
            // Anchor drags key the upper arm and forearm. They already fed
            // the solve above. Replaying those absolute keys would detach
            // a held palm. Project reload moves the target to the magazine,
            // so opening the fingers does not free the arm. Direct wrist
            // edits can break the grip. Traversal owns its separate contact.
            // A holstered reload can leave this same take running while
            // the pistol owns the palms. Preserve its solved grip as well.
            const bool held = handTargets->projectRifleGrip || sampledGrip_ == PlayerGripPose::Sidearm;
            std::array<bool, 2> traversal{}, freeArm{};
            for (std::size_t side = 0; side < handRig_.arms.size(); ++side) {
                const auto& arm = handRig_.arms[side];
                const auto& brace = stats_.handConstraints.brace;
                traversal[side] = (brace && brace->side == side) ||
                    (handTargets->withdrawal && handTargets->withdrawal->side == side) ||
                    (side == 1 && (handTargets->slideAlpha > 0.F || handTargets->platformThrowAlpha > 0.F ||
                                   handTargets->ledge.weight > 0.F));
                freeArm[side] = !traversal[side] && (!held || studioTake_.keyed(arm.wrist));
            }
            // The take was sampled before the cover fit. Only restore
            // intentionally free arms and finger keys after the solve.
            studioTake_.applyWhere(constrainedLocal_, [&](auto joint) {
                for (std::size_t side = 0; side < handRig_.arms.size(); ++side) {
                    const auto& arm = handRig_.arms[side];
                    if (joint == arm.shoulder || joint == arm.elbow || joint == arm.wrist ||
                        static_cast<std::int32_t>(joint) == animationAsset_.skeleton.joints[arm.wrist].parent)
                        return freeArm[side];
                }
                const auto& name = animationAsset_.skeleton.joints[joint].name;
                return name.starts_with("DEF-f_") || name.starts_with("DEF-thumb");
            });
            bool valid = runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_);
            for (std::size_t side = 0; valid && side < handRig_.arms.size(); ++side) {
                if (traversal[side]) continue;
                novacore::animation::Mat4 palm;
                valid = novacore::animation::evaluateSocket(animationAsset_.skeleton, constrainedGlobal_,
                                                           handRig_.arms[side].socketIndex, palm) &&
                        measureStudioPalm(palm, *handTargets, side, stats_.handConstraints);
            }
            auto& result = stats_.handConstraints;
            if (!valid) result.status = HandConstraintStatus::Invalid;
            else result.status = result.reached[0] && result.reached[1]
                ? HandConstraintStatus::Applied : HandConstraintStatus::Unreachable;
        }
        const auto& contacts = stats_.handConstraints;
        // A wall, slide or throw owns its own target and swivel. Do not feed
        // those poles into a subsequent free grip, even on withdrawal.
        if (contacts.status == HandConstraintStatus::Applied && !contacts.brace &&
            !handTargets->supportWall && !handTargets->withdrawal &&
            handTargets->slideAlpha <= 0.F && handTargets->platformThrowAlpha <= 0.F &&
            ((sampledGrip_ == PlayerGripPose::RifleSupport && handTargets->projectRifleGrip) ||
             (sampledGrip_ == PlayerGripPose::Vesper && !handTargets->projectRifleGrip))) {
            previousGripPoles_ = handTargets->elbowPolesModel;
        }
        if (contacts.brace && contacts.reached[contacts.brace->side] && handTargets->allowWallWithdrawal) {
            lastBrace_ = contacts.brace;
            withdrawalAge_ = 0.F;
        } else if (!contacts.applied()) {
            lastBrace_.reset();
        }
        constrainedPoseReady_ = constrainedPoseReady_ || stats_.handConstraints.applied();
#else
        stats_.handConstraints.status = HandConstraintStatus::Invalid;
#endif
    }
    if (stats_.handConstraints.applied()) {
        ++stats_.constrainedFrameCount;
    }
    if (stats_.handConstraints.status == HandConstraintStatus::Unreachable) {
        ++stats_.unreachableHandFrameCount;
    } else if (stats_.handConstraints.status == HandConstraintStatus::Invalid) {
        ++stats_.invalidHandFrameCount;
        if (readyClip_ != nullptr) {
            ++stats_.failedFrameCount;
            stats_.poseReady = false;
            errors_.push_back("Developer Rifle Ready hand constraints rejected the sampled pose");
            return false;
        }
    }
    const auto& finalPose = constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose();
    if (!skinMeshes(finalPose, output)) {
        previousGripPoles_.reset();
        ++stats_.failedFrameCount;
        stats_.poseReady = false;
        return false;
    }

    ++stats_.skinnedFrameCount;
    ++stats_.evaluatedFrameCount;
    stats_.poseReady = true;
    stats_.currentClip = activeClip_ != nullptr ? activeClip_->name : std::string{};
    return true;
}

bool PlayerSkeletalAnimator::skinMeshes(const novacore::animation::GlobalPose& pose, SkinningOutput output) {
    const auto skin = [&](const auto& source, const auto& asset, const auto& mapping, auto& mesh, auto& palette) {
        partPose_.joints.resize(mapping.size());
        for (std::size_t i = 0; i < mapping.size(); ++i) {
            partPose_.joints[i] = pose.joints[mapping[i]];
        }
        const auto& partPose = hasCompanion_ ? partPose_ : pose;
        const auto result = output == SkinningOutput::JointPalettes
            ? novacore::assets::buildGltfSkinPalette(asset, partPose, palette)
            : novacore::assets::skinGltfMesh(source, asset, partPose, mesh);
        if (!result.ok()) {
            errors_.insert(errors_.end(), result.errors.begin(), result.errors.end());
        }
        return result.ok();
    };
    primaryPalette_.clear();
    companionPalette_.clear();
    const bool ok = skin(*sourceMesh_, hasCompanion_ ? primarySkinAsset_ : animationAsset_, primaryPoseMap_,
                         skinnedMesh_, primaryPalette_) &&
                    (!hasCompanion_ || skin(companionSource_, companionSkinAsset_, companionPoseMap_,
                                            companionSkinned_, companionPalette_));
    cpuVerticesCurrent_ = ok && output == SkinningOutput::Vertices;
    return ok;
}

const novacore::assets::GltfMeshData& PlayerSkeletalAnimator::bindMesh(PlayerMeshPart part) const {
    if (part == PlayerMeshPart::Companion) return companionSource_;
    static const novacore::assets::GltfMeshData empty;
    return sourceMesh_ ? *sourceMesh_ : empty;
}

std::span<const novacore::animation::Mat4> PlayerSkeletalAnimator::jointPalette(PlayerMeshPart part) const {
    if (!stats_.poseReady || samplePending_) return {};
    return part == PlayerMeshPart::Companion ? companionPalette_ : primaryPalette_;
}

bool PlayerSkeletalAnimator::ensureCpuVertices() {
    if (!stats_.poseReady || samplePending_) return false;
    return cpuVerticesCurrent_ || skinMeshes(constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose());
}

const novacore::assets::GltfMeshData* PlayerSkeletalAnimator::skinnedMesh() const {
    return cpuVerticesCurrent_ && stats_.poseReady && !samplePending_ ? &skinnedMesh_ : nullptr;
}

const novacore::assets::GltfMeshData* PlayerSkeletalAnimator::skinnedCompanion() const {
    return hasCompanion_ && cpuVerticesCurrent_ && stats_.poseReady && !samplePending_ ? &companionSkinned_ : nullptr;
}

void PlayerSkeletalAnimator::fitElbowPolesToHands(PlayerHandTargets& targets) const {
    const auto* pose = globalPose();
    if (!pose || !handRig_.valid) return;
    if (const auto poles = pose_detail::fittedElbows(skeleton(), *pose, handRig_, targets,
                                                    previousGripPoles_, gripDelta_)) {
        targets.elbowPolesModel = *poles;
    }
}

const novacore::animation::GlobalPose* PlayerSkeletalAnimator::globalPose() const {
    return stats_.poseReady ? (constrainedPoseReady_ ? &constrainedGlobal_ : &runtime_.globalPose()) : nullptr;
}

bool PlayerSkeletalAnimator::socketTransform(std::string_view socketName,
                                             novacore::animation::Mat4& outTransform) const {
    const auto* pose = globalPose();
    return pose != nullptr &&
           novacore::animation::evaluateSocket(animationAsset_.skeleton, *pose, socketName, outTransform);
}

const PlayerSkeletalAnimatorStats& PlayerSkeletalAnimator::stats() const { return stats_; }

const std::vector<std::string>& PlayerSkeletalAnimator::warnings() const { return warnings_; }

const std::vector<std::string>& PlayerSkeletalAnimator::errors() const { return errors_; }

const novacore::animation::AnimationClip* PlayerSkeletalAnimator::selectClip(CharacterAnimationClip clip) const {
    switch (clip) {
    case CharacterAnimationClip::Idle:
        if (armedIdleClip_ != nullptr) { return armedIdleClip_; }
        return findClipByHints({"idle", "hard stand", "stand", "aim"});
    case CharacterAnimationClip::Land:
        if (landClip_ != nullptr) { return landClip_; }
        [[fallthrough]];
    case CharacterAnimationClip::Crouch:
        return findClipByHints({"idle", "hard stand", "stand", "aim"});
    case CharacterAnimationClip::Walk:
        if (readyWalkClip_ != nullptr) { return readyWalkClip_; }
        return findClipByHints({"walk"});
    case CharacterAnimationClip::Slide:
    case CharacterAnimationClip::Airborne:
    case CharacterAnimationClip::WallRun:
    case CharacterAnimationClip::Jump:
    case CharacterAnimationClip::Fall:
        // The procedural body poses supply their own legs and torso. Start
        // from the stable carry so the pelvis does not borrow a run stride.
        if (traversalRig_.legLength > 0.0F) return selectClip(CharacterAnimationClip::Idle);
        [[fallthrough]];
    case CharacterAnimationClip::Sprint:
    case CharacterAnimationClip::Mantle:
        if (readyRunClip_ != nullptr) { return readyRunClip_; }
        if (const auto* run = findClipByHints({"run", "sprint"}); run != nullptr) {
            return run;
        }
        return findClipByHints({"walk", "idle", "hard stand"});
    case CharacterAnimationClip::Reload:
        if (const auto* reload = findClipByHints({"reload"}); reload != nullptr) {
            return reload;
        }
        return findClipByHints({"aim", "idle", "hard stand"});
    case CharacterAnimationClip::Ads:
    case CharacterAnimationClip::Fire:
        return findClipByHints({"aim", "idle", "hard stand"});
    }
    return nullptr;
}

const novacore::animation::AnimationClip*
PlayerSkeletalAnimator::findClipByHints(std::initializer_list<std::string_view> hints) const {
    for (const auto hint : hints) {
        const auto found =
            std::ranges::find_if(animationAsset_.clips, [hint](const novacore::animation::AnimationClip& clip) {
                return containsHint(clip.name, hint);
            });
        if (found != animationAsset_.clips.end()) {
            return &*found;
        }
    }
    return nullptr;
}

bool PlayerSkeletalAnimator::activateClip(const novacore::animation::AnimationClip& clip, float transitionSeconds,
                                         float startTime) {
    const auto wrap = &clip == landClip_ ? novacore::animation::WrapMode::Clamp
                                        : novacore::animation::WrapMode::Loop;
    const auto validation = activeClip_ == nullptr ? runtime_.play(clip, wrap, startTime)
                                                   : runtime_.crossFade(clip, std::max(0.0F, transitionSeconds),
                                                                        wrap, startTime);
    if (!validation.valid()) {
        for (const auto& issue : validation.issues) {
            if (issue.severity == novacore::animation::ValidationSeverity::Error) {
                errors_.push_back(issue.path + ": " + issue.message);
            }
        }
        return false;
    }
    if (&clip == landClip_ || &clip == gloveCarryClip_) {
        novacore::animation::Mat4 grip;
        if (runtime_.socketTransform("socket_hand_r", grip)) {
            equippedGripAnchor_ = novacore::animation::matrixTranslation(grip) - equippedGripDisplacement_;
        }
        gripFadeRemaining_ = 0.0F;
    } else if (equippedGripAnchor_) {
        gripFadeRemaining_ = transitionSeconds;
        equippedGripAnchor_.reset();
    }
    activeClip_ = &clip;
    return true;
}

} // namespace nemisis::player
