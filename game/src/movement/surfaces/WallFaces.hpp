#pragma once

#include "../locomotion/WallRun.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"

#include <numbers>
#include <vector>

namespace nemisis::movement::locomotion {
namespace wall {
using Box = novacore::physics::StaticCollider;
using Kind = novacore::physics::SurfaceKind;
using Vec = novacore::math::Vec3;
inline constexpr float skin = novacore::physics::CharacterSweepQuery{}.skinWidth;
// Same height, hip and width limits as dev::canRunAlongFace. The width
// here is measured on the union of adjoining faces.
inline constexpr float minSpan = 2.4F;

struct Face {
    Vec center, normal, tangent;
    float halfLength;
    float offset(Vec p) const { return dotHorizontal(p - center, tangent); }
};

// Recover the actual box plane. At a free end the capsule probe normal
// points out from the corner and would gradually steer a runner around it.
[[nodiscard]] inline Face facing(const Box& box, Vec toward) {
    const float yaw = box.yawDegrees * (std::numbers::pi_v<float> / 180.F);
    const Vec x{std::cos(yaw), 0, -std::sin(yaw)}, z{-x.z, 0, x.x};
    const bool acrossX = std::abs(dotHorizontal(toward, x)) >= std::abs(dotHorizontal(toward, z));
    const Vec axis = acrossX ? x : z;
    const Vec normal = dotHorizontal(toward, axis) < 0.F ? axis * -1.F : axis;
    const auto half = box.halfExtents;
    return {box.center + normal * (acrossX ? half.x : half.z), normal, {-normal.z, 0, normal.x},
            acrossX ? half.z : half.x};
}

[[nodiscard]] inline bool supports(const Box& box, float feetY) {
    if (!box.blocksMovement || box.velocity.lengthSquared() != 0.F) return false;
    if (box.kind == Kind::WallRun) return feetY < box.center.y + box.halfExtents.y &&
        feetY + dev::kPlayerStandingHeight > box.center.y - box.halfExtents.y;
    return (box.kind == Kind::Wall || box.kind == Kind::Cover) && box.halfExtents.y >= 1.F &&
        std::abs(feetY + .9F - box.center.y) <= box.halfExtents.y;
}

[[nodiscard]] inline bool longEnough(const Box& box, const Face& face) {
    return face.halfLength * 2.F >= minSpan || (box.kind == Kind::WallRun &&
        face.halfLength >= std::max(box.halfExtents.x, box.halfExtents.z));
}

// On a convex corner the probe returns the radial contact on a box
// vertex. Keep that measured frame while the player steers onto the next
// face. A thin panel's end cap is not a second run.
[[nodiscard]] inline bool guidedTurn(const novacore::physics::PhysicsWorld& world, const Box& box,
                                     const Face& face, Vec feet, const PlayerMovementState& start,
                                     HorizontalInput input) {
    const bool reverse = dotHorizontal(start.wallRunTangent,
        {-start.wallRunNormal.z, 0, start.wallRunNormal.x}) < 0.F;
    const auto along = reverse ? face.tangent * -1.F : face.tangent;
    const bool arriving = dotHorizontal(feet - face.center, along) > 0.F;
    const Vec entryNormal = arriving ? face.normal : along * -1.F;
    const Vec exitNormal = arriving ? along : face.normal;
    if (-input.magnitude * dotHorizontal(input.direction, entryNormal) < .35F ||
        dotHorizontal(input.direction, exitNormal) < -.1F) return false;
    const auto incoming = facing(box, entryNormal);
    const auto outgoing = facing(box, exitNormal);
    constexpr float inset = dev::kPlayerCapsuleRadius * .5F;
    if (!supports(box, feet.y)) {
        // A thin roof can become the closest *physical* contact at the
        // corner. Only use its rim above two contiguous supporting walls.
        // Never start a run on trim, or follow it across an opening.
        if (box.kind != Kind::Wall || box.halfExtents.y > .25F || !box.blocksMovement ||
            box.velocity.lengthSquared() != 0.F || box.center.y <= feet.y ||
            std::abs(face.offset(feet)) < face.halfLength - inset) return false;
        const auto vertex = incoming.center + exitNormal * incoming.halfLength;
        const auto backed = [&](Vec normal, Vec end) {
            for (const auto& below : world.staticColliders()) {
                if (!supports(below, feet.y) ||
                    below.center.y + below.halfExtents.y < box.center.y - box.halfExtents.y - skin) continue;
                const auto plane = facing(below, normal);
                if (dotHorizontal(plane.normal, normal) < .99999F || !longEnough(below, plane) ||
                    2.F * dotHorizontal(plane.center - below.center, normal) < inset) continue;
                const auto gap = vertex - plane.center;
                if (std::abs(dotHorizontal(gap, normal)) <= skin &&
                    std::abs(dotHorizontal(gap, end) - plane.halfLength) <= inset) return true;
            }
            return false;
        };
        return backed(entryNormal, exitNormal) && backed(exitNormal, entryNormal);
    }
    const bool before = longEnough(box, incoming);
    const bool after = longEnough(box, outgoing);
    if (before == after) return before;
    // Two perpendicular modules can overlap at the join. Require contact
    // along both axes, including the actual thickness of each piece.
    for (const auto& other : world.staticColliders()) {
        if (&other == &box || !supports(other, feet.y)) continue;
        const auto next = facing(other, before ? exitNormal : entryNormal);
        if (!longEnough(other, next) || dotHorizontal(next.normal, before ? exitNormal : entryNormal) < .99999F)
            continue;
        const auto& in = before ? incoming : next;
        const auto& out = before ? next : outgoing;
        const auto delta = out.center + entryNormal * out.halfLength - in.center - exitNormal * in.halfLength;
        const float dx = -dotHorizontal(delta, entryNormal);
        const float dz = dotHorizontal(delta, exitNormal);
        if (dx < -skin || dz < -skin || dx > inset || dz > inset) continue;
        if (dx <= 2.F * dotHorizontal(in.center - (before ? box : other).center, entryNormal) + skin &&
            dz <= 2.F * dotHorizontal(out.center - (before ? other : box).center, exitNormal) + skin) return true;
    }
    return false;
}

// Only inspect neighbours for short modules or when the step straddles
// an endpoint. Neither collider IDs nor the order of the boxes define a run.
[[nodiscard]] inline bool joined(const novacore::physics::PhysicsWorld& world, const Box& box,
                                const Face& face, Vec feet, float from, float to) {
    std::vector<std::pair<float, float>> spans{{-face.halfLength, face.halfLength}};
    const float end = std::copysign(face.halfLength, std::abs(from) > std::abs(to) ? from : to);
    bool bend = false;
    for (const auto& other : world.staticColliders()) {
        if (&other == &box || !supports(other, feet.y)) continue;
        // A remote parallel facade cannot contribute to this local span.
        const float reach = other.halfExtents.x + other.halfExtents.z + minSpan + dev::kPlayerCapsuleRadius;
        if (std::abs(other.center.x - feet.x) > reach || std::abs(other.center.z - feet.z) > reach) continue;
        const auto next = facing(other, face.normal);
        const float alignment = dotHorizontal(face.normal, next.normal);
        if (alignment < minWallAlignment) continue;
        const auto delta = next.center - face.center;
        const float shift = dotHorizontal(delta, face.normal);
        if (alignment > .99999F && std::abs(shift) <= dev::kPlayerCapsuleRadius * .25F) {
            const float center = face.offset(next.center);
            if (std::abs(shift) > skin) {
                const float thickness = 2.F * dotHorizontal(shift > 0.F ? next.center - other.center :
                    face.center - box.center, face.normal);
                if (std::abs(shift) > thickness + skin ||
                    std::abs(center) > face.halfLength + next.halfLength + skin) continue;
            }
            spans.emplace_back(center - next.halfLength, center + next.halfLength);
        } else if (longEnough(other, next) || next.halfLength >= std::max(other.halfExtents.x, other.halfExtents.z)) {
            // On the outside of a bend the nearest point is briefly the
            // common vertex. Allow its radial normal only for a real joint.
            const auto across = delta - face.tangent * end - next.tangent * std::copysign(next.halfLength, end);
            if (dotHorizontal(across, across) <= skin * skin) bend = true;
        }
    }
    std::sort(spans.begin(), spans.end());
    float left = spans.front().first, right = spans.front().second;
    for (const auto& [lo, hi] : spans) {
        if (lo > right + skin) {
            if (right >= 0.F) break;
            left = lo;
        }
        right = std::max(right, hi);
    }
    const bool covered = std::min(from, to) >= left - skin && std::max(from, to) <= right + skin;
    return (longEnough(box, face) || right - left >= minSpan - skin) && (covered || bend);
}
} // namespace wall

[[nodiscard]] inline bool supportedWallFace(const novacore::physics::PhysicsWorld& world,
    const dev::GreyboxCollisionResult& hit, const PlayerMovementState& start, HorizontalInput input) {
    if (hit.wallPrimitiveId.empty()) return false;
    const auto* box = world.findStaticCollider(hit.wallPrimitiveId);
    if (!box) return false;
    const auto face = wall::facing(*box, hit.wallNormal);
    if (!wall::supports(*box, hit.position.y)) return start.mode == MovementMode::WallRunning &&
        wall::guidedTurn(world, *box, face, hit.position, start, input);
    const float to = face.offset(hit.position);
    // Check both ends of a stride, so even a gap shorter than one tick
    // cannot be skipped by landing directly on the next panel.
    const float from = start.mode == MovementMode::WallRunning ? face.offset(start.position) : to;
    if (wall::longEnough(*box, face) && std::max(std::abs(from), std::abs(to)) <= face.halfLength + wall::skin)
        return true;
    return wall::joined(world, *box, face, hit.position, from, to) ||
        (start.mode == MovementMode::WallRunning && std::max(std::abs(from), std::abs(to)) > face.halfLength &&
         wall::guidedTurn(world, *box, face, hit.position, start, input));
}

// A tangent step at the outside of a joint can just miss the next plane.
// Measure at most the drift of that tangent from a capsule-radius arc.
// The corrected (shorter) chord still has to pass the normal sweep and
// face checks, including a common vertex and the original probe distance.
[[nodiscard]] inline bool followBend(const novacore::physics::PhysicsWorld& world,
    const PlayerMovementState& start, dev::GreyboxCollisionQuery& query) {
    const auto stride = horizontalVelocity(query.position - start.position);
    constexpr float radius = dev::kPlayerCapsuleRadius;
    const float drift = std::sqrt(radius * radius + stride.lengthSquared()) - radius;
    const auto near = world.probeWall({query.position, radius, query.height, query.wallProbeDistance + drift});
    const float alignment = dotHorizontal(start.wallRunNormal, near.normal);
    if (!near.hit || near.distance <= query.wallProbeDistance || alignment < minWallAlignment) return false;
    auto chord = stride - near.normal * (near.distance - query.wallProbeDistance + wall::skin);
    if (chord.lengthSquared() > stride.lengthSquared())
        chord = normalizedOrZero(chord) * std::sqrt(stride.lengthSquared());
    query.position.x = start.position.x + chord.x;
    query.position.z = start.position.z + chord.z;
    return true;
}
} // namespace nemisis::movement::locomotion
