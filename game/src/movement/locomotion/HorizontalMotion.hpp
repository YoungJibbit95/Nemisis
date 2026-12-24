#pragma once

#include "nemisis/movement/MovementSystem.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::movement::locomotion {

struct HorizontalInput final {
    novacore::math::Vec3 direction{};
    float magnitude = 0.0F;
};

[[nodiscard]] inline float clamp01(float value) {
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] inline float horizontalSpeed(novacore::math::Vec3 velocity) {
    return std::sqrt((velocity.x * velocity.x) + (velocity.z * velocity.z));
}

[[nodiscard]] inline float dotHorizontal(novacore::math::Vec3 lhs, novacore::math::Vec3 rhs) {
    return (lhs.x * rhs.x) + (lhs.z * rhs.z);
}

[[nodiscard]] inline novacore::math::Vec3 horizontalVelocity(novacore::math::Vec3 velocity) {
    return novacore::math::Vec3{velocity.x, 0.0F, velocity.z};
}

[[nodiscard]] inline novacore::math::Vec3 normalizedOrZero(novacore::math::Vec3 value) {
    const float lengthSquared = value.lengthSquared();
    if (lengthSquared <= 0.0001F) {
        return {};
    }

    const float inverseLength = 1.0F / std::sqrt(lengthSquared);
    return value * inverseLength;
}

[[nodiscard]] inline HorizontalInput horizontalInput(novacore::math::Vec2 move) {
    const float lengthSquared = move.lengthSquared();
    if (lengthSquared <= 0.0001F) {
        return {};
    }

    const float length = std::sqrt(lengthSquared);
    const float inverseLength = 1.0F / length;
    return HorizontalInput{
        novacore::math::Vec3{move.x * inverseLength, 0.0F, move.y * inverseLength},
        clamp01(length),
    };
}

[[nodiscard]] inline float consumeCooldown(float value, float fixedDeltaSeconds) {
    return std::max(0.0F, value - fixedDeltaSeconds);
}

[[nodiscard]] inline float approachFloat(float current, float target, float maxDelta) {
    if (current < target) {
        return std::min(target, current + std::max(0.0F, maxDelta));
    }
    return std::max(target, current - std::max(0.0F, maxDelta));
}

[[nodiscard]] inline novacore::math::Vec3 approachHorizontalVelocity(
    novacore::math::Vec3 velocity,
    novacore::math::Vec3 target,
    float acceleration,
    float fixedDeltaSeconds) {
    const auto delta = target - horizontalVelocity(velocity);
    const float deltaLength = std::sqrt(delta.lengthSquared());
    if (deltaLength <= 0.0001F) {
        velocity.x = target.x;
        velocity.z = target.z;
        return velocity;
    }

    const float maxStep = std::max(0.0F, acceleration) * fixedDeltaSeconds;
    const auto step = delta * (std::min(deltaLength, maxStep) / deltaLength);
    velocity.x += step.x;
    velocity.z += step.z;
    return velocity;
}

[[nodiscard]] inline novacore::math::Vec3 applyGroundFriction(
    novacore::math::Vec3 velocity,
    const MovementTuning& tuning,
    float fixedDeltaSeconds) {
    const float speed = horizontalSpeed(velocity);
    if (speed <= 0.001F) {
        velocity.x = 0.0F;
        velocity.z = 0.0F;
        return velocity;
    }

    const float control = std::max(speed, tuning.groundStopSpeed);
    const float drop = control * tuning.groundFriction * fixedDeltaSeconds;
    const float newSpeed = std::max(0.0F, speed - drop);
    const float scale = newSpeed / speed;
    velocity.x *= scale;
    velocity.z *= scale;
    return velocity;
}

[[nodiscard]] inline novacore::math::Vec3 clampHorizontalSpeed(
    novacore::math::Vec3 velocity,
    float maxSpeed) {
    const float speed = horizontalSpeed(velocity);
    if (speed <= maxSpeed || speed <= 0.0001F) {
        return velocity;
    }

    const float scale = maxSpeed / speed;
    velocity.x *= scale;
    velocity.z *= scale;
    return velocity;
}

[[nodiscard]] inline novacore::math::Vec3 accelerateAlongDirection(
    novacore::math::Vec3 velocity,
    novacore::math::Vec3 direction,
    float wishSpeed,
    float acceleration,
    float fixedDeltaSeconds) {
    const float speedAlongWish = dotHorizontal(velocity, direction);
    const float speedToAdd = wishSpeed - speedAlongWish;
    if (speedToAdd <= 0.0F) {
        return velocity;
    }
    const float accelerationStep = std::min(speedToAdd, std::max(0.0F, acceleration) * fixedDeltaSeconds);
    velocity.x += direction.x * accelerationStep;
    velocity.z += direction.z * accelerationStep;
    return velocity;
}

[[nodiscard]] inline novacore::math::Vec3 applyAirControl(
    novacore::math::Vec3 velocity,
    novacore::math::Vec3 direction,
    float inputMagnitude,
    const MovementTuning& tuning,
    float fixedDeltaSeconds) {
    const float speed = horizontalSpeed(velocity);
    if (speed <= 0.001F || direction.lengthSquared() <= 0.0001F) {
        return velocity;
    }

    const auto currentDirection = normalizedOrZero(horizontalVelocity(velocity));
    const float alignment = dotHorizontal(currentDirection, direction);
    if (alignment <= 0.0F) {
        return accelerateAlongDirection(
            velocity,
            direction,
            tuning.airMaxSpeed * inputMagnitude,
            tuning.airCounterAcceleration,
            fixedDeltaSeconds);
    }

    const float control = clamp01(tuning.airControl * inputMagnitude * inputMagnitude * fixedDeltaSeconds);
    const auto controlledDirection = normalizedOrZero(currentDirection + ((direction - currentDirection) * control));
    velocity.x = controlledDirection.x * speed;
    velocity.z = controlledDirection.z * speed;
    return velocity;
}

} // namespace nemisis::movement::locomotion
