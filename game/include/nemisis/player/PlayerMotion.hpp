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

struct CarryPose final {
    // Translation in metres on camera right, up and forward. Angles use
    // the same model axes as FirstPersonRigAttachment.
    novacore::math::Vec3 position{};
    float pitchDegrees = 0.F;
    float yawDegrees = 0.F;
    float rollDegrees = 0.F;
};

} // namespace nemisis::player
