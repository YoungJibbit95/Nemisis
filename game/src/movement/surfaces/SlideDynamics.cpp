#include "SlideDynamics.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::movement {
namespace {

void limitSlideSpeed(novacore::math::Vec3& velocity, const MovementTuning& tuning) {
    const float speed = std::hypot(velocity.x, velocity.z);
    const float limit = std::max(0.0F, std::min(tuning.slideMaxSpeed, tuning.maxValidatedHorizontalSpeed));
    if (speed > limit) {
        const float scale = limit / speed;
        velocity.x *= scale;
        velocity.z *= scale;
    }
}

} // namespace

void applySlideLanding(novacore::math::Vec3& velocity, novacore::math::Vec3 supportNormal,
                       float impactSpeed, const MovementTuning& tuning) {
    // Blend toward the incoming velocity projected onto the support plane.
    // Only the closing component can turn into downhill travel. A crouched
    // landing absorbs most of it and all fall speed above the hard landing
    // threshold. The sweep owns Y, so there is no second lift or gravity step.
    constexpr float transfer = .2F;
    const float fall = std::min(impactSpeed, tuning.hardLandingSpeed);
    if (fall > 0.F && (velocity.x != 0.F || velocity.z != 0.F)) {
        const float closing = fall * supportNormal.y -
            (velocity.x * supportNormal.x + velocity.z * supportNormal.z);
        const float impulse = transfer * std::max(0.F, closing);
        velocity.x += impulse * supportNormal.x;
        velocity.z += impulse * supportNormal.z;
    }
    limitSlideSpeed(velocity, tuning);
}

void applySlideGravity(novacore::math::Vec3& velocity, novacore::math::Vec3 supportNormal,
                       const MovementTuning& tuning, float dt) {
    // The sweep supplies the supporting height. The motor carries only the
    // horizontal part of the gravity vector projected onto the support plane.
    const float gravityStep = -tuning.gravity * supportNormal.y * dt;
    velocity.x += gravityStep * supportNormal.x;
    velocity.z += gravityStep * supportNormal.z;
    limitSlideSpeed(velocity, tuning);
}

} // namespace nemisis::movement
