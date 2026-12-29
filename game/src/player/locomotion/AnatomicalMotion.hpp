#pragma once

#include "../PlayerPoseMath.hpp"
#include "DirectionalGaits.hpp"
#include "nemisis/player/PlayerAnimation.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player::pose_detail {

[[nodiscard]] inline float eased(float x) {
    const float t = std::clamp(x, 0.F, 1.F);
    return t * t * (3.F - 2.F * t);
}

// The motion capture supplies a phase and shape, never a world trajectory.
// The motor and the network renderer already own travel and contact timing.
struct LoadTransfer {
    float drive{};
    float braking{};
    float impulse{};
    float stance{};
    float angle{};
    float span{};
    novacore::math::Vec3 heading{0, 0, 1};
    RecordedGait gait{};
};

[[nodiscard]] inline float cyclePhase(float radians) {
    const float step = radians / (2.F * std::numbers::pi_v<float>);
    return step - std::floor(step);
}

[[nodiscard]] inline RecordedGait blendStride(const RecordedGait& a, const RecordedGait& b, float weight) {
    return {std::lerp(a.leftKneeDegrees, b.leftKneeDegrees, weight),
            std::lerp(a.rightKneeDegrees, b.rightKneeDegrees, weight),
            std::lerp(a.leftContact, b.leftContact, weight),
            std::lerp(a.rightContact, b.rightContact, weight),
            std::lerp(a.pelvisLiftMeters, b.pelvisLiftMeters, weight),
            std::lerp(a.pelvisYawDegrees, b.pelvisYawDegrees, weight),
            std::lerp(a.chestYawDegrees, b.chestYawDegrees, weight)};
}

// All profiles start at left strike. Use the filtered motor heading without
// normalizing through zero on a reversal. At zero speed the retained phase
// still determines which knee receives the braking load.
[[nodiscard]] inline RecordedGait directionalGait(float phase, Vec3 heading, float speed) {
    const float run = eased((speed - 2.8F) / 4.2F);
    auto gait = recordedGait(phase);
    if (run > 0.F) gait = blendStride(gait, sampleGait(cycles::forwardRun, phase), run);
    const auto mix = [&](const auto& walk, const auto& fast, float weight) {
        auto source = sampleGait(walk, phase);
        if (run > 0.F) source = blendStride(source, sampleGait(fast, phase), run);
        gait = blendStride(gait, source, weight);
    };
    // Squared axis weights give the two relevant recordings equal weight
    // on a diagonal and fade the side-specific channels before changing side.
    const float side = std::min(1.F, heading.x * heading.x);
    if (heading.z < 0.F && side < 1.F)
        mix(cycles::backWalk, cycles::backRun, std::min(1.F, heading.z * heading.z / (1.F - side)));
    if (heading.x > 0.F) mix(cycles::leftWalk, cycles::leftRun, side);
    if (heading.x < 0.F) mix(cycles::rightWalk, cycles::rightRun, side);
    return gait;
}

[[nodiscard]] inline LoadTransfer sampleLoad(const CharacterAnimationFrame& frame) {
    const float phase = cyclePhase(frame.gaitPhase);
    const float grounded = 1.F - std::clamp(std::max({frame.slideAlpha, frame.airborneAlpha,
        frame.wallRunAlpha, frame.mantleAlpha, frame.landAlpha}), 0.F, 1.F);
    const auto& step = frame.step;
    // Static previews have no preceding velocity sample.
    const float speed = frame.simulationTick ? step.speed : std::clamp(frame.stride01, 0.F, 1.F) * 9.F;
    const float drive = frame.simulationTick ? step.drive : eased(speed / 1.6F) * grounded;
    const auto heading = frame.simulationTick ? step.heading :
        unit({-frame.locomotionRight, 0, frame.locomotionForward});
    const float span = 2.F * std::numbers::pi_v<float> * speed /
        gaitRadiansPerSecond(speed, movement::MovementMode::Grounded);
    return {drive, step.braking, step.impulse, grounded, phase, span, heading, directionalGait(phase, heading, speed)};
}

// Shape a clavicle swing in the chest frame. The two sides of the Project
// skeleton both point down local +Y, but are mirrored about model X.
// Keep the sight and mount (siblings of the clavicles) out of this layer.
[[nodiscard]] inline novacore::math::Quat clavicleSwing(
    const CharacterAnimationFrame& frame, const LoadTransfer& load, float pitch, bool support, bool observer) {
    const float side = support ? 1.F : -1.F;
    const float aim = std::clamp(frame.adsAlpha, 0.F, 1.F);
    const float charge = std::max(frame.slideAlpha, frame.crouchAlpha * .6F);
    const float exchange = std::clamp(frame.reloadAlpha + frame.platformThrowAlpha + frame.wallRunAlpha, 0.F, 1.F);
    const float free = 1.F - exchange;
    // At full ADS the stock is seated. Retain the calibrated sight-side
    // shoulder rhythm while the lower body keeps its directional cycle.
    const auto shoulder = aim > 0.F ? blendStride(load.gait, recordedGait(load.angle), aim) : load.gait;
    const float yaw = std::clamp(shoulder.chestYawDegrees - shoulder.pelvisYawDegrees, -22.F, 22.F);
    const float twist = yaw * load.drive * (observer ? .22F : .15F) * (1.F - .65F * aim);
    const float lift = shoulder.pelvisLiftMeters * load.drive * 24.F;
    const float settle = .52F * frame.idleBreath01 + .18F * std::sin(frame.variationPhase) * (1.F - aim);
    const float rise = std::sin(std::clamp(pitch, -88.F, 88.F) * (std::numbers::pi_v<float> / 180.F));
    const float catchSide = frame.shoulderLoad();
    const float elevation = (rise * (1.3F + aim) + .5F * charge + settle + lift - side * catchSide * 1.25F +
                             .65F * load.braking + .55F * load.impulse) * free;
    const float transport = (support ? .32F : .82F) * load.impulse + 1.15F * load.braking;
    const float protract = side * transport - load.heading.x * load.drive * .8F +
        1.6F * catchSide * (1.F - .75F * aim);
    // The swivel follows elevation, but saturates before the scapula crowds the neck.
    const float swivel = std::clamp(twist + protract, -4.F, 4.F) * free;
    constexpr float half = std::numbers::pi_v<float> / 360.F;
    return novacore::animation::normalize({-.24F * elevation * half, swivel * half,
                                          side * std::clamp(elevation, -3.F, 3.F) * half, 1.F});
}

struct BentLeg {
    novacore::math::Vec3 upper;
    novacore::math::Vec3 lower;
};

// Project onto the feasible two-segment annulus before solving. Compression
// and lateral load narrow the flexion envelope. A positive forward pole
// prevents the knee from switching sides as the boot crosses the hip line.
[[nodiscard]] inline BentLeg bendLeg(novacore::math::Vec3 span, float thigh, float shin,
                                     novacore::math::Vec3 forward, float side, float load, float lateral) {
    using novacore::math::Vec3;
    const auto distance = std::sqrt(span.lengthSquared());
    const auto axis = distance > 1.e-5F && std::isfinite(distance) ? span * (1.F / distance) : Vec3{0,-1,0};
    const float stance = std::clamp(load, 0.F, 1.F);
    const float shear = std::clamp(side * lateral, -1.F, 1.F);
    constexpr float deg = std::numbers::pi_v<float> / 180.F;
    // These are rig envelopes, not clinical joint limits.
    const auto reach = [&](float angle) {
        return std::sqrt(std::max(0.F, thigh * thigh + shin * shin + 2.F * thigh * shin * std::cos(angle * deg)));
    };
    const float shortest = reach(145.F - 12.F * stance - 7.F * std::abs(shear));
    const float longest = reach(8.F + 3.F * stance);
    const float d = std::clamp(std::isfinite(distance) ? distance : longest, shortest, longest);
    const float along = (thigh * thigh - shin * shin + d * d) / (2.F * d);
    const float bend = std::sqrt(std::max(0.F, thigh * thigh - along * along));
    const float outside = .13F + .15F * (bend / thigh) + .08F * shear * stance;
    forward.x += side * outside;
    auto pole = unit(forward - axis * dot(forward, axis));
    if (pole.lengthSquared() < .5F) pole = unit(cross(axis, {side,0,0}));
    const auto knee = axis * along + pole * bend;
    return {knee, axis * d - knee};
}

// Rotate the boot only in flight. At contact the reference sole is flat,
// even when the retargeted knee signal has not returned to its neutral value.
struct SwingFoot {
    float height;
    float pitch;
};
[[nodiscard]] inline SwingFoot swingFoot(float swing, float kneeDegrees, float clearance, float speed) {
    const float sine = std::sin(std::numbers::pi_v<float> * std::clamp(swing, 0.F, 1.F));
    // The heel rolls before the ankle clears the floor, then the heel
    // lands before the forefoot. Keep height tangent to the ground.
    const float roll = sine * speed;
    const float flexion = eased((kneeDegrees - 12.F) / 50.F);
    const float rocker = std::lerp(11.F, -15.F, eased((swing - .18F) / .56F));
    return {clearance * roll * sine * (.84F + .36F * flexion), roll * rocker * (.65F + .45F * flexion)};
}

} // namespace nemisis::player::pose_detail
