#pragma once

#include "nemisis/movement/FacilityMotor.hpp"
#include "../locomotion/Slide.hpp"
#include "../locomotion/WallRun.hpp"
#include "../../dev/collision/RampWallResponse.hpp"
#include "SlideDynamics.hpp"

namespace nemisis::movement::locomotion {

// Query the same capsule and walkability rules as the motor, allowing only
// downward snap. This query measures clearance. It never relocates the actor.
[[nodiscard]] inline float supportClearance(const novacore::physics::PhysicsWorld& world,
                                            const dev::GreyboxCollisionResult& hit, float height, float minimum) {
    if (hit.grounded) return 0.F;
    novacore::physics::CharacterQuery probe;
    probe.position = hit.position;
    probe.radius = dev::kPlayerCapsuleRadius;
    probe.height = height;
    probe.snapDownDistance = minimum;
    probe.enableStepUp = false;
    probe.wallProbeDistance = 0.F;
    const auto support = world.resolveCharacter(probe);
    return support.grounded ? std::max(0.F, hit.position.y - support.groundHeight) : minimum;
}

[[nodiscard]] inline WallRunContact wallContact(const PlayerMovementState& state,
    const novacore::physics::PhysicsWorld& world, const dev::GreyboxCollisionResult& hit,
    const MovementTuning& tuning, float height) {
    const bool running = state.mode == MovementMode::WallRunning;
    if (!running && (!hit.nearWallRunSurface || hit.grounded ||
        (state.mode != MovementMode::Airborne && state.mode != MovementMode::Dashing))) return {};

    WallRunContact contact{hit.nearWallRunSurface, hit.wallNormal, hit.wallTangent};
    // A real obstruction takes priority over both the probe and its grace
    // window. The probe may still select the long wall beside the character.
    const auto face = running ? state.wallRunNormal : hit.wallNormal;
    dev::detail::visitBlockingRampWalls(hit, [&](novacore::math::Vec3 n) {
        if (dotHorizontal(face, n) < minWallAlignment && dotHorizontal(state.velocity, n) < -.0001F) {
            contact.obstructed = true;
        }
    });
    if (contact.available) {
        // Only a supported static face can renew grace. A moving collider
        // needs a replicated support frame before it can carry a wall run.
        const auto* box = world.findStaticCollider(hit.wallPrimitiveId);
        if (!box || !box->blocksMovement || box->velocity.lengthSquared() != 0.F ||
            !(hit.wallDistance <= tuning.wallRunProbeDistance + novacore::physics::CharacterQuery{}.skinWidth)) {
            contact.obstructed = true;
        }
    }
    contact.groundClearance = supportClearance(world, hit, height, tuning.wallRunMinHeight);
    return contact;
}

inline void applySlideSupport(PlayerMovementState& state, const dev::GreyboxCollisionResult& hit,
                              const MovementTuning& tuning, float dt, bool continuingSlide,
                              const player::PlayerInputCommand& command) {
    if (continuingSlide && hit.nearSlideSurface) {
        // Steering already paid dry friction this tick. Reconcile only the
        // passive loss after the sweep confirms low traction. Never refund
        // counter-steering or apply this correction on the entry impulse.
        const auto surface = novacore::physics::surfaceResponseFor(novacore::physics::SurfaceKind::Slide);
        const float speed = horizontalSpeed(state.velocity);
        const float limit = std::min(tuning.slideMaxSpeed, tuning.maxValidatedHorizontalSpeed);
        const float drag = std::max(0.F, tuning.slideFriction) * dt;
        if (speed > .001F && speed < limit) {
            // Feather low-friction assistance on the actual glide axis.
            // A full stop request keeps the dry drag already paid by
            // steering, even where downhill gravity exceeds slick braking.
            const auto heading = horizontalVelocity(state.velocity) * (1.F / speed);
            const float assist = driveFraction(heading, horizontalInput(command.move));
            const float returned = drag * (1.F - clamp01(surface.frictionScale)) * assist;
            const float scale = std::min(limit, speed + returned) / speed;
            state.velocity.x *= scale;
            state.velocity.z *= scale;
        }
    }
    if (hit.onRamp) applySlideGravity(state.velocity, hit.groundNormal, tuning, dt);
}

// Rotated proxies can correct both world axes on a single wall hit.
// Clip against the measured planes in every stance to keep the tangent.
inline void clipTraversalVelocity(PlayerMovementState& state, const dev::GreyboxCollisionResult& hit,
                                  bool wasRunning) {
    const bool running = state.mode == MovementMode::WallRunning;
    if (hit.blocked && (hit.sweepHit || state.mode == MovementMode::Sliding || wasRunning || running)) {
        if (hit.ceilingHit && state.velocity.y > 0.F) state.velocity.y = 0.F;
        state.velocity = dev::detail::clipRampWalls(state.velocity, hit);
    } else {
        state.velocity = dev::clipGreyboxVelocity(state.velocity, hit, running);
    }
    if (state.mode == MovementMode::Sliding || wasRunning || running || hit.blocked) {
        state.lastHorizontalSpeed = horizontalSpeed(state.velocity);
    }
}

} // namespace nemisis::movement::locomotion
