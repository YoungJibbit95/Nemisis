#pragma once

#include "nemisis/dev/GreyboxCollision.hpp"

namespace nemisis::dev::detail {

// The resolve list includes walls in traversal-probe range. A swept contact
// already represents a hit even if the body travelled some distance to it.
template<class Visit>
void visitBlockingRampWalls(const GreyboxCollisionResult& collision, Visit visit) {
    for (const auto& contact : collision.sweepContacts) {
        if (contact.blocking && !contact.walkable) {
            visit(contact.normal);
        }
    }
    for (const auto& contact : collision.contacts) {
        if (contact.blocking && !contact.walkable &&
            contact.distance <= novacore::physics::CharacterSweepQuery{}.skinWidth) {
            visit(contact.normal);
        }
    }
}

inline novacore::math::Vec3 clipRampWalls(novacore::math::Vec3 velocity,
                                          const GreyboxCollisionResult& collision) {
    visitBlockingRampWalls(collision, [&](novacore::math::Vec3 n) {
        const float lengthSq = n.x * n.x + n.z * n.z;
        const float into = velocity.x * n.x + velocity.z * n.z;
        if (lengthSq > 0.0001F && into < 0.0F) {
            velocity.x -= n.x * (into / lengthSq);
            velocity.z -= n.z * (into / lengthSq);
        }
    });
    // At an oblique corner the last projection can point into an earlier wall.
    visitBlockingRampWalls(collision, [&](novacore::math::Vec3 n) {
        if (velocity.x * n.x + velocity.z * n.z < -0.00001F) {
            velocity.x = 0.0F;
            velocity.z = 0.0F;
        }
    });
    return velocity;
}

} // namespace nemisis::dev::detail
