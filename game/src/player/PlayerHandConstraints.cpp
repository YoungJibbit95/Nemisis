#include "nemisis/player/PlayerHandConstraints.hpp"
#include "ProjectHandConstraints.hpp"

#include "ozz/animation/runtime/ik_two_bone_job.h"
#include "ozz/base/maths/simd_quaternion.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace nemisis::player {
namespace {
using namespace novacore;

constexpr float kLengthEpsilon = 0.000001F;
constexpr float kFrameTolerance = 0.0001F;

float dot(math::Vec3 a, math::Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
math::Vec3 cross(math::Vec3 a, math::Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
bool unit(math::Vec3 value, math::Vec3& out) {
    const float squared = value.lengthSquared();
    if (!animation::isFinite(value) || !std::isfinite(squared) || squared <= kLengthEpsilon * kLengthEpsilon) {
        return false;
    }
    out = value * (1.0F / std::sqrt(squared));
    return true;
}
bool uniformPositive(math::Vec3 scale) {
    return animation::isFinite(scale) && scale.x > kLengthEpsilon &&
        std::abs(scale.x - scale.y) <= kFrameTolerance * scale.x &&
        std::abs(scale.x - scale.z) <= kFrameTolerance * scale.x;
}

struct UniformFrame final {
    math::Vec3 position{};
    math::Quat rotation{};
    float scale = 1.0F;
};

// Accept an affine rotation with positive uniform scale, never shear/reflection.
bool frameFromMatrix(const animation::Mat4& matrix, UniformFrame& out) {
    if (!std::ranges::all_of(matrix.values, [](float value) { return std::isfinite(value); }) ||
        std::abs(matrix.at(3, 0)) > kFrameTolerance || std::abs(matrix.at(3, 1)) > kFrameTolerance ||
        std::abs(matrix.at(3, 2)) > kFrameTolerance || std::abs(matrix.at(3, 3) - 1.0F) > kFrameTolerance) {
        return false;
    }
    const math::Vec3 x{matrix.at(0, 0), matrix.at(1, 0), matrix.at(2, 0)};
    const math::Vec3 y{matrix.at(0, 1), matrix.at(1, 1), matrix.at(2, 1)};
    const math::Vec3 z{matrix.at(0, 2), matrix.at(1, 2), matrix.at(2, 2)};
    const math::Vec3 scale{std::sqrt(x.lengthSquared()), std::sqrt(y.lengthSquared()), std::sqrt(z.lengthSquared())};
    if (!uniformPositive(scale)) {
        return false;
    }
    const auto a = x * (1.0F / scale.x);
    const auto b = y * (1.0F / scale.y);
    const auto c = z * (1.0F / scale.z);
    if (std::abs(dot(a, b)) > kFrameTolerance || std::abs(dot(a, c)) > kFrameTolerance ||
        std::abs(dot(b, c)) > kFrameTolerance || dot(cross(a, b), c) < 1.0F - kFrameTolerance) {
        return false;
    }
    math::Quat q;
    const float trace = a.x + b.y + c.z;
    if (trace > 0.0F) {
        const float s = std::sqrt(trace + 1.0F) * 2.0F;
        q = {(b.z - c.y) / s, (c.x - a.z) / s, (a.y - b.x) / s, s * 0.25F};
    } else if (a.x > b.y && a.x > c.z) {
        const float s = std::sqrt(1.0F + a.x - b.y - c.z) * 2.0F;
        q = {s * 0.25F, (b.x + a.y) / s, (c.x + a.z) / s, (b.z - c.y) / s};
    } else if (b.y > c.z) {
        const float s = std::sqrt(1.0F + b.y - a.x - c.z) * 2.0F;
        q = {(b.x + a.y) / s, s * 0.25F, (c.y + b.z) / s, (c.x - a.z) / s};
    } else {
        const float s = std::sqrt(1.0F + c.z - a.x - b.y) * 2.0F;
        q = {(c.x + a.z) / s, (c.y + b.z) / s, s * 0.25F, (a.y - b.x) / s};
    }
    if (!animation::isFinite(q) || animation::quaternionLengthSquared(q) <= kLengthEpsilon) {
        return false;
    }
    out = {animation::matrixTranslation(matrix), animation::normalize(q), scale.x};
    return true;
}

bool validArm(const HandIKArm& arm, const animation::Skeleton& skeleton) {
    const auto count = skeleton.joints.size();
    return arm.shoulder < count && arm.elbow < count && arm.wrist < count &&
        arm.shoulder != arm.elbow && arm.elbow != arm.wrist && arm.shoulder != arm.wrist &&
        arm.socketIndex < skeleton.sockets.size() && skeleton.sockets[arm.socketIndex].joint == arm.wrist &&
        skeleton.joints[arm.elbow].parent == static_cast<std::int32_t>(arm.shoulder) &&
        skeleton.joints[arm.wrist].parent == static_cast<std::int32_t>(arm.elbow);
}

bool independentArms(const PlayerHandConstraintRig& rig, const animation::Skeleton& skeleton) {
    for (std::size_t side = 0; side < rig.arms.size(); ++side) {
        const auto& other = rig.arms[1U - side];
        int joint = static_cast<int>(rig.arms[side].shoulder);
        while (joint >= 0) {
            const auto index = static_cast<animation::JointIndex>(joint);
            if (index == other.shoulder || index == other.elbow || index == other.wrist) {
                return false;
            }
            joint = skeleton.joints[index].parent;
        }
    }
    return true;
}

ozz::math::Float4x4 toOzz(const animation::Mat4& matrix) {
    ozz::math::Float4x4 result;
    for (std::size_t column = 0; column < 4; ++column) {
        result.cols[column] = ozz::math::simd_float4::Load(
            matrix.at(0, column), matrix.at(1, column), matrix.at(2, column), matrix.at(3, column));
    }
    return result;
}
math::Quat fromOzz(const ozz::math::SimdQuaternion& value) {
    float elements[4];
    ozz::math::StorePtrU(value.xyzw, elements);
    return {elements[0], elements[1], elements[2], elements[3]};
}

// Both cooks point the phalanges down local Y. The authored palms have
// different roll and rest curl. Remove swing toward the palm while retaining
// the bind roll of each individual segment, including the thumb.
void calibrateFingers(const animation::Skeleton& skeleton, PlayerHandConstraintRig& rig, bool project) {
    constexpr std::array names{"index", "middle", "ring", "little", "thumb"};
    constexpr std::array fan{.22F, .065F, -.065F, -.24F, .86F};
    for (std::size_t side = 0; side < rig.arms.size(); ++side) {
        auto& arm = rig.arms[side];
        const float mirror = side == 1 ? 1.F : -1.F;
        for (std::size_t finger = 0; finger < names.size(); ++finger) {
            const std::string prefix = project ? (finger == 4 ? "DEF-thumb" :
                std::string("DEF-f_") + (finger == 3 ? "pinky" : names[finger])) : names[finger];
            math::Quat parentInHand{};
            for (int link = 0; link < 3; ++link) {
                const auto joint = animation::findJoint(skeleton,
                    prefix + ".0" + std::to_string(link + 1) + (side == 1 ? ".L" : ".R"));
                if (!joint) break;
                const auto& bone = skeleton.joints[*joint];
                if (link == 0) {
                    auto ancestor = bone.parent;
                    while (ancestor >= 0 && static_cast<animation::JointIndex>(ancestor) != arm.wrist) {
                        const auto& parent = skeleton.joints[ancestor];
                        parentInHand = animation::multiply(parent.bindLocal.rotation, parentInHand);
                        ancestor = parent.parent;
                    }
                    if (ancestor < 0) break;
                } else if (bone.parent != static_cast<int>(arm.openHand[finger * 3 + link - 1].joint)) {
                    break;
                }
                const auto rest = animation::multiply(parentInHand, bone.bindLocal.rotation);
                const auto y = animation::rotate(rest, {0, 1, 0});
                const float spread = fan[finger] * (finger == 4 && link > 0 ? .7F : 1.F);
                math::Vec3 direction;
                const float curl = finger == 4 ? -.05F : .055F * static_cast<float>(link + 1);
                const auto axis = project ? math::Vec3{mirror * curl, 1.F, spread} :
                    math::Vec3{-spread, 1.F, mirror * curl};
                if (!unit(axis, direction) || dot(y, direction) < -.999F) break;
                const auto v = cross(y, direction);
                const auto swing = animation::normalize({v.x, v.y, v.z, 1.F + dot(y, direction)});
                // Swing is expressed in the hand frame, so convert it to the
                // immediate parent's frame before storing the local rotation.
                const auto extended = animation::multiply(swing, rest);
                arm.openHand[finger * 3 + link] = {
                    *joint, animation::multiply(animation::conjugate(parentInHand), extended)};
                parentInHand = extended;
            }
        }
    }
}

float smooth(float t) {
    t = std::clamp(t, 0.F, 1.F);
    return t * t * (3.F - 2.F * t);
}

// Slide and platform start with a short smoothstep. Share the rotation of
// the palm across that interval rather than concentrating it at mid-reach.
float supportTurn(float weight) {
    const float phase = .5F - std::sin(std::asin(std::clamp(1.F - 2.F * weight, -1.F, 1.F)) / 3.F);
    return std::lerp(weight, phase, .75F);
}

constexpr float kWallSideLimit = .65F;

// Keep the full plant during normal banking. Camera turns take the glove
// back to the grip before the wall leaves the arm's side of the rig.
float wallTurnWeight(float sideFacing, float clearance, float glove, float reach) {
    // Chord length varies nearly linearly with angle, unlike the cosine.
    constexpr float bankChord = .21F; // 12 degrees
    const float limitChord = std::sqrt(2.F * (1.F - kWallSideLimit));
    const float chord = std::sqrt(std::max(0.F, 2.F - 2.F * sideFacing));
    const float turn = smooth((limitChord - chord) / (limitChord - bankChord));
    // The near shoulder can cross the panel first on a pitched, banked turn.
    // Ease out over the last 18% of reach before only the glove pad fits.
    const float room = smooth((clearance - glove) / (.18F * reach));
    return turn * room;
}

struct WallReach {
    WallBracePose pose;
    float viewWeight;
};

std::optional<WallReach> evaluateWallReach(
    const SupportWall& wall, const UniformFrame& world, math::Vec3 shoulderWorld,
    float reach, bool project, std::size_t side) {
    const auto n = wall.normal;
    const bool xFace = std::abs(n.x) == 1.F && n.y == 0.F && n.z == 0.F;
    const bool zFace = std::abs(n.z) == 1.F && n.y == 0.F && n.x == 0.F;
    const float mirror = side == 1 ? 1.F : -1.F;
    const auto toModel = animation::conjugate(world.rotation);
    const auto away = animation::rotate(toModel, n);
    const float sideFacing = -away.x * mirror;
    if ((!xFace && !zFace) || sideFacing <= kWallSideLimit || !animation::isFinite(wall.center) ||
        !animation::isFinite(wall.halfExtents)) return std::nullopt;
    const auto up = math::Vec3{0, 1, 0};
    const auto tangent = cross(up, n) * mirror;
    const auto depth = xFace ? wall.halfExtents.x : wall.halfExtents.z;
    const auto clearance = (dot(shoulderWorld - wall.center, n) - depth) / world.scale;
    if (!(depth > 0.F && clearance > 0.F && reach > kLengthEpsilon)) return std::nullopt;
    const auto forward = animation::rotate(toModel, tangent);
    // Wrist to the furthest weighted glove vertex along the palm normal.
    // A1's hands have different geometry. Iris has a mirrored pair.
    const float glove = project ? .038F : (side == 1 ? .041F : .047F);
    // Draw the wrist back along the wall to preserve flexion. An open palm
    // near the lip follows it down so the weighted fingers stay on the face.
    const auto top = (wall.center.y + wall.halfExtents.y - shoulderWorld.y) / world.scale;
    const float lift = project ? std::clamp(top - .22F, -.34F, -.045F) : .062F;
    const auto across = away * (glove - clearance) + animation::rotate(toModel, up) * lift;
    const float spare = .88F * .88F * reach * reach - across.lengthSquared();
    const float along = std::sqrt(std::max(.14F * .14F, spare));
    const auto offset = forward * std::min((project ? .78F : .70F) * reach, along) + across;
    const auto pad = shoulderWorld + animation::rotate(world.rotation, offset) * world.scale - wall.center;
    const float span = xFace ? wall.halfExtents.z : wall.halfExtents.x;
    const float lateral = (span - std::abs(dot(pad, tangent))) / world.scale;
    const float vertical = (wall.halfExtents.y - std::abs(pad.y)) / world.scale;
    const float verticalFade = project ? smooth((vertical - .18F) / .035F) : smooth((vertical - .195F) / .08F);
    const float weight = wall.weight * std::min(verticalFade, smooth((lateral - .195F) / .08F)) *
        smooth((.97F - std::sqrt(offset.lengthSquared()) / reach) / .08F);
    const float rake = project ? (side == 1 ? 1.12F : 1.40F) : .76F / .65F;
    // Near the top edge the support wrist drops well below the shoulder.
    // Follow the rim with the fingers instead of folding the wrist upward.
    const float rise = project && side == 1 ? 1.F - .85F * smooth((-lift - .12F) / .22F) : 1.F;
    const auto fingers = animation::rotate(toModel, tangent * rake + up * rise);
    // The trigger elbow hangs down. Tuck the support elbow toward the ribs.
    const float tuck = project ? (side == 1 ? .78F : .10F) : .42F;
    const auto bend = away * tuck + animation::rotate(toModel, up) * -1.F -
        forward * (project && side == 1 ? .75F : 0.F);
    return WallReach{{side, offset, fingers, away * -1.F, bend, weight},
                     wallTurnWeight(sideFacing, clearance, glove, reach)};
}

} // namespace

bool detail::traversalGrip(const HandIKArm& arm, std::size_t side, const animation::Skeleton& skeleton,
                           const animation::GlobalPose& base, const PlayerHandTargets& targets,
                           math::Vec3& position, math::Quat& rotation, math::Vec3& pole, animation::LocalPose& local,
                           PlayerHandConstraintResult& result) {
    const bool ledge = side == 1 && targets.ledge.weight > 0.F;
    const bool throwing = targets.platformThrowAlpha > 0.F;
    const bool tryWall = !throwing && targets.supportWall && targets.supportWall->weight > 0.F;
    const bool canWithdraw = targets.withdrawal && targets.withdrawal->side == side &&
        !throwing && targets.slideAlpha <= 0.F && targets.allowWallWithdrawal;
    if (!ledge && !tryWall && !canWithdraw && (side == 0 || (!throwing && !(targets.slideAlpha > 0.F)))) return false;
    UniformFrame world;
    if (!frameFromMatrix(targets.armsWorld, world)) return false;
    const auto shoulder = animation::matrixTranslation(base.joints[arm.shoulder]);
    const auto elbow = animation::matrixTranslation(base.joints[arm.elbow]);
    const auto wrist = animation::matrixTranslation(base.joints[arm.wrist]);
    const auto reach = std::sqrt((elbow - shoulder).lengthSquared()) + std::sqrt((wrist - elbow).lengthSquared());
    const bool project = skeleton.joints[arm.wrist].name.starts_with("DEF-");
    const float mirror = side == 1 ? 1.F : -1.F;
    math::Vec3 offset, fingers, palm, bend;
    float weight, extension = 1.F;
    const auto wall = tryWall
        ? evaluateWallReach(*targets.supportWall, world, animation::transformPoint(targets.armsWorld, shoulder),
                            reach, project, side)
        : std::nullopt;
    // Feet can turn onto the next face or stay on an edge past the hand's
    // reach. Finish the previous brace in shoulder space when that happens.
    // View fading is applied afterward so head turns don't restart the timer.
    const bool bracing = wall && (!canWithdraw || wall->pose.weight >= targets.withdrawal->weight);
    const bool withdrawing = !bracing && canWithdraw;
    if (ledge) {
        weight = supportTurn(targets.ledge.weight);
        offset = targets.ledge.wrist - shoulder;
        fingers = targets.ledge.fingers;
        palm = targets.ledge.palm;
        bend = {.85F, -.2F, -.7F};
        // After push-off the trailing hand comes with the body instead
        // of trying to hold an edge that is already beyond its reach.
        const float distance = std::sqrt(offset.lengthSquared());
        if (distance > reach * .96F) offset = offset * (.96F * reach / distance);
    } else if (bracing || withdrawing) {
        const auto& pose = bracing ? wall->pose : *targets.withdrawal;
        offset = pose.offset;
        fingers = pose.fingers;
        palm = pose.palm;
        bend = pose.bend;
        if (project && side == 1 && !unit(bend, bend)) return false;
        weight = pose.weight * (bracing ? wall->viewWeight : 1.F);
    } else if (side == 1 && throwing) {
        // Draw in at the ribs, snap down and forward, then let the fingers
        // trail the wrist as the hand returns to the support socket.
        const float phase = targets.platformThrowPhase;
        const float cast = project ? smooth((phase - .08F) / .40F) : smooth((phase - .16F) / .32F);
        const float recover = smooth((phase - .52F) / .42F);
        weight = targets.platformThrowAlpha;
        if (project) weight = std::min(weight, supportTurn(std::clamp(phase / .48F, 0.F, 1.F)));
        offset = math::Vec3{.015F + .13F * cast, -.015F - .25F * cast + .16F * recover,
                            .55F + .35F * cast - .26F * recover} * reach;
        if (project) offset = offset + math::Vec3{0.F, .16F, -.16F} * ((1.F - cast) * (1.F - recover) * reach);
        fingers = {.12F + .38F * cast, .42F - .92F * cast + .33F * recover, 1.F};
        palm = {-.45F + .42F * cast, -1.F, 0};
        bend = {.48F, -1.F, -.18F};
        // The Project weight already times the four-tick opening gesture.
        extension = (project ? 1.F : .48F + .52F * smooth((phase - .23F) / .21F)) - .22F * recover;
    } else if (side == 1 && targets.slideAlpha > 0.F) {
        weight = targets.slideAlpha;
        if (project) weight = supportTurn(weight);
        // Model +X points left. Sweep out on a left carve, tuck in on
        // the right and shorten the forward reach as the wrist drops.
        const float bank = targets.slideBank;
        const float load = targets.slideLoad;
        offset = math::Vec3{.155F - .115F * bank, -.32F - .225F * load, .84F - .15F * load} * reach;
        fingers = {.54F - .19F * bank, -.06F - .13F * load, 1.F};
        palm = {-.12F, -1.F, 0};
        bend = {.78F - .23F * bank, -1.F, -.16F};
        extension = .91F;
    } else {
        return false;
    }
    if (!std::isfinite(weight) || weight <= 0.F || !unit(fingers, fingers) ||
        !unit(palm - fingers * dot(palm, fingers), palm)) return false;
    weight = std::min(weight, 1.F);
    const auto x = project ? palm * mirror : cross(fingers, palm) * mirror;
    const auto z = cross(x, fingers);
    animation::Mat4 basis;
    basis.values = {x.x, fingers.x, z.x, 0, x.y, fingers.y, z.y, 0, x.z, fingers.z, z.z, 0, 0, 0, 0, 1};
    UniformFrame hand;
    math::Vec3 blendedPole;
    auto swivel = animation::lerp(pole, bend, weight);
    if (project && side == 1 && (bracing || withdrawing)) {
        // The tucked wall pole and the rifle pole can be over 120 degrees
        // apart. Arc outside the ribs (+X) as the palm crosses the shoulder.
        // Preserve both endpoints and the exact timing of the hand contact.
        swivel = swivel + math::Vec3{1.5F, -.75F, 0} * (weight * (1.F - weight));
    }
    if (!frameFromMatrix(basis, hand) || !unit(swivel, blendedPole)) return false;
    if (bracing) result.brace = WallBracePose{side, offset, fingers, palm, bend, weight};
    const auto& socket = skeleton.sockets[arm.socketIndex].local;
    const auto target = shoulder + offset + animation::rotate(hand.rotation, socket.translation);
    const auto orientation = animation::multiply(world.rotation, animation::multiply(hand.rotation, socket.rotation));
    if (ledge) {
        // Pass in front of the chest before catching the fore-end. The
        // observer's binary ADS flag can change in a single pose while
        // the airborne hand is still returning from a lost contact.
        const auto across = shoulder + math::Vec3{-.30F, .055F, .44F} * reach;
        position = animation::lerp(position, animation::transformPoint(targets.armsWorld, across),
                                   smooth(weight / .48F));
    }
    position = animation::lerp(position, animation::transformPoint(targets.armsWorld, target), weight);
    if (project && !bracing && !withdrawing) {
        // The carried and face-down palms are nearly opposite. Pass through
        // a thumb-up pose so the shortest arc cannot flip as the chest turns.
        // In the left hand's joint frame +X is the palm and +Y the
        // fingers. Point them inward (-X) and forward (+Z) at mid reach.
        constexpr math::Quat thumbUp{0.F, .70710678F, .70710678F, 0.F};
        const auto midway = animation::multiply(world.rotation, animation::multiply(thumbUp, socket.rotation));
        rotation = animation::slerp(animation::slerp(rotation, midway, weight),
                                    animation::slerp(midway, orientation, weight), weight);
    } else {
        rotation = animation::slerp(rotation, orientation, weight);
    }
    pole = blendedPole;
    for (const auto& digit : arm.openHand) {
        if (digit.joint >= local.joints.size()) continue;
        auto& q = local.joints[digit.joint].rotation;
        q = animation::slerp(q, digit.extended, weight * extension);
    }
    return true;
}

bool buildPlayerHandConstraintRig(const animation::Skeleton& skeleton, PlayerHandConstraintRig& outRig) {
    outRig = {};
    if (!animation::validateSkeleton(skeleton).valid()) {
        return false;
    }
    if (animation::findJoint(skeleton, "DEF-upper_arm.R")) {
        if (!detail::buildProjectHandConstraintRig(skeleton, outRig)) return false;
        calibrateFingers(skeleton, outRig, true);
        return true;
    }
    PlayerHandConstraintRig candidate;
    constexpr std::array names{
        std::array<std::string_view, 4>{"upper_arm.R", "lower_arm.R", "hand.R", "socket_hand_r"},
        std::array<std::string_view, 4>{"upper_arm.L", "lower_arm.L", "hand.L", "socket_hand_l"}};
    for (std::size_t side = 0; side < names.size(); ++side) {
        auto& arm = candidate.arms[side];
        for (std::size_t part = 0; part < 3U; ++part) {
            if (std::ranges::count_if(skeleton.joints, [&](const auto& joint) {
                    return joint.name == names[side][part];
                }) != 1) {
                return false;
            }
        }
        if (std::ranges::count_if(skeleton.sockets, [&](const auto& socket) {
                return socket.name == names[side][3];
            }) != 1) {
            return false;
        }
        const auto shoulder = animation::findJoint(skeleton, names[side][0]);
        const auto elbow = animation::findJoint(skeleton, names[side][1]);
        const auto wrist = animation::findJoint(skeleton, names[side][2]);
        const auto socket = animation::findSocket(skeleton, names[side][3]);
        if (!shoulder || !elbow || !wrist || !socket) {
            return false;
        }
        arm.shoulder = *shoulder;
        arm.elbow = *elbow;
        arm.wrist = *wrist;
        arm.socketIndex = *socket;
        if (!validArm(arm, skeleton)) {
            return false;
        }
    }
    if (!independentArms(candidate, skeleton)) {
        return false;
    }
    animation::GlobalPose bind;
    if (!animation::evaluateGlobalPose(skeleton, animation::makeBindPose(skeleton), bind)) {
        return false;
    }
    for (auto& arm : candidate.arms) {
        UniformFrame shoulder, elbow, wrist, parent;
        const auto parentIndex = skeleton.joints[arm.shoulder].parent;
        if (!frameFromMatrix(bind.joints[arm.shoulder], shoulder) || !frameFromMatrix(bind.joints[arm.elbow], elbow) ||
            !frameFromMatrix(bind.joints[arm.wrist], wrist) ||
            (parentIndex >= 0 && !frameFromMatrix(bind.joints[static_cast<std::size_t>(parentIndex)], parent))) {
            return false;
        }
        const auto upper = elbow.position - shoulder.position;
        const auto lower = wrist.position - elbow.position;
        math::Vec3 direction, plane, pole;
        if (!unit(wrist.position - shoulder.position, direction) || !unit(cross(upper, lower) * -1.0F, plane) ||
            !unit(upper - direction * dot(upper, direction), pole)) {
            return false;
        }
        arm.poleParent = animation::rotate(animation::conjugate(parent.rotation), pole);
        arm.bendAxisMid = animation::rotate(animation::conjugate(elbow.rotation), plane);
    }
    calibrateFingers(skeleton, candidate, false);
    candidate.valid = true;
    outRig = candidate;
    return true;
}

PlayerHandConstraintResult applyPlayerHandConstraints(
    const PlayerHandConstraintRig& rig, const animation::Skeleton& skeleton,
    const animation::LocalPose& baseLocal, const animation::GlobalPose& baseGlobal,
    const PlayerHandTargets& targets, animation::LocalPose& outLocal, animation::GlobalPose& outGlobal,
    const animation::GlobalPoseEvaluator* evaluator) {
    if (animation::findJoint(skeleton, "DEF-upper_arm.R")) {
        return detail::applyProjectHandConstraints(rig, skeleton, baseLocal, baseGlobal, targets, outLocal, outGlobal,
                                                   evaluator);
    }
    // The normal caller uses distinct reusable outputs. Preserve transactional
    // behavior for an explicitly in-place call as well.
    animation::LocalPose aliasLocal;
    animation::GlobalPose aliasGlobal;
    const auto* local = &baseLocal;
    const auto* global = &baseGlobal;
    if (&baseLocal == &outLocal) { aliasLocal = baseLocal; local = &aliasLocal; }
    if (&baseGlobal == &outGlobal) { aliasGlobal = baseGlobal; global = &aliasGlobal; }
    outLocal = *local;
    outGlobal = *global;
    const auto invalid = [&]() {
        outLocal = *local;
        outGlobal = *global;
        PlayerHandConstraintResult result;
        result.status = HandConstraintStatus::Invalid;
        return result;
    };
    if (!rig.valid || !detail::validateHandSkeleton(skeleton, evaluator) || !animation::validatePose(skeleton, *local).valid() ||
        global->joints.size() != skeleton.joints.size() || !validArm(rig.arms[0], skeleton) ||
        !validArm(rig.arms[1], skeleton) || !independentArms(rig, skeleton)) {
        return invalid();
    }
    for (std::size_t joint = 0; joint < local->joints.size(); ++joint) {
        UniformFrame checked;
        if (!uniformPositive(local->joints[joint].scale) || !frameFromMatrix(global->joints[joint], checked)) {
            return invalid();
        }
    }
    UniformFrame armsWorld;
    if (!frameFromMatrix(targets.armsWorld, armsWorld)) {
        return invalid();
    }
    PlayerHandConstraintResult result;
    result.status = HandConstraintStatus::Applied;
    std::array grips{targets.rightGripWorld, targets.leftGripWorld};
    for (std::size_t side = 0; side < rig.arms.size(); ++side) {
        const auto& arm = rig.arms[side];
        const auto& socket = skeleton.sockets[arm.socketIndex];
        UniformFrame grip, shoulder, elbow, wrist, parent;
        const auto parentIndex = skeleton.joints[arm.shoulder].parent;
        math::Vec3 pole, referenceAxis;
        if (!animation::isFinite(socket.local) || !uniformPositive(socket.local.scale) ||
            animation::quaternionLengthSquared(socket.local.rotation) <= kLengthEpsilon ||
            !frameFromMatrix(grips[side], grip) || !frameFromMatrix(global->joints[arm.shoulder], shoulder) ||
            !frameFromMatrix(global->joints[arm.elbow], elbow) || !frameFromMatrix(global->joints[arm.wrist], wrist) ||
            (parentIndex >= 0 && !frameFromMatrix(global->joints[static_cast<std::size_t>(parentIndex)], parent)) ||
            !unit(arm.poleParent, pole) || !unit(arm.bendAxisMid, referenceAxis)) {
            return invalid();
        }
        pole = animation::rotate(parent.rotation, pole);
        if (targets.elbowPolesModel && !unit((*targets.elbowPolesModel)[side], pole)) {
            return invalid();
        }
        const bool released = detail::traversalGrip(arm, side, skeleton, *global, targets,
            grip.position, grip.rotation, pole, outLocal, result);
        if (released) grips[side] = animation::matrixFromTransform({grip.position, grip.rotation});
        const auto desiredHand = animation::multiply(animation::multiply(animation::conjugate(armsWorld.rotation),
            grip.rotation), animation::conjugate(animation::normalize(socket.local.rotation)));
        const auto gripModel = animation::rotate(animation::conjugate(armsWorld.rotation), grip.position - armsWorld.position) *
            (1.0F / armsWorld.scale);
        const auto wristGoal = gripModel - animation::rotate(desiredHand, socket.local.translation * wrist.scale);
        const auto upper = elbow.position - shoulder.position;
        const auto lower = wrist.position - elbow.position;
        math::Vec3 upperDirection, lowerDirection;
        if (!animation::isFinite(wristGoal) || !unit(upper, upperDirection) || !unit(lower, lowerDirection)) {
            return invalid();
        }
        math::Vec3 axis;
        const auto bend = cross(upperDirection, lowerDirection) * -1.0F;
        if (bend.lengthSquared() > 0.00000001F && unit(bend, axis)) {
            axis = animation::rotate(animation::conjugate(elbow.rotation), axis);
            if (dot(axis, referenceAxis) < 0.0F) { axis = axis * -1.0F; }
        } else {
            axis = referenceAxis;
        }
        auto solverGoal = wristGoal;
        math::Vec3 targetDirection;
        if (!unit(wristGoal - shoulder.position, targetDirection)) {
            // A coincident target cannot define a rotation axis. Keep the
            // authored shoulder-to-wrist direction for the closest folded pose.
            if (!unit(wrist.position - shoulder.position, targetDirection)) { targetDirection = upperDirection; }
            solverGoal = shoulder.position + targetDirection * (kLengthEpsilon * 2.0F);
        }
        if (cross(targetDirection, pole).lengthSquared() <= kLengthEpsilon) {
            // At the pole singularity, use the other authored bend-plane axis.
            // This remains deterministic and never feeds a zero plane to ozz.
            pole = animation::rotate(elbow.rotation, referenceAxis);
            if (cross(targetDirection, pole).lengthSquared() <= kLengthEpsilon) { return invalid(); }
        }
        const auto m0 = toOzz(global->joints[arm.shoulder]);
        const auto m1 = toOzz(global->joints[arm.elbow]);
        const auto m2 = toOzz(global->joints[arm.wrist]);
        ozz::math::SimdQuaternion q0, q1;
        ozz::animation::IKTwoBoneJob job;
        job.start_joint = &m0;
        job.mid_joint = &m1;
        job.end_joint = &m2;
        job.target = ozz::math::simd_float4::Load(solverGoal.x, solverGoal.y, solverGoal.z, 0);
        job.mid_axis = ozz::math::simd_float4::Load(axis.x, axis.y, axis.z, 0);
        job.pole_vector = ozz::math::simd_float4::Load(pole.x, pole.y, pole.z, 0);
        job.start_joint_correction = &q0;
        job.mid_joint_correction = &q1;
        job.reached = &result.reached[side];
        if (!job.Run()) { return invalid(); }
        const auto first = fromOzz(q0);
        const auto second = fromOzz(q1);
        if (!animation::isFinite(first) || !animation::isFinite(second) ||
            animation::quaternionLengthSquared(first) <= kLengthEpsilon ||
            animation::quaternionLengthSquared(second) <= kLengthEpsilon) {
            return invalid();
        }
        outLocal.joints[arm.shoulder].rotation = animation::multiply(local->joints[arm.shoulder].rotation, first);
        outLocal.joints[arm.elbow].rotation = animation::multiply(local->joints[arm.elbow].rotation, second);
        const auto correctedParent = animation::multiply(animation::multiply(parent.rotation,
            outLocal.joints[arm.shoulder].rotation), outLocal.joints[arm.elbow].rotation);
        auto wristLocal = animation::multiply(animation::conjugate(correctedParent), desiredHand);
        if (targets.elbowPolesModel || released) {
            // Roll the forearm about its own length. The hand keeps the final
            // contact frame while the glove cuff shares the axial rotation.
            math::Vec3 foreAxis;
            if (!unit(outLocal.joints[arm.wrist].translation, foreAxis)) return invalid();
            const auto delta = animation::multiply(wristLocal,
                animation::conjugate(skeleton.joints[arm.wrist].bindLocal.rotation));
            const float along = dot({delta.x, delta.y, delta.z}, foreAxis);
            const math::Quat twist{along*foreAxis.x, along*foreAxis.y, along*foreAxis.z, delta.w};
            if (animation::quaternionLengthSquared(twist) > kLengthEpsilon) {
                // The two-bone solution defines the elbow's swing plane. Its
                // distal roll follows the mounted palm, leaving a small amount
                // at the wrist. A fraction of the shortest arc jumps when the
                // left palm passes a half turn during the cell exchange. A
                // periodic residual agrees on either side of that crossing
                // and gives a direct pose seek the same result as playback.
                const auto unitTwist = animation::normalize(twist);
                const float sineHalf = dot({unitTwist.x, unitTwist.y, unitTwist.z}, foreAxis);
                constexpr float maxWristRollRadians = .25F;
                const float halfResidual = maxWristRollRadians * sineHalf * unitTwist.w;
                const float sineResidual = std::sin(halfResidual);
                const math::Quat wristRoll{foreAxis.x * sineResidual, foreAxis.y * sineResidual,
                                           foreAxis.z * sineResidual, std::cos(halfResidual)};
                const auto foreRoll = animation::multiply(unitTwist, animation::conjugate(wristRoll));
                auto& elbowRotation = outLocal.joints[arm.elbow].rotation;
                elbowRotation = animation::multiply(elbowRotation, foreRoll);
                wristLocal = animation::multiply(animation::conjugate(foreRoll), wristLocal);
            }
        }
        outLocal.joints[arm.wrist].rotation = wristLocal;
    }
    if (!detail::evaluateHandPose(skeleton, evaluator, outLocal, outGlobal)) {
        return invalid();
    }
    for (std::size_t side = 0; side < rig.arms.size(); ++side) {
        animation::Mat4 socket;
        if (!animation::evaluateSocket(skeleton, outGlobal, rig.arms[side].socketIndex, socket)) { return invalid(); }
        const auto actual = animation::transformPoint(targets.armsWorld, animation::matrixTranslation(socket));
        result.residualMeters[side] = std::sqrt((actual - animation::matrixTranslation(grips[side])).lengthSquared());
        if (!std::isfinite(result.residualMeters[side])) { return invalid(); }
        result.reached[side] = result.reached[side] && result.residualMeters[side] < 0.001F;
        if (!result.reached[side]) { result.status = HandConstraintStatus::Unreachable; }
    }
    return result;
}

} // namespace nemisis::player
