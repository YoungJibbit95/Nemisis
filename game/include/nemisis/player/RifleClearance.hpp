#pragma once

#include "nemisis/player/PlayerFirstPersonRig.hpp"
#include "novacore/physics/CharacterController.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace nemisis::player {

// Local poses are already in world space. An observer's pose is relative to
// the interpolated feet and yaw used for both the operator and its weapon.
struct RifleObstacles {
    const novacore::physics::PhysicsWorld* world = nullptr;
    novacore::animation::Mat4 worldFromPose{};
};

// Fit the rigid receiver before resolving the palms, magazine and muzzle.
// The same Project grip, bore and magazine dimensions are used by M4 and Iris.
// No camera, motor or ballistic transform is written by this operation.
[[nodiscard]] inline float clearRifle(const RifleObstacles& scene, const FirstPersonRigAttachment& arms,
                                      novacore::math::Vec3 eye, FirstPersonRigAttachment& weapon,
                                      float sprintCarry, float exchange) {
    using namespace novacore::animation;
    using namespace novacore::physics;
    using novacore::math::Vec3;
    if (!scene.world) return 0.F;
    constexpr float radians = std::numbers::pi_v<float> / 180.F;
    const float yaw = arms.yawDegrees * radians;
    const Vec3 front{std::sin(yaw), 0, std::cos(yaw)}, left{front.z, 0, -front.x};
    // Pivot up alongside the cheek. Keep the trigger wrist below the
    // shoulder and let the forward hand rise around the muzzle axis.
    FirstPersonRigAttachment close = weapon;
    // Keep the trigger wrist high on a forward-leaning sprint. Turn the
    // well across the chest to leave room for the extracted magazine.
    const float run = std::clamp(sprintCarry, 0.F, 1.F) * (1.F - exchange);
    close.position = arms.position + front * .15F - left * .085F;
    close.position.y = eye.y - .37F + .102F * run;
    close.yawDegrees = arms.yawDegrees + 18.F + 12.F * exchange;
    close.pitchDegrees = -73.F + 6.F * run;
    close.rollDegrees = 3.F + 7.F * exchange;
    const auto mix = [&](float t) {
        FirstPersonRigAttachment pose = weapon;
        const auto arc = [t](float a, float b) { return a + t * std::remainder(b - a, 360.F); };
        pose.position = lerp(weapon.position, close.position, t);
        pose.yawDegrees = arc(weapon.yawDegrees, close.yawDegrees);
        pose.pitchDegrees = arc(weapon.pitchDegrees, close.pitchDegrees);
        pose.rollDegrees = arc(weapon.rollDegrees, close.rollDegrees);
        return pose;
    };

    // Evaluate the envelope of the turn, not just a forward ray. A jamb
    // can block the handguard halfway into the turn while both endpoints
    // are clear. A soft border starts the movement before reaching it.
    struct Sphere { Vec3 point; float radius; };
    constexpr std::array hull{
        Sphere{{0,.09F,.615F},.048F}, Sphere{{0,.09F,.515F},.069F},
        Sphere{{0,.09F,.407F},.076F}, Sphere{{0,.08F,.288F},.100F},
        Sphere{{0,.08F,.147F},.110F}, Sphere{{0,.08F,.015F},.115F},
        Sphere{{0,-.08F,.135F},.107F}, Sphere{{0,.07F,-.144F},.090F}};
    constexpr unsigned intervals = 12;
    std::array<Mat4, intervals + 1> path;
    path.front() = multiply(scene.worldFromPose, firstPersonAttachmentMatrix(weapon));
    bool prepared = false;
    const auto center = transformPoint(scene.worldFromPose, eye);
    std::array<float, intervals + 1> blocked{};
    for (const auto& block : scene.world->staticColliders()) {
        if (!block.blocksMovement || block.kind == SurfaceKind::Trigger) continue;
        const auto h = block.halfExtents, delta = center - block.center;
        if (std::abs(delta.y) > h.y + 1.4F || std::abs(delta.x) > h.x + h.z + 1.6F ||
            std::abs(delta.z) > h.x + h.z + 1.6F) continue;
        const float a = block.yawDegrees * radians, c = std::cos(a), s = std::sin(a);
        const auto local = [c,s](Vec3 v) { return Vec3{c*v.x-s*v.z, v.y, s*v.x+c*v.z}; };
        const auto d = local(delta);
        if (std::abs(d.x) > h.x + 1.6F || std::abs(d.z) > h.z + 1.6F) continue;
        // Clip the box against the inclined top of a ramp.
        Vec3 slope{};
        switch (block.rampDirection) {
            case RampDirection::PositiveX: slope.x = -h.y / h.x; break;
            case RampDirection::NegativeX: slope.x = h.y / h.x; break;
            case RampDirection::PositiveZ: slope.z = -h.y / h.z; break;
            case RampDirection::NegativeZ: slope.z = h.y / h.z; break;
            case RampDirection::None: break;
        }
        const float scale = 1.F / std::sqrt(1.F + slope.lengthSquared());
        const auto proximity = [&](const Mat4& mount) {
            float nearest = 0.F;
            for (const auto& point : hull) {
                const auto p = local(transformPoint(mount, point.point) - block.center);
                float gap = std::max({std::abs(p.x)-h.x, std::abs(p.y)-h.y, std::abs(p.z)-h.z});
                if (block.rampDirection != RampDirection::None)
                    gap = std::max(gap, (p.y + slope.x * p.x + slope.z * p.z) * scale);
                constexpr float feather = .25F;
                const float t = std::clamp(1.F - (gap - point.radius) / feather, 0.F, 1.F);
                nearest = std::max(nearest, t);
                if (nearest >= 1.F) break;
            }
            return nearest * nearest * (3.F - 2.F * nearest);
        };
        // A lintel above a level rifle must not pull the muzzle up into it.
        // Engage only from a threat to the current hold.
        const float initial = proximity(path.front());
        if (initial <= 0.F) continue;
        blocked.front() = std::max(blocked.front(), initial);
        if (!prepared) {
            for (unsigned i = 1; i <= intervals; ++i)
                path[i] = multiply(scene.worldFromPose, firstPersonAttachmentMatrix(mix(float(i) / intervals)));
            prepared = true;
        }
        const float influence = std::min(1.F, 1.24F * initial);
        for (unsigned i = 1; i <= intervals; ++i)
            if (blocked[i] < influence)
                blocked[i] = std::max(blocked[i], influence * proximity(path[i]));
    }
    // Integrate the remaining blocked arc. Each sample contributes smoothly
    // when it clears the surface, even on a very thin door frame.
    float arc = 0.F, remaining = blocked.back();
    for (unsigned i = intervals; i-- > 0;) {
        remaining = std::max(remaining, blocked[i]);
        arc += remaining;
    }
    const float weight = arc / intervals;
    if (weight > 0.F) weapon = mix(weight);
    return weight;
}

} // namespace nemisis::player
