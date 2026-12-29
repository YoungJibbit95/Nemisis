#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "../PlayerPoseMath.hpp"
#include "TraversalMotion.hpp"
#include "AnatomicalMotion.hpp"
#include "SoleSupport.hpp"
#include "ShotResponse.hpp"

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
    const auto basis = pose_detail::InverseBasis::from(parent);
    return basis ? (*basis)(direction) : novacore::math::Vec3{};
}

[[nodiscard]] novacore::animation::Mat4 betweenJoints(const novacore::animation::Skeleton& skeleton,
    const novacore::animation::LocalPose& local, novacore::animation::JointIndex from,
    novacore::animation::JointIndex child) {
    using namespace novacore::animation;
    Mat4 result{};
    auto p = skeleton.joints[child].parent;
    while (p >= 0 && p != static_cast<std::int32_t>(from)) {
        result = multiply(matrixFromTransform(local.joints[p]), result);
        p = skeleton.joints[p].parent;
    }
    return result;
}

// Both the flat gait and the final ground fit solve through Rigify's
// weighted .001 children. Their animated scales affect the reach.
[[nodiscard]] bool poseLeg(const novacore::animation::Skeleton& skeleton, novacore::animation::LocalPose& local,
    const auto& leg, const novacore::animation::Mat4& parent, novacore::math::Vec3 ankle,
    novacore::math::Quat sole, novacore::math::Vec3 forward, float side, float contact,
    float lateral, float weight, bool alignSole = false) {
    using namespace novacore::animation;
    const auto scaledLink = [&](JointIndex from, JointIndex child) {
        return multiply(matrixFromTransform({{}, {}, local.joints[from].scale}),
                        betweenJoints(skeleton, local, from, child));
    };
    const auto inverse = pose_detail::InverseBasis::from(parent);
    const auto thighLink = scaledLink(leg.thigh, leg.calf);
    const auto inverseLink = pose_detail::InverseBasis::from(thighLink);
    if (!inverse || !inverseLink) return false;
    auto& thigh = local.joints[leg.thigh];
    auto& calf = local.joints[leg.calf];
    auto& boot = local.joints[leg.foot];
    const auto upper = transformPoint(thighLink, calf.translation);
    const auto lower = transformPoint(scaledLink(leg.calf, leg.foot), boot.translation);
    const auto span = (*inverse)(ankle - transformPoint(parent, thigh.translation));
    const auto pole = (*inverse)(forward);
    const float upperLength = novacore::math::length(upper);
    auto thighRotation = thigh.rotation;
    auto calfRotation = calf.rotation;
    float lowerLength = novacore::math::length(transformDirection(thighLink, rotate(calfRotation, lower)));
    for (int pass = 0; pass < 3; ++pass) {
        if (!(upperLength > 1.e-5F && lowerLength > 1.e-5F)) return false;
        const auto bend = pose_detail::bendLeg(span, upperLength, lowerLength, pole, side,
                                               contact, lateral);
        thighRotation = multiply(swingBetween(rotate(thigh.rotation, upper), bend.upper), thigh.rotation);
        const auto target = (*inverseLink)(rotate(conjugate(thighRotation), bend.lower));
        calfRotation = multiply(swingBetween(rotate(calf.rotation, lower), target), calf.rotation);
        // Non-uniform scale changes the effective calf length when it
        // swings. Correct the length at the measured orientation only.
        const float next = novacore::math::length(transformDirection(thighLink, rotate(calfRotation, lower)));
        if (std::abs(next - lowerLength) < .00001F) break;
        lowerLength = next;
    }
    thigh.rotation = slerp(thigh.rotation, thighRotation, weight);
    calf.rotation = slerp(calf.rotation, calfRotation, weight);
    const auto bootParent = modelRotation(skeleton, local, skeleton.joints[leg.foot].parent);
    boot.rotation = slerp(boot.rotation, multiply(conjugate(bootParent), sole), weight);
    if (alignSole && std::min({boot.scale.x, boot.scale.y, boot.scale.z}) > 1.e-5F) {
        // A plane normal travels by inverse transpose. The animated shin
        // and its twist links are not rigid, especially in a deep crouch.
        const auto knee = multiply(multiply(parent, matrixFromTransform(thigh)),
                                   betweenJoints(skeleton, local, leg.thigh, leg.calf));
        const auto ankleParent = multiply(multiply(knee, matrixFromTransform(calf)),
                                          betweenJoints(skeleton, local, leg.calf, leg.foot));
        const auto up = rotate(conjugate(leg.bootAtRest), {0, 1, 0});
        const auto normal = rotate(sole, up);
        const auto projected = [&](novacore::math::Vec3 axis) {
            return dot(normal, transformDirection(ankleParent, axis));
        };
        const novacore::math::Vec3 desired{projected({1,0,0}), projected({0,1,0}), projected({0,0,1})};
        const auto current = rotate(boot.rotation, {up.x / boot.scale.x, up.y / boot.scale.y, up.z / boot.scale.z});
        boot.rotation = normalize(multiply(swingBetween(current, desired), boot.rotation));
    }
    return true;
}

struct StepSample {
    float phase;
    float stance;
    float swing;
    pose_detail::SwingFoot boot;
};

[[nodiscard]] StepSample projectStep(const CharacterAnimationFrame& frame,
    const pose_detail::LoadTransfer& load, float length, bool left) {
    const float phase = pose_detail::cyclePhase((load.angle + (left ? 0.F : .5F)) * 2.F * std::numbers::pi_v<float>);
    const float lateral = std::abs(load.heading.x);
    const float crouch = std::clamp(frame.crouchAlpha, 0.F, 1.F);
    const float distance = std::max(.01F, load.span);
    const float stance = std::min(.58F, length * (.48F - .14F * lateral - .05F * crouch) / distance);
    const float swing = std::clamp((phase - stance) / (1.F - stance), 0.F, 1.F);
    auto foot = pose_detail::swingFoot(swing, left ? load.gait.leftKneeDegrees : load.gait.rightKneeDegrees,
        length * (.092F + .13F * std::min(1.F, frame.step.speed / 8.6F)) * (1.F - .48F * crouch),
        pose_detail::eased(load.drive));
    // Reverse the rocker for a toe-first backward step and keep the sole
    // closer to level during a lateral shuffle.
    foot.pitch *= .26F + .74F * load.heading.z;
    return {phase, stance, swing, foot};
}

} // namespace

bool PlayerSkeletalAnimator::sampleProjectGait(const CharacterAnimationFrame& frame,
                                               const pose_detail::LoadTransfer& load) {
    using namespace novacore::animation;
    using novacore::math::Vec3;
    if (observerPelvis_ || !readyClip_ || traversalRig_.legLength <= 0.F) return true;
    const float crouch = std::clamp(frame.crouchAlpha, 0.F, 1.F);
    const float moving = pose_detail::eased(load.drive);
    const float plant = pose_detail::eased(frame.step.plant) *
        (1.F - std::max({frame.slideAlpha, frame.mantleAlpha, frame.wallRunAlpha}));
    const float stance = std::max({moving, crouch, load.braking}) * pose_detail::eased(load.stance);
    const float weight = std::max(stance, plant);
    if (weight < .001F) return true;

    const auto& skeleton = animationAsset_.skeleton;
    const auto& model = (constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose()).joints;
    if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
    auto& local = constrainedLocal_;
    const auto& rig = traversalRig_;
    const auto pivot = matrixTranslation(model[rig.pelvis]);
    const float length = rig.legLength;
    const float footLevel = .5F * (rig.legs[0].ankleAtRest.y + rig.legs[1].ankleAtRest.y);
    const auto& gait = load.gait;
    const float transfer = (gait.leftContact - gait.rightContact) * moving * .6F +
        .4F * frame.step.support * moving + frame.step.loadedSide +
        frame.step.support * (.52F * crouch + .75F * plant);
    const float sway = .021F * transfer - .011F * load.heading.x * moving;
    const float lift = std::clamp(gait.pelvisLiftMeters, -.04F, .04F) * .64F * moving;
    const float height = footLevel + length * (.846F - .047F * crouch - .048F * load.braking) + lift;
    // Leave the torso's catch intact, reserving room for both bent knees.
    const float drop = std::lerp(height - pivot.y, std::min(0.F, footLevel + length * .89F - pivot.y), plant);
    const auto shift = (Vec3{sway, drop, -.032F * crouch} + load.heading * (.028F * load.braking)) * weight;
    const auto turn = modelTurn(2.5F * load.braking * weight, gait.pelvisYawDegrees * moving * weight,
                                -1.6F * transfer * weight);
    // The Project pelvis and weighted waist are separate from the ORG
    // chest, eye and mount branch. Do not feed a second stride into aim.
    for (auto joint : {rig.pelvis, *rig.bodyRoots[1]}) {
        const auto parent = skeleton.joints[joint].parent;
        const auto rotation = modelRotation(skeleton, local, parent);
        auto& root = local.joints[joint];
        root.translation = root.translation + (parent < 0 ? shift : modelToLocalDirection(model[parent], shift));
        root.rotation = multiply(conjugate(rotation), multiply(turn, multiply(rotation, root.rotation)));
    }

    const auto base = skeleton.joints[rig.pelvis].parent;
    const auto pelvis = multiply(base >= 0 ? model[base] : Mat4{}, matrixFromTransform(local.joints[rig.pelvis]));

    // The game attaches the rig with pitch then roll about the motor.
    // Invert that residual rotation and translation for fixed sole targets.
    const float root = projectRootWeight(frame);
    const auto inverseRoot = multiply(modelTurn(0, 0, -root * frame.thirdPersonBodyRollDegrees),
                                      modelTurn(-root * frame.thirdPersonBodyPitchDegrees, 0, 0));
    for (const auto& leg : rig.legs) {
        const bool left = &leg == &rig.legs.front();
        const float side = left ? 1.F : -1.F;
        const auto [phase, stance, swing, foot] = projectStep(frame, load, length, left);
        const float lateral = std::abs(load.heading.x);
        const float distance = std::max(.01F, load.span);
        const float stride = distance * stance;
        const float travel = phase < stance ? .5F * stride - distance * phase
            : stride * (pose_detail::eased(swing) - .5F);
        const float stagger = .045F * frame.step.loadedSide + .032F * frame.step.support * crouch;
        // The filtered heading contracts on a cut. Open the receiving stance
        // before the next strike instead of crossing the two ankles when the
        // new leading foot has not yet caught up to the lateral velocity.
        const float turn = load.braking * (1.F - lateral) * std::abs(frame.locomotionRight);
        const float width = .125F * lateral + .16F * turn;
        const auto walking = leg.ankleAtRest + load.heading * (travel * moving) +
            Vec3{side * (width * moving + .028F * crouch), foot.height, side * stagger};
        const auto planted = leg.ankleAtRest + Vec3{side * .035F, 0, side * frame.step.lead * .034F};
        const auto ankle = rotate(inverseRoot, lerp(walking, planted, plant) - frame.thirdPersonBodyOffset * root);
        const auto parent = multiply(pelvis, betweenJoints(skeleton, local, rig.pelvis, leg.thigh));
        const auto sole = multiply(inverseRoot,
            multiply(modelTurn(foot.pitch * (1.F - plant), 0, 0), leg.bootAtRest));
        if (!poseLeg(skeleton, local, leg, parent, ankle, sole, {.18F * load.heading.x * moving, 0, 1},
                     side, left ? gait.leftContact : gait.rightContact, load.heading.x, weight)) return false;
    }
    constrainedPoseReady_ = runtime_.evaluatePose(local, constrainedGlobal_);
    return constrainedPoseReady_;
}

void PlayerSkeletalAnimator::fitRifleShoulders(float clearance) {
    using namespace novacore::animation;
    const bool impulse = sampledShot_.shoulder > 0.F || sampledShot_.rebound > 0.F || sampledShot_.burst > 0.F;
    if ((!(clearance > 0.F) && !impulse) || !samplePending_ || !readyClip_ ||
        sampledGrip_ != PlayerGripPose::RifleSupport || !handRig_.valid) return;
    const auto& sk = skeleton();
    const auto right = sk.joints[handRig_.arms[0].shoulder].parent;
    const auto left = sk.joints[handRig_.arms[1].shoulder].parent;
    if (right < 0 || left < 0 || sk.joints[right].name != "ORG-shoulder.R" ||
        sk.joints[left].name != "ORG-shoulder.L") return;
    if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
    const float w = clearance > 0.F ? std::min(1.F, clearance) : 0.F;
    if (impulse) {
        const bool changed = pose_detail::applyShotResponse(sk, handRig_, constrainedLocal_, sampledShot_, sampledAds_, w);
        if (w == 0.F) {
            if (changed) constrainedPoseReady_ = runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_);
            return;
        }
    }
    // At high ready the wrist passes close to the shoulder. Reduce the
    // allowed swivel about this short reach, keeping the palm on its socket.
    gripDelta_ *= std::lerp(1.F, .34F, std::min(1.F, 2.F * w));
    // Draw the trigger shoulder back and let the support clavicle lead
    // the lift. The separate eye and rifle mount stay on the original chest.
    for (const auto joint : {right, left}) {
        const auto parent = modelRotation(sk, constrainedLocal_, sk.joints[joint].parent);
        const auto turn = joint == right ? modelTurn(0.F, -10.F * w, 4.F * w)
                                         : modelTurn(0.F, -6.F * w, 10.F * w);
        auto& rotation = constrainedLocal_.joints[joint].rotation;
        rotation = normalize(multiply(multiply(conjugate(parent), turn), multiply(parent, rotation)));
    }
    constrainedPoseReady_ = runtime_.evaluatePose(constrainedLocal_, constrainedGlobal_);
}

unsigned PlayerSkeletalAnimator::fitGroundedFeet(const CharacterAnimationFrame& frame, movement::MovementMode mode,
    const novacore::physics::PhysicsWorld& world, novacore::math::Vec3 feet, const novacore::animation::Mat4& worldFromRig) {
    using namespace novacore::animation;
    using novacore::math::Vec3;
    const auto& rig = traversalRig_;
    // History lasts only from one successful ground solve to the next.
    // Never carry it over a jump, lost surface, teleport or respawn.
    const auto previous = supportHistory_;
    supportHistory_ = {};
    const bool sliding = mode == movement::MovementMode::Sliding;
    const float slide = std::clamp(frame.slideAlpha, 0.F, 1.F);
    const bool glide = sliding || slide > .001F;
    if (!samplePending_ || studioFrame_ || !readyClip_ || observerPelvis_ || !(rig.legLength > 0.F) ||
        (!sliding && mode != movement::MovementMode::Grounded) || frame.ledge.weight > .001F ||
        frame.mantleAlpha > .01F || frame.wallRunAlpha > .01F || !isFinite(feet)) return 0;
    const auto inverse = pose_detail::InverseBasis::from(worldFromRig);
    if (!inverse || !isFinite(matrixTranslation(worldFromRig))) return 0;
    const float dt = gripDelta_;
    const float limit = .08F + 12.F * dt;
    const bool continuous = previous.tick && frame.simulationTick >= previous.tick &&
        frame.simulationTick - previous.tick <= 12 && dt > 0.F && dt <= .1F &&
        (feet - previous.origin).lengthSquared() < limit * limit;
    StepHistory next{};
    next.tick = frame.simulationTick;
    next.origin = feet;
    const auto& model = (constrainedPoseReady_ ? constrainedGlobal_ : runtime_.globalPose()).joints;
    const auto position = [&](JointIndex joint) { return transformPoint(worldFromRig, matrixTranslation(model[joint])); };
    const auto load = pose_detail::sampleLoad(frame);
    const float plant = pose_detail::eased(frame.step.plant);
    const std::array steps{projectStep(frame, load, rig.legLength, true), projectStep(frame, load, rig.legLength, false)};
    auto forward = transformDirection(worldFromRig, {0, 0, 1});
    forward.y = 0.F;
    forward = unit(forward);
    const Vec3 lateral{forward.z, 0, -forward.x};
    // At rest the retained gait phase may still describe a swing. Do not
    // use it to pick the next stair until the player starts moving again.
    const float stride = load.drive < .08F || frame.step.plant > .95F ? 0.F : (1.F - plant) * (1.F - slide);
    std::array<pose_detail::Footprint, 2> prints;
    std::array<Vec3, 2> ankles;
    std::array<float, 2> toe{}, yaw{};
    std::array<Vec3, 2> poles{};
    for (std::size_t i = 0; i < prints.size(); ++i) {
        auto& ankle = ankles[i];
        ankle = position(rig.legs[i].foot);
        // Midpoint of the Project heel and toe in the player's yaw frame.
        const float free = pose_detail::eased(std::min(steps[i].swing, 1.F - steps[i].swing) / .11F) *
            pose_detail::eased(load.drive) * stride;
        if (continuous && !glide) {
            const auto& boot = previous.boots[i];
            // Cancel actual world motion during support, including a change
            // of yaw. Only carry the previous correction into swing, never
            // pin a lifted boot to the ground. Height always comes from a
            // fresh tread sample at the corrected horizontal position.
            const bool plantNow = free == 0.F && steps[i].boot.height * stride < .002F;
            auto offset = boot.planted && plantNow ? boot.ankle - ankle :
                boot.release * std::exp(-16.F * dt);
            offset.y = 0.F;
            const float length = novacore::math::length(offset);
            if (length > .32F) offset = offset * (.32F / length);
            const float side = i ? -1.F : 1.F;
            const float width = side * dot(ankle + offset - feet, lateral);
            if (width < .052F) offset = offset + lateral * (side * (.052F - width));
            ankle = ankle + offset;
        }
        const auto heading = forward * load.heading.z + lateral * load.heading.x;
        const float anticipate = pose_detail::eased((steps[i].swing - .68F) / .16F) *
            std::min(.28F, 2.25F * load.span * (1.F - steps[i].phase)) * stride;
        auto ahead = forward;
        auto across = lateral;
        poles[i] = {.18F * load.heading.x * pose_detail::eased(load.drive), 0, 1};
        if (glide) {
            // Read the turn and heel rocker from the sampled leg. The lead
            // ski tracks velocity while the trailing sole brakes across it.
            const auto& leg = rig.legs[i];
            const auto& local = constrainedPoseReady_ ? constrainedLocal_ : runtime_.localPose();
            const auto relative = multiply(modelRotation(skeleton(), local, leg.foot), conjugate(leg.bootAtRest));
            const auto axis = rotate(relative, {0, 0, 1});
            constexpr float deg = 180.F / std::numbers::pi_v<float>;
            yaw[i] = std::clamp(deg * std::atan2(axis.x, axis.z), -50.F, 50.F) * slide;
            toe[i] = std::clamp(-deg * std::asin(std::clamp(axis.y, -1.F, 1.F)), -24.F, 0.F) * slide;
            const auto ski = rotate(modelTurn(0, yaw[i], 0), {0, 0, 1});
            ahead = forward * ski.z + lateral * ski.x;
            across = lateral * ski.z - forward * ski.x;
            // Keep the sampled plane of flexion through the final reach
            // correction. bendLeg adds its own outward knee allowance.
            const auto hip = position(leg.thigh);
            const auto span = unit(ankle - hip);
            const auto upper = position(leg.calf) - hip;
            auto pole = unit((*inverse)(upper - span * dot(upper, span)));
            pole.x -= i ? -.22F : .22F;
            poles[i] = lerp(poles[i], pole, slide);
        }
        prints[i] = {ankle + ahead * .082F + across * (i ? -.024F : .024F), across, ahead, free, heading * anticipate};
    }
    const auto contacts = pose_detail::supportUnderBoots(world, feet, prints);
    if (!contacts[0] && !contacts[1]) return 0;

    std::array<Vec3, 2> goals{};
    std::array<novacore::math::Quat, 2> boots{};
    float low = -.35F, high = .24F;
    unsigned support = 0;
    for (std::size_t i = 0; i < contacts.size(); ++i) {
        const auto& leg = rig.legs[i];
        const auto ankle = ankles[i];
        if (!contacts[i]) {
            goals[i] = matrixTranslation(model[leg.foot]);
            boots[i] = modelRotation(skeleton(), constrainedPoseReady_ ? constrainedLocal_ : runtime_.localPose(), leg.foot);
            continue;
        }
        const auto& tread = *contacts[i];
        const auto foot = steps[i].boot;
        const float pitch = foot.pitch * stride + toe[i];
        const float roll = std::sin(pitch * std::numbers::pi_v<float> / 180.F);
        const float rocker = std::max(.211F * roll, -.055F * roll);
        // A lifted toe leaves the heel in contact. The support point on
        // the rounded Project sole is about 30 mm behind the ankle.
        const float swingLift = foot.height * stride + rocker * (1.F - slide);
        float lift = swingLift;
        if (glide) {
            const float heel = .030F * std::abs(roll) + leg.ankleAtRest.y * (std::sqrt(1.F - roll * roll) - 1.F);
            lift += slide * (heel + .0005F);
        }
        if (swingLift < .002F && prints[i].swing < .001F) support |= 1U << i;
        const auto n = tread.normal;
        // The support plane passes through the tread, not the capsule.
        // Recover the ankle height above it along world vertical.
        auto target = ankle + (tread.point - prints[i].center);
        target.y = tread.point.y + (leg.ankleAtRest.y - dot(n, target - tread.point)) / n.y + lift;
        auto& boot = next.boots[i];
        boot.ankle = target;
        boot.planted = !glide && (support & (1U << i)) != 0;
        boot.release = ankle - position(leg.foot);
        goals[i] = (*inverse)(target - matrixTranslation(worldFromRig));
        boots[i] = multiply(swingBetween({0,1,0}, (*inverse)(n)), multiply(modelTurn(pitch, yaw[i], 0), leg.bootAtRest));
        // Reserve flexion for the lower leg on a split stance. A crouched
        // local eye clamp may also require lifting the pelvis off the boot.
        const auto reach = position(leg.thigh) - target;
        const float planar = reach.x * reach.x + reach.z * reach.z;
        const float radius = rig.legLength * .934F;
        high = std::min(high, std::sqrt(std::max(.01F, radius * radius - planar)) - reach.y);
        const float minSpan = (.46F - .07F * prints[i].swing) * rig.legLength;
        low = std::max(low, std::lerp(minSpan, std::sqrt(std::max(.01F, minSpan * minSpan - planar)), slide) - reach.y);
    }

    const auto& sk = skeleton();
    if (!constrainedPoseReady_) constrainedLocal_ = runtime_.localPose();
    auto& local = constrainedLocal_;
    // A low ceiling or a simultaneous landing can lower the local eye
    // before the hips finish absorbing the impact. Remove only that
    // extra translation from the pelvis, never from the view or mount.
    const float nominalY = feet.y + frame.thirdPersonBodyOffset.y * projectRootWeight(frame);
    const float clamp = glide ? std::max(0.F, nominalY - matrixTranslation(worldFromRig).y) : 0.F;
    const float settle = -.075F * frame.crouchAlpha * (1.F - slide) + clamp * (sliding ? 1.F : slide);
    const float drop = std::clamp(std::max(low, std::min(high, settle)), -.35F, .24F + clamp);
    const auto shift = (*inverse)({0, drop, 0});
    const auto move = [&](JointIndex joint, Vec3 offset) {
        const auto parent = sk.joints[joint].parent;
        auto& t = local.joints[joint].translation;
        t = t + (parent < 0 ? offset : modelToLocalDirection(model[parent], offset));
    };
    move(rig.pelvis, shift);
    move(*rig.bodyRoots[1], shift);
    // Distribute the counter-motion over the weighted lumbar links.
    // Neither the chest skin nor the separate sight branch follows the hip.
    std::int32_t joint = *rig.chestRoots[1];
    for (int i = 0; i < 3 && joint >= 0 && joint != static_cast<std::int32_t>(*rig.bodyRoots[1]); ++i) {
        move(static_cast<JointIndex>(joint), shift * (-1.F / 3.F));
        joint = sk.joints[joint].parent;
    }
    const auto base = sk.joints[rig.pelvis].parent;
    const auto pelvis = multiply(base >= 0 ? model[base] : Mat4{}, matrixFromTransform(local.joints[rig.pelvis]));
    for (std::size_t i = 0; i < rig.legs.size(); ++i) {
        const auto& leg = rig.legs[i];
        const auto parent = multiply(pelvis, betweenJoints(sk, local, rig.pelvis, leg.thigh));
        const auto contact = i ? load.gait.rightContact : load.gait.leftContact;
        if (!poseLeg(sk, local, leg, parent, goals[i], boots[i], poles[i], i ? -1.F : 1.F,
                     std::lerp(contact, .3F, slide), load.heading.x, 1.F, true)) return 0;
    }
    constrainedPoseReady_ = runtime_.evaluatePose(local, constrainedGlobal_);
    if (constrainedPoseReady_) supportHistory_ = next;
    return constrainedPoseReady_ ? support : 0;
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

    const float speed = std::clamp(frame.stride01, 0.0F, 1.0F);
    const bool crouched = frame.locomotionClip == CharacterAnimationClip::Crouch;
    const float crouch = crouched ? std::clamp(frame.crouchAlpha, 0.F, 1.F) : 0.F;
    const bool stepping = frame.locomotionClip == CharacterAnimationClip::Walk ||
                          frame.locomotionClip == CharacterAnimationClip::Sprint || (crouched && speed > .02F);
    if (!stepping || activeClip_ == landClip_) releaseFeet();
    if (stepping && distance > 0.0001F && dt > 0.0F) {
        // The interpolated render root is the source of travel and direction.
        // A brief pause at the latest snapshot leaves the gait at its current phase.
        const auto target = displacement * (1.0F / dt);
        observerTravel_ = lerp(observerTravel_, target, 1.0F - std::exp(-22.0F * dt));
    }
    const float travelSpeed = std::sqrt(observerTravel_.lengthSquared());
    const float walking = stepping && travelSpeed > 0.10F ?
        std::clamp((speed - 0.02F) * 12.5F, 0.0F, 1.0F) : 0.0F;
    const float targetWeight = std::max(crouch, walking);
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
    // The animation frame supplies the same strike clock as the local
    // arms. The interpolated root still owns the world-space plant.
    const float cycleDistance = std::max(.7F, 2.F * pi * travelSpeed /
        gaitRadiansPerSecond(travelSpeed, movement::MovementMode::Grounded));
    const float reachSpan = std::lerp(0.34F, 0.25F, std::abs(direction.x));
    const float stanceDistance = std::min(cycleDistance * 0.52F, reachSpan);
    const float stanceFraction = stanceDistance / cycleDistance;
    const float previousCycle = observerGaitPhase_;
    const float delta = pose_detail::cyclePhase(frame.gaitPhase) - previousCycle;
    const float advance = stepping && distance > .0001F
        ? (frame.simulationTick ? delta - std::floor(delta) : distance / cycleDistance) : 0.F;
    const float nextCycle = previousCycle + advance;
    const float cycle = nextCycle - std::floor(nextCycle);
    observerGaitPhase_ = cycle;
    const Vec3 step = direction * (stanceDistance * 0.5F * walking);
    const auto gait = pose_detail::directionalGait(cycle, direction, travelSpeed);
    const float transfer = (gait.leftContact - gait.rightContact) * walking +
        frame.step.loadedSide + .52F * frame.step.support * crouch;
    const float mirror = std::copysign(1.F, observerLegs_[1].ankleAtRest.x);
    const float lift = std::clamp(gait.pelvisLiftMeters * .46F, -.008F, .008F);
    const Vec3 compression{.009F * transfer * mirror,
        -.052F + lift * walking - .052F * crouch - .016F * frame.step.braking, .008F * frame.step.braking};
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
    const auto turn = modelTurn(2.F * frame.step.braking * observerGaitWeight_,
        gait.pelvisYawDegrees * mirror * walking * observerGaitWeight_, -1.5F * transfer * mirror * observerGaitWeight_);
    const auto loadedPelvis = multiply(turn, pelvisModel);
    const auto pivot = matrixTranslation(model[pelvis]);
    joints[pelvis].translation = joints[pelvis].translation + rotate(conjugate(pelvisParent), shift);
    joints[pelvis].rotation = multiply(conjugate(pelvisParent), loadedPelvis);
    auto& spine = joints[observerSpine_];
    spine.translation = rotate(conjugate(loadedPelvis), rotate(pelvisModel, spine.translation) - shift);
    spine.rotation = multiply(conjugate(loadedPelvis), multiply(pelvisModel, spine.rotation));

    for (auto& leg : observerLegs_) {
        const float side = std::copysign(1.0F, leg.ankleAtRest.x);
        const bool left = &leg == &observerLegs_[1];
        const float offset = left ? 0.F : .5F;
        const float offsetPhase = nextCycle + offset;
        const float phase = offsetPhase - std::floor(offsetPhase);
        const float swing = std::clamp((phase - stanceFraction) / (1.0F - stanceFraction), 0.0F, 1.0F);
        auto ankleCenter = leg.ankleAtRest;
        ankleCenter.x += side * (.075F * std::abs(direction.x) * walking + .018F * crouch);
        const float sweep = std::lerp(-1.0F, 1.0F, swing * swing * (3.0F - 2.0F * swing));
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
        const auto foot = pose_detail::swingFoot(swing, left ? gait.leftKneeDegrees : gait.rightKneeDegrees,
            .104F * (1.F - .48F * crouch), walking * std::min(1.F, travelSpeed * .35F));
        ankle.y += foot.height;

        const auto origin = matrixTranslation(model[leg.thigh]);
        const auto knee = matrixTranslation(model[leg.calf]);
        const auto hip = pivot + shift + rotate(turn, origin - pivot);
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
        const auto bend = pose_detail::bendLeg(span, upperLength, lowerLength,
            {.12F * direction.x * walking, 0, 1}, side, leg.plantedAnkle ? 1.F : 0.F, direction.x);
        const auto thighSwing = swingBetween(upper, bend.upper);
        const auto thighModel = multiply(thighSwing, multiply(pelvisModel, sampled.joints[leg.thigh].rotation));
        const auto calfModel = multiply(swingBetween(rotate(thighSwing, lower), bend.lower),
                                       multiply(thighModel, sampled.joints[leg.calf].rotation));
        const auto boot = multiply(modelTurn(foot.pitch, 0, 0), leg.bootAtRest);
        joints[leg.thigh].rotation = slerp(joints[leg.thigh].rotation,
                                         multiply(conjugate(loadedPelvis), thighModel), observerGaitWeight_);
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
    const auto& ledge = frame.ledge;
    const float climb = ledge.weight;
    const float total = slide + wall + air + land + climb;
    const float poseWeight = std::min(total, 1.0F);
    if (poseWeight < 0.001F && throwWeight < 0.001F && ledge.clearance < .001F) return true;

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
    // Keep the incoming airborne bank and sight rotation unchanged on abort.
    const float actionNormalization = 1.0F / std::max(1.0F, slide + wall + air + land);
    auto shift = ((slideHeading * (-0.12F * slide)) +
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
    // Rotate traversal around the source pelvis. Weight transfer on the
    // leg branch must never translate the eye or rifle on the torso branch.
    const auto pivot = matrixTranslation((observerPelvis_ ? model : runtime_.globalPose().joints)[traversalRig_.pelvis]);
    if (climb > .001F) {
        // The motor raises the capsule feet before crossing the face.
        // Fold the body under its shoulder instead of playing an upright
        // run on that trajectory. The chest retains its aiming axes.
        const auto& f = ledge.forward;
        const auto phase = ledge.phase;
        const auto transfer = pose_detail::eased((phase - .23F) / .42F);
        const float high = ledge.vault ? 0.F : 1.F;
        const auto ahead = dot(ledge.edge, f);
        const auto reach = std::clamp(ahead - .12F + .20F * transfer, .08F, .68F);
        const float lift = .44F + .13F * transfer - high * .09F * (1.F - transfer);
        const float bearing = !ledge.vault && phase < .5F ? 1.F : ledge.brace;
        const float height = std::lerp(.88F, ledge.edge.y + lift, bearing);
        const auto desired = f * std::lerp(.37F, reach, ledge.brace) +
            Vec3{.20F, height, 0.F};
        const auto shoulder = handRig_.valid ? matrixTranslation(model[handRig_.arms[1].shoulder])
                                             : pivot + Vec3{.2F,.45F,.15F};
        const auto goal = LedgeSpace(frame).point(desired);
        shift = shift + (goal - shoulder) * climb;
    }
    // Let the launch carry the high-side shoulder and rifle together
    // before the wrist takes weight. The motor owns all actual travel.
    shift.y += .19F * ledge.clearance;
    const auto moveWithPelvis = [&](Vec3 p) { return pivot + shift + rotate(bodyTurn, p - pivot); };
    const auto& glide = frame.slideLoad;
    const float speed = pose_detail::eased(glide.speed / 10.F);
    // The leading heel keeps travelling while the bent leg takes the load.
    // Steering can reverse before the velocity does. Transfer weight to the
    // new side without exchanging the two feet.
    const float leadSide = observerPelvis_ && frame.simulationTick ? -frame.step.lead : frame.step.lead;
    const float steer = -.58F * glide.drift - .42F * glide.turn;
    const float extend = (.64F * speed + .36F * glide.settle) * (1.F - glide.exit);
    const auto seat = Vec3{.055F * steer - leadSide * (.017F + .017F * glide.impact),
                           .035F * glide.exit - .045F * glide.impact - .014F * std::abs(glide.turn),
                           .038F * glide.exit - .020F * extend} * (legLength * slide);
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
    if (slide > 0.F) {
        // The Project leg root is below the rotated torso. Its weighted
        // waist is on a separate branch, while A1 parents the spine directly
        // to the pelvis. Keep the existing eye and mount transforms on both.
        const auto unturned = rotate(conjugate(bodyTurn), seat);
        const auto translate = [&](JointIndex joint, Vec3 offset) {
            const auto parent = skeleton.joints[joint].parent;
            auto& t = local.joints[joint].translation;
            t = t + (parent < 0 ? offset : modelToLocalDirection(model[parent], offset));
        };
        translate(traversalRig_.pelvis, observerPelvis_ ? seat : unturned);
        if (observerPelvis_) {
            translate(observerSpine_, unturned * -1.F);
        } else {
            translate(*traversalRig_.bodyRoots[1], seat);
            auto spine = static_cast<std::int32_t>(*traversalRig_.chestRoots[1]);
            for (int i = 0; i < 3 && spine >= 0; ++i) {
                translate(static_cast<JointIndex>(spine), unturned * (-1.F / 3.F));
                spine = skeleton.joints[spine].parent;
            }
        }
    }

    if (poseWeight >= 0.001F) {
        const auto& legs = traversalRig_.legs;
        // The wall offset is relative to the motor origin. Imported stand
        // poses may have a lateral offset before the first-person cook.
        const float restBootCenter = (legs[0].ankleAtRest.x + legs[1].ankleAtRest.x) * .5F;
        // Blend the boot target before solving. Interpolating only the
        // joint angles swings the sole below the floor as the hips sink.
        // Release the authored knee pole first, preserving overall timing.
        // A1's nearly straight legs need the full angular crossfade.
        const float remaining = 1.F - slide;
        const float legWeight = observerPelvis_ ? poseWeight :
            std::lerp(poseWeight, 1.F, 1.F - remaining * remaining * remaining);
        for (const auto& leg : legs) {
            const auto side = std::copysign(1.F, leg.ankleAtRest.x - restBootCenter);
            const float lead = side * leadSide > 0.F ? 1.F : 0.F;
            const float nearWall = (1.0F - side * wallSide) * 0.5F;
            const float step = std::sin(frame.swayPhase()) * -side;
            // Hold the lead heel above the sole plane as the toe rises.
            // The trailing foot opens into the curve for lateral support.
            const float rocker = std::lerp(2.F, 7.F + 10.F * extend, lead) * (1.F - glide.exit);
            const float skiYaw = std::lerp(side * 13.F + 17.F * steer,
                -32.F * glide.drift - 8.F * glide.turn, lead) * (1.F - glide.exit);
            const float width = .05F + (.09F - .03F * lead) * std::abs(steer) + .035F * glide.impact;
            const auto slideStep = Vec3{side * width + std::lerp(.05F, .15F, lead) * steer,
                .055F * std::sin(rocker / degrees) / legLength,
                std::lerp(.17F - .055F * extend, .42F + .19F * extend - .07F * glide.impact, lead)};
            // Only the wall-side boot reaches across. The free leg pumps for balance.
            const Vec3 wallStep{-wallSide * (0.05F + 0.21F * nearWall) - restBootCenter / legLength,
                0.18F + 0.23F * nearWall + 0.09F * step, (0.19F + 0.06F * nearWall) * step};
            // Takeoff splits the legs; the apex draws them together before the catch.
            // Widen the receiving stance on the leading side only.
            const float leadOut = side * std::max(0.0F, side * traversalStrafe_);
            const Vec3 airStep{side * std::lerp(0.035F, 0.095F, traversalFall_) + 0.08F * leadOut,
                (0.22F + 0.16F * lead) * (1.0F - 0.73F * traversalFall_) + traversalRise_ * 0.10F * lead,
                std::lerp(-0.15F, 0.14F, lead) + (2.0F * lead - 1.0F) * 0.16F * traversalRise_};
            const Vec3 landStep{side * 0.04F + 0.08F * leadOut, 0.0F, 0.0F};
            const auto hip = moveWithPelvis(matrixTranslation(model[leg.thigh])) + seat;
            Vec3 crossing{};
            if (climb > .001F) {
                // Right knee clears first. A vault swings both feet away
                // from the supporting left arm. A pull-up brings one boot
                // under the body after the hand takes the load.
                const bool right = observerPelvis_ ? side > 0.F : side < 0.F;
                const auto fold = pose_detail::eased((ledge.phase - (right ? .23F : .40F)) / .32F);
                const auto f = ledge.forward;
                const Vec3 leftAxis{f.z, 0.F, -f.x};
                const float advance = std::lerp(-.20F, .16F, pose_detail::eased((ledge.phase - .10F) / .16F));
                const auto vaultStep = leftAxis * (right ? -.41F : -.27F) +
                    f * (right ? advance : -.21F) + Vec3{0, right ? .03F : -.23F, 0};
                const auto pullStep = leftAxis * (right ? -.16F : .11F) +
                    f * std::lerp(-.36F, right ? .28F : -.24F, fold) +
                    Vec3{0, std::lerp(-.56F, right ? -.10F : -.23F, fold), 0};
                crossing = (hip - leg.ankleAtRest) * (1.F / legLength) + (ledge.vault ? vaultStep : pullStep);
            }
            auto ankle = leg.ankleAtRest + (slideStep * slide + wallStep * wall + airStep * air + landStep * land +
                crossing * climb)
                * (legLength / total);
            // Pull the toe up over the lip, then ease the sole back to level.
            const float toe = (-rocker * slide + (12.0F - 13.0F * traversalFall_) * air
                + (4.0F + 12.0F * step) * wall - 15.F * climb) / total;
            // Turn the wall-side sole toward the face, keeping the free boot closer to level.
            auto boot = multiply(modelTurn(toe, (skiYaw * slide + 6.0F * wallLean) / total,
                -(6.0F + 31.0F * nearWall) * wallLean / total), leg.bootAtRest);
            if (legWeight > poseWeight) {
                const float advance = poseWeight / legWeight;
                ankle = lerp(matrixTranslation(model[leg.foot]), ankle, advance);
                boot = slerp(modelRotation(skeleton, local, leg.foot), boot, advance);
            }

            const auto origin = matrixTranslation(model[leg.thigh]);
            const auto knee = matrixTranslation(model[leg.calf]);
            const auto upper = rotate(bodyTurn, knee - origin);
            const auto lower = rotate(bodyTurn, matrixTranslation(model[leg.foot]) - knee);
            const float upperLength = novacore::math::length(upper);
            const float lowerLength = novacore::math::length(lower);
            const auto slidePole = Vec3{.46F * steer + side * (.32F - .22F * lead), 0, 1};
            const auto forward = Vec3{0, 0, 1} + slidePole * (slide / total) +
                Vec3{ledge.vault ? -.65F : side * .68F, ledge.vault ? .48F : .95F, 0} * (climb / total);
            const auto bend = pose_detail::bendLeg(ankle - hip, upperLength, lowerLength, forward, side,
                (land + wall * nearWall + .3F * slide) / total, traversalStrafe_);
            const auto thighSwing = swingBetween(upper, bend.upper);
            const auto calfSwing = swingBetween(rotate(thighSwing, lower), bend.lower);
            // Solve through Rigify's intermediate twist joints without changing
            // their keys or stretching the segments.
            const auto parentOf = [&](JointIndex joint) { return modelRotation(skeleton, local, skeleton.joints[joint].parent); };
            const auto thighModel = multiply(thighSwing, modelRotation(skeleton, local, leg.thigh));
            const auto calfModel = multiply(calfSwing, multiply(thighSwing, modelRotation(skeleton, local, leg.calf)));
            const auto thighParent = parentOf(leg.thigh);
            const auto calfParent = multiply(thighSwing, parentOf(leg.calf));
            const auto footParent = multiply(calfSwing, multiply(thighSwing, parentOf(leg.foot)));
            local.joints[leg.thigh].rotation = slerp(local.joints[leg.thigh].rotation,
                multiply(conjugate(thighParent), thighModel), legWeight);
            local.joints[leg.calf].rotation = slerp(local.joints[leg.calf].rotation,
                multiply(conjugate(calfParent), calfModel), legWeight);
            local.joints[leg.foot].rotation = slerp(local.joints[leg.foot].rotation,
                multiply(conjugate(footParent), boot), legWeight);
        }
    }
    constrainedPoseReady_ = runtime_.evaluatePose(local, constrainedGlobal_);
    return constrainedPoseReady_;
}

} // namespace nemisis::player
