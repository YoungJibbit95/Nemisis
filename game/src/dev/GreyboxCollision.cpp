#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/dev/WallRunSurface.hpp"
#include "collision/RampWallResponse.hpp"

#include "novacore/physics/CharacterController.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::dev {

namespace {

[[nodiscard]] novacore::physics::RampDirection toPhysicsRampDirection(GreyboxRampDirection direction) {
    switch (direction) {
    case GreyboxRampDirection::PositiveZ:
        return novacore::physics::RampDirection::PositiveZ;
    case GreyboxRampDirection::NegativeZ:
        return novacore::physics::RampDirection::NegativeZ;
    case GreyboxRampDirection::PositiveX:
        return novacore::physics::RampDirection::PositiveX;
    case GreyboxRampDirection::NegativeX:
        return novacore::physics::RampDirection::NegativeX;
    case GreyboxRampDirection::None:
        break;
    }
    return novacore::physics::RampDirection::None;
}

[[nodiscard]] novacore::physics::SurfaceKind toPhysicsSurfaceKind(const GreyboxPrimitive& primitive) {
    switch (primitive.kind) {
    case GreyboxPrimitiveKind::Floor:
        return novacore::physics::SurfaceKind::Floor;
    case GreyboxPrimitiveKind::Wall:
        return novacore::physics::SurfaceKind::Wall;
    case GreyboxPrimitiveKind::Ramp:
        return primitive.id.find("slide") != std::string::npos
            ? novacore::physics::SurfaceKind::Slide
            : novacore::physics::SurfaceKind::Ramp;
    case GreyboxPrimitiveKind::Cover:
        return novacore::physics::SurfaceKind::Cover;
    case GreyboxPrimitiveKind::Ledge:
        return novacore::physics::SurfaceKind::Ledge;
    case GreyboxPrimitiveKind::WallRunPanel:
        return novacore::physics::SurfaceKind::WallRun;
    case GreyboxPrimitiveKind::Spawn:
    case GreyboxPrimitiveKind::RangeMarker:
    case GreyboxPrimitiveKind::Target:
        return novacore::physics::SurfaceKind::Trigger;
    }
    return novacore::physics::SurfaceKind::Wall;
}

[[nodiscard]] GreyboxPrimitiveKind fallbackKindForPhysics(novacore::physics::SurfaceKind kind) {
    switch (kind) {
    case novacore::physics::SurfaceKind::Floor:
        return GreyboxPrimitiveKind::Floor;
    case novacore::physics::SurfaceKind::Wall:
        return GreyboxPrimitiveKind::Wall;
    case novacore::physics::SurfaceKind::Ramp:
    case novacore::physics::SurfaceKind::Slide:
        return GreyboxPrimitiveKind::Ramp;
    case novacore::physics::SurfaceKind::Cover:
        return GreyboxPrimitiveKind::Cover;
    case novacore::physics::SurfaceKind::WallRun:
        return GreyboxPrimitiveKind::WallRunPanel;
    case novacore::physics::SurfaceKind::Ledge:
        return GreyboxPrimitiveKind::Ledge;
    case novacore::physics::SurfaceKind::Trigger:
        return GreyboxPrimitiveKind::RangeMarker;
    }
    return GreyboxPrimitiveKind::Wall;
}

[[nodiscard]] novacore::physics::PhysicsWorld buildPhysicsWorld(const GreyboxWorld& world) {
    novacore::physics::PhysicsWorld physicsWorld;
    physicsWorld.setBounds(world.boundsHalfExtents);
    physicsWorld.setImplicitBoundaryCollision(!world.authored);

    for (const auto& primitive : world.primitives) {
        if (!primitive.blocksMovement) {
            continue;
        }

        physicsWorld.addStaticCollider(novacore::physics::StaticCollider{
            primitive.id,
            toPhysicsSurfaceKind(primitive),
            primitive.center,
            primitive.halfExtents,
            primitive.blocksMovement,
            toPhysicsRampDirection(primitive.rampDirection),
            primitive.stepOverrideHeight,
        });
    }

    for (const auto& collider:world.studioColliders) physicsWorld.addStaticCollider(collider);
    return physicsWorld;
}

[[nodiscard]] GreyboxPrimitiveKind kindForPrimitiveId(
    const GreyboxWorld& world,
    const std::string& id,
    novacore::physics::SurfaceKind fallback) {
    if (const auto* primitive = findPrimitive(world, id)) {
        return primitive->kind;
    }
    return fallbackKindForPhysics(fallback);
}

[[nodiscard]] GreyboxContactRole toGreyboxContactRole(novacore::physics::CharacterContactRole role) {
    switch (role) {
    case novacore::physics::CharacterContactRole::Ground:
        return GreyboxContactRole::Ground;
    case novacore::physics::CharacterContactRole::Step:
        return GreyboxContactRole::Step;
    case novacore::physics::CharacterContactRole::Wall:
        return GreyboxContactRole::Wall;
    case novacore::physics::CharacterContactRole::Bounds:
        return GreyboxContactRole::Bounds;
    case novacore::physics::CharacterContactRole::Ceiling:
        return GreyboxContactRole::Ceiling;
    case novacore::physics::CharacterContactRole::Sweep:
        return GreyboxContactRole::Sweep;
    }
    return GreyboxContactRole::Wall;
}

[[nodiscard]] GreyboxContact toGreyboxContact(
    const GreyboxWorld& world,
    const novacore::physics::CharacterContact& contact) {
    return GreyboxContact{
        contact.colliderId,
        kindForPrimitiveId(world, contact.colliderId, contact.surfaceKind),
        toGreyboxContactRole(contact.role),
        contact.point,
        contact.normal,
        contact.distance,
        contact.fraction,
        contact.penetrationDepth,
        contact.blocking,
        contact.walkable,
    };
}

} // namespace

float playerCapsuleHeight(float crouchFraction) {
    return std::lerp(kPlayerStandingHeight, kPlayerCrouchHeight, std::clamp(crouchFraction, 0.0F, 1.0F));
}

bool canStandFromCrouch(const novacore::physics::PhysicsWorld& physicsWorld,
    novacore::math::Vec3 feet, float crouchFraction) {
    // Sweep the current capsule's head through the space the standing shape would occupy.
    // This is only a clearance test; the stance change never moves the feet.
    novacore::physics::CharacterSweepQuery clearance{};
    clearance.startPosition = feet;
    clearance.radius = kPlayerCapsuleRadius;
    clearance.height = playerCapsuleHeight(crouchFraction);
    clearance.desiredDisplacement.y = kPlayerStandingHeight - clearance.height;
    clearance.enableGroundSnap = false;
    clearance.enableStepUp = false;
    return !physicsWorld.sweepCharacter(clearance).ceilingHit;
}

novacore::physics::PhysicsWorld buildGreyboxPhysicsWorld(const GreyboxWorld& world) {
    return buildPhysicsWorld(world);
}

GreyboxCollisionResult resolveGreyboxPlayerCollision(
    const GreyboxWorld& world,
    GreyboxCollisionQuery query) {
    return resolveGreyboxPlayerCollision(world, buildGreyboxPhysicsWorld(world), query);
}

GreyboxCollisionResult resolveGreyboxPlayerCollision(
    const GreyboxWorld& world,
    const novacore::physics::PhysicsWorld& physicsWorld,
    GreyboxCollisionQuery query) {
    novacore::physics::CharacterResolveResult resolved{};
    novacore::physics::CharacterSweepResult swept{};
    if (query.useSweep) {
        novacore::physics::CharacterSweepQuery sweepQuery{};
        sweepQuery.startPosition = query.previousPosition;
        sweepQuery.desiredDisplacement = query.position - query.previousPosition;
        sweepQuery.radius = query.radius;
        sweepQuery.height = query.height;
        sweepQuery.maxStepHeight = query.maxStepHeight;
        sweepQuery.snapDownDistance = query.snapDownDistance;
        sweepQuery.walkableSlopeCosine = query.walkableSlopeCosine;
        sweepQuery.wallProbeDistance = query.wallProbeDistance;
        sweepQuery.maxIterations = query.maxSweepIterations;
        sweepQuery.enableGroundSnap = query.enableGroundSnap;
        sweepQuery.enableStepUp = query.enableStepUp;
        swept = physicsWorld.sweepCharacter(sweepQuery);
        resolved = swept.resolve;
    } else {
        novacore::physics::CharacterQuery physicsQuery{};
        physicsQuery.position = query.position;
        physicsQuery.radius = query.radius;
        physicsQuery.height = query.height;
        physicsQuery.maxStepHeight = query.maxStepHeight;
        physicsQuery.snapDownDistance = query.snapDownDistance;
        physicsQuery.walkableSlopeCosine = query.walkableSlopeCosine;
        physicsQuery.wallProbeDistance = query.wallProbeDistance;
        physicsQuery.enableGroundSnap = query.enableGroundSnap;
        physicsQuery.enableStepUp = query.enableStepUp;
        resolved = physicsWorld.resolveCharacter(physicsQuery);
    }

    GreyboxCollisionResult result{};
    result.position = resolved.position;
    result.correction = resolved.correction;
    result.groundNormal = resolved.groundNormal;
    result.wallNormal = resolved.wallNormal;
    result.wallTangent = resolved.wallTangent;
    result.groundHeight = resolved.groundHeight;
    result.wallDistance = resolved.wallDistance;
    result.hitCount = resolved.hitCount;
    result.sweepFraction = swept.firstHitFraction;
    result.sweepIterations = swept.iterationCount;
    result.grounded = resolved.grounded;
    result.blocked = resolved.blocked;
    result.stepped = resolved.stepped;
    result.onRamp = resolved.onRamp;
    result.nearWallRunSurface = resolved.nearWallRunSurface;
    result.nearSlideSurface = resolved.nearSlideSurface;
    result.lastPrimitiveId = resolved.lastColliderId;
    result.groundPrimitiveId = resolved.groundColliderId;
    result.wallPrimitiveId = resolved.wallColliderId;
    result.swept = query.useSweep;
    result.sweepHit = swept.hit;
    result.ceilingHit = swept.ceilingHit;
    result.sweepPrimitiveId = swept.hitColliderId;
    result.groundKind = kindForPrimitiveId(world, resolved.groundColliderId, resolved.groundKind);
    result.wallKind = fallbackKindForPhysics(resolved.wallKind);
    if (!resolved.wallColliderId.empty()) {
        if (const auto* wall = findPrimitive(world, resolved.wallColliderId)) {
            result.wallKind = wall->kind;
            result.nearWallRunSurface = wall->blocksMovement && canRunAlongFace(
                wall->kind, wall->center, wall->halfExtents, result.wallNormal, result.position.y);
        } else if (!result.nearWallRunSurface) {
            // Rotated Studio collision proxies have no matching greybox primitive.
            const auto* box = physicsWorld.findStaticCollider(resolved.wallColliderId);
            result.nearWallRunSurface = box && box->blocksMovement && box->velocity.lengthSquared() == 0.F &&
                canRunAlongFace(result.wallKind, box->center, box->halfExtents, result.wallNormal,
                                result.position.y, box->yawDegrees);
        }
    }
    result.sweepKind = kindForPrimitiveId(world, swept.hitColliderId, swept.hitKind);
    result.sweepStartPosition = swept.startPosition;
    result.requestedDisplacement = query.useSweep ? swept.desiredDisplacement : novacore::math::Vec3{};
    result.appliedDisplacement = query.useSweep ? swept.appliedDisplacement : novacore::math::Vec3{};
    result.remainingDisplacement = query.useSweep ? swept.remainingDisplacement : novacore::math::Vec3{};
    result.sweepNormal = swept.hitNormal;
    result.contacts.reserve(resolved.contacts.size());
    for (const auto& contact : resolved.contacts) {
        result.contacts.push_back(toGreyboxContact(world, contact));
    }
    result.sweepContacts.reserve(swept.sweepContacts.size());
    for (const auto& contact : swept.sweepContacts) {
        result.sweepContacts.push_back(toGreyboxContact(world, contact));
    }

    const auto mantle = physicsWorld.probeMantle(novacore::physics::MantleProbe{
        result.position,
        query.mantleForward,
        query.radius,
        query.height,
        query.mantleMaxDistance,
        query.mantleMinHeight,
        query.mantleMaxHeight,
        0.18F,
    });
    result.mantleCandidate = mantle.hit;
    result.mantleObstaclePoint = mantle.obstaclePoint;
    result.mantleTargetPosition = mantle.targetPosition;
    result.mantleNormal = mantle.normal;
    result.mantleDistance = mantle.distance;
    result.mantleHeight = mantle.height;
    result.mantlePrimitiveId = mantle.colliderId;
    result.mantleKind = kindForPrimitiveId(world, mantle.colliderId, mantle.kind);
    return result;
}

novacore::math::Vec3 clipGreyboxVelocity(
    novacore::math::Vec3 velocity, const GreyboxCollisionResult& collision, bool wallRunning) {
    if (collision.ceilingHit && velocity.y > 0.0F) {
        velocity.y = 0.0F;
    }
    if (collision.blocked && !(wallRunning && collision.nearWallRunSurface)) {
        if (collision.onRamp && collision.grounded && collision.swept) {
            // Rising along the support itself produces horizontal depenetration.
            // Only a second, blocking surface may remove horizontal momentum.
            return detail::clipRampWalls(velocity, collision);
        }
        if (std::abs(collision.correction.x) > 0.0001F ||
            (collision.sweepHit && std::abs(collision.sweepNormal.x) > 0.50F)) {
            velocity.x = 0.0F;
        }
        if (std::abs(collision.correction.z) > 0.0001F ||
            (collision.sweepHit && std::abs(collision.sweepNormal.z) > 0.50F)) {
            velocity.z = 0.0F;
        }
    }
    return velocity;
}

const char* greyboxContactRoleName(GreyboxContactRole role) {
    switch (role) {
    case GreyboxContactRole::Ground:
        return "ground";
    case GreyboxContactRole::Step:
        return "step";
    case GreyboxContactRole::Wall:
        return "wall";
    case GreyboxContactRole::Bounds:
        return "bounds";
    case GreyboxContactRole::Ceiling:
        return "ceiling";
    case GreyboxContactRole::Sweep:
        return "sweep";
    }
    return "unknown";
}

} // namespace nemisis::dev
