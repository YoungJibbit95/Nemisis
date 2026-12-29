#include "nemisis/player/PlayerAnimation.hpp"
#include "locomotion/CombatCarry.hpp"
#include "locomotion/TraversalMotion.hpp"
#include "locomotion/CarryMotion.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player {

namespace {

constexpr float kPi = 3.1415926535F;
constexpr float kTwoPi = kPi * 2.0F;
constexpr float kRadiansToDegrees = 180.0F / kPi;
constexpr float kDegreesToRadians = kPi / 180.0F;
constexpr float kFireKickDurationSeconds = 0.105F;
constexpr float kRifleRecoverySeconds = .28F;
constexpr float kLandDurationSeconds = 0.24F;

[[nodiscard]] constexpr std::size_t boneIndex(CharacterBone bone) {
    return static_cast<std::size_t>(bone);
}

[[nodiscard]] constexpr std::size_t socketIndex(CharacterSocket socket) {
    return static_cast<std::size_t>(socket);
}

[[nodiscard]] float finiteOr(float value, float fallback = 0.0F) {
    return std::isfinite(value) ? value : fallback;
}

[[nodiscard]] float clamp01(float value) {
    return std::clamp(finiteOr(value), 0.0F, 1.0F);
}

[[nodiscard]] float approach(float current, float target, float rate, float deltaSeconds) {
    const float maxStep = std::max(0.0F, finiteOr(rate)) * std::max(0.0F, finiteOr(deltaSeconds));
    if (current < target) {
        return std::min(target, current + maxStep);
    }
    return std::max(target, current - maxStep);
}

[[nodiscard]] float consumeTimer(float value, float deltaSeconds) {
    return std::max(0.0F, finiteOr(value) - std::max(0.0F, finiteOr(deltaSeconds)));
}

[[nodiscard]] float wrapPhase(float phase) {
    phase = std::fmod(finiteOr(phase), kTwoPi);
    return phase < 0.0F ? phase + kTwoPi : phase;
}

[[nodiscard]] float wrap01(float value) {
    value = std::fmod(finiteOr(value), 1.0F);
    return value < 0.0F ? value + 1.0F : value;
}

[[nodiscard]] float smoothstep01(float value) {
    value = clamp01(value);
    return value * value * (3.0F - (2.0F * value));
}

[[nodiscard]] float ease(float value, float start, float end) {
    return smoothstep01((value - start) / (end - start));
}

// Sample in seconds from the fire marker. A render-only evaluation, a
// repeated snapshot and a low-rate observer must not integrate extra kicks.
[[nodiscard]] RifleShot sampleRifleShot(const CharacterAnimationState& state) {
    if (state.shotRemaining <= 0.F) return {};
    const auto& start = state.shotStart;
    const float t = kRifleRecoverySeconds - state.shotRemaining;
    const float load = start.burst;
    const auto pulse = [t](float from, float peak, float attack, float hold, float end) {
        return std::lerp(from, peak, ease(t, 0.F, attack)) * (1.F - ease(t, hold, end));
    };
    // The trigger stays back through consecutive rounds. The stock loads
    // the shoulder before the remaining fingers tighten. Let the body
    // follow through after the separate 105 ms sight correction has ended.
    return {
        pulse(start.trigger, 1.F, .012F, .085F + .025F * load, .172F + .030F * load),
        pulse(start.squeeze, .84F + .16F * load, .045F, .070F, .200F + .052F * load),
        pulse(start.shoulder, .88F + .12F * load, .032F, .036F, .134F + .045F * load),
        start.rebound * (1.F - ease(t, 0.F, .045F)) +
            ease(t, .062F, .116F) * (1.F - ease(t, .116F, .212F + .055F * load)),
        load * (1.F - ease(t, .120F, kRifleRecoverySeconds))
    };
}

void beginRifleShot(CharacterAnimationState& state) {
    // Only the local fire result or the observer's unpresented fire marker
    // can start a pulse. A restored weapon's shot counter is not an event.
    auto incoming = sampleRifleShot(state);
    const float interval = kRifleRecoverySeconds - state.shotRemaining;
    const float rapid = 1.F - ease(interval, .115F, .245F);
    incoming.burst = clamp01(incoming.burst + .42F * rapid);
    incoming.trigger = std::max(incoming.trigger, .74F);
    incoming.squeeze = std::max(incoming.squeeze, .12F);
    incoming.shoulder = std::max(incoming.shoulder, .08F);
    state.shotStart = incoming;
    state.shotRemaining = kRifleRecoverySeconds;
}

[[nodiscard]] float horizontalSpeed(novacore::math::Vec3 velocity) {
    const float x = finiteOr(velocity.x);
    const float z = finiteOr(velocity.z);
    return std::sqrt((x * x) + (z * z));
}

[[nodiscard]] novacore::math::Vec3 normalizedHorizontal(
    novacore::math::Vec3 value,
    novacore::math::Vec3 fallback) {
    const float length = horizontalSpeed(value);
    if (length <= 0.0001F) {
        const float fallbackLength = horizontalSpeed(fallback);
        if (fallbackLength <= 0.0001F) {
            return {0.0F, 0.0F, 1.0F};
        }
        return {fallback.x / fallbackLength, 0.0F, fallback.z / fallbackLength};
    }
    return {value.x / length, 0.0F, value.z / length};
}

[[nodiscard]] float dotHorizontal(novacore::math::Vec3 lhs, novacore::math::Vec3 rhs) {
    return (finiteOr(lhs.x) * finiteOr(rhs.x)) + (finiteOr(lhs.z) * finiteOr(rhs.z));
}

[[nodiscard]] float cueAlpha(float remaining, float duration) {
    return duration > 0.0F ? clamp01(remaining / duration) : 0.0F;
}

[[nodiscard]] bool isGroundedLike(movement::MovementMode mode) {
    return mode == movement::MovementMode::Grounded ||
        mode == movement::MovementMode::Sliding;
}

[[nodiscard]] bool isAirborneLike(movement::MovementMode mode) {
    return mode == movement::MovementMode::Airborne ||
        mode == movement::MovementMode::Dashing ||
        mode == movement::MovementMode::WallRunning;
}

[[nodiscard]] bool hasMeasuredSupport(const CharacterAnimationInput& input) {
    return std::isfinite(input.landingSpeed) && input.landingSpeed >= 0.0F;
}

[[nodiscard]] bool isLoopingClip(CharacterAnimationClip clip) {
    return clip == CharacterAnimationClip::Idle ||
        clip == CharacterAnimationClip::Walk ||
        clip == CharacterAnimationClip::Sprint ||
        clip == CharacterAnimationClip::Crouch ||
        clip == CharacterAnimationClip::Airborne ||
        clip == CharacterAnimationClip::Fall ||
        clip == CharacterAnimationClip::WallRun ||
        clip == CharacterAnimationClip::Ads;
}

[[nodiscard]] float clipDurationSeconds(CharacterAnimationClip clip) {
    switch (clip) {
    case CharacterAnimationClip::Idle:
        return 2.40F;
    case CharacterAnimationClip::Walk:
        return 0.82F;
    case CharacterAnimationClip::Sprint:
        return 0.58F;
    case CharacterAnimationClip::Crouch:
        return 1.05F;
    case CharacterAnimationClip::Slide:
        return 0.65F;
    case CharacterAnimationClip::Jump:
        return 0.42F;
    case CharacterAnimationClip::Airborne:
        return 0.90F;
    case CharacterAnimationClip::Fall:
        return 0.72F;
    case CharacterAnimationClip::Land:
        return kLandDurationSeconds;
    case CharacterAnimationClip::WallRun:
        return 0.68F;
    case CharacterAnimationClip::Mantle:
        return 0.80F;
    case CharacterAnimationClip::Reload:
        return 1.0F;
    case CharacterAnimationClip::Ads:
        return 0.18F;
    case CharacterAnimationClip::Fire:
        return kFireKickDurationSeconds;
    }
    return 1.0F;
}

[[nodiscard]] float normalizedClipTime(CharacterAnimationClip clip, float elapsedSeconds) {
    const float duration = std::max(0.001F, clipDurationSeconds(clip));
    const float normalized = std::max(0.0F, finiteOr(elapsedSeconds)) / duration;
    return isLoopingClip(clip) ? wrap01(normalized) : clamp01(normalized);
}

[[nodiscard]] CharacterClipPhase playbackPhase(CharacterAnimationClip clip, float normalizedTime) {
    if (isLoopingClip(clip)) {
        return CharacterClipPhase::Loop;
    }
    if (normalizedTime < 0.20F) {
        return CharacterClipPhase::Enter;
    }
    if (normalizedTime >= 0.82F) {
        return CharacterClipPhase::Exit;
    }
    return CharacterClipPhase::Loop;
}

[[nodiscard]] CharacterAnimationClip chooseLocomotionClip(
    const CharacterAnimationInput& input,
    const CharacterAnimationState& state) {
    if (input.movementMode == movement::MovementMode::Mantling) {
        return CharacterAnimationClip::Mantle;
    }
    if (input.movementMode == movement::MovementMode::WallRunning) {
        return CharacterAnimationClip::WallRun;
    }
    if (input.movementMode == movement::MovementMode::Sliding) {
        return CharacterAnimationClip::Slide;
    }
    if (input.movementMode == movement::MovementMode::Airborne ||
        input.movementMode == movement::MovementMode::Dashing) {
        if (input.velocity.y > 0.35F) {
            return CharacterAnimationClip::Jump;
        }
        if (input.velocity.y < -0.35F) {
            return CharacterAnimationClip::Fall;
        }
        return CharacterAnimationClip::Airborne;
    }
    // The full authored catch reads too heavy for a curb or shallow drop.
    if (state.landSeconds > 0.0F && state.landStrength >= 0.55F) {
        return CharacterAnimationClip::Land;
    }
    if (input.crouchHeld) {
        return CharacterAnimationClip::Crouch;
    }
    if (input.speed01 >= 0.68F || input.tacticalSprintHeld) {
        return CharacterAnimationClip::Sprint;
    }
    if (input.speed01 >= 0.10F || horizontalSpeed(input.velocity) > 0.32F) {
        return CharacterAnimationClip::Walk;
    }
    return CharacterAnimationClip::Idle;
}

[[nodiscard]] CharacterAnimationClip chooseUpperBodyClip(
    const CharacterAnimationInput& input,
    float fireAlpha) {
    if (input.weapon.reloading) {
        return CharacterAnimationClip::Reload;
    }
    if (fireAlpha > 0.0F) {
        return CharacterAnimationClip::Fire;
    }
    if (input.adsHeld || input.weapon.adsAlpha > 0.62F) {
        return CharacterAnimationClip::Ads;
    }
    return CharacterAnimationClip::Idle;
}

[[nodiscard]] float locomotionAlphaFor(CharacterAnimationClip clip, const CharacterAnimationInput& input) {
    switch (clip) {
    case CharacterAnimationClip::Idle:
        return 1.0F - clamp01(input.speed01 * 3.0F);
    case CharacterAnimationClip::Walk:
        return clamp01(input.speed01 * 1.4F);
    case CharacterAnimationClip::Sprint:
        return clamp01((input.speed01 - 0.55F) / 0.45F);
    case CharacterAnimationClip::Crouch:
    case CharacterAnimationClip::Jump:
    case CharacterAnimationClip::Fall:
    case CharacterAnimationClip::Land:
    case CharacterAnimationClip::Slide:
    case CharacterAnimationClip::Airborne:
    case CharacterAnimationClip::WallRun:
    case CharacterAnimationClip::Mantle:
        return 1.0F;
    case CharacterAnimationClip::Reload:
    case CharacterAnimationClip::Ads:
    case CharacterAnimationClip::Fire:
        return 0.0F;
    }
    return 0.0F;
}

[[nodiscard]] float upperBodyAlphaFor(
    CharacterAnimationClip clip,
    const CharacterAnimationInput& input,
    float fireAlpha) {
    switch (clip) {
    case CharacterAnimationClip::Reload:
        return input.weapon.reloading ? 1.0F : 0.0F;
    case CharacterAnimationClip::Fire:
        return fireAlpha;
    case CharacterAnimationClip::Ads:
        return std::max(input.weapon.adsAlpha, input.adsHeld ? 0.85F : 0.0F);
    default:
        return 0.0F;
    }
}

[[nodiscard]] novacore::math::Vec3 makeVec(float x, float y, float z) {
    return novacore::math::Vec3{x, y, z};
}

[[nodiscard]] novacore::math::Quat multiply(
    novacore::math::Quat lhs,
    novacore::math::Quat rhs) {
    return {
        (lhs.w * rhs.x) + (lhs.x * rhs.w) + (lhs.y * rhs.z) - (lhs.z * rhs.y),
        (lhs.w * rhs.y) - (lhs.x * rhs.z) + (lhs.y * rhs.w) + (lhs.z * rhs.x),
        (lhs.w * rhs.z) + (lhs.x * rhs.y) - (lhs.y * rhs.x) + (lhs.z * rhs.w),
        (lhs.w * rhs.w) - (lhs.x * rhs.x) - (lhs.y * rhs.y) - (lhs.z * rhs.z),
    };
}

[[nodiscard]] novacore::math::Quat rotationDegrees(float pitch, float yaw, float roll) {
    const float halfPitch = finiteOr(pitch) * kDegreesToRadians * 0.5F;
    const float halfYaw = finiteOr(yaw) * kDegreesToRadians * 0.5F;
    const float halfRoll = finiteOr(roll) * kDegreesToRadians * 0.5F;
    const novacore::math::Quat x{std::sin(halfPitch), 0.0F, 0.0F, std::cos(halfPitch)};
    const novacore::math::Quat y{0.0F, std::sin(halfYaw), 0.0F, std::cos(halfYaw)};
    const novacore::math::Quat z{0.0F, 0.0F, std::sin(halfRoll), std::cos(halfRoll)};
    return multiply(multiply(y, x), z);
}

void pushEvent(
    CharacterAnimationState& state,
    CharacterAnimationEvent event,
    float normalizedTime,
    float weight = 1.0F) {
    if (state.eventCount >= state.events.size()) {
        return;
    }
    state.events[state.eventCount++] = CharacterAnimationEventMarker{
        event,
        clamp01(normalizedTime),
        clamp01(weight),
        state.simulationTick,
    };
}

[[nodiscard]] bool crossedLoopMarker(float previous, float advance, float marker) {
    const float before = std::floor(previous - marker);
    const float after = std::floor(previous + std::max(0.0F, advance) - marker);
    return after > before;
}

// Sample before advanceStep replaces the incoming world velocity. Both the
// owner and compact remote poses carry velocity, but only the owner has
// steering input, the slide timer and measured landing speed.
void advanceSlide(CharacterAnimationState& state, const CharacterAnimationInput& input,
                  float speed, float dt) {
    using Mode = movement::MovementMode;
    auto& load = state.slideLoad;
    if (input.movementMode != Mode::Sliding) {
        state.slideSeconds = state.slideSteering = 0.F;
        if (state.slideBlend <= .00001F) {
            load = {};
        } else {
            // Freeze the outgoing shape, then release on slideAlpha. The
            // jump or first running step can already point the other way.
            load.exit = ease(1.F - state.slideBlend, 0.F, .8F);
        }
        return;
    }

    const bool entry = state.previousMode != Mode::Sliding;
    const auto right = normalizedHorizontal(input.facingRight, {1, 0, 0});
    const float lateral = dotHorizontal(input.velocity, right) / std::max(speed, 1.F);
    const float before = horizontalSpeed(state.previousTravel);
    const float oldLateral = before > 1.F ? dotHorizontal(state.previousTravel, right) / before : lateral;
    const float midpoint = .5F * (lateral + oldLateral);
    state.slideSeconds += dt;
    load.speed = speed;
    load.drift = std::clamp(std::lerp(entry ? oldLateral : load.drift, midpoint, traversalResponse(dt)), -1.F, 1.F);
    load.exit = 0.F;
    const float contactAge = std::max(state.slideSeconds, kLandDurationSeconds - state.landSeconds);
    load.impact = state.contactImpact * (1.F - ease(contactAge, .085F, kLandDurationSeconds));
    load.settle = ease(state.slideSeconds, .045F, .225F);

    // Measure lateral acceleration from the change in *world* direction.
    // Project both headings onto today's right, so neither drag nor turning
    // only the view banks the shoulders. Filter twice to reject the remote
    // velocity quantizer (0.25 m/s). Exact constant-input response over dt.
    if (entry) load.turn = state.slideSteering = 0.F;
    if (dt > .00001F) {
        const float impulse = (lateral - oldLateral) * std::min(before, speed);
        const float fullSteer = movement::MovementTuning{}.slideSteeringAcceleration * dt;
        // A single diagonal quantization step can span several fast frames.
        const float limit = std::max(.36F, 2.F * fullSteer);
        const float target = std::clamp(impulse, -limit, limit) / fullSteer;
        const float time = 24.F * dt;
        const float decay = std::exp(-time);
        const float excess = state.slideSteering - target;
        load.turn = std::clamp(target + (load.turn - target + time * excess) * decay, -1.F, 1.F);
        state.slideSteering = target + excess * decay;
    }
}

// Keep support on the simulation sample. Local camera speed is filtered,
// remote speed isn't, and either renderer can skip or repeat a sample.
void advanceStep(CharacterAnimationState& state, const CharacterAnimationInput& input,
                 float speed, float dt, float fireAlpha) {
    if (dt <= 0.F) return;
    auto& step = state.step;
    const bool floor = input.movementMode == movement::MovementMode::Grounded;
    const bool slide = input.movementMode == movement::MovementMode::Sliding;
    const float response = 1.F - std::exp(-18.F * dt);
    const novacore::math::Vec3 travel{finiteOr(input.velocity.x), 0.F, finiteOr(input.velocity.z)};
    const auto incoming = state.previousTravel;
    const float before = horizontalSpeed(incoming);
    // Measure the loss along the incoming velocity, including a cut or
    // reversal at constant speed. Turning only the camera transfers no load.
    const float loss = before > .01F && (floor || slide) && isGroundedLike(state.previousMode)
        ? std::clamp((before - dotHorizontal(travel, incoming) / before) / 8.6F, 0.F, 1.F) : 0.F;
    // A unit stop peaks after 1/14 s. Integrate the impulse and its
    // signed support together so reversing direction cannot teleport
    // the stock or immediately swap the loaded shoulder.
    const float time = 14.F * dt;
    const float decay = std::exp(-time);
    state.stopImpulse += loss;
    state.stopSide += loss * step.support;
    const float gain = std::numbers::e_v<float> * time;
    step.braking = clamp01((step.braking + gain * state.stopImpulse) * decay);
    step.loadedSide = std::clamp((step.loadedSide + gain * state.stopSide) * decay, -step.braking, step.braking);
    state.stopImpulse *= decay;
    state.stopSide *= decay;
    state.previousTravel = travel;

    // A contact belongs to the last crossed half-cycle. Keep that boot
    // through the slide, flight and catch, including an interrupted exit.
    const float priorLead = step.lead;
    if (state.simulationTick == 1 || (floor && state.slideBlend == 0.F && state.airborneBlend == 0.F)) {
        step.lead = state.locomotionPhase < kPi ? 1.F : -1.F;
    }
    // Split a sample at the actual heel strike. Otherwise a 30 Hz
    // observer takes the entire frame on the new leg.
    if (priorLead != step.lead && state.simulationTick > 1 && speed > .1F) {
        const float after = std::min(dt, std::fmod(state.locomotionPhase, kPi) /
            gaitRadiansPerSecond(speed, input.movementMode));
        step.support = std::lerp(step.support, priorLead, 1.F - std::exp(-18.F * (dt - after)));
        step.support = std::lerp(step.support, step.lead, 1.F - std::exp(-18.F * after));
    } else {
        step.support = std::lerp(step.support, step.lead, response);
    }
    step.speed = std::lerp(step.speed, std::min(speed, 9.F), response);
    step.drive = std::lerp(step.drive, floor ? ease(speed, .1F, 1.6F) : 0.F, response);
    if (input.weapon.weaponId != "ar_01") {
        step.impulse = std::lerp(step.impulse, fireAlpha, 1.F - std::exp(-(fireAlpha > step.impulse ? 48.F : 13.F) * dt));
    }
    if (speed > .1F && (floor || slide)) {
        const auto forward = normalizedHorizontal(input.facingForward, {0, 0, 1});
        const auto right = normalizedHorizontal(input.facingRight, {1, 0, 0});
        const novacore::math::Vec3 direction{-dotHorizontal(travel, right) / speed, 0.F,
                                              dotHorizontal(travel, forward) / speed};
        step.heading = step.heading.lengthSquared() < 1.e-6F && step.drive < .5F
            ? direction : step.heading + (direction - step.heading) * response;
    }

    // A stationary landing has a full two-boot contact even on a soft
    // impact. Its release is independent of the shoulder compression.
    const bool catchFloor = floor && state.landSeconds > 0.F && speed < .1F;
    step.plant = approach(step.plant, catchFloor ? 1.F : 0.F, catchFloor ? 12.5F : 9.F, dt);
}

void updateClipState(
    CharacterAnimationClip desired,
    CharacterAnimationClip& active,
    CharacterAnimationClip& previous,
    float& elapsedSeconds,
    float& transitionAlpha,
    float transitionDurationSeconds,
    float deltaSeconds) {
    if (desired != active) {
        previous = active;
        active = desired;
        elapsedSeconds = 0.0F;
        transitionAlpha = 0.0F;
    } else {
        elapsedSeconds += deltaSeconds;
    }
    transitionAlpha = approach(
        transitionAlpha,
        1.0F,
        1.0F / std::max(0.001F, transitionDurationSeconds),
        deltaSeconds);
}

void setBone(
    CharacterSkeletonPose& pose,
    CharacterBone bone,
    CharacterBone parent,
    novacore::math::Vec3 translation,
    novacore::math::Quat rotation = {}) {
    pose.bones[boneIndex(bone)] = CharacterBonePose{
        bone,
        parent,
        CharacterPoseTransform{translation, rotation, {1.0F, 1.0F, 1.0F}},
    };
}

void setSocket(
    CharacterSkeletonPose& pose,
    CharacterSocket socket,
    CharacterBone parent,
    novacore::math::Vec3 translation,
    novacore::math::Quat rotation = {}) {
    pose.sockets[socketIndex(socket)] = CharacterSocketPose{
        socket,
        parent,
        CharacterPoseTransform{translation, rotation, {1.0F, 1.0F, 1.0F}},
    };
}

void buildSkeletonPose(CharacterAnimationFrame& frame, const CharacterAnimationInput& input) {
    const float gaitSin = std::sin(frame.gaitPhase);
    const float gaitCos = std::cos(frame.gaitPhase);
    const float moving = frame.stride01 * (1.0F - frame.landAlpha);
    const float legSwing = gaitSin * 28.0F * moving;
    const float armSwing = -legSwing * (1.0F - (frame.adsAlpha * 0.85F));
    const float crouch = frame.crouchAlpha;
    const float slide = frame.slideAlpha;
    const float mantle = frame.mantleAlpha;
    const float reloadArc = normalizedReloadArc(input.weapon, frame.reloadActionTime, frame.reloadAlpha,
                                                frame.simulationTick != 0);
    const float aimPitch = std::clamp(finiteOr(input.aimPitchDegrees), -85.0F, 85.0F) * frame.adsAlpha;
    const float aimYaw = std::clamp(finiteOr(input.aimYawDegrees), -90.0F, 90.0F) * frame.adsAlpha;
    const float lowerBodyPitch = (-15.0F * crouch) + (-26.0F * slide) + (9.0F * mantle);
    const float pelvisDrop = (-0.18F * crouch) + (-0.30F * slide) + (0.08F * frame.landAlpha);
    const float kneeBend = (32.0F * crouch) + (48.0F * slide) + (18.0F * frame.landAlpha);
    const float upperPitch = (aimPitch * 0.48F) + (frame.fireAlpha * -2.5F);
    const float upperYaw = (aimYaw * 0.55F) + (frame.turnLean * 3.0F);

    setBone(frame.pose, CharacterBone::Root, CharacterBone::Invalid, frame.thirdPersonBodyOffset,
        rotationDegrees(frame.thirdPersonBodyPitchDegrees, 0.0F, frame.thirdPersonBodyRollDegrees));
    setBone(frame.pose, CharacterBone::Pelvis, CharacterBone::Root, {0.0F, 0.92F + pelvisDrop, 0.04F * crouch},
        rotationDegrees(lowerBodyPitch, frame.turnLean * 4.0F, -frame.turnLean * 2.0F));
    setBone(frame.pose, CharacterBone::SpineLower, CharacterBone::Pelvis, {0.0F, 0.18F, 0.0F},
        rotationDegrees(upperPitch * 0.25F, upperYaw * 0.20F, -frame.wallRunLean * 3.0F));
    setBone(frame.pose, CharacterBone::SpineUpper, CharacterBone::SpineLower, {0.0F, 0.18F, 0.0F},
        rotationDegrees(upperPitch * 0.35F, upperYaw * 0.34F, -frame.wallRunLean * 4.0F));
    const auto load = motion::mountCarry(frame, 0.F);
    setBone(frame.pose, CharacterBone::Chest, CharacterBone::SpineUpper, {0.0F, 0.17F, 0.0F},
        rotationDegrees(upperPitch * 0.40F + .5F * load.pitchDegrees,
                        upperYaw * 0.46F + .55F * load.yawDegrees,
                        -frame.wallRunLean * 3.0F + .5F * load.rollDegrees));
    setBone(frame.pose, CharacterBone::Neck, CharacterBone::Chest, {0.0F, 0.16F, 0.0F},
        rotationDegrees(aimPitch * 0.12F, aimYaw * 0.12F, frame.wallRunLean * 2.0F));
    setBone(frame.pose, CharacterBone::Head, CharacterBone::Neck, {0.0F, 0.14F, 0.0F},
        rotationDegrees(aimPitch * 0.08F, aimYaw * 0.08F, 0.0F));

    setBone(frame.pose, CharacterBone::ClavicleLeft, CharacterBone::Chest, {-0.12F, 0.10F, 0.0F},
        rotationDegrees(.3F * load.pitchDegrees, -8.0F * frame.adsAlpha + .3F * load.yawDegrees,
                        -3.0F + .35F * load.rollDegrees));
    setBone(frame.pose, CharacterBone::UpperArmLeft, CharacterBone::ClavicleLeft, {-0.18F, 0.0F, 0.0F},
        rotationDegrees(armSwing - (36.0F * frame.adsAlpha) - (35.0F * reloadArc) - (78.0F * mantle), 0.0F, -8.0F));
    setBone(frame.pose, CharacterBone::ForearmLeft, CharacterBone::UpperArmLeft, {-0.25F, 0.0F, 0.0F},
        rotationDegrees(-42.0F * frame.adsAlpha - (28.0F * reloadArc) - (42.0F * mantle), 0.0F, 4.0F));
    setBone(frame.pose, CharacterBone::HandLeft, CharacterBone::ForearmLeft, {-0.22F, 0.0F, 0.0F},
        rotationDegrees(-8.0F * reloadArc, 0.0F, 12.0F * frame.energyPlatformAlpha));

    setBone(frame.pose, CharacterBone::ClavicleRight, CharacterBone::Chest, {0.12F, 0.10F, 0.0F},
        rotationDegrees(.3F * load.pitchDegrees, 8.0F * frame.adsAlpha + .3F * load.yawDegrees,
                        3.0F + .35F * load.rollDegrees));
    setBone(frame.pose, CharacterBone::UpperArmRight, CharacterBone::ClavicleRight, {0.18F, 0.0F, 0.0F},
        rotationDegrees(-armSwing - (32.0F * frame.adsAlpha) - (70.0F * mantle) - (3.0F * frame.fireAlpha), 0.0F, 8.0F));
    setBone(frame.pose, CharacterBone::ForearmRight, CharacterBone::UpperArmRight, {0.25F, 0.0F, 0.0F},
        rotationDegrees(-38.0F * frame.adsAlpha - (38.0F * mantle) - (4.0F * frame.fireAlpha), 0.0F, -4.0F));
    setBone(frame.pose, CharacterBone::HandRight, CharacterBone::ForearmRight, {0.22F, 0.0F, 0.0F},
        rotationDegrees(-2.0F * frame.fireAlpha, input.weapon.recoilYawOffsetDegrees * 0.25F, 0.0F));

    setBone(frame.pose, CharacterBone::ThighLeft, CharacterBone::Pelvis, {-0.10F, -0.05F, 0.0F},
        rotationDegrees(legSwing + kneeBend, 0.0F, 0.0F));
    setBone(frame.pose, CharacterBone::CalfLeft, CharacterBone::ThighLeft, {0.0F, -0.42F, 0.0F},
        rotationDegrees((-kneeBend * 1.35F) + std::max(0.0F, -gaitCos) * 12.0F * moving, 0.0F, 0.0F));
    setBone(frame.pose, CharacterBone::FootLeft, CharacterBone::CalfLeft, {0.0F, -0.42F, 0.05F},
        rotationDegrees(kneeBend * 0.35F, 0.0F, 0.0F));
    setBone(frame.pose, CharacterBone::ThighRight, CharacterBone::Pelvis, {0.10F, -0.05F, 0.0F},
        rotationDegrees(-legSwing + kneeBend, 0.0F, 0.0F));
    setBone(frame.pose, CharacterBone::CalfRight, CharacterBone::ThighRight, {0.0F, -0.42F, 0.0F},
        rotationDegrees((-kneeBend * 1.35F) + std::max(0.0F, gaitCos) * 12.0F * moving, 0.0F, 0.0F));
    setBone(frame.pose, CharacterBone::FootRight, CharacterBone::CalfRight, {0.0F, -0.42F, 0.05F},
        rotationDegrees(kneeBend * 0.35F, 0.0F, 0.0F));

    setSocket(frame.pose, CharacterSocket::Camera, CharacterBone::Head, {0.0F, 0.12F, 0.02F});
    setSocket(frame.pose, CharacterSocket::WeaponGrip, CharacterBone::HandRight, {0.02F, -0.02F, -0.06F},
        rotationDegrees(0.0F, 90.0F, 0.0F));
    setSocket(frame.pose, CharacterSocket::SupportHand, CharacterBone::HandLeft, {0.0F, -0.01F, -0.03F});
    setSocket(frame.pose, CharacterSocket::Muzzle, CharacterBone::HandRight, {0.03F, -0.02F, -0.72F});
    setSocket(frame.pose, CharacterSocket::FootLeft, CharacterBone::FootLeft, {0.0F, -0.02F, 0.10F});
    setSocket(frame.pose, CharacterSocket::FootRight, CharacterBone::FootRight, {0.0F, -0.02F, 0.10F});
}

void appendAdditiveLayer(
    CharacterAnimationFrame& frame,
    CharacterAnimationClip clip,
    CharacterPoseLayer layer,
    float weight,
    float normalizedTime) {
    if (weight <= 0.001F || frame.additiveLayerCount >= frame.additiveLayers.size()) {
        return;
    }
    frame.additiveLayers[frame.additiveLayerCount++] = {
        clip,
        layer,
        clamp01(weight),
        clamp01(normalizedTime),
    };
}

} // namespace

void resetCharacterAnimation(CharacterAnimationState& state) {
    const auto nextGeneration = state.poseGeneration + 1U;
    state = {};
    state.poseGeneration = nextGeneration;
}

void recordObservedRifleShot(CharacterAnimationState& state, float secondsSincePreviousShot) {
    // Measure the preceding impulse at this marker, not at the last draw.
    // This also preserves the load of several shots during a visibility gap.
    state.shotRemaining = consumeTimer(kRifleRecoverySeconds, secondsSincePreviousShot);
    beginRifleShot(state);
}

CharacterAnimationFrame updateCharacterAnimation(
    CharacterAnimationState& state,
    const CharacterAnimationInput& input) {
    const float dt = std::clamp(finiteOr(input.fixedDeltaSeconds), 0.0F, 0.10F);
    const bool groundedLike = isGroundedLike(input.movementMode);
    const float horizontal = horizontalSpeed(input.velocity);
    const float strideRate = gaitRadiansPerSecond(horizontal, input.movementMode);
    const float previousGait01 = wrap01(state.locomotionPhase / kTwoPi);
    const bool stepping = input.movementMode == movement::MovementMode::Grounded && horizontal > .1F;
    const float gaitAdvance01 = stepping ? (strideRate * dt) / kTwoPi : 0.F;

    if (!state.simulationTick) state.bobPhase = state.locomotionPhase;
    ++state.simulationTick;
    state.eventCount = 0U;
    state.bobPhase = wrapPhase(state.bobPhase + strideRate * dt);
    if (stepping) state.locomotionPhase = wrapPhase(state.locomotionPhase + strideRate * dt);
    state.idleBreathPhase = wrapPhase(state.idleBreathPhase + (1.45F * dt));
    // A smooth, deterministic variation in weight transfer. Never advance the
    // authoritative stride markers with this secondary motion.
    state.variationPhase = wrapPhase(state.variationPhase + (0.87F + 0.042F * horizontal) * dt);
    const bool throwing = input.movementTech.doubleJumpPlatformThrown || input.movementTech.energyPlatformInFlight;
    if (throwing && !state.wasThrowing) state.throwSeconds = kPlatformCastSeconds;
    state.wasThrowing = throwing;
    state.throwSeconds = consumeTimer(state.throwSeconds, dt);
    // A landing hold belongs to the contact that started it. Once a jump or
    // traversal leaves that contact, let the existing pose weight release.
    state.landSeconds = groundedLike ? consumeTimer(state.landSeconds, dt) : 0.0F;

    const bool measured = hasMeasuredSupport(input);
    const bool landing = groundedLike && (measured ? input.landingSpeed > 0.0F : isAirborneLike(state.previousMode));
    if (landing) {
        state.landSeconds = kLandDurationSeconds;
        const float impactSpeed = measured ? input.landingSpeed : std::abs(state.previousVerticalVelocity);
        const float impact = clamp01(impactSpeed / 12.0F);
        // The observer's vertical speed is already clipped on contact.
        // Extrapolate only an established descent over the missing interval.
        const float descent = std::max(0.F, -state.previousVerticalVelocity);
        state.contactImpact = measured ? impact : clamp01((descent + dt * state.observedFallAcceleration) / 12.F);
        state.landStrength = measured ? impact : 1.0F;
        pushEvent(state, CharacterAnimationEvent::Land, 0.0F, impact);
    }
    if (!measured && dt > 0.F && input.movementMode == movement::MovementMode::Airborne &&
        state.previousMode == movement::MovementMode::Airborne && state.previousVerticalVelocity < 0.F) {
        state.observedFallAcceleration = std::clamp(
            (state.previousVerticalVelocity - finiteOr(input.velocity.y)) / dt, 0.F, -movement::MovementTuning{}.gravity);
    } else {
        state.observedFallAcceleration = 0.F;
    }
    // A buffered contact jump can begin without a grounded frame. The
    // positive velocity change also identifies a real HoloStep lift.
    const bool launch = isGroundedLike(state.previousMode) || (measured &&
        (input.movementTech.wallJumpDetachTriggered ||
         (state.previousVerticalVelocity <= 0.0F && input.velocity.y >= 0.5F)));
    if (launch && input.movementMode == movement::MovementMode::Airborne &&
        input.velocity.y > 0.0F) {
        const float strength = measured ? clamp01(input.velocity.y / 8.0F) : 1.0F;
        pushEvent(state, CharacterAnimationEvent::JumpStart, 0.0F, strength);
    }
    if (isAirborneLike(state.previousMode) && isAirborneLike(input.movementMode) &&
        state.previousVerticalVelocity > 0.0F && input.velocity.y <= 0.0F) {
        pushEvent(state, CharacterAnimationEvent::Apex, 0.5F);
    }
    if (state.previousMode != movement::MovementMode::Sliding &&
        input.movementMode == movement::MovementMode::Sliding) {
        pushEvent(state, CharacterAnimationEvent::SlideStart, 0.0F);
    }
    if (state.previousMode != movement::MovementMode::WallRunning &&
        input.movementMode == movement::MovementMode::WallRunning) {
        pushEvent(state, CharacterAnimationEvent::WallRunStart, 0.0F);
    }
    if (state.previousMode == movement::MovementMode::WallRunning &&
        input.movementMode != movement::MovementMode::WallRunning) {
        pushEvent(state, CharacterAnimationEvent::WallRunEnd, 1.0F);
    }
    if (state.previousMode != movement::MovementMode::Mantling &&
        input.movementMode == movement::MovementMode::Mantling) {
        pushEvent(state, CharacterAnimationEvent::MantleReach, 0.0F);
    }
    if (input.movementMode == movement::MovementMode::Mantling &&
        state.previousMantleProgress01 < 0.45F && input.mantleProgress01 >= 0.45F) {
        pushEvent(state, CharacterAnimationEvent::MantlePull, input.mantleProgress01);
    }
    if (state.previousMode == movement::MovementMode::Mantling &&
        input.movementMode == movement::MovementMode::Grounded) {
        pushEvent(state, CharacterAnimationEvent::MantleComplete, 1.0F);
    }

    const bool changedWeapon = input.weapon.weaponId != state.previousWeaponId;
    if (changedWeapon) {
        state.equipLower = !state.previousWeaponId.empty() && !input.weapon.weaponId.empty() ? 1.0F : 0.0F;
        state.previousWeaponId = input.weapon.weaponId;
        state.fireKickSeconds = 0.0F;
        state.shotRemaining = 0.F;
        // The match may have recorded the new weapon's first shot before
        // this actor was visible enough to sample an equip pose.
        if (!input.useObservedShotAge) state.shotStart = {};
        state.step.impulse = 0.F;
        state.previousReloading = false;
        state.previousReloadProgress01 = 0.0F;
        state.reloadBlend = 0.0F;
        state.reloadActionTime = 0.0F;
    }
    const bool rifle = input.weapon.weaponId == "ar_01";
    if (input.useObservedShotAge) {
        const float age = input.weapon.timeSinceLastShotSeconds;
        state.fireKickSeconds = consumeTimer(kFireKickDurationSeconds, age);
        state.shotRemaining = rifle ? consumeTimer(kRifleRecoverySeconds, age) : 0.F;
        if (state.shotRemaining == 0.F) state.shotStart = {};
    } else {
        state.fireKickSeconds = input.weaponFired ? kFireKickDurationSeconds : consumeTimer(state.fireKickSeconds, dt);
        if (rifle) {
            state.shotRemaining = consumeTimer(state.shotRemaining, dt);
            if (input.weaponFired) beginRifleShot(state);
        }
    }
    if (input.weaponFired) {
        state.equipLower = 0.0F;
        pushEvent(state, CharacterAnimationEvent::Fire, 0.0F);
    }
    if (!state.previousReloading && input.weapon.reloading) {
        pushEvent(state, CharacterAnimationEvent::ReloadStart, 0.0F);
    }
    if (input.weapon.reloading && state.previousReloadProgress01 < 0.50F &&
        input.weapon.reloadProgress >= 0.50F) {
        pushEvent(state, CharacterAnimationEvent::ReloadInsert, 0.50F);
    }
    if (state.previousReloading && !input.weapon.reloading && input.weapon.reloadProgress >= 1.0F) {
        pushEvent(state, CharacterAnimationEvent::ReloadComplete, 1.0F);
    }
    const bool adsActive = input.adsHeld || input.weapon.adsAlpha > 0.50F;
    if (!state.previousAdsActive && adsActive) {
        pushEvent(state, CharacterAnimationEvent::AdsEnter, 0.0F);
    } else if (state.previousAdsActive && !adsActive) {
        pushEvent(state, CharacterAnimationEvent::AdsExit, 1.0F);
    }

    const float fireAlpha = clamp01(state.fireKickSeconds / kFireKickDurationSeconds);
    const CharacterAnimationClip desiredLocomotion = chooseLocomotionClip(input, state);
    const CharacterAnimationClip desiredUpperBody = chooseUpperBodyClip(input, fireAlpha);
    updateClipState(
        desiredLocomotion,
        state.locomotionClip,
        state.previousLocomotionClip,
        state.locomotionClipSeconds,
        state.locomotionTransitionAlpha,
        desiredLocomotion == CharacterAnimationClip::Land ? 0.055F : 0.11F,
        dt);
    updateClipState(
        desiredUpperBody,
        state.upperBodyClip,
        state.previousUpperBodyClip,
        state.upperBodyClipSeconds,
        state.upperBodyTransitionAlpha,
        desiredUpperBody == CharacterAnimationClip::Fire ? 0.025F : 0.08F,
        dt);

    if (stepping && desiredLocomotion != CharacterAnimationClip::Land) {
        const float weight = clamp01(input.speed01 * (desiredLocomotion == CharacterAnimationClip::Crouch ? 0.75F : 1.0F));
        if (crossedLoopMarker(previousGait01, gaitAdvance01, 0.0F)) {
            pushEvent(state, CharacterAnimationEvent::FootstepLeft, 0.0F, weight);
        }
        if (crossedLoopMarker(previousGait01, gaitAdvance01, 0.5F)) {
            pushEvent(state, CharacterAnimationEvent::FootstepRight, 0.5F, weight);
        }
    }

    const float adsTarget = (input.adsHeld || input.weapon.adsAlpha > 0.01F) ?
        std::max(input.weapon.adsAlpha, input.adsHeld ? 1.0F : 0.0F) : 0.0F;
    const float wallRunTarget = input.movementMode == movement::MovementMode::WallRunning ? 1.0F : 0.0F;
    const float mantleTarget = input.movementMode == movement::MovementMode::Mantling ? 1.0F : 0.0F;
    const float slideTarget = input.movementMode == movement::MovementMode::Sliding ? 1.0F : 0.0F;
    const float airborneTarget = isAirborneLike(input.movementMode) ? 1.0F : 0.0F;
    const float crouchTarget = input.crouchHeld && isGroundedLike(input.movementMode) ? 1.0F : 0.0F;
    // Transfer the impulse to the shoulders and release it before the end
    // of the stance. The authored clip can continue to settle the boots.
    const float landAge = kLandDurationSeconds - state.landSeconds;
    const float recovery = measured ? 1.0F - ease(landAge, 0.045F, 0.205F) : 1.0F;
    const float landTarget = state.landSeconds > 0.0F ? state.landStrength * recovery : 0.0F;
    const float turnTarget = std::clamp(finiteOr(input.turnDeltaDegrees) / 35.0F, -1.0F, 1.0F);

    // A cancelled exchange can leave the palm below the receiver. Keep
    // the existing withdrawal even when a shot arrives during the return.
    // A completed reload still hands the ready mount back immediately.
    const bool interrupt = rifle && !input.weapon.reloading && input.weapon.reloadProgress < 1.F;
    state.reloadBlend = advanceReloadExchange(state.reloadBlend, input.weapon, input.weaponFired && !interrupt, dt);
    if (input.weapon.reloading || input.weapon.reloadProgress >= 1.0F) {
        state.reloadActionTime = clamp01(input.weapon.reloadProgress);
    }
    if (!changedWeapon) {
        state.equipLower = approach(state.equipLower, 0.0F, adsActive ? 10.0F : 5.8F, dt);
    }
    // Do not reach back to a wall between rounds.
    // Only the part of the current sample after the hold can start a reach.
    const float released = kRifleRecoverySeconds - state.shotRemaining - (.12F + .02F * state.shotStart.burst);
    const bool firing = state.fireKickSeconds > 0.F || released < 0.F;
    // This carry also drives the eye branch. Keep its original timing.
    // Extended burst recovery belongs to the arm and weapon only.
    const bool sprinting = desiredLocomotion == CharacterAnimationClip::Sprint && !adsActive &&
        !input.weapon.reloading && state.fireKickSeconds == 0.0F;
    // The full-length rifle turns across the chest in a sprint. On the
    // ground give it one ready-up stroke, including a stop without ADS.
    // Other actions still take the hand back on their original schedule.
    const bool runningRifle = rifle &&
        input.movementMode == movement::MovementMode::Grounded && !input.weapon.reloading &&
        !changedWeapon && state.fireKickSeconds == 0.F;
    constexpr float rifleCarrySeconds = 0.18F;
    const float carryRate = runningRifle ? 1.F / rifleCarrySeconds : (sprinting ? 7.F : 12.F);
    const float incomingCarry = state.sprintCarry;
    state.sprintCarry = approach(state.sprintCarry, sprinting ? 1.F : 0.F, carryRate, dt);
    if (runningRifle && input.adsHeld) {
        // A faster kit can finish early. Consume the remaining carry here
        // so a quick ADS release cannot bring the sprint pose back.
        state.sprintCarry = std::min(state.sprintCarry, 1.F - clamp01(input.weapon.adsAlpha));
    }
    if (input.weapon.weaponId == "shotgun_01") {
        // Allow the long held rifle to settle after the gait cross-fade, with
        // a consistent shoulder and contact frame through deceleration.
        const float gaitCarry = ease(input.speed01, .10F, .48F);
        // At tactical takeoff the Run clip leads smoothed camera speed.
        // Let the weapon and shoulder follow the same incoming clip weight.
        const float startingSprint = sprinting && state.previousLocomotionClip == CharacterAnimationClip::Idle
            ? smoothstep01(state.locomotionTransitionAlpha) : 0.0F;
        const float carry = std::max(gaitCarry, startingSprint);
        if (carry >= state.breachCarryAlpha) {
            state.breachCarryAlpha = carry;
            state.breachCarryHoldSeconds = .23F;
        } else if (state.breachCarryHoldSeconds > 0.0F) {
            state.breachCarryHoldSeconds = consumeTimer(state.breachCarryHoldSeconds, dt);
        } else {
            state.breachCarryAlpha = approach(state.breachCarryAlpha, carry, 5.5F, dt);
        }
    } else {
        state.breachCarryAlpha = 0.0F;
        state.breachCarryHoldSeconds = 0.0F;
    }
    state.adsBlend = approach(state.adsBlend, adsTarget, 9.5F, dt);
    // Keep an existing brace's withdrawal separate from permission to
    // acquire another one. Recoil pulses overlap during automatic fire.
    if (firing || input.weapon.reloading) {
        state.wallReachProgress = 0.F;
    } else {
        state.wallReachProgress = changedWeapon ? 1.F :
            approach(state.wallReachProgress, 1.F, 1.F / kRifleSupportReturnSeconds, std::min(dt, released));
    }
    state.wallRunBlend = approach(state.wallRunBlend, wallRunTarget, 8.0F, dt);
    if (wallRunTarget > 0.0F) {
        const float side = -dotHorizontal(input.movementTech.wallRunNormal, input.facingRight);
        // Observers have no local camera. Use the actual wall even with roll disabled.
        const float desiredSide = std::abs(side) > 0.05F ? std::copysign(1.0F, side) :
            std::clamp(finiteOr(input.cameraRollDegrees) / 14.0F, -1.0F, 1.0F);
        state.wallSide = state.previousMode != movement::MovementMode::WallRunning && state.wallRunBlend <= 8.0F * dt
            ? desiredSide : approach(state.wallSide, desiredSide, 12.0F, dt);
    }
    state.mantleBlend = approach(state.mantleBlend, mantleTarget, 10.0F, dt);
    const bool enteringSlide = state.slideBlend <= 0.F && slideTarget > 0.F;
    state.slideBlend = approach(state.slideBlend, slideTarget, 10.0F, dt);
    // A rifle already turned across the chest needs more time to turn
    // the palm from the fore-end to the ground. Keep the pelvis on its
    // original timing and take the reach duration from the entering pose.
    if (enteringSlide) {
        state.slideGripProgress = 0.F;
        state.slideReachSeconds = std::lerp(.10F, rifleCarrySeconds, ease(incomingCarry, .65F, 1.F));
    }
    const float reachSeconds = slideTarget > 0.F ? state.slideReachSeconds : kRifleSupportReturnSeconds;
    state.slideReachProgress = approach(state.slideReachProgress, slideTarget, 1.F / reachSeconds, dt);
    // Move the low hand and its carry together. Repeated recoil pulses must
    // neither restart the return nor reach back out between rounds.
    if (state.slideReachProgress <= .00001F) {
        state.slideReachProgress = 0.F;
        state.slideGripProgress = 0.F;
    } else if (changedWeapon && !enteringSlide) {
        state.slideGripProgress = 1.F;
    } else if (state.slideGripProgress > 0.F || fireAlpha > 0.F || input.weapon.reloading) {
        state.slideGripProgress = enteringSlide ? 1.F :
            approach(state.slideGripProgress, 1.F, 1.F / kRifleSupportReturnSeconds, dt);
    }
    // Letting go of ADS during recoil must not send a hand that's already
    // on the fore-end back toward the floor. Keep the prop's slower return.
    const float slideReach = smoothstep01(state.slideReachProgress) * (1.F - smoothstep01(state.slideGripProgress)) *
        (1.F - std::max(state.adsBlend, clamp01(input.weapon.adsAlpha)));
    state.slideSupportAlpha = state.slideGripProgress > 0.F
        ? std::min(state.slideSupportAlpha, slideReach) : slideReach;
    state.airborneBlend = approach(state.airborneBlend, airborneTarget, 8.0F, dt);
    state.crouchBlend = approach(state.crouchBlend, crouchTarget, 8.0F, dt);
    const float landBlendRate = landTarget > 0.0F || !groundedLike ? 16.0F : 7.0F;
    state.landBlend = approach(state.landBlend, landTarget, landBlendRate, dt);
    state.turnLean = approach(state.turnLean, turnTarget, 8.0F, dt);

    motion::advanceCarry(state.carry, input, state.wallSide, dt);
    advanceSlide(state, input, horizontal, dt);
    advanceStep(state, input, horizontal, dt, fireAlpha);
    state.previousMode = input.movementMode;
    state.previousVerticalVelocity = finiteOr(input.velocity.y);
    state.previousMantleProgress01 = clamp01(input.mantleProgress01);
    state.previousReloadProgress01 = clamp01(input.weapon.reloadProgress);
    state.previousReloading = input.weapon.reloading;
    state.previousAdsActive = adsActive;

    auto frame = evaluateCharacterAnimation(state, input);
    // Follow the same 20/s response as the traversal skeleton. Retain the
    // incoming motion across a push-off, landing or interrupted recovery.
    state.airborneCarry = std::lerp(state.airborneCarry, airborneCarryTarget(frame), traversalResponse(dt));
    frame.airborneCarry = state.airborneCarry;
    return frame;
}

CharacterAnimationFrame updateCharacterAnimation(
    CharacterAnimationState& state, const CharacterAnimationInput& input,
    const movement::PlayerMovementState& motion, const movement::MovementTuning& tuning) {
    using novacore::math::Vec3;
    const bool active = motion.mode == movement::MovementMode::Mantling && motion.mantleTimeRemaining > 0.F;
    if (!active && state.ledge.weight == 0.F && state.ledge.clearance == 0.F) {
        return updateCharacterAnimation(state, input);
    }
    auto sample = input;
    const float phase = active ? clamp01(motion.mantleProgressSeconds /
        std::max(.001F, tuning.mantleDurationSeconds)) : 0.F;
    sample.mantleProgress01 = phase;
    auto frame = updateCharacterAnimation(state, sample);
    auto& pose = state.ledge;
    const auto lip = motion.tech.mantleTargetPosition;
    const auto normal = motion.tech.mantleNormal;
    const float dt = std::clamp(finiteOr(input.fixedDeltaSeconds), 0.F, .1F);
    if (active && horizontalSpeed(normal) > .5F && std::isfinite(lip.y) &&
        (lip - motion.position).lengthSquared() < 36.F) {
        const auto forward = normalizedHorizontal(input.facingForward, {0, 0, 1});
        const auto local = [forward](Vec3 v) {
            return Vec3{v.x * forward.z - v.z * forward.x, v.y, dotHorizontal(v, forward)};
        };
        pose.edge = local(lip - motion.position);
        pose.forward = local(normalizedHorizontal(normal, {0, 0, -1})) * -1.F;
        pose.vault = lip.y > motion.mantleTargetPosition.y + .01F;
        pose.phase = phase;
        pose.roll = finiteOr(input.cameraRollDegrees);
        // The serialized progress is scaled to the base clip duration.
        // Recover elapsed motor time even when entering view mid-route.
        const float age = phase * motion.mantleTimeRemaining / std::max(.0001F, 1.F - phase);
        const float distance = dotHorizontal(pose.edge, pose.forward);
        const float face = ease(pose.forward.z, .35F, .8F);
        // A distant observer can first see the vault already in its rise.
        // Finish the reach before the apex even on that shorter approach.
        const float remainingRise = (lip.y - motion.mantleStartPosition.y) / std::max(1.F, tuning.jumpVelocity);
        const float reachTime = pose.vault ? std::clamp(1.25F * remainingRise, .10F, .13F) : .125F;
        const float reach = ease(age, 0.F, reachTime);
        const float push = pose.vault ? ease(.08F - distance, 0.F, 1.12F) : ease(phase, .54F, .93F);
        pose.brace = reach * (1.F - push) * face;
        pose.weight = (pose.vault ? reach : ease(age, 0.F, .105F)) *
            (1.F - ease(phase, pose.vault ? .63F : .68F, 1.F)) * face;
        pose.clearance = pose.vault ? 0.F : ease(age + dt, 0.F, .028F) *
            (1.F - ease(age, .055F, .15F));
        state.ledgeRelease = 0.F;
        frame.ledge = pose;
    } else if (pose.weight > 0.F || pose.clearance > 0.F) {
        // A cancelled sweep removes the collider immediately. Keep only
        // the outgoing pose in actor space, never a world-space attachment.
        state.ledgeRelease += dt;
        const float release = 1.F - ease(state.ledgeRelease, 0.F, .17F);
        if (release <= 0.F) pose = {};
        frame.ledge = pose;
        frame.ledge.weight *= release;
        frame.ledge.brace *= release;
        frame.ledge.clearance *= release;
    }
    return frame;
}

CharacterAnimationFrame evaluateCharacterAnimation(
    const CharacterAnimationState& state,
    const CharacterAnimationInput& input) {
    CharacterAnimationFrame frame{};
    const float fireAlpha = clamp01(state.fireKickSeconds / kFireKickDurationSeconds);
    const bool hasUpdatedState = state.simulationTick > 0U;
    frame.locomotionClip = hasUpdatedState ? state.locomotionClip : chooseLocomotionClip(input, state);
    frame.upperBodyClip = hasUpdatedState ? state.upperBodyClip : chooseUpperBodyClip(input, fireAlpha);
    frame.previousLocomotionClip = hasUpdatedState ? state.previousLocomotionClip : frame.locomotionClip;
    frame.previousUpperBodyClip = hasUpdatedState ? state.previousUpperBodyClip : frame.upperBodyClip;
    frame.locomotionAlpha = locomotionAlphaFor(frame.locomotionClip, input);
    frame.upperBodyAlpha = upperBodyAlphaFor(frame.upperBodyClip, input, fireAlpha);
    frame.gaitPhase = state.locomotionPhase;
    frame.bobPhase = state.bobPhase;
    frame.step = state.step;
    frame.rifleShot = sampleRifleShot(state);
    if (input.weapon.weaponId == "ar_01") frame.step.impulse = frame.rifleShot.shoulder;
    frame.stride01 = clamp01(input.speed01);
    frame.idleBreath01 = (std::sin(state.idleBreathPhase) * 0.5F) + 0.5F;
    frame.adsAlpha = std::max(state.adsBlend, clamp01(input.weapon.adsAlpha));
    frame.reloadAlpha = state.reloadBlend;
    frame.reloadActionTime = state.reloadActionTime;
    frame.equipLowerAlpha = state.equipLower;
    frame.sprintCarryAlpha = state.sprintCarry;
    frame.breachCarryAlpha = state.breachCarryAlpha;
    frame.fireAlpha = fireAlpha;
    frame.slideAlpha = smoothstep01(state.slideBlend);
    frame.slideLoad = state.slideLoad;
    frame.slideGripAlpha = smoothstep01(state.slideGripProgress);
    frame.slideSupportAlpha = state.slideSupportAlpha;
    frame.airborneAlpha = state.airborneBlend;
    frame.wallRunAlpha = smoothstep01(state.wallRunBlend);
    frame.wallReachAlpha = smoothstep01(state.wallReachProgress);
    frame.mantleAlpha = std::max(state.mantleBlend, clamp01(input.mantleProgress01));
    frame.crouchAlpha = state.crouchBlend;
    frame.landAlpha = state.landBlend;
    frame.jumpAlpha = input.movementMode == movement::MovementMode::Airborne ?
        clamp01((input.velocity.y + 0.35F) / 4.0F) : 0.0F;
    frame.fallAlpha = input.movementMode == movement::MovementMode::Airborne ?
        clamp01((-input.velocity.y + 0.35F) / 5.5F) : 0.0F;
    frame.airborneCarry = state.airborneCarry;
    frame.energyPlatformAlpha = cueAlpha(
        input.movementTech.energyPlatformSeconds,
        movement::kEnergyPlatformCueSeconds);
    frame.variationPhase = state.variationPhase;
    const float throwTime = 1.0F - clamp01(state.throwSeconds / kPlatformCastSeconds);
    frame.platformThrowPhase = platformCastPhase(throwTime);
    frame.platformThrowAlpha = ease(throwTime, 0.0F, .125F) *
        (1.0F - ease(throwTime, 0.34F, 1.0F)) * frame.airborneAlpha *
        (1.0F - std::max(frame.wallRunAlpha, frame.mantleAlpha));
    frame.gravityBootAlpha = std::max(
        cueAlpha(input.movementTech.gravityInverterGlowSeconds, movement::kGravityInverterGlowCueSeconds),
        input.movementTech.gravityInvertersActive ? 0.78F : 0.0F);
    frame.mantleReachAlpha = std::max(
        cueAlpha(input.movementTech.mantleReachSeconds, movement::kMantleReachCueSeconds),
        cueAlpha(input.movementTech.mantleClimbSeconds, movement::kMantleClimbCueSeconds));
    frame.locomotionTransitionAlpha = state.locomotionTransitionAlpha;
    frame.upperBodyTransitionAlpha = state.upperBodyTransitionAlpha;
    frame.turnLean = state.turnLean;
    frame.simulationTick = state.simulationTick;
    frame.poseGeneration = state.poseGeneration;
    frame.eventCount = std::min(state.eventCount, frame.events.size());
    std::copy_n(state.events.begin(), frame.eventCount, frame.events.begin());

    if (frame.locomotionClip == CharacterAnimationClip::Mantle) {
        frame.locomotionNormalizedTime = clamp01(input.mantleProgress01);
    } else if (frame.locomotionClip == CharacterAnimationClip::Walk ||
        frame.locomotionClip == CharacterAnimationClip::Sprint ||
        frame.locomotionClip == CharacterAnimationClip::Crouch) {
        frame.locomotionNormalizedTime = wrap01(state.locomotionPhase / kTwoPi);
    } else {
        frame.locomotionNormalizedTime = normalizedClipTime(frame.locomotionClip, state.locomotionClipSeconds);
    }
    if (frame.upperBodyClip == CharacterAnimationClip::Reload) {
        frame.upperBodyNormalizedTime = clamp01(input.weapon.reloadProgress);
    } else if (frame.upperBodyClip == CharacterAnimationClip::Fire) {
        frame.upperBodyNormalizedTime = 1.0F - fireAlpha;
    } else {
        frame.upperBodyNormalizedTime = normalizedClipTime(frame.upperBodyClip, state.upperBodyClipSeconds);
    }
    frame.locomotionPhase = playbackPhase(frame.locomotionClip, frame.locomotionNormalizedTime);
    frame.upperBodyPhase = playbackPhase(frame.upperBodyClip, frame.upperBodyNormalizedTime);

    const novacore::math::Vec3 movementDirection = normalizedHorizontal(input.velocity, input.facingForward);
    const novacore::math::Vec3 facingForward = normalizedHorizontal(input.facingForward, {0.0F, 0.0F, 1.0F});
    const novacore::math::Vec3 facingRight = normalizedHorizontal(input.facingRight, {1.0F, 0.0F, 0.0F});
    if (horizontalSpeed(input.velocity) > 0.001F) {
        frame.locomotionForward = std::clamp(dotHorizontal(movementDirection, facingForward), -1.0F, 1.0F);
        frame.locomotionRight = std::clamp(dotHorizontal(movementDirection, facingRight), -1.0F, 1.0F);
        frame.movementAngleDegrees = std::atan2(frame.locomotionRight, frame.locomotionForward) * kRadiansToDegrees;
    }

    appendAdditiveLayer(
        frame,
        CharacterAnimationClip::Ads,
        CharacterPoseLayer::UpperBody,
        frame.adsAlpha,
        frame.adsAlpha);
    appendAdditiveLayer(
        frame,
        CharacterAnimationClip::Fire,
        CharacterPoseLayer::Arms,
        frame.fireAlpha,
        1.0F - frame.fireAlpha);
    appendAdditiveLayer(
        frame,
        CharacterAnimationClip::Reload,
        CharacterPoseLayer::UpperBody,
        frame.reloadAlpha,
        clamp01(input.weapon.reloadProgress));

    const float gaitSin = std::sin(frame.swayPhase());
    const float gaitCos = std::cos(frame.swayPhase());
    const float groundedStride = isGroundedLike(input.movementMode) ? frame.stride01 : frame.stride01 * 0.35F;
    const float freeWeapon = 1.0F - (frame.adsAlpha * 0.78F);
    const float sprintAlpha = smoothstep01(frame.sprintCarryAlpha);
    const float reloadArc = normalizedReloadArc(input.weapon, frame.reloadActionTime, frame.reloadAlpha,
                                                frame.simulationTick != 0);
    const float mantleEase = smoothstep01(input.mantleProgress01);
    const float wallRunLean = state.wallSide * frame.wallRunAlpha;
    const float crouch = frame.crouchAlpha;
    const float land = frame.landAlpha;
    // A real impact loads the forearms less than the body. The aim pose
    // shares the same camera ray and keeps most of that motion in the legs.
    const float freeAim = 1.0F - frame.adsAlpha;
    const bool measured = hasMeasuredSupport(input);
    const float armImpact = measured ? landingCompression(frame) * freeAim : 0.0F;
    const float weaponImpact = measured ? land * freeAim : land;
    frame.wallRunLean = wallRunLean;

    frame.firstPersonWeaponOffset =
        makeVec(gaitSin * 0.012F * groundedStride, gaitCos * 0.010F * groundedStride, 0.0F) +
        makeVec(0.045F * sprintAlpha, -0.066F * sprintAlpha, -0.155F * sprintAlpha) * freeWeapon +
        makeVec(0.020F, -0.115F, -0.070F) * frame.slideAlpha * freeWeapon +
        makeVec(0.012F, -0.055F, -0.025F) * crouch * freeWeapon +
        makeVec(wallRunLean * 0.030F, -0.026F * frame.wallRunAlpha, -0.024F * frame.wallRunAlpha) * freeWeapon +
        makeVec(0.044F, -0.085F + (mantleEase * 0.145F), -0.110F) * frame.mantleAlpha * freeWeapon +
        makeVec(0.0F, -0.025F * weaponImpact, 0.018F * weaponImpact) +
        makeVec(0.0F, -0.120F * reloadArc, -0.018F * reloadArc) +
        makeVec(0.0F, 0.026F * frame.fireAlpha, -0.018F * frame.fireAlpha);

    frame.firstPersonArmsOffset =
        makeVec(gaitSin * 0.010F * groundedStride, gaitCos * 0.008F * groundedStride, 0.0F) +
        makeVec(0.038F * sprintAlpha, -0.056F * sprintAlpha, -0.100F * sprintAlpha) * freeWeapon +
        makeVec(0.020F, -0.090F, -0.052F) * frame.slideAlpha * freeWeapon +
        makeVec(0.010F, -0.045F, -0.020F) * crouch * freeWeapon +
        makeVec(wallRunLean * 0.024F, -0.020F * frame.wallRunAlpha, -0.020F * frame.wallRunAlpha) * freeWeapon +
        makeVec(0.024F, -0.035F + (mantleEase * 0.175F), -0.045F) * frame.mantleAlpha +
        makeVec(0.0F, -0.017F, 0.009F) * armImpact +
        makeVec(-0.048F * reloadArc, -0.110F * reloadArc, 0.0F) +
        makeVec(-0.040F * frame.energyPlatformAlpha, -0.035F * frame.energyPlatformAlpha, 0.030F * frame.energyPlatformAlpha);

    frame.firstPersonBodyOffset =
        makeVec(gaitSin * 0.012F * groundedStride, -0.020F * groundedStride, gaitCos * 0.008F * groundedStride) +
        makeVec(0.0F, -0.160F * frame.slideAlpha, -0.030F * frame.slideAlpha) +
        makeVec(0.0F, -0.090F * crouch, 0.025F * crouch) +
        makeVec(wallRunLean * 0.024F, -0.020F * frame.wallRunAlpha, 0.0F) +
        makeVec(0.0F, 0.050F * frame.mantleAlpha, -0.020F * frame.mantleAlpha);

    frame.rightHandLocalOffset =
        makeVec(0.110F, -0.112F, -0.170F) +
        makeVec(0.012F * gaitSin * groundedStride, -0.020F * reloadArc, 0.010F * frame.fireAlpha) +
        makeVec(0.010F * wallRunLean, 0.0F, -0.012F * frame.wallRunAlpha);
    frame.leftHandLocalOffset =
        makeVec(-0.185F, -0.120F, 0.145F) +
        makeVec(-0.020F * reloadArc, -0.025F * reloadArc, 0.035F * reloadArc) +
        makeVec(-0.058F * frame.energyPlatformAlpha, -0.050F * frame.energyPlatformAlpha, 0.065F * frame.energyPlatformAlpha) +
        makeVec(0.018F * wallRunLean, 0.0F, -0.010F * frame.wallRunAlpha);
    frame.supportElbowLocalOffset =
        makeVec(-0.260F, -0.185F, -0.030F) +
        makeVec(-0.040F * reloadArc, -0.060F * reloadArc, 0.020F * reloadArc) +
        makeVec(-0.030F * frame.mantleReachAlpha, 0.035F * frame.mantleReachAlpha, 0.060F * frame.mantleReachAlpha);

    frame.thirdPersonBodyOffset =
        makeVec(0.0F, 0.030F * frame.airborneAlpha, 0.0F) +
        makeVec(0.0F, -0.100F * frame.slideAlpha, 0.0F) +
        makeVec(0.0F, -0.070F * crouch, 0.020F * crouch) +
        makeVec(0.0F, -0.035F * land, 0.0F) +
        makeVec(0.0F, 0.090F * frame.mantleAlpha, 0.0F);

    frame.firstPersonWeaponYawAddDegrees =
        (gaitSin * 0.32F * groundedStride * freeWeapon) +
        (wallRunLean * 1.5F) -
        (reloadArc * 1.8F) +
        (frame.turnLean * 0.8F);
    frame.firstPersonWeaponPitchAddDegrees =
        (-4.8F * sprintAlpha * freeWeapon) -
        (6.8F * frame.slideAlpha * freeWeapon) -
        (2.5F * crouch * freeWeapon) -
        (7.0F * frame.mantleAlpha * freeWeapon) +
        (2.0F * weaponImpact) +
        (9.0F * reloadArc) +
        (input.weapon.recoilPitchOffsetDegrees * 0.34F) -
        (frame.fireAlpha * 1.8F);
    frame.firstPersonWeaponRollAddDegrees =
        (gaitSin * 1.1F * groundedStride * freeWeapon) +
        (4.4F * sprintAlpha * freeWeapon) -
        (7.2F * frame.slideAlpha * freeWeapon) +
        (wallRunLean * 5.4F) -
        (8.5F * reloadArc) +
        (frame.energyPlatformAlpha * 2.0F) +
        (frame.turnLean * 1.5F);

    frame.firstPersonArmsYawAddDegrees =
        (gaitSin * 0.22F * groundedStride) +
        (wallRunLean * 1.2F) -
        (reloadArc * 1.3F) +
        (frame.turnLean * 0.6F);
    frame.firstPersonArmsPitchAddDegrees =
        (-3.5F * sprintAlpha * freeWeapon) -
        (5.2F * frame.slideAlpha * freeWeapon) -
        (2.0F * crouch * freeWeapon) -
        (8.0F * frame.mantleAlpha * (1.0F - (mantleEase * 0.35F))) +
        (1.5F * armImpact) +
        (8.0F * reloadArc) -
        (frame.energyPlatformAlpha * 7.5F) -
        (frame.fireAlpha * 1.2F);
    frame.firstPersonArmsRollAddDegrees =
        (gaitSin * 0.95F * groundedStride) +
        (3.6F * sprintAlpha * freeWeapon) -
        (5.0F * frame.slideAlpha * freeWeapon) +
        (wallRunLean * 4.2F) -
        (11.5F * reloadArc) +
        (frame.energyPlatformAlpha * 5.0F) +
        (frame.turnLean * 1.2F);

    frame.firstPersonBodyPitchDegrees =
        (-6.0F * frame.slideAlpha) +
        (-3.0F * crouch) +
        (4.0F * frame.mantleAlpha) -
        (2.0F * frame.airborneAlpha) +
        (3.0F * land);
    // Positive wallRunLean denotes a wall on the right. With +Z forward,
    // negative model roll takes the shoulders left, away from that face.
    frame.firstPersonBodyRollDegrees =
        (-wallRunLean * 5.0F) +
        (gaitSin * 0.6F * groundedStride) +
        (frame.turnLean * 2.0F);
    frame.thirdPersonBodyPitchDegrees =
        (-10.0F * frame.slideAlpha) +
        (-5.0F * crouch) +
        (7.0F * frame.mantleAlpha) -
        (2.5F * frame.airborneAlpha) +
        (5.0F * land);
    frame.thirdPersonBodyRollDegrees =
        (-wallRunLean * 8.0F) +
        (gaitSin * 1.2F * groundedStride) +
        (frame.turnLean * 4.0F);

    motion::composeCarry(frame, state.carry, facingRight, facingForward);
    buildSkeletonPose(frame, input);
    return frame;
}

std::string_view characterAnimationClipName(CharacterAnimationClip clip) {
    switch (clip) {
    case CharacterAnimationClip::Idle: return "idle";
    case CharacterAnimationClip::Walk: return "walk";
    case CharacterAnimationClip::Sprint: return "sprint";
    case CharacterAnimationClip::Slide: return "slide";
    case CharacterAnimationClip::Airborne: return "airborne";
    case CharacterAnimationClip::WallRun: return "wallrun";
    case CharacterAnimationClip::Mantle: return "mantle";
    case CharacterAnimationClip::Reload: return "reload";
    case CharacterAnimationClip::Ads: return "ads";
    case CharacterAnimationClip::Fire: return "fire";
    case CharacterAnimationClip::Crouch: return "crouch";
    case CharacterAnimationClip::Jump: return "jump";
    case CharacterAnimationClip::Fall: return "fall";
    case CharacterAnimationClip::Land: return "land";
    }
    return "unknown";
}

std::string_view characterAnimationEventName(CharacterAnimationEvent event) {
    switch (event) {
    case CharacterAnimationEvent::FootstepLeft: return "footstep_left";
    case CharacterAnimationEvent::FootstepRight: return "footstep_right";
    case CharacterAnimationEvent::JumpStart: return "jump_start";
    case CharacterAnimationEvent::Apex: return "apex";
    case CharacterAnimationEvent::Land: return "land";
    case CharacterAnimationEvent::SlideStart: return "slide_start";
    case CharacterAnimationEvent::WallRunStart: return "wallrun_start";
    case CharacterAnimationEvent::WallRunEnd: return "wallrun_end";
    case CharacterAnimationEvent::MantleReach: return "mantle_reach";
    case CharacterAnimationEvent::MantlePull: return "mantle_pull";
    case CharacterAnimationEvent::MantleComplete: return "mantle_complete";
    case CharacterAnimationEvent::AdsEnter: return "ads_enter";
    case CharacterAnimationEvent::AdsExit: return "ads_exit";
    case CharacterAnimationEvent::Fire: return "fire";
    case CharacterAnimationEvent::ReloadStart: return "reload_start";
    case CharacterAnimationEvent::ReloadInsert: return "reload_insert";
    case CharacterAnimationEvent::ReloadComplete: return "reload_complete";
    }
    return "unknown";
}

std::string_view characterBoneName(CharacterBone bone) {
    switch (bone) {
    case CharacterBone::Root: return "root";
    case CharacterBone::Pelvis: return "pelvis";
    case CharacterBone::SpineLower: return "spine_lower";
    case CharacterBone::SpineUpper: return "spine_upper";
    case CharacterBone::Chest: return "chest";
    case CharacterBone::Neck: return "neck";
    case CharacterBone::Head: return "head";
    case CharacterBone::ClavicleLeft: return "clavicle_l";
    case CharacterBone::UpperArmLeft: return "upper_arm_l";
    case CharacterBone::ForearmLeft: return "forearm_l";
    case CharacterBone::HandLeft: return "hand_l";
    case CharacterBone::ClavicleRight: return "clavicle_r";
    case CharacterBone::UpperArmRight: return "upper_arm_r";
    case CharacterBone::ForearmRight: return "forearm_r";
    case CharacterBone::HandRight: return "hand_r";
    case CharacterBone::ThighLeft: return "thigh_l";
    case CharacterBone::CalfLeft: return "calf_l";
    case CharacterBone::FootLeft: return "foot_l";
    case CharacterBone::ThighRight: return "thigh_r";
    case CharacterBone::CalfRight: return "calf_r";
    case CharacterBone::FootRight: return "foot_r";
    case CharacterBone::Count:
    case CharacterBone::Invalid:
        break;
    }
    return "unknown";
}

std::string_view characterSocketName(CharacterSocket socket) {
    switch (socket) {
    case CharacterSocket::Camera: return "camera";
    case CharacterSocket::WeaponGrip: return "weapon_grip";
    case CharacterSocket::SupportHand: return "support_hand";
    case CharacterSocket::Muzzle: return "muzzle";
    case CharacterSocket::FootLeft: return "foot_l";
    case CharacterSocket::FootRight: return "foot_r";
    case CharacterSocket::Count: break;
    }
    return "unknown";
}

const CharacterBonePose* findCharacterBonePose(
    const CharacterSkeletonPose& pose,
    CharacterBone bone) {
    const std::size_t index = boneIndex(bone);
    return index < pose.bones.size() ? &pose.bones[index] : nullptr;
}

const CharacterSocketPose* findCharacterSocketPose(
    const CharacterSkeletonPose& pose,
    CharacterSocket socket) {
    const std::size_t index = socketIndex(socket);
    return index < pose.sockets.size() ? &pose.sockets[index] : nullptr;
}

bool hasCharacterAnimationEvent(
    const CharacterAnimationFrame& frame,
    CharacterAnimationEvent event) {
    const std::size_t count = std::min(frame.eventCount, frame.events.size());
    for (std::size_t index = 0U; index < count; ++index) {
        if (frame.events[index].event == event) {
            return true;
        }
    }
    return false;
}

} // namespace nemisis::player
