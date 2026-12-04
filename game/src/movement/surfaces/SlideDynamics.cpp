#include "SlideDynamics.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::movement {

void applySlideGravity(novacore::math::Vec3& velocity, novacore::math::Vec3 supportNormal,
                       const MovementTuning& tuning, float dt) {
    // The sweep supplies the supporting height. The motor carries only the
    // horizontal part of the gravity vector projected onto the support plane.
    const float gravityStep = -tuning.gravity * supportNormal.y * dt;
    velocity.x += gravityStep * supportNormal.x;
    velocity.z += gravityStep * supportNormal.z;
    const float speed = std::hypot(velocity.x, velocity.z);
    const float limit = std::max(0.0F, std::min(tuning.slideMaxSpeed, tuning.maxValidatedHorizontalSpeed));
    if (speed > limit) {
        const float scale = limit / speed;
        velocity.x *= scale;
        velocity.z *= scale;
    }
}

} // namespace nemisis::movement
