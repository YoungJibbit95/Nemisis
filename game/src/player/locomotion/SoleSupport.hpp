#pragma once

#include "../PlayerPoseMath.hpp"
#include "novacore/physics/CharacterController.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>

namespace nemisis::player::pose_detail {

struct Footprint {
    Vec3 center;
    Vec3 right;
    Vec3 forward;
    float swing;
    Vec3 lead{};
};

struct Tread {
    Vec3 point;
    Vec3 normal;
};

// One local broad phase for both feet. Work in the collider's horizontal
// axes. A riser is a discontinuity, never a slope between two ray hits.
[[nodiscard]] inline std::array<std::optional<Tread>, 2> supportUnderBoots(
    const novacore::physics::PhysicsWorld& world, Vec3 root, const std::array<Footprint, 2>& soles) {
    using namespace novacore::physics;
    constexpr float step = .425F;
    // At a stop the motor can overhang the last tread by its full radius.
    // Include a forward stride and the animated toe in the search as well.
    constexpr float search = step + .28F + .16F;
    struct Candidate {
        std::optional<Tread> surface;
        std::optional<Tread> lip;
        Vec3 separation{};
        float obstruction = -1.e9F;
        float distance = search;
        float rise = -1.e9F;
        float blend = 0.F;
    };
    std::array result{Candidate{}, Candidate{}};
    if (world.implicitBoundaryCollision() && std::abs(root.y) <= step) {
        for (std::size_t i = 0; i < soles.size(); ++i)
            result[i].surface = Tread{{soles[i].center.x, 0, soles[i].center.z}, {0, 1, 0}};
    }
    for (const auto& block : world.staticColliders()) {
        const auto half = block.halfExtents;
        const auto delta = root - block.center;
        if (!block.blocksMovement || block.kind == SurfaceKind::Trigger ||
            std::abs(delta.y) > half.y + step ||
            std::abs(delta.x) > half.x + half.z + 1.F || std::abs(delta.z) > half.x + half.z + 1.F) continue;
        const float radians = block.yawDegrees * (std::numbers::pi_v<float> / 180.F);
        const Vec3 x{std::cos(radians), 0, -std::sin(radians)};
        const Vec3 z{-x.z, 0, x.x};
        Vec3 gradient{};
        if (!(half.x > 0.F && half.z > 0.F)) continue;
        switch (block.rampDirection) {
        case RampDirection::PositiveX: gradient = x * (half.y / half.x); break;
        case RampDirection::NegativeX: gradient = x * (-half.y / half.x); break;
        case RampDirection::PositiveZ: gradient = z * (half.y / half.z); break;
        case RampDirection::NegativeZ: gradient = z * (-half.y / half.z); break;
        case RampDirection::None: break;
        }
        const Vec3 normal = unit(Vec3{0,1,0} - gradient);
        if (normal.y < .68F) continue;
        const float base = block.center.y + (block.rampDirection == RampDirection::None ? half.y : 0.F);
        for (std::size_t i = 0; i < soles.size(); ++i) {
            const auto& boot = soles[i];
            auto& out = result[i];
            // Look ahead to the landing tread near heel strike. Only use
            // that prediction to select the plane, never to move a planted
            // foot along an uninterrupted surface.
            const Vec3 local = boot.center + boot.lead - block.center;
            const float u = dot(local, x), v = dot(local, z);
            const float dx = std::abs(u) - half.x, dz = std::abs(v) - half.z;
            const float distance = std::max(dx, dz);
            if (distance > search) continue;
            // Project the outsole, including the skinned toe cap, onto
            // this tread. Leave enough room for the foot's animated scale.
            const auto margin = [&](Vec3 axis) {
                return .157F * std::abs(dot(boot.forward, axis)) + .060F * std::abs(dot(boot.right, axis));
            };
            const float mx = margin(x), mz = margin(z);
            const float limitX = std::max(0.F, half.x - mx), limitZ = std::max(0.F, half.z - mz);
            const float pu = u - dot(boot.lead, x), pv = v - dot(boot.lead, z);
            auto point = boot.center + x * (std::clamp(pu, -limitX, limitX) - pu) +
                                      z * (std::clamp(pv, -limitZ, limitZ) - pv);
            point.y = base + dot(gradient, point - block.center);
            if (std::abs(point.y - root.y) > step) continue;
            if (distance <= 0.F) {
                if (block.rampDirection == RampDirection::None && boot.swing > 0.F) {
                    point.x = std::lerp(point.x, boot.center.x, boot.swing);
                    point.z = std::lerp(point.z, boot.center.z, boot.swing);
                }
                if (!out.surface || point.y >= out.surface->point.y) out.surface = Tread{point, normal};
            } else {
                // A capsule can still be over a ledge when the projected
                // ankle is beyond it. Only use the nearby lip over a void.
                if (distance < out.distance && std::abs(root.y - point.y) < .045F &&
                    std::abs(dot(delta, x)) <= half.x + step && std::abs(dot(delta, z)) <= half.z + step) {
                    out.lip = Tread{point, normal};
                    out.distance = distance;
                }
                const float overlapX = half.x + mx - std::abs(pu), overlapZ = half.z + mz - std::abs(pv);
                const float overlap = std::min(overlapX, overlapZ);
                if (overlap > 0.F && point.y > out.obstruction) {
                    out.obstruction = point.y;
                    out.separation = overlapX < overlapZ ? x * (std::copysign(half.x + mx, u) - pu)
                                                         : z * (std::copysign(half.z + mz, v) - pv);
                }
                // In flight the toe must rise before reaching a riser, and
                // the trailing heel must clear it before descending.
                if (block.rampDirection == RampDirection::None && boot.swing > 0.F &&
                    overlap > -.39F && point.y > out.rise) {
                    const float t = std::min(1.F, 1.F + overlap / .39F);
                    out.rise = point.y;
                    out.blend = std::min(1.F, 2.F * boot.swing) * t * t * (3.F - 2.F * t);
                }
            }
        }
    }
    std::array<std::optional<Tread>, 2> contacts{};
    for (std::size_t i = 0; i < result.size(); ++i) {
        const auto& hit = result[i];
        contacts[i] = hit.surface ? hit.surface : hit.lip;
        if (hit.surface && hit.obstruction > hit.surface->point.y + .025F) {
            auto& p = contacts[i]->point;
            const auto n = contacts[i]->normal;
            // Adjoining treads can already have moved the ankle by part
            // or all of the required distance. Only add the remainder.
            const auto axis = unit(hit.separation);
            // Withdraw the toe first, then let the ankle descend.
            const float withdraw = std::min(1.F, 2.F * (1.F - soles[i].swing));
            const auto back = axis * std::max(0.F, dot(axis, hit.separation) * withdraw
                                                     - dot(axis, p - soles[i].center));
            p = p + back;
            p.y -= dot(n, back) / n.y;
        }
        if (hit.surface && hit.rise > hit.surface->point.y)
            contacts[i]->point.y = std::lerp(contacts[i]->point.y, hit.rise, hit.blend);
    }
    return contacts;
}

} // namespace nemisis::player::pose_detail
