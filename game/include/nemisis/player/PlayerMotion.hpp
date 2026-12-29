#pragma once

#include "novacore/math/Types.hpp"

namespace nemisis::player {

// Presentation history only. Velocities stay in world space so turning the
// view while coasting never creates a fictitious acceleration.
struct VelocityResponse final {
    novacore::math::Vec3 tracked{};
    novacore::math::Vec3 slope{};
    novacore::math::Vec3 pulse{};
    bool initialized = false;
};

struct CarryState final {
    VelocityResponse inertia{};
    float footLoad = 0.F;
    float slideLoad = 0.F;
    float wallLoad = 0.F;
};

// One sample per animation update, shared by the feet, clavicles and
// equipment. Positive support is anatomical left (+X on the Project rig).
struct StepMotion final {
    novacore::math::Vec3 heading{};
    float speed = 0.F;
    float drive = 0.F;
    float braking = 0.F;
    float impulse = 0.F;
    float support = 0.F;
    float loadedSide = 0.F;
    float lead = 1.F;
    float plant = 0.F;
};

// Feet-relative in the +Z facing frame. The same sample can be drawn in
// the local world or under a remote operator's independently placed root.
struct LedgePose final {
    novacore::math::Vec3 edge{};
    novacore::math::Vec3 forward{};
    float phase = 0.F;
    float weight = 0.F;
    float brace = 0.F;
    float clearance = 0.F;
    float roll = 0.F;
    bool vault = false;
};

struct CarryPose final {
    // Translation in metres on camera right, up and forward. Angles use
    // the same model axes as FirstPersonRigAttachment.
    novacore::math::Vec3 position{};
    float pitchDegrees = 0.F;
    float yawDegrees = 0.F;
    float rollDegrees = 0.F;
};

} // namespace nemisis::player
