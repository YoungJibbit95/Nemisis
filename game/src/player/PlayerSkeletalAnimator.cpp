#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "nemisis/player/VesperCellPose.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <initializer_list>
#include <numbers>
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

[[nodiscard]] float dot(novacore::math::Vec3 a, novacore::math::Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

[[nodiscard]] novacore::math::Vec3 cross(novacore::math::Vec3 a, novacore::math::Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

[[nodiscard]] novacore::math::Vec3 unit(novacore::math::Vec3 v) {
    const auto length = std::sqrt(v.lengthSquared());
    return length > 1e-6F ? v * (1.0F / length) : novacore::math::Vec3{};
}

[[nodiscard]] novacore::math::Quat modelRotation(
    const novacore::animation::Skeleton& skeleton, const novacore::animation::LocalPose& pose,
    std::int32_t joint) {
    using namespace novacore::animation;
    novacore::math::Quat rotation{};
    while (joint >= 0) {
        const auto index = static_cast<std::size_t>(joint);
        rotation = multiply(pose.joints[index].rotation, rotation);
        joint = skeleton.joints[index].parent;
    }
    return normalize(rotation);
}

[[nodiscard]] novacore::math::Quat swingBetween(novacore::math::Vec3 from, novacore::math::Vec3 to) {
    // Both vectors point down the supported leg, so an opposite-vector case
    // cannot occur within the gait's reach envelope.
    from = unit(from);
    to = unit(to);
    const auto axis = cross(from, to);
    return novacore::animation::normalize({axis.x, axis.y, axis.z, 1.0F + dot(from, to)});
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

    if (!bindObserverGait()) {
        errors_.push_back("A1 observer gait requires the authored pelvis, spine and leg hierarchy");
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
    rifleIdleCarryWeight_ = activeClip_ == armedIdleClip_ ? 1.0F : 0.0F;
    return true;
}

void PlayerSkeletalAnimator::reset() {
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
    constrainedLocal_ = {};
    constrainedGlobal_ = {};
    constrainedPoseReady_ = false;
    observerLegs_ = {};
    observerPelvis_.reset();
    observerSpine_ = {};
    previousObserverOrigin_.reset();
    observerTravel_ = {};
    observerGaitPhase_ = 0.0F;
    observerGaitWeight_ = 0.0F;
    activeClip_ = nullptr;
    landClip_ = nullptr;
    gloveCarryClip_ = nullptr;
    gloveReloadClip_ = nullptr;
    equippedGripAnchor_.reset();
    equippedGripDisplacement_ = {};
    gripFadeRemaining_ = 0.0F;
    rifleIdleCarryWeight_ = 0.0F;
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
    const auto* gripClip = grip == PlayerGripPose::Sidearm ? sidearmGripClip_ :
        rifleGrip ? armedIdleClip_ : nullptr;
    if (gripClip != nullptr && (gripClip != activeClip_ || runtime_.transitioning())) {
        if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
        for (const auto& track : gripClip->tracks) {
            if (rifleGrip) {
                // Carry the measured digit rotations across the older
                // locomotion clips. The right hand keeps its hold through a
                // reload while the support fingers follow their action clip.
                const auto& name = animationAsset_.skeleton.joints[track.joint].name;
                const bool finger = name.starts_with("DEF-f_") || name.starts_with("DEF-thumb");
                if (!finger || (name.ends_with(".L") && frame.reloadAlpha > 0.0F)) {
                    continue;
                }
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
        const auto* exchange = animationAsset_.findClip(field ? "vesper_field_exchange" : "Project M4 Exchange Grip");
        if (grasp || exchange) {
            if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
            weapons::WeaponRuntimeState exchangeState{};
            exchangeState.reloading = frame.reloadAlpha > 0.F;
            exchangeState.reloadProgress = frame.reloadActionTime;
            const float release = field ? vesperCellContactWeight(frame.reloadActionTime,frame.reloadAlpha)
                : evaluateProjectWeaponMotion(frame,exchangeState,weapons::WeaponClass::AssaultRifle,0.F,0.F).supportReloadAlpha;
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
    samplePending_ = true;
    stats_.poseReady = true;
    stats_.currentClip = activeClip_ != nullptr ? activeClip_->name : std::string{};
    return true;
}

bool PlayerSkeletalAnimator::bindObserverGait() {
    using namespace novacore::animation;
    const auto& skeleton = animationAsset_.skeleton;
    if (!findSocket(skeleton, "socket_field_ready") ||
        !animationAsset_.findClip("chr_a1_stylized_operator_01_walk")) {
        return true;
    }

    const auto pelvis = findJoint(skeleton, "pelvis");
    const auto spine = findJoint(skeleton, "spine");
    const auto isChild = [&](JointIndex joint, JointIndex parent) {
        return skeleton.joints[joint].parent == static_cast<std::int32_t>(parent);
    };
    if (!pelvis || !spine || !isChild(*spine, *pelvis)) return false;
    const auto bind = makeBindPose(skeleton);
    GlobalPose modelBind;
    if (!runtime_.evaluatePose(bind, modelBind)) return false;
    for (std::size_t side = 0; side < observerLegs_.size(); ++side) {
        const auto thigh = findJoint(skeleton, side == 0 ? "thigh.R" : "thigh.L");
        const auto calf = findJoint(skeleton, side == 0 ? "calf.R" : "calf.L");
        const auto foot = findJoint(skeleton, side == 0 ? "foot.R" : "foot.L");
        if (!thigh || !calf || !foot || !isChild(*thigh, *pelvis) ||
            !isChild(*calf, *thigh) || !isChild(*foot, *calf)) return false;
        observerLegs_[side] = {*thigh, *calf, *foot, matrixTranslation(modelBind.joints[*foot]),
                               modelRotation(skeleton, bind, *foot), std::nullopt};
    }
    observerPelvis_ = pelvis;
    observerSpine_ = *spine;
    return true;
}

bool PlayerSkeletalAnimator::sampleObserverGait(const CharacterAnimationFrame& frame, float dt,
                                               const std::optional<ObserverGaitRoot>& root) {
    using namespace novacore::animation;
    using novacore::math::Vec3;
    if (!observerPelvis_) return true;

    const auto releaseFeet = [&] {
        for (auto& leg : observerLegs_) leg.plantedAnkle.reset();
    };
    if (!root || !isFinite(root->position) || !std::isfinite(root->yawDegrees)) {
        previousObserverOrigin_.reset();
        observerTravel_ = {};
        observerGaitPhase_ = observerGaitWeight_ = 0.0F;
        releaseFeet();
        return true;
    }

    auto displacement = root->position - previousObserverOrigin_.value_or(root->position);
    previousObserverOrigin_ = root->position;
    displacement.y = 0.0F;
    float distance = std::sqrt(displacement.lengthSquared());
    // Drop stale contacts on respawn, visibility changes or playback snaps.
    if (distance > std::max(0.65F, 13.0F * dt)) {
        distance = 0.0F;
        observerGaitPhase_ = observerGaitWeight_ = 0.0F;
        observerTravel_ = {};
        releaseFeet();
    }

    const bool stepping = frame.locomotionClip == CharacterAnimationClip::Walk ||
                          frame.locomotionClip == CharacterAnimationClip::Sprint;
    const float speed = std::clamp(frame.stride01, 0.0F, 1.0F);
    if (!stepping || activeClip_ == landClip_) releaseFeet();
    if (stepping && distance > 0.0001F && dt > 0.0F) {
        // The interpolated render root is the source of travel and direction.
        // A brief pause at the latest snapshot leaves the gait at its current phase.
        const auto target = displacement * (1.0F / dt);
        observerTravel_ = lerp(observerTravel_, target, 1.0F - std::exp(-22.0F * dt));
    }
    const float travelSpeed = std::sqrt(observerTravel_.lengthSquared());
    const float targetWeight = stepping && travelSpeed > 0.10F ?
        std::clamp((speed - 0.02F) * 12.5F, 0.0F, 1.0F) : 0.0F;
    // Yield to the authored landing immediately when it has been selected.
    const float blendStep = dt * 12.0F;
    observerGaitWeight_ = activeClip_ == landClip_ || !std::isfinite(targetWeight) ? 0.0F
        : observerGaitWeight_ + std::clamp(targetWeight - observerGaitWeight_, -blendStep, blendStep);
    if (observerGaitWeight_ <= 0.0F) {
        if (!stepping) {
            observerTravel_ = {};
            observerGaitPhase_ = 0.0F;
        }
        return true;
    }

    constexpr float pi = std::numbers::pi_v<float>;
    const float yaw = root->yawDegrees * (pi / 360.0F);
    const novacore::math::Quat facing{0.0F, std::sin(yaw), 0.0F, std::cos(yaw)};
    const auto direction = rotate(conjugate(facing), unit(observerTravel_));
    // At sprint speed these short legs can carry only a brief stance. Span
    // is measured in world metres and cadence advances only as the root travels.
    const float cycleDistance = std::clamp(0.48F + 0.42F * travelSpeed, 0.7F, 4.1F);
    const float reachSpan = std::lerp(0.34F, 0.25F, std::abs(direction.x));
    const float stanceDistance = std::min(cycleDistance * 0.52F, reachSpan);
    const float stanceFraction = stanceDistance / cycleDistance;
    const float previousCycle = observerGaitPhase_;
    const float advance = stepping ? distance / cycleDistance : 0.0F;
    const float nextCycle = previousCycle + advance;
    const float cycle = nextCycle - std::floor(nextCycle);
    observerGaitPhase_ = cycle;
    const Vec3 step = direction * (stanceDistance * 0.5F);
    const Vec3 compression{0.0F, -0.048F - 0.006F * std::cos(4.0F * pi * cycle), 0.0F};
    const auto& sampled = runtime_.localPose();
    const auto& model = runtime_.globalPose().joints;
    const auto& skeleton = animationAsset_.skeleton;
    const auto pelvis = *observerPelvis_;
    const auto pelvisParent = modelRotation(skeleton, sampled, skeleton.joints[pelvis].parent);
    const auto pelvisModel = multiply(pelvisParent, sampled.joints[pelvis].rotation);
    constrainedLocal_ = sampled;
    auto& joints = constrainedLocal_.joints;
    // Feet gain room to extend while the spine, head and equipment keep
    // their original model-space transforms.
    const auto shift = compression * observerGaitWeight_;
    joints[pelvis].translation = joints[pelvis].translation + rotate(conjugate(pelvisParent), shift);
    joints[observerSpine_].translation = joints[observerSpine_].translation - rotate(conjugate(pelvisModel), shift);

    for (auto& leg : observerLegs_) {
        const float side = std::copysign(1.0F, leg.ankleAtRest.x);
        const float offset = side > 0.0F ? 0.5F : 0.0F;
        const float offsetPhase = nextCycle + offset;
        const float phase = offsetPhase - std::floor(offsetPhase);
        const float swing = std::clamp((phase - stanceFraction) / (1.0F - stanceFraction), 0.0F, 1.0F);
        auto ankleCenter = leg.ankleAtRest;
        ankleCenter.x += side * 0.075F * std::abs(direction.x);
        const float sweep = std::lerp(-1.0F, 1.0F, swing * swing * (3.0F - 2.0F * swing));
        const float rise = std::sin(pi * swing);
        auto ankle = ankleCenter + step * sweep;
        if (stepping && phase < stanceFraction) {
            const bool newContact = std::floor(offsetPhase) != std::floor(previousCycle + offset);
            if (!leg.plantedAnkle || newContact) {
                // Interpolate the origin back to the contact when it fell
                // between samples. Store the ankle in world space through stance.
                const float crossed = advance > 0.0F ? std::min(1.0F, phase / advance) : 0.0F;
                leg.plantedAnkle = root->position - displacement * crossed + rotate(facing, ankleCenter + step);
            }
            ankle = rotate(conjugate(facing), *leg.plantedAnkle - root->position);
        } else {
            leg.plantedAnkle.reset();
        }
        ankle.x = side * std::max(side * ankle.x, 0.08F);
        const float lift = rise * std::min(1.0F, travelSpeed * 0.35F);
        ankle.y += 0.10F * lift * rise;

        const auto origin = matrixTranslation(model[leg.thigh]);
        const auto knee = matrixTranslation(model[leg.calf]);
        const auto hip = origin + compression;
        const auto upper = knee - origin;
        const auto lower = matrixTranslation(model[leg.foot]) - knee;
        const float upperLength = std::sqrt(upper.lengthSquared());
        const float lowerLength = std::sqrt(lower.lengthSquared());
        const float reach = upperLength + lowerLength - 0.002F;
        auto span = ankle - hip;
        const float horizontal = std::hypot(span.x, span.z);
        // At a sharp pivot/reversal, the old plant can exceed reach. Bound
        // the leg while it finishes that brief contact.
        const float available = std::sqrt(std::max(0.0F, reach * reach - span.y * span.y));
        if (horizontal > available) {
            span.x *= available / horizontal;
            span.z *= available / horizontal;
        }
        const float distance = std::sqrt(span.lengthSquared());
        const auto axis = span * (1.0F / distance);
        const float kneeAlong = (upperLength * upperLength - lowerLength * lowerLength + distance * distance) /
            (2.0F * distance);
        const Vec3 forwardOutside{side * 0.18F, 0.0F, 1.0F};
        const auto pole = unit(forwardOutside - axis * dot(forwardOutside, axis));
        const auto solvedUpper = axis * kneeAlong +
            pole * std::sqrt(std::max(0.0F, upperLength * upperLength - kneeAlong * kneeAlong));
        const auto thighSwing = swingBetween(upper, solvedUpper);
        const auto thighModel = multiply(thighSwing, multiply(pelvisModel, sampled.joints[leg.thigh].rotation));
        const auto calfModel = multiply(swingBetween(rotate(thighSwing, lower), span - solvedUpper),
                                       multiply(thighModel, sampled.joints[leg.calf].rotation));
        const float toe = -0.09F * lift; // quaternion half angle
        const auto boot = multiply({std::sin(toe), 0.0F, 0.0F, std::cos(toe)}, leg.bootAtRest);
        joints[leg.thigh].rotation = slerp(joints[leg.thigh].rotation,
                                         multiply(conjugate(pelvisModel), thighModel), observerGaitWeight_);
        joints[leg.calf].rotation = slerp(joints[leg.calf].rotation,
                                        multiply(conjugate(thighModel), calfModel), observerGaitWeight_);
        joints[leg.foot].rotation = slerp(joints[leg.foot].rotation,
                                        multiply(conjugate(calfModel), boot), observerGaitWeight_);
    }
    constrainedPoseReady_ = runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_);
    return constrainedPoseReady_;
}

bool PlayerSkeletalAnimator::skinPose(const PlayerHandTargets* handTargets, SkinningOutput output) {
    if (!stats_.initialized || !samplePending_) {
        return false;
    }
    samplePending_ = false;
    stats_.handConstraints = {};
    if (handTargets != nullptr) {
#if defined(NEMISIS_ENABLE_HAND_IK)
        stats_.handConstraints = applyPlayerHandConstraints(
            handRig_, animationAsset_.skeleton, constrainedPoseReady_ ? constrainedLocal_ : runtime_.localPose(),
            constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose(), *handTargets, constrainedLocal_,
            constrainedGlobal_, runtime_.globalPoseEvaluator());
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
    using namespace novacore;
    const auto* pose = globalPose();
    if (!pose || !handRig_.valid) return;
    // The middle knuckle is a stable palm landmark. Place the elbow in the
    // plane that brings the forearm toward the wrist along the palm, while
    // retaining the fixed bone lengths and the authored wrist contact.
    const auto inverseDirection = [](const animation::Mat4& frame, math::Vec3 direction) {
        const auto x = animation::transformDirection(frame, {1,0,0});
        const auto y = animation::transformDirection(frame, {0,1,0});
        const auto z = animation::transformDirection(frame, {0,0,1});
        const float det = dot(x, cross(y,z));
        return std::abs(det) > 1.e-12F ?
            math::Vec3{dot(direction,cross(y,z)),dot(direction,cross(z,x)),dot(direction,cross(x,y))} * (1.F/det) :
            math::Vec3{};
    };
    std::array<math::Vec3,2> poles;
    for (std::size_t side = 0; side < 2; ++side) {
        const auto& arm = handRig_.arms[side];
        const bool project = skeleton().joints[arm.wrist].name.starts_with("DEF-");
        const auto knuckle = animation::findJoint(skeleton(), project ?
            (side ? "DEF-f_middle.01.L" : "DEF-f_middle.01.R") : (side ? "middle.01.L" : "middle.01.R"));
        animation::Mat4 palm;
        if (!knuckle || !animation::evaluateSocket(skeleton(), *pose, arm.socketIndex, palm)) return;
        const auto wrist = animation::matrixTranslation(pose->joints[arm.wrist]);
        const auto backward = wrist - animation::matrixTranslation(pose->joints[*knuckle]);
        const auto target = side ? targets.leftGripWorld : targets.rightGripWorld;
        const auto inArms = [&](math::Vec3 vector) {
            return inverseDirection(targets.armsWorld, animation::transformDirection(target, inverseDirection(palm, vector)));
        };
        const auto shoulder = animation::matrixTranslation(pose->joints[arm.shoulder]);
        const auto grip = inverseDirection(targets.armsWorld,
            animation::matrixTranslation(target) - animation::matrixTranslation(targets.armsWorld));
        const auto reach = unit(grip + inArms(wrist - animation::matrixTranslation(palm)) - shoulder);
        const auto inBendPlane = [&](math::Vec3 v) { return v - reach * dot(v, reach); };
        const auto otherShoulder = animation::matrixTranslation(pose->joints[handRig_.arms[1 - side].shoulder]);
        const auto underArm = unit(inBendPlane(unit(shoulder - otherShoulder) * .55F + math::Vec3{0,-1,0}));
        const auto handPlane = inBendPlane(unit(inArms(backward)));
        // A palm nearly parallel to the reach has no reliable elbow side. Let
        // the elbow hang below its shoulder there. For carry, a lighter
        // downward bias keeps the sleeve below the support palm in the view.
        const float strength = std::clamp(handPlane.lengthSquared() / .25F, 0.F, 1.F);
        const float elbowBias = 1.F - .88F * strength * strength * (3.F - 2.F * strength);
        poles[side] = unit(handPlane + underArm * elbowBias);
        if (targets.projectRifleGrip && side == 1 && underArm.lengthSquared() > .9F) {
            // The changing palm normal during the exchange must not lift the
            // elbow into the eye. Bound its swivel about the reach direction
            // while letting the hand roll freely on the forearm.
            const float outward = dot(underArm, handPlane);
            const auto across = handPlane - underArm * outward;
            poles[side] = unit(underArm * std::max(.48F, outward + .35F) + across * .80F);
        }
        if (poles[side].lengthSquared() < .9F) return;
    }
    targets.elbowPolesModel = poles;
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
    case CharacterAnimationClip::Sprint:
    case CharacterAnimationClip::Slide:
    case CharacterAnimationClip::Airborne:
    case CharacterAnimationClip::WallRun:
    case CharacterAnimationClip::Mantle:
    case CharacterAnimationClip::Jump:
    case CharacterAnimationClip::Fall:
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
