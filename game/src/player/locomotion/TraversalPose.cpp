#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "../PlayerPoseMath.hpp"
#include "TraversalMotion.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player {

namespace {

using pose_detail::cross;
using pose_detail::dot;
using pose_detail::unit;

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
    from = unit(from);
    to = unit(to);
    const float w = 1.0F + dot(from, to);
    auto axis = cross(from, to);
    if (w < 1e-5F) {
        axis = unit(cross(from, std::abs(from.x) < 0.9F
            ? novacore::math::Vec3{1, 0, 0} : novacore::math::Vec3{0, 1, 0}));
    }
    return novacore::animation::normalize({axis.x, axis.y, axis.z, w});
}

[[nodiscard]] novacore::math::Quat modelTurn(float pitch, float yaw, float roll) {
    using namespace novacore::animation;
    using novacore::math::Quat;
    constexpr float halfRadians = std::numbers::pi_v<float> / 360.0F;
    pitch *= halfRadians;
    yaw *= halfRadians;
    roll *= halfRadians;
    return multiply(multiply(Quat{0, 0, std::sin(roll), std::cos(roll)},
                             Quat{0, std::sin(yaw), 0, std::cos(yaw)}),
                    {std::sin(pitch), 0, 0, std::cos(pitch)});
}

[[nodiscard]] novacore::math::Vec3 modelToLocalDirection(
    const novacore::animation::Mat4& parent, novacore::math::Vec3 direction) {
    using novacore::animation::transformDirection;
    const auto x = transformDirection(parent, {1, 0, 0});
    const auto y = transformDirection(parent, {0, 1, 0});
    const auto z = transformDirection(parent, {0, 0, 1});
    const auto u = cross(y, z);
    const auto v = cross(z, x);
    const auto w = cross(x, y);
    return novacore::math::Vec3{dot(u, direction), dot(v, direction), dot(w, direction)} * (1.0F / dot(x, u));
}

} // namespace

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

bool PlayerSkeletalAnimator::bindTraversalRig() {
    using namespace novacore::animation;
    const auto& skeleton = animationAsset_.skeleton;
    if (observerPelvis_) {
        traversalRig_.pelvis = *observerPelvis_;
        traversalRig_.bodyRoots[0] = observerPelvis_;
        traversalRig_.chestRoots[0] = observerSpine_;
        traversalRig_.legs = observerLegs_;
    } else {
        // The cooked Rigify outputs keep the weighted torso on a different
        // branch from the legs, arms and eye. Both branches share the pelvis
        // pivot and receive the same model-space motion.
        const auto torso = findJoint(skeleton, "torso");
        const auto leftFoot = findJoint(skeleton, "DEF-foot.L");
        const auto rightFoot = findJoint(skeleton, "DEF-foot.R");
        if (!torso || (!leftFoot && !rightFoot)) return true;
        const auto pelvis = findJoint(skeleton, "ORG-spine");
        const auto weightedPelvis = findJoint(skeleton, "DEF-spine");
        const auto chest = findJoint(skeleton, "spine_fk.003");
        const auto weightedChest = findJoint(skeleton, "DEF-spine.003");
        if (!pelvis || !weightedPelvis || !chest || !weightedChest || !leftFoot || !rightFoot) return false;
        traversalRig_.pelvis = *pelvis;
        traversalRig_.bodyRoots = {*torso, *weightedPelvis};
        traversalRig_.chestRoots = {*chest, *weightedChest};
        constexpr std::array thighNames{"DEF-thigh.L", "DEF-thigh.R"};
        constexpr std::array calfNames{"DEF-shin.L", "DEF-shin.R"};
        const auto descendsFrom = [&](JointIndex joint, JointIndex ancestor) {
            for (auto parent = skeleton.joints[joint].parent; parent >= 0; parent = skeleton.joints[parent].parent) {
                if (parent == static_cast<std::int32_t>(ancestor)) return true;
            }
            return false;
        };
        const std::array feet{*leftFoot, *rightFoot};
        for (std::size_t i = 0; i < feet.size(); ++i) {
            const auto thigh = findJoint(skeleton, thighNames[i]);
            const auto calf = findJoint(skeleton, calfNames[i]);
            if (!thigh || !calf || !descendsFrom(*thigh, *pelvis) ||
                !descendsFrom(*calf, *thigh) || !descendsFrom(feet[i], *calf)) return false;
            traversalRig_.legs[i] = {*thigh, *calf, feet[i], {}, {}, std::nullopt};
        }
    }

    const auto bind = makeBindPose(skeleton);
    GlobalPose modelBind;
    if (!runtime_.evaluatePose(bind, modelBind)) return false;
    for (auto& leg : traversalRig_.legs) {
        const auto hip = matrixTranslation(modelBind.joints[leg.thigh]);
        const auto knee = matrixTranslation(modelBind.joints[leg.calf]);
        leg.ankleAtRest = matrixTranslation(modelBind.joints[leg.foot]);
        leg.bootAtRest = modelRotation(skeleton, bind, leg.foot);
        traversalRig_.legLength += 0.5F * (novacore::math::length(knee - hip)
            + novacore::math::length(leg.ankleAtRest - knee));
    }
    return traversalRig_.legLength > 0.1F;
}

bool PlayerSkeletalAnimator::sampleTraversalPose(const CharacterAnimationFrame& frame, float dt) {
    using namespace novacore::animation;
    using novacore::math::Vec3;
    const float legLength = traversalRig_.legLength;
    if (legLength <= 0.0F) return true;
    const float response = traversalResponse(dt);
    traversalRise_ = std::lerp(traversalRise_, std::clamp(frame.jumpAlpha, 0.0F, 1.0F), response);
    traversalFall_ = std::lerp(traversalFall_, std::clamp(frame.fallAlpha, 0.0F, 1.0F), response);
    const float slide = std::clamp(frame.slideAlpha, 0.0F, 1.0F);
    const float wall = std::clamp(frame.wallRunAlpha, 0.0F, 1.0F);
    // The airborne blend outlasts the landing crossfade. Once the authored
    // catch owns the ankles, do not solve the old airborne step over them.
    const float plant = landClip_ && activeClip_ == landClip_ && frame.locomotionClip == CharacterAnimationClip::Land
        ? std::clamp(frame.locomotionTransitionAlpha, 0.0F, 1.0F) : 0.0F;
    const float air = std::clamp(frame.airborneAlpha, 0.0F, 1.0F) * (1.0F - std::max({slide, wall, plant}));
    const float land = landClip_ == nullptr ? std::clamp(frame.landAlpha, 0.0F, 1.0F) : 0.0F;
    const float compression = landClip_ == nullptr ? landingCompression(frame) : 0.0F;
    // Camera right is model -X. Let resolved travel redirect the
    // approaching foot without snapping a knee, then hold the plant.
    const float lateral = -frame.locomotionRight * frame.stride01;
    traversalStrafe_ = std::lerp(traversalStrafe_, std::clamp(lateral, -1.0F, 1.0F), response * (1.0F - land));
    const float throwWeight = std::clamp(frame.platformThrowAlpha, 0.0F, 1.0F);
    const float total = slide + wall + air + land;
    const float poseWeight = std::min(total, 1.0F);
    if (poseWeight < 0.001F && throwWeight < 0.001F) return true;

    const float wallLean = std::clamp(frame.wallRunLean, -wall, wall);
    const float wallSide = wall > 0.001F ? wallLean / wall : 0.0F;
    // At yaw zero the character faces +Z, with camera right along -X.
    constexpr float degrees = 180.0F / std::numbers::pi_v<float>;
    const float travelYaw = std::atan2(-frame.locomotionRight, std::max(0.28F, frame.locomotionForward)) * degrees;
    const float slideYaw = std::clamp(travelYaw, -45.0F, 45.0F);
    const auto slideHeading = rotate(modelTurn(0.0F, slideYaw, 0.0F), {0, 0, 1});
    const float throwTime = std::clamp(frame.platformThrowPhase, 0.0F, 1.0F);
    const float throwTwist = throwWeight * std::lerp(-8.0F, 10.0F, throwTime);
    const float pelvisDrop = observerPelvis_ ? 0.30F : 0.49F;
    // Keep the outside hip under the wall-side boot. The upper body banks
    // into the open space while the near shoulder stays within arm's reach.
    const float hipTowardWall = observerPelvis_ ? 0.145F : 0.205F;
    const float actionNormalization = 1.0F / std::max(1.0F, total);
    const auto shift = ((slideHeading * (-0.12F * slide)) +
        Vec3{-hipTowardWall * wallLean, -pelvisDrop * slide - 0.11F * compression - 0.03F * wall, 0.04F * compression})
        * actionNormalization;
    const auto bodyTurn = modelTurn(
        (-13.0F * slide + 10.0F * wall + (5.0F - 11.0F * traversalRise_) * air + 14.0F * compression) * actionNormalization,
        (0.50F * slideYaw * slide - 7.0F * wallLean) * actionNormalization + 0.25F * throwTwist,
        (-18.0F * wallLean - 4.0F * slide) * actionNormalization + 4.0F * throwWeight);
    const auto chestTurn = modelTurn(
        (-9.0F * slide - 4.0F * wall + 8.0F * compression) * actionNormalization + 4.0F * throwWeight,
        throwTwist, 2.0F * wallLean * actionNormalization);

    const auto& skeleton = animationAsset_.skeleton;
    const auto& model = (constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose()).joints;
    if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
    auto& local = constrainedLocal_;
    const auto pivot = matrixTranslation(model[traversalRig_.pelvis]);
    const auto moveWithPelvis = [&](Vec3 p) { return pivot + shift + rotate(bodyTurn, p - pivot); };
    for (const auto joint : traversalRig_.bodyRoots) {
        if (!joint) continue;
        const auto parent = skeleton.joints[*joint].parent;
        const auto parentRotation = modelRotation(skeleton, local, parent);
        auto& root = local.joints[*joint];
        const auto origin = matrixTranslation(model[*joint]);
        const auto displacement = moveWithPelvis(origin) - origin;
        root.translation = root.translation + (parent < 0 ? displacement : modelToLocalDirection(model[parent], displacement));
        root.rotation = normalize(multiply(multiply(conjugate(parentRotation), bodyTurn),
            multiply(parentRotation, root.rotation)));
    }
    for (const auto joint : traversalRig_.chestRoots) {
        if (!joint) continue;
        const auto parentRotation = modelRotation(skeleton, local, skeleton.joints[*joint].parent);
        auto& rotation = local.joints[*joint].rotation;
        rotation = normalize(multiply(multiply(conjugate(parentRotation), chestTurn), multiply(parentRotation, rotation)));
    }

    if (poseWeight >= 0.001F) {
        const auto& legs = traversalRig_.legs;
        // The wall offset is relative to the motor origin. Imported stand
        // poses may have a lateral offset before the first-person cook.
        const float restBootCenter = (legs[0].ankleAtRest.x + legs[1].ankleAtRest.x) * (0.5F / legLength);
        for (const auto& leg : legs) {
            const auto side = std::copysign(1.0F, leg.ankleAtRest.x - pivot.x);
            const float lead = side > 0.0F ? 1.0F : 0.0F;
            const float nearWall = (1.0F - side * wallSide) * 0.5F;
            const float step = std::sin(frame.gaitPhase + lead * std::numbers::pi_v<float>);
            // Lead boot skis forward while the other knee folds under the pelvis.
            const auto slideStep = slideHeading * std::lerp(0.20F, 0.60F, lead)
                + Vec3{side * 0.05F, std::lerp(0.035F, 0.065F, lead), 0};
            // Only the wall-side boot reaches across. The free leg pumps for balance.
            const Vec3 wallStep{-wallSide * (0.05F + 0.21F * nearWall) - restBootCenter,
                0.18F + 0.23F * nearWall + 0.09F * step, (0.19F + 0.06F * nearWall) * step};
            // Takeoff splits the legs; the apex draws them together before the catch.
            // Widen the receiving stance on the leading side only.
            const float leadOut = side * std::max(0.0F, side * traversalStrafe_);
            const Vec3 airStep{side * std::lerp(0.035F, 0.095F, traversalFall_) + 0.08F * leadOut,
                (0.22F + 0.16F * lead) * (1.0F - 0.73F * traversalFall_) + traversalRise_ * 0.10F * lead,
                std::lerp(-0.15F, 0.14F, lead) + (2.0F * lead - 1.0F) * 0.16F * traversalRise_};
            const Vec3 landStep{side * 0.04F + 0.08F * leadOut, 0.0F, 0.0F};
            const auto ankle = leg.ankleAtRest + (slideStep * slide + wallStep * wall + airStep * air + landStep * land)
                * (legLength / total);
            const float toe = (-std::lerp(5.0F, 16.0F, lead) * slide + (12.0F - 13.0F * traversalFall_) * air
                + (4.0F + 12.0F * step) * wall) / total;
            // Turn the wall-side sole toward the face, keeping the free boot closer to level.
            const auto boot = multiply(modelTurn(toe, (slideYaw * slide + 6.0F * wallLean) / total,
                -(6.0F + 31.0F * nearWall) * wallLean / total), leg.bootAtRest);

            const auto origin = matrixTranslation(model[leg.thigh]);
            const auto knee = matrixTranslation(model[leg.calf]);
            const auto hip = moveWithPelvis(origin);
            const auto upper = rotate(bodyTurn, knee - origin);
            const auto lower = rotate(bodyTurn, matrixTranslation(model[leg.foot]) - knee);
            const float upperLength = novacore::math::length(upper);
            const float lowerLength = novacore::math::length(lower);
            auto span = ankle - hip;
            float distance = novacore::math::length(span);
            const auto axis = distance > 1e-5F ? span * (1.0F / distance) : Vec3{0, -1, 0};
            // Bound the ankle to reachable geometry, leaving a slight bend at
            // extension and limiting the hinge to 145 degrees of flexion.
            constexpr float deepFlexCos = -0.819152F; // cos(145 degrees)
            const float minReach = std::sqrt(upperLength * upperLength + lowerLength * lowerLength
                + 2.0F * upperLength * lowerLength * deepFlexCos);
            distance = std::clamp(distance, minReach, upperLength + lowerLength - 0.004F);
            span = axis * distance;
            const float kneeAlong = (upperLength * upperLength - lowerLength * lowerLength + distance * distance)
                / (2.0F * distance);
            const auto forward = Vec3{side * 0.16F, 0, 1} + slideHeading * (slide / total);
            auto pole = unit(forward - axis * dot(forward, axis));
            if (pole.lengthSquared() < 0.5F) pole = unit(cross(axis, {side, 0, 0}));
            const auto solvedUpper = axis * kneeAlong +
                pole * std::sqrt(std::max(0.0F, upperLength * upperLength - kneeAlong * kneeAlong));
            const auto thighSwing = swingBetween(upper, solvedUpper);
            const auto calfSwing = swingBetween(rotate(thighSwing, lower), span - solvedUpper);
            // Solve through Rigify's intermediate twist joints without changing
            // their keys or stretching the segments.
            const auto parentOf = [&](JointIndex joint) { return modelRotation(skeleton, local, skeleton.joints[joint].parent); };
            const auto thighModel = multiply(thighSwing, modelRotation(skeleton, local, leg.thigh));
            const auto calfModel = multiply(calfSwing, multiply(thighSwing, modelRotation(skeleton, local, leg.calf)));
            const auto thighParent = parentOf(leg.thigh);
            const auto calfParent = multiply(thighSwing, parentOf(leg.calf));
            const auto footParent = multiply(calfSwing, multiply(thighSwing, parentOf(leg.foot)));
            local.joints[leg.thigh].rotation = slerp(local.joints[leg.thigh].rotation,
                multiply(conjugate(thighParent), thighModel), poseWeight);
            local.joints[leg.calf].rotation = slerp(local.joints[leg.calf].rotation,
                multiply(conjugate(calfParent), calfModel), poseWeight);
            local.joints[leg.foot].rotation = slerp(local.joints[leg.foot].rotation,
                multiply(conjugate(footParent), boot), poseWeight);
        }
    }
    constrainedPoseReady_ = runtime_.evaluatePose(local, constrainedGlobal_);
    return constrainedPoseReady_;
}

} // namespace nemisis::player
