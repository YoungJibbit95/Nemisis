#pragma once
#include "nemisis/net/FacilityMatch.hpp"
#include <array>
#include <span>

namespace nemisis::net::elevation {
using Vec3 = novacore::math::Vec3;
enum class Travel { Walk, Step, Ramp, Mantle, Drop };
struct Link {
    int to = -1;
    Travel action = Travel::Walk;
};
struct Leg {
    Vec3 from{}, to{};
    Travel action = Travel::Walk;
    int source = -1, destination = -1;
};
struct Plan {
    std::array<Leg, 192> legs{};
    unsigned count = 0;
    bool reached = false;
};
struct Drive {
    Vec3 wish{}, gaze{}; // World stick and world view direction.
    bool jumpPressed = false, jumpHeld = false, sprint = false;
    bool arrived = false, failed = false;
    unsigned leg = 0;
};
} // namespace nemisis::net::elevation
