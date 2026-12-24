#include "LocomotionReplay.hpp"
#include "nemisis/movement/FacilityMotor.hpp"

#include <cmath>
#include <iostream>

namespace {
using namespace nemisis;
constexpr float dt = 1.0F / 60.0F;

struct Sample {
    float speed;
    float travel;
    bool supported;
};

Sample slide(dev::GreyboxRampDirection incline, float speed, int ticks,
             movement::MovementTuning tuning = {}, bool barrier = false) {
    dev::GreyboxWorld world{};
    world.authored = true;
    const bool flat = incline == dev::GreyboxRampDirection::None;
    world.primitives.push_back({"course", flat ? dev::GreyboxPrimitiveKind::Floor : dev::GreyboxPrimitiveKind::Ramp,
        {0, 0, 0}, {8, 2, 8}, {}, true, incline});
    if (barrier) {
        world.primitives.push_back({"end_wall", dev::GreyboxPrimitiveKind::Wall,
            {0, 2, 0.85F}, {8, 3, 0.05F}, {}, true});
    }
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor(tuning);
    movement::PlayerMovementState state{};
    state.mode = movement::MovementMode::Sliding;
    state.slideTimeRemaining = tuning.slideMaxDurationSeconds;
    state.crouched = true;
    state.crouchFraction = 1.0F;
    state.position.y = flat ? 2.0F : 0.0F;
    state.velocity.z = speed;
    bool supported = true;
    for (int tick = 0; tick < ticks; ++tick) {
        const auto contact = movement::stepFacilityMotor(state, motor, world, collision, {}, {0,0,1}, dt);
        supported &= contact.groundPrimitiveId == "course" && state.mode == movement::MovementMode::Sliding;
    }
    return {state.velocity.z, state.position.z, supported};
}
}

int main() {
    if (!locomotion_replay::run()) return 1;
    using enum nemisis::dev::GreyboxRampDirection;
    const auto flat = slide(None, 9.0F, 12);
    const auto up = slide(PositiveZ, 9.0F, 12);
    const auto down = slide(NegativeZ, 9.0F, 12);
    std::cout << "SLIDE_SLOPE speed_mps up=" << up.speed << " flat=" << flat.speed
              << " down=" << down.speed << " travel_m up=" << up.travel
              << " flat=" << flat.travel << " down=" << down.travel << '\n';
    const auto tuning = nemisis::movement::MovementTuning{};
    const float expectedFlat = 9.0F - tuning.slideFriction * 12 * dt;
    // At a rise/run of 1/4 the horizontal component of gravity along the
    // supporting plane has magnitude |g| * (1/4) / (1 + (1/4)^2).
    const float delta = std::abs(tuning.gravity) * (4.0F / 17.0F) * 12 * dt;
    const bool physics = flat.supported && up.supported && down.supported &&
        std::abs(flat.speed - expectedFlat) < 0.002F &&
        std::abs(up.speed - (expectedFlat - delta)) < 0.002F &&
        std::abs(down.speed - (expectedFlat + delta)) < 0.002F &&
        up.travel < flat.travel && flat.travel < down.travel;
    auto capped = tuning;
    capped.slideFriction = 0;
    capped.maxValidatedHorizontalSpeed = 9.0F;
    const auto fast = slide(NegativeZ, 9.0F, 12, capped);
    const auto stopped = slide(PositiveZ, 9.0F, 12, tuning, true);
    std::cout << "SLIDE_WALL travel_m=" << stopped.travel << " speed_mps=" << stopped.speed << '\n';
    const bool stoppedAtWall = stopped.travel > 0.30F && stopped.travel < 0.39F && std::abs(stopped.speed) < 0.001F;
    const auto nearWall = slide(PositiveZ, 9.0F, 2, tuning, true);
    const auto noWall = slide(PositiveZ, 9.0F, 2, tuning);
    nemisis::dev::GreyboxCollisionResult corner{};
    corner.blocked = corner.swept = corner.onRamp = corner.grounded = true;
    nemisis::dev::GreyboxContact wall{};
    wall.blocking = true;
    wall.normal = {1, 0, 0};
    corner.sweepContacts.push_back(wall);
    wall.normal = {-0.7071068F, 0, 0.7071068F};
    corner.sweepContacts.push_back(wall);
    const auto clipped = nemisis::dev::clipGreyboxVelocity({-1, 0, -3}, corner, false);
    if (!physics || !stoppedAtWall || std::abs(nearWall.speed - noWall.speed) > 0.001F ||
        clipped.lengthSquared() > 0.0001F || !fast.supported || fast.speed > capped.maxValidatedHorizontalSpeed + 0.001F) {
        std::cerr << "The supported slide must follow the ramp gradient and speed limit\n";
        return 1;
    }
}
