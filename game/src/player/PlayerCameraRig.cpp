#include "nemisis/player/PlayerCameraRig.hpp"
#include "locomotion/VelocityResponse.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "novacore/render/CameraProjection.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::player {

namespace {

constexpr float kPi = 3.14159265358979323846F;
constexpr float kCrouchedStrideScale = 0.55F;

[[nodiscard]] float clamp01(float value) {
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] float wrapDegrees(float value) {
    while (value >= 180.0F) {
        value -= 360.0F;
    }
    while (value < -180.0F) {
        value += 360.0F;
    }
    return value;
}

[[nodiscard]] float shortestAngleDelta(float from, float to) {
    return wrapDegrees(to - from);
}

[[nodiscard]] float smoothFactor(float sharpness, float dt) {
    if (sharpness <= 0.0F) {
        return 1.0F;
    }
    return 1.0F - std::exp(-sharpness * std::max(0.0F, dt));
}

[[nodiscard]] float lerp(float a, float b, float t) {
    return a + ((b - a) * t);
}

[[nodiscard]] novacore::math::Vec3 lerpVec3(novacore::math::Vec3 a, novacore::math::Vec3 b, float t) {
    return novacore::math::Vec3{
        lerp(a.x, b.x, t),
        lerp(a.y, b.y, t),
        lerp(a.z, b.z, t),
    };
}

[[nodiscard]] bool isSliding(movement::MovementMode mode) {
    return mode == movement::MovementMode::Sliding;
}

[[nodiscard]] bool isDashing(movement::MovementMode mode) {
    return mode == movement::MovementMode::Dashing;
}

[[nodiscard]] bool isAirborne(movement::MovementMode mode) {
    return mode == movement::MovementMode::Airborne;
}

[[nodiscard]] bool isWallRunning(movement::MovementMode mode) {
    return mode == movement::MovementMode::WallRunning;
}

[[nodiscard]] bool supported(movement::MovementMode mode) {
    return mode == movement::MovementMode::Grounded || isSliding(mode);
}

[[nodiscard]] float movementSpeed01(const CameraRigInput& input) {
    constexpr float kFastReferenceSpeed = 8.6F;
    return clamp01(cameraRigHorizontalSpeed(input.playerVelocity) / kFastReferenceSpeed);
}

[[nodiscard]] float aimFov(const CameraRigTuning& tuning, float ads) {
    return lerp(tuning.baseVerticalFovDegrees, tuning.baseVerticalFovDegrees * .82F, clamp01(ads));
}

[[nodiscard]] float targetFov(const CameraRigInput& input, const CameraRigTuning& tuning,
                              float speed01, float standingFraction) {
    // A held sprint key survives takeoff and sliding. Select a single
    // envelope per mode so that a faster stance never doubles the kick.
    const float sprint = input.tacticalSprintHeld ? tuning.tacticalSprintFovKickDegrees :
        (input.sprintHeld ? tuning.sprintFovKickDegrees : 0.0F);
    const float pace = speed01 * (2.0F - speed01);
    float kick = sprint * pace * standingFraction;
    if (isSliding(input.movementMode)) {
        kick = tuning.slideFovKickDegrees * pace;
    } else if (isDashing(input.movementMode)) {
        kick = tuning.dashFovKickDegrees;
    } else if (isWallRunning(input.movementMode)) {
        kick = tuning.wallRunFovKickDegrees * pace;
    } else if (isAirborne(input.movementMode)) {
        kick = tuning.airborneFovKickDegrees + 0.55F * sprint * pace;
    } else if (input.movementMode == movement::MovementMode::Mantling) {
        kick = 0.F;
    }
    // A fully aimed view has one magnification at every movement speed.
    return aimFov(tuning, input.weapon.adsAlpha) + kick * (1.F - clamp01(input.weapon.adsAlpha));
}

[[nodiscard]] float lateralVelocity(const CameraRigInput& input) {
    const auto right = viewVectors(input.authoredView).horizontalRight;
    return input.playerVelocity.x * right.x + input.playerVelocity.z * right.z;
}

[[nodiscard]] float wallBank(novacore::math::Vec3 normal, novacore::math::Vec3 right,
                             const CameraRigTuning& tuning, float motionScale) {
    // Bank away from the contact and through level when looking into the wall.
    const float side = std::clamp(-(normal.x * right.x + normal.z * right.z), -1.F, 1.F);
    const float reduced = 1.F - clamp01(motionScale);
    return tuning.wallRunRollDegrees * side * (1.F - reduced * reduced * reduced);
}

[[nodiscard]] float targetRoll(const CameraRigInput& input, const CameraRigTuning& tuning, float motionScale) {
    float target = 0.0F;
    if (isSliding(input.movementMode)) {
        target += tuning.slideRollDegrees;
    }
    if (isDashing(input.movementMode)) {
        const float direction = lateralVelocity(input) >= 0.0F ? 1.0F : -1.0F;
        target += tuning.dashRollDegrees * direction;
    }
    if (isWallRunning(input.movementMode)) {
        return wallBank(input.wallRunNormal, viewVectors(input.authoredView).horizontalRight, tuning, motionScale);
    }
    const float strafeSway = std::clamp(lateralVelocity(input) * 0.10F, -1.0F, 1.0F);
    target += strafeSway * tuning.velocitySwayDegrees;
    return target * motionScale;
}

// Carry angular velocity through a turn or a change of support.
[[nodiscard]] float advanceBank(float angle, float& velocity, float target, float dt, float limit) {
    constexpr float rate = 19.F;
    const float spring = velocity + rate * (angle - target);
    const float decay = std::exp(-rate * dt);
    const float next = target + (angle - target + spring * dt) * decay;
    velocity = std::clamp((velocity - rate * spring * dt) * decay, -limit, limit);
    return angle + std::clamp(next - angle, -limit * dt, limit * dt);
}

[[nodiscard]] novacore::math::Vec3 targetHeadBob(
    const CameraRigInput& input,
    const CameraRigTuning& tuning,
    float speed01,
    float phase,
    float standingFraction) {
    if (input.movementMode != movement::MovementMode::Grounded || speed01 <= 0.02F) {
        return {};
    }

    const bool sprinting = input.sprintHeld || input.tacticalSprintHeld;
    const float gaitAmplitude = sprinting
        ? std::lerp(tuning.bobWalkAmplitude, tuning.bobSprintAmplitude, standingFraction)
        : tuning.bobWalkAmplitude;
    const float amplitude = gaitAmplitude * std::lerp(kCrouchedStrideScale, 1.0F, standingFraction)
        * speed01 * (1.0F - 0.65F * clamp01(input.weapon.adsAlpha));
    const float stride = std::sin(phase);
    auto bob = viewVectors(input.authoredView).horizontalRight * (stride * amplitude * 0.38F);
    bob.y = stride * stride * amplitude;
    return bob;
}

[[nodiscard]] novacore::math::Vec3 targetWeaponSway(
    const CameraRigInput& input,
    const CameraRigTuning& tuning,
    float speed01,
    float lookYawVelocity,
    float lookPitchVelocity,
    float landingKick) {
    const float adsDamp = 1.0F - (std::clamp(input.weapon.adsAlpha, 0.0F, 1.0F) * 0.68F);
    const float lookX = std::clamp(
        lookYawVelocity * tuning.lookSwayHorizontalScale,
        -tuning.maxLookSwayMeters,
        tuning.maxLookSwayMeters);
    const float lookY = std::clamp(
        lookPitchVelocity * tuning.lookSwayVerticalScale,
        -tuning.maxLookSwayMeters,
        tuning.maxLookSwayMeters);
    return novacore::math::Vec3{
        (std::clamp(-lateralVelocity(input) * tuning.weaponSwayScale, -0.09F, 0.09F) + lookX) * adsDamp,
        ((isSliding(input.movementMode) ? -0.05F : 0.0F) -
            (speed01 * 0.025F) + lookY - landingKick) * adsDamp,
        std::clamp(-cameraRigHorizontalSpeed(input.playerVelocity) * 0.004F, -0.05F, 0.0F) * adsDamp,
    };
}

[[nodiscard]] PlayerViewComponent targetVisualView(
    const CameraRigInput& input,
    const CameraRigTuning& tuning,
    float motionScale) {
    // Keep movement out of the pose consumed by weapon and hand constraints.
    PlayerViewComponent view = input.authoredView;
    view.pitchDegrees = std::clamp(
        view.pitchDegrees + input.weapon.recoilPitchOffsetDegrees * tuning.recoilPitchVisualScale * motionScale,
        -tuning.maxVisualPitchDegrees,
        tuning.maxVisualPitchDegrees);
    view.yawDegrees = wrapDegrees(view.yawDegrees + input.weapon.recoilYawOffsetDegrees *
        tuning.recoilYawVisualScale * motionScale);
    return view;
}

} // namespace

novacore::math::Vec3 gameplayEyePosition(novacore::math::Vec3 feet,
    movement::MovementMode mode, float crouchFraction, const CameraRigTuning& tuning) {
    const float fraction = isSliding(mode) ? 1.0F : std::clamp(crouchFraction, 0.0F, 1.0F);
    feet.y += std::lerp(tuning.eyeHeight, tuning.crouchEyeHeight, fraction);
    return feet;
}

void resetCameraRig(CameraRigState& state) {
    state = CameraRigState{};
}

float cameraRigHorizontalSpeed(novacore::math::Vec3 velocity) {
    return std::sqrt((velocity.x * velocity.x) + (velocity.z * velocity.z));
}

novacore::math::Vec3 confirmedCameraTravel(const dev::GreyboxCollisionResult& collision,
    novacore::math::Vec3 previousFeet, const movement::PlayerMovementState& movement, float previousCrouchFraction) {
    if (!collision.swept || collision.sweepHit || collision.blocked || collision.stepped ||
        collision.onRamp || collision.ceilingHit || movement.landedThisTick ||
        movement.crouchFraction != previousCrouchFraction) {
        return {};
    }
    const auto travel = movement.position - previousFeet;
    const bool flatSupportTravel = collision.grounded && travel.y == 0.0F &&
        (movement.mode == movement::MovementMode::Grounded || isSliding(movement.mode));
    const bool wallStride = isWallRunning(movement.mode) && movement.hasWallRunContact &&
        collision.nearWallRunSurface && (movement.wallRunNormal - collision.wallNormal).lengthSquared() < .000001F;
    const bool clearFlightTravel = !collision.grounded && (isAirborne(movement.mode) || wallStride) &&
        (movement.position - collision.position).lengthSquared() == 0.0F;
    // A confirmed lift, transfer or descent can use the same sub-tick
    // travel as a jump. Split edge sweeps fail the start check below.
    const bool mantleTravel = movement.mode == movement::MovementMode::Mantling &&
        movement.mantleTimeRemaining > 0.F && (movement.position - collision.position).lengthSquared() == 0.F;
    if (!flatSupportTravel && !clearFlightTravel && !mantleTravel) {
        return {};
    }

    constexpr float contactToleranceSquared = 0.000001F;
    constexpr float maxTravelSquared = 0.5F * 0.5F;
    // A depenetrated start, ground snap, large warp, or corrected end must use the latest pose.
    if (!(travel.lengthSquared() <= maxTravelSquared &&
        (previousFeet - collision.sweepStartPosition).lengthSquared() <= contactToleranceSquared &&
        (travel - collision.requestedDisplacement).lengthSquared() <= contactToleranceSquared)) {
        return {};
    }
    return travel;
}

novacore::math::Vec3 cameraTravelRenderOffset(novacore::math::Vec3 travel, double tickAlpha) {
    if (!std::isfinite(tickAlpha)) {
        return {};
    }
    return travel * static_cast<float>(std::clamp(tickAlpha, 0.0, 1.0) - 1.0);
}

namespace {
using EyePoint = novacore::math::Vec3;
constexpr float eyeMargin = .08F;
constexpr float positionToleranceSq = .001F * .001F;
constexpr float maxCorrectionSq = .20F * .20F;

// The resolved collision volume is convex. A chord entirely inside that
// volume, including the near-plane margin, needs no extra world query.
bool insidePlayer(EyePoint point, EyePoint feet, float height) {
    constexpr float inset = dev::kPlayerCapsuleRadius - eyeMargin;
    const auto offset = point - feet;
    return offset.y >= eyeMargin && offset.y <= height - eyeMargin &&
        offset.x * offset.x + offset.z * offset.z <= inset * inset;
}

bool clearEyePath(const novacore::physics::PhysicsWorld& world, EyePoint start, EyePoint end) {
    novacore::physics::CharacterSweepQuery query;
    query.startPosition = start - EyePoint{0, eyeMargin, 0};
    query.desiredDisplacement = end - start;
    query.radius = eyeMargin;
    query.height = 2.F * eyeMargin;
    query.wallProbeDistance = 0.F;
    query.enableStepUp = query.enableGroundSnap = false;
    query.maxIterations = 1;
    const auto sweep = world.sweepCharacter(query);
    return !sweep.hit && !sweep.ceilingHit &&
        (sweep.startPosition - query.startPosition).lengthSquared() <= positionToleranceSq &&
        (sweep.appliedDisplacement - query.desiredDisplacement).lengthSquared() <= positionToleranceSq;
}
} // namespace

void CameraTravel::beginTick() {
    // A catch-up tick got a fresh rig but no render callback. Advance
    // only its own eye, stance and correction. The next presentation
    // checks the final segment against the world before showing it.
    if (phase_ == Phase::Rigged) {
        // The socket follows the body yaw. Carry only its last local
        // displacement, never a world-space pose from a previous turn.
        const float turn = (rigYaw_ - socketYaw_) * (kPi / 180.F);
        const float c = std::cos(turn), s = std::sin(turn);
        const auto offset = socketOffset_;
        const auto eye = stanceEye(rigEye_ + EyePoint{c * offset.x + s * offset.z, offset.y,
                                                     c * offset.z - s * offset.x});
        previousEyeHeight_ = eye.y - feet_.y;
        to_ = eye + correction_;
        phase_ = Phase::Recording;
    } else {
        phase_ = phase_ == Phase::Presented ? Phase::Recording : Phase::Cut;
    }
}

void CameraTravel::confirm(const dev::GreyboxCollisionResult& sweep, EyePoint previousFeet,
                           const movement::PlayerMovementState& movement, bool predicted) {
    const auto feet = movement.position;
    const auto start = sweep.sweepStartPosition;
    const auto discrepancy = previousFeet - start;
    const bool mantle = movement.mode == movement::MovementMode::Mantling;
    const bool climbing = mantling_ || mantle;
    const bool corrected = discrepancy.lengthSquared() > positionToleranceSq;
    // A mantle can return the second sweep of a lift/transfer. That partial
    // start must be the actual corner, never an arbitrary corrected pose.
    const auto corner = feet.y > previousFeet.y ? EyePoint{previousFeet.x, feet.y, previousFeet.z}
                                                  : EyePoint{feet.x, previousFeet.y, feet.z};
    const bool split = mantling_ && feet.y != previousFeet.y &&
        (corner - start).lengthSquared() <= positionToleranceSq;
    // A landing and every uphill slide stride can be a blocking sweep.
    // Keep a small replay correction through walkable support only. Walls,
    // ceilings and the partial path around a lip must still discard it.
    const auto obstacle = [](const dev::GreyboxContact& c) { return c.blocking && !c.walkable; };
    const bool supportOnly = predicted && sweep.grounded && sweep.sweepHit &&
        sweep.sweepNormal.y >= dev::GreyboxCollisionQuery{}.walkableSlopeCosine &&
        std::none_of(sweep.sweepContacts.begin(), sweep.sweepContacts.end(), obstacle) &&
        std::none_of(sweep.contacts.begin(), sweep.contacts.end(), obstacle);
    const bool canCorrect = predicted && !climbing && !sweep.ceilingHit && !sweep.stepped &&
        (supportOnly || (!sweep.blocked && !sweep.sweepHit));
    const bool reconcile = canCorrect && corrected && discrepancy.lengthSquared() <= maxCorrectionSq;
    connect_ = phase_ == Phase::Recording && sweep.swept &&
        (feet_ - previousFeet).lengthSquared() <= positionToleranceSq &&
        (sweep.position - feet).lengthSquared() <= positionToleranceSq &&
        (start + sweep.appliedDisplacement - feet).lengthSquared() <= positionToleranceSq &&
        (feet - previousFeet).lengthSquared() <= .5F * .5F &&
        (!corrected || reconcile || split);
    // The motor retains its last normal for late jumps. Only a measured
    // face may sustain the bank. Nearby air travel leads into the catch.
    const bool leaving = wallPhase_ == WallPhase::Supported || wallPhase_ == WallPhase::Released;
    if (sweep.swept && sweep.nearWallRunSurface && movement.hasWallRunContact &&
        isWallRunning(movement.mode) && !sweep.grounded && sweep.wallNormal.lengthSquared() > .99F) {
        wallPhase_ = WallPhase::Supported;
        supportNormal_ = sweep.wallNormal;
    } else if (sweep.swept && isAirborne(movement.mode) &&
               ((connect_ && (leaving || mantling_)) || movement.tech.wallJumpDetachTriggered ||
                movement.tech.wallJumpDetachSeconds > 0.F)) {
        wallPhase_ = WallPhase::Released;
    } else {
        wallPhase_ = sweep.swept && sweep.nearWallRunSurface && isAirborne(movement.mode)
            ? WallPhase::Approaching : WallPhase::Free;
    }
    // Decay in simulation time, never per rendered frame. The correction
    // lives only in this presentation object, outside prediction snapshots.
    if (reconcile) correction_ = correction_ + discrepancy;
    if (!connect_ || !canCorrect || correction_.lengthSquared() > maxCorrectionSq) correction_ = {};
    correction_ = correction_ * .7F;
    height_ = std::lerp(dev::kPlayerStandingHeight, dev::kPlayerCrouchHeight, clamp01(movement.crouchFraction));
    if (connect_ && movement.landedThisTick && isSliding(movement.mode)) {
        // Ease the stop over the contact and compression samples. Carry
        // only the measured drop, never an owner correction or a step up.
        const float drop = std::max(0.F, start.y - feet.y);
        slideFloor_ = previousEyeHeight_ + std::min(.03F, drop / 3.F);
    }
    mantling_ = mantle;
    feet_ = feet;
    phase_ = Phase::Confirmed;
}

CameraRigFrame CameraTravel::updateRig(CameraRigState& state, const CameraRigInput& input,
                                       bool reducedMotion, const CameraRigTuning& tuning) {
    // The first snapshot of a new life has no sweep to replay. Seed its
    // current eye so the following tick can already interpolate from it.
    if (phase_ != Phase::Confirmed || !state.initialized) {
        *this = {};
        feet_ = input.playerPosition;
        height_ = std::lerp(dev::kPlayerStandingHeight, dev::kPlayerCrouchHeight, clamp01(input.crouchFraction));
        mantling_ = input.movementMode == movement::MovementMode::Mantling;
        phase_ = Phase::Confirmed;
    }
    // Do not add a stance drop to a fall on the contact tick. Descend
    // from the last socket over the next 100 ms, including interruptions.
    const float dt = std::max(0.F, input.fixedDeltaSeconds);
    const bool sliding = isSliding(input.movementMode);
    const bool wasSliding = isSliding(state.previousMovementMode);
    const bool entering = sliding && !wasSliding;
    // Keep aim through the first grounded exit, a jump on that edge and
    // its touchdown. Stance recovery may finish before the flight ends.
    const bool slideFlight = slideAim_ && isAirborne(state.previousMovementMode);
    const bool atOrAboveGround = isAirborne(input.movementMode) || input.movementMode == movement::MovementMode::Grounded;
    slideAim_ = sliding || (connect_ && (wasSliding || slideFlight) && atOrAboveGround);
    if (!connect_) slideFloor_ = 0.F;
    else if (entering) slideFloor_ = std::min(tuning.eyeHeight + tuning.airTravelMeters,
                                              std::max(slideFloor_, previousEyeHeight_));
    if (!(entering && input.landingSpeed > 0.F))
        slideFloor_ -= (tuning.eyeHeight - tuning.crouchEyeHeight) * 10.F * dt;
    if (slideFloor_ <= tuning.crouchEyeHeight) slideFloor_ = 0.F;
    // Unfold under one world-space rise budget. Otherwise standing up
    // contributes a second full vertical speed on top of the jump.
    leavingSlide_ = connect_ && !reducedMotion && !sliding &&
        (leavingSlide_ || (wasSliding && isAirborne(input.movementMode)));
    if (leavingSlide_) {
        constexpr float riseSpeed = 7.6F;
        // A compressed landing can put the eye just below the crouch
        // socket. Carry that compression into the lift instead of paying
        // it back all at once. Never lag behind the actual vertical motion.
        const float carriedHeight = std::min(previousEyeHeight_, tuning.crouchEyeHeight);
        slideRiseLimit_ = std::max(to_.y - correction_.y + riseSpeed * dt,
                                   feet_.y + carriedHeight);
    }
    const auto frame = updateCameraRig(state, input, tuning);
    previousLens_ = lens_;
    const bool cut = !connect_ || reduced_ != reducedMotion;
    if (cut || reducedMotion || input.visualMotionScale <= 0.F) {
        bankRate_ = 0.F;
        banking_ = false;
        slideBrake_ = 0.F;
    }
    reduced_ = reducedMotion;
    // ADS and the combined FoV use the same fixed-step filter. Fade only
    // the excess over the filtered aim curve, including on an ADS reversal.
    const float aim = aimFov(tuning, frame.adsAlpha);
    if (reduced_) {
        lens_ = {0.F, 0.F, aim};
        // The skeletal eye has its own stride, even with shake at zero.
        // Follow the motor's stance and discard all socket excursions.
        eyeOffset_ = gameplayEyePosition({}, input.movementMode, input.crouchFraction, tuning);
    } else {
        const auto basis = viewVectors(input.authoredView);
        const auto pulse = state.inertia.pulse;
        const auto load = [&](EyePoint axis) {
            return std::tanh((pulse.x * axis.x + pulse.z * axis.z) / 5.F);
        };
        const float carry = motion::freeCarry(input.weapon.adsAlpha);
        const float strength = carry * std::clamp(input.visualMotionScale, 0.F, 2.F);
        const float forward = load(basis.horizontalForward);
        const float lateral = load(basis.horizontalRight);
        // A slide uses roll and the speed envelope instead of translating
        // or pitching the eye across the shot. Preserve the pose for IK.
        eyeOffset_ = slideAim_ ? EyePoint{} : (basis.horizontalForward * (-.018F * forward) +
                      basis.horizontalRight * (-.012F * lateral)) * strength;
        const float pitch = .52F * forward - .24F * std::tanh(pulse.y / 6.F) - 9.F * state.landingKick;
        lens_ = {std::clamp(pitch * strength, -1.2F, 1.2F), frame.rollDegrees,
                 lerp(aim, frame.verticalFovDegrees, carry)};
        if (slideAim_ || wallPhase_ != WallPhase::Free || mantling_) lens_.pitch = 0.F;
        // Compare velocity to its first-order history, before the delayed
        // shoulder pulse. Steering changes the bank on the same tick.
        // Use travel axes so a quick look cannot bank a straight stop.
        float carve = 0.F;
        float brake = 0.F;
        if (sliding && !cut && strength > 0.F) {
            const auto v = input.playerVelocity;
            const auto lag = v - state.inertia.tracked;
            const float speed = std::max(2.F, cameraRigHorizontalSpeed(v));
            constexpr float responseSpeed = 1.6F;
            const float scale = 1.F / (speed * responseSpeed);
            carve = std::tanh((v.x * lag.z - v.z * lag.x) * scale);
            brake = std::tanh(std::max(0.F, -(v.x * lag.x + v.z * lag.z) * scale));
        }
        slideBrake_ = lerp(slideBrake_, brake, smoothFactor(tuning.fovSharpness, dt));
        const float brakeFov = .2F * std::max(0.F, tuning.slideFovKickDegrees) * slideBrake_ * strength;
        lens_.fov -= std::min(std::max(0.F, lens_.fov - aim), brakeFov);
        const bool running = isWallRunning(input.movementMode);
        if (running || sliding) banking_ = input.visualMotionScale > 0.F;
        if (banking_) {
            // The rig can retain a previous face after the sweep has lost
            // contact. Follow the new target directly until the two agree.
            // The lateral load includes acceleration as the tangent turns.
            float target = 0.F;
            if (sliding) {
                target = tuning.slideRollDegrees * carve * strength;
            } else if (wallPhase_ == WallPhase::Supported) {
                target = wallBank(supportNormal_, basis.horizontalRight, tuning, input.visualMotionScale) +
                    state.loadRollDegrees;
            } else if (!running && !slideAim_) {
                target = targetRoll(input, tuning, std::min(input.visualMotionScale, 2.F)) + state.loadRollDegrees;
            }
            lens_.roll = cut ? target : advanceBank(previousLens_.roll, bankRate_, target, dt,
                                                     7.F * std::abs(tuning.wallRunRollDegrees));
            if (!running && !slideAim_ && std::abs(lens_.roll - frame.rollDegrees) < .02F && std::abs(bankRate_) < 2.F) {
                bankRate_ = 0.F;
                banking_ = false;
                lens_.roll = frame.rollDegrees;
            }
        }
    }
    if (cut) {
        previousLens_ = lens_;
        socketOffset_ = {};
    }
    rigEye_ = frame.position;
    rigYaw_ = input.authoredView.yawDegrees;
    phase_ = Phase::Rigged;
    return frame;
}

void CameraTravel::applyLens(novacore::render::RenderCamera3D& camera, PlayerViewComponent authored,
                             double alpha) const {
    if (phase_ != Phase::Presented || !std::isfinite(alpha)) return;
    const float t = clamp01(static_cast<float>(alpha));
    camera.rollDegrees = lerp(previousLens_.roll, lens_.roll, t);
    camera.verticalFovDegrees = lerp(previousLens_.fov, lens_.fov, t);
    if (reduced_) {
        camera.yawDegrees = authored.yawDegrees;
        camera.pitchDegrees = authored.pitchDegrees;
    } else if (!slideAim_ && !mantling_ && wallPhase_ != WallPhase::Supported && wallPhase_ != WallPhase::Released) {
        // On the wall or carrying the jump, preserve the late look and
        // weapon recoil exactly, including alpha zero on a sudden catch.
        camera.pitchDegrees = std::clamp(camera.pitchDegrees + lerp(previousLens_.pitch, lens_.pitch, t),
                                         -89.F, 89.F);
    }
}

EyePoint CameraTravel::stanceEye(EyePoint eye) {
    auto desired = (reduced_ ? feet_ : eye) + eyeOffset_;
    // The animated socket may sway even with zero camera load. Keep
    // only its height through the carve, launch and touchdown.
    if (slideAim_) {
        desired.x = feet_.x;
        desired.z = feet_.z;
    }
    if (slideFloor_ > 0.F) desired.y = std::max(desired.y, feet_.y + slideFloor_);
    if (leavingSlide_) {
        if (desired.y <= slideRiseLimit_ && height_ >= dev::kPlayerStandingHeight) leavingSlide_ = false;
        desired.y = std::min(desired.y, slideRiseLimit_);
    }
    return desired;
}

EyePoint CameraTravel::renderOffset(const novacore::physics::PhysicsWorld& world, EyePoint feet,
                                     EyePoint eye, double alpha) {
    const bool pending = phase_ == Phase::Confirmed || phase_ == Phase::Rigged;
    if ((!pending && phase_ != Phase::Presented) || !std::isfinite(alpha) ||
        !std::isfinite(eye.lengthSquared()) || !((feet - feet_).lengthSquared() <= positionToleranceSq)) {
        *this = {};
        return {};
    }
    if (pending) {
        const auto inside = [&](EyePoint p) { return insidePlayer(p, feet_, height_); };
        // Start on the free side, even if an animated socket has moved past
        // a wall or a lowering roof. No collision slide is valid for an eye.
        const auto desired = stanceEye(eye);
        const float rawHeight = reduced_ ? eyeOffset_.y : eye.y + eyeOffset_.y - feet_.y;
        const auto anchor = feet_ + EyePoint{0, std::clamp(rawHeight, eyeMargin, height_ - eyeMargin), 0};
        auto safe = desired;
        if (!inside(desired) && !clearEyePath(world, anchor, desired)) {
            safe = anchor;
            slideFloor_ = 0.F;
            leavingSlide_ = false;
        }
        // Only a small, unobstructed socket displacement is suitable
        // for the next missing sample. Never extrapolate a rejected eye.
        const auto offset = eye - rigEye_;
        socketOffset_ = phase_ == Phase::Rigged && !reduced_ && (safe - desired).lengthSquared() == 0.F &&
            offset.lengthSquared() <= eyeMargin * eyeMargin ? offset : EyePoint{};
        socketYaw_ = rigYaw_;
        const auto target = safe + correction_;
        if (correction_.lengthSquared() > 0.F && !(inside(safe) && inside(target)) &&
            !clearEyePath(world, safe, target)) correction_ = {};
        from_ = to_;
        to_ = safe + correction_;
        previousEyeHeight_ = safe.y - feet_.y;
        if (!connect_ || (from_ - to_).lengthSquared() > .8F * .8F ||
            (!(inside(from_) && inside(to_)) && !clearEyePath(world, to_, from_))) {
            from_ = to_;
        }
        phase_ = Phase::Presented;
    }
    return (to_ - eye) + cameraTravelRenderOffset(to_ - from_, alpha);
}

CameraRigFrame updateCameraRig(
    CameraRigState& state,
    const CameraRigInput& input,
    const CameraRigTuning& tuning) {
    const float dt = std::max(0.0F, input.fixedDeltaSeconds);
    const float motionScale = std::clamp(input.visualMotionScale, 0.0F, 2.0F);
    const float speed01 = movementSpeed01(input);
    // The sprint request can stay held while the motor keeps the capsule
    // lowered under a ceiling. Blend the grounded cues through that stance.
    const float standingFraction = input.movementMode == movement::MovementMode::Grounded
        ? 1.0F - clamp01(input.crouchFraction) : 1.0F;
    const bool previewLanding = state.initialized &&
        state.previousMovementMode == movement::MovementMode::Airborne &&
        (input.movementMode == movement::MovementMode::Grounded || isSliding(input.movementMode));
    // The held weight responds on contact. The eyes sample the previous
    // compression so the first landing frame follows the solved eye height.
    const float landingEyeOffset = state.landingKick * motionScale *
        std::lerp(0.28F, 0.07F, clamp01(input.weapon.adsAlpha));
    const float recovery = std::max(1.0F, tuning.landingKickRecovery);
    const float impact = input.landingSpeed >= 0.0F ? input.landingSpeed :
        (previewLanding ? -state.previousVerticalVelocity : 0.0F);
    if (impact > 0.0F) {
        const float impactSpeed = clamp01(impact / 12.0F);
        const float peak = tuning.landingKickMeters * impactSpeed;
        const float impulseVelocity = std::numbers::e_v<float> * recovery * (peak - state.landingKick);
        state.landingKickVelocity = std::max(state.landingKickVelocity, impulseVelocity);
    }
    // Exact integration of a critically damped spring. For an isolated
    // landing the compression peaks at 1 / recovery seconds and releases
    // without oscillating.
    const float spring = state.landingKickVelocity + recovery * state.landingKick;
    const float decay = std::exp(-recovery * dt);
    state.landingKick = (state.landingKick + spring * dt) * decay;
    state.landingKickVelocity = (state.landingKickVelocity - recovery * spring * dt) * decay;

    if (state.initialized && dt > 0.00001F) {
        const float targetYawVelocity = shortestAngleDelta(state.previousAuthoredView.yawDegrees, input.authoredView.yawDegrees) / dt;
        const float targetPitchVelocity = (input.authoredView.pitchDegrees - state.previousAuthoredView.pitchDegrees) / dt;
        const float velocityT = smoothFactor(tuning.lookVelocitySharpness, dt);
        state.lookYawVelocity = lerp(state.lookYawVelocity, targetYawVelocity, velocityT);
        state.lookPitchVelocity = lerp(state.lookPitchVelocity, targetPitchVelocity, velocityT);
    }
    const float strideRate = gaitRadiansPerSecond(cameraRigHorizontalSpeed(input.playerVelocity), input.movementMode);
    state.bobPhase = std::fmod(state.bobPhase + strideRate * dt, 2.0F * kPi);

    const auto targetBob = targetHeadBob(input, tuning, speed01, state.bobPhase, standingFraction) * motionScale;
    const auto targetSway = targetWeaponSway(
        input,
        tuning,
        speed01,
        state.lookYawVelocity,
        state.lookPitchVelocity,
        state.landingKick * motionScale);
    const auto eyePosition = gameplayEyePosition(input.playerPosition, input.movementMode, input.crouchFraction, tuning);
    const auto targetPosition = eyePosition + targetBob;
    const auto targetView = targetVisualView(input, tuning, motionScale);
    const float desiredFov = targetFov(input, tuning, speed01, standingFraction);
    const float desiredRoll = targetRoll(input, tuning, motionScale);
    float supportOffset = 0.F;

    if (!state.initialized) {
        state.initialized = true;
        state.position = targetPosition;
        state.view = targetView;
        state.headBobOffset = targetBob;
        state.weaponSwayOffset = targetSway;
        state.rollDegrees = desiredRoll;
        state.verticalFovDegrees = desiredFov;
        state.speed01 = speed01;
        state.adsAlpha = input.weapon.adsAlpha;
    } else {
        const float positionT = smoothFactor(tuning.positionSharpness, dt);
        const float viewT = smoothFactor(tuning.viewSharpness, dt);
        const float fovT = smoothFactor(tuning.fovSharpness, dt);
        // Remove the previous presentation offsets before measuring travel.
        // Crouch already advances in the motor. The socket animates its own
        // stance transition and must not receive a second crouch curve.
        const float previousEye = state.position.y + state.landingEyeOffset -
            state.airEyeOffset - state.headBobOffset.y;
        const float rise = eyePosition.y - previousEye;
        state.headBobOffset = lerpVec3(state.headBobOffset, targetBob, positionT);
        state.position = eyePosition + state.headBobOffset;
        constexpr dev::GreyboxCollisionQuery support{};
        const bool changingStance = input.crouchFraction > 0.F && input.crouchFraction < 1.F;
        if (supported(input.movementMode) && state.previousMovementMode == input.movementMode && !changingStance &&
            rise <= support.maxStepHeight && rise >= -support.snapDownDistance && impact <= 0.F) {
            // The project eye socket reads airEyeOffset too. Use it for
            // bounded support travel only between consecutive grounded
            // samples. Never carry this lag into a jump or a correction.
            const float clearance = std::max(0.F, std::min(dev::kPlayerStandingHeight - tuning.eyeHeight,
                dev::kPlayerCrouchHeight - tuning.crouchEyeHeight));
            const float limit = clearance * std::lerp(1.F, .25F, clamp01(input.weapon.adsAlpha));
            supportOffset = std::clamp(state.airEyeOffset - rise, -limit, limit) * (1.F - positionT);
        }
        state.weaponSwayOffset = lerpVec3(state.weaponSwayOffset, targetSway, positionT);
        // Apply look on this tick. Only the added visual recoil eases.
        const float previousYawOffset = shortestAngleDelta(state.previousAuthoredView.yawDegrees, state.view.yawDegrees);
        const float targetYawOffset = shortestAngleDelta(input.authoredView.yawDegrees, targetView.yawDegrees);
        state.view.yawDegrees = wrapDegrees(input.authoredView.yawDegrees + lerp(previousYawOffset, targetYawOffset, viewT));
        const float pitchOffset = lerp(state.view.pitchDegrees - state.previousAuthoredView.pitchDegrees,
            targetView.pitchDegrees - input.authoredView.pitchDegrees, viewT);
        state.view.pitchDegrees = std::clamp(input.authoredView.pitchDegrees + pitchOffset,
            -tuning.maxVisualPitchDegrees, tuning.maxVisualPitchDegrees);
        const float bank = state.rollDegrees - state.loadRollDegrees;
        // A jump can reverse the requested bank in a few ticks. Limit the
        // sustained roll rate through level without delaying authored aim.
        const float maxStep = std::abs(tuning.wallRunRollDegrees) * 9.F * dt;
        const float delta = (desiredRoll - bank) * viewT;
        const bool wallBank = isWallRunning(input.movementMode) || isWallRunning(state.previousMovementMode) ||
            std::abs(bank) > std::abs(tuning.slideRollDegrees);
        state.rollDegrees = motionScale > 0.F ? bank +
            (wallBank && maxStep > 0.F ? std::clamp(delta, -maxStep, maxStep) : delta) : 0.F;
        state.verticalFovDegrees = lerp(state.verticalFovDegrees, desiredFov, fovT);
        state.speed01 = lerp(state.speed01, speed01, positionT);
        state.adsAlpha = lerp(state.adsAlpha, input.weapon.adsAlpha, fovT);
    }
    // The eye lags acceleration, floats through the apex and leads the
    // descending body slightly. This never contributes to the next step filter.
    const float vertical = std::tanh(input.playerVelocity.y / 5.0F);
    const float targetAir = isAirborne(input.movementMode) && state.previousMovementMode != movement::MovementMode::Mantling
        ? -vertical * tuning.airTravelMeters * motionScale * (1.0F - clamp01(input.weapon.adsAlpha)) : 0.0F;
    const float priorAir = isAirborne(state.previousMovementMode) ? state.airEyeOffset : 0.F;
    state.airEyeOffset = isAirborne(input.movementMode) && motionScale > 0.F
        ? lerp(priorAir, targetAir, smoothFactor(15.0F, dt)) : supportOffset;
    state.position.y += state.airEyeOffset - landingEyeOffset;
    state.landingEyeOffset = landingEyeOffset;
    // A small lateral shoulder reaction, independent of the sustained
    // traversal bank. Remove last tick's contribution before filtering so
    // it never feeds back into the camera or leaves a tail at full ADS.
    motion::advanceVelocity(state.inertia, input.playerVelocity, 24.F, dt);
    const auto right = viewVectors(input.authoredView).horizontalRight;
    const auto pulse = state.inertia.pulse;
    const float sideways = pulse.x * right.x + pulse.z * right.z;
    const float contactSide = -(input.wallRunNormal.x * right.x + input.wallRunNormal.z * right.z);
    const float plant = isWallRunning(input.movementMode)
        ? .13F * contactSide * std::cos(2.F * state.bobPhase)
        : (input.movementMode == movement::MovementMode::Grounded
            ? .10F * standingFraction * std::cos(state.bobPhase) : 0.F);
    state.contactRollDegrees = lerp(state.contactRollDegrees, plant * speed01, smoothFactor(20.F, dt));
    state.loadRollDegrees = (.32F * std::tanh(sideways / 5.F) + state.contactRollDegrees) *
        std::min(1.F, motionScale) * motion::freeCarry(input.weapon.adsAlpha);
    state.rollDegrees += state.loadRollDegrees;
    state.previousAuthoredView = input.authoredView;
    state.previousMovementMode = input.movementMode;
    state.previousVerticalVelocity = input.playerVelocity.y;

    return CameraRigFrame{
        state.position,
        state.view,
        state.headBobOffset,
        state.weaponSwayOffset,
        state.rollDegrees,
        state.verticalFovDegrees,
        state.speed01,
        state.adsAlpha,
    };
}

} // namespace nemisis::player
