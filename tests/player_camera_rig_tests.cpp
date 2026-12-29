#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "novacore/render/CameraProjection.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

void expectNear(float actual, float expected, float tolerance, std::string_view message) {
    const float delta = actual > expected ? actual - expected : expected - actual;
    expect(delta <= tolerance, message);
}

void testRenderCameraTravelReplaysOnlyConfirmedGroundMotion() {
    using namespace nemisis;
    using novacore::math::Vec3;
    const Vec3 previous{4.0F, 0.0F, 6.0F};
    movement::PlayerMovementState motor;
    motor.position = previous + Vec3{0.12F, 0.0F, -0.06F};
    dev::GreyboxCollisionResult swept;
    swept.swept = swept.grounded = true;
    swept.sweepStartPosition = previous;
    swept.requestedDisplacement = motor.position - previous;
    const auto travel = player::confirmedCameraTravel(swept, previous, motor, motor.crouchFraction);
    expectNear(travel.x, 0.12F, 0.00001F, "clear capsule path supports fractional-frame strafe");
    expectNear(player::cameraTravelRenderOffset(travel, 0.0).x, -0.12F, 0.00001F,
               "first render fraction starts at previous solved feet position");
    expectNear(player::cameraTravelRenderOffset(travel, 60.0 / 165.0).x, -0.07636364F, 0.00001F,
               "the next 165 Hz sample advances within the same 60 Hz movement tick");
    expectNear(player::cameraTravelRenderOffset(travel, 2.0 * 60.0 / 165.0).x, -0.03272727F, 0.00001F,
               "a second intermediate frame also advances without another physics tick");
    expect(player::cameraTravelRenderOffset(travel, 1.5).lengthSquared() == 0.0F &&
           player::cameraTravelRenderOffset(travel, std::numeric_limits<double>::quiet_NaN()).lengthSquared() == 0.0F,
           "large or invalid alpha cannot extrapolate past solved movement");
    expectNear(player::cameraTravelRenderOffset(travel, -1.0).x, -0.12F, 0.00001F,
               "negative alpha cannot extrapolate before the solved start");

    for (const auto blocker : {&dev::GreyboxCollisionResult::sweepHit, &dev::GreyboxCollisionResult::blocked,
                              &dev::GreyboxCollisionResult::stepped, &dev::GreyboxCollisionResult::onRamp,
                              &dev::GreyboxCollisionResult::ceilingHit}) {
        auto corrected = swept;
        corrected.*blocker = true;
        expect(player::confirmedCameraTravel(corrected, previous, motor, motor.crouchFraction).lengthSquared() == 0.0F,
               "a solved path with contact never interpolates along a chord");
    }
    auto moved = motor;
    moved.position.y += 0.02F;
    expect(player::confirmedCameraTravel(swept, previous, moved, moved.crouchFraction).lengthSquared() == 0.0F,
           "ground snap stays at the latest sample");
    moved = motor;
    moved.crouchFraction = 1.0F;
    moved.mode = movement::MovementMode::Sliding;
    expect(player::confirmedCameraTravel(swept, previous, moved, 0.0F).lengthSquared() == 0.0F,
           "a newly lowered stance takes effect immediately");
    expect(player::confirmedCameraTravel(swept, previous, moved, 1.0F).lengthSquared() > 0.0F,
           "steady slide on a clear floor reuses solved horizontal motion");
    moved.position.x += 10.0F;
    swept.requestedDisplacement = moved.position - previous;
    expect(player::confirmedCameraTravel(swept, previous, moved, 1.0F).lengthSquared() == 0.0F,
           "a large positional discontinuity takes effect immediately");
}

void testRenderCameraTravelResamplesClearFlight() {
    using namespace nemisis;
    using novacore::math::Vec3;
    constexpr double ticksPerSecond = 60.0;
    for (const float verticalStep : {0.10F, -0.10F}) {
        const Vec3 origin{4.0F, 4.0F, 6.0F};
        const Vec3 step{0.12F, verticalStep, -0.04F};
        for (const int renderRate : {30, 60, 120, 165, 240}) {
            float largestErrorSquared = 0.0F;
            float largestVerticalStep = 0.0F;
            float previousRenderY = 0.0F;
            int stationaryFrames = 0;
            for (int frame = 0; frame <= renderRate / 4; ++frame) {
                const double tickTime = 1.0 + frame * ticksPerSecond / renderRate;
                const int tick = static_cast<int>(tickTime);
                movement::PlayerMovementState motor;
                motor.mode = movement::MovementMode::Airborne;
                motor.position = origin + step * static_cast<float>(tick);
                const auto previousFeet = origin + step * static_cast<float>(tick - 1);
                dev::GreyboxCollisionResult sweep;
                sweep.swept = true;
                sweep.sweepStartPosition = previousFeet;
                sweep.position = motor.position;
                sweep.requestedDisplacement = motor.position - previousFeet;
                const auto travel = player::confirmedCameraTravel(sweep, previousFeet, motor, motor.crouchFraction);
                const auto displayed = motor.position + player::cameraTravelRenderOffset(travel, tickTime - tick);
                const auto expected = origin + step * static_cast<float>(tickTime - 1.0);
                largestErrorSquared = std::max(largestErrorSquared, (displayed - expected).lengthSquared());
                if (frame > 0) {
                    const float distance = std::abs(displayed.y - previousRenderY);
                    largestVerticalStep = std::max(largestVerticalStep, distance);
                    stationaryFrames += distance < 0.00001F ? 1 : 0;
                }
                previousRenderY = displayed.y;
            }
            std::cout << "clear flight " << (verticalStep > 0.0F ? "rise" : "fall") << ' ' << renderRate
                      << " Hz: largest vertical frame step " << largestVerticalStep * 1000.0F
                      << " mm, stationary frames " << stationaryFrames << '\n';
            expect(largestErrorSquared < 1e-8F, "clear flight presents the solved segment at each render fraction");
            expectNear(largestVerticalStep, std::abs(verticalStep) * 60.0F / renderRate, 0.00001F,
                       "vertical frame steps track render cadence throughout clear flight");
            expect(stationaryFrames == 0, "clear flight advances on fractional render frames");
        }
    }
}

void testFlightCameraTravelRejectsSupportAndCorrections() {
    using namespace nemisis;
    using novacore::math::Vec3;
    const Vec3 previousFeet{4.0F, 4.0F, 6.0F};
    movement::PlayerMovementState motor;
    motor.mode = movement::MovementMode::Airborne;
    motor.position = previousFeet + Vec3{0.12F, -0.10F, 0.0F};
    dev::GreyboxCollisionResult sweep;
    sweep.swept = true;
    sweep.sweepStartPosition = previousFeet;
    sweep.position = motor.position;
    sweep.requestedDisplacement = motor.position - previousFeet;
    const auto travel = [&](const auto& candidateSweep, const auto& candidateMotor) {
        return player::confirmedCameraTravel(candidateSweep, previousFeet, candidateMotor, motor.crouchFraction);
    };
    expect(travel(sweep, motor).lengthSquared() > 0.0F, "clear descending sweep is eligible");
    for (const auto blocker : {&dev::GreyboxCollisionResult::grounded, &dev::GreyboxCollisionResult::sweepHit,
                              &dev::GreyboxCollisionResult::blocked, &dev::GreyboxCollisionResult::stepped,
                              &dev::GreyboxCollisionResult::onRamp, &dev::GreyboxCollisionResult::ceilingHit}) {
        auto contact = sweep;
        contact.*blocker = true;
        expect(travel(contact, motor).lengthSquared() == 0.0F, "air travel stops interpolating at solved contact");
    }
    auto invalidSweep = sweep;
    invalidSweep.swept = false;
    expect(travel(invalidSweep, motor).lengthSquared() == 0.0F, "missing sweep uses the current pose");
    invalidSweep = sweep;
    invalidSweep.sweepStartPosition.x += 0.02F;
    expect(travel(invalidSweep, motor).lengthSquared() == 0.0F, "reconciliation or depenetration uses the current pose");
    invalidSweep = sweep;
    invalidSweep.position.y -= 0.02F;
    expect(travel(invalidSweep, motor).lengthSquared() == 0.0F, "stale sweep endpoint uses the current pose");
    invalidSweep = sweep;
    invalidSweep.requestedDisplacement.y -= 0.02F;
    expect(travel(invalidSweep, motor).lengthSquared() == 0.0F, "corrected flight path uses the current pose");
    auto changed = motor;
    changed.crouchFraction = 0.5F;
    expect(travel(sweep, changed).lengthSquared() == 0.0F, "airborne stance change uses the current pose");
    for (const auto mode : {movement::MovementMode::WallRunning, movement::MovementMode::Mantling,
                           movement::MovementMode::Dashing}) {
        changed = motor;
        changed.mode = mode;
        expect(travel(sweep, changed).lengthSquared() == 0.0F, "special traversal uses the current pose");
    }
    auto landing = sweep;
    landing.grounded = true;
    changed = motor;
    changed.mode = movement::MovementMode::Grounded;
    expect(travel(landing, changed).lengthSquared() == 0.0F, "first landing height is applied immediately");
    changed.position.y = previousFeet.y;
    changed.landedThisTick = true;
    landing.position = changed.position;
    landing.requestedDisplacement = changed.position - previousFeet;
    expect(travel(landing, changed).lengthSquared() == 0.0F, "confirmed impact uses the current pose even on a flat sweep");

    changed = motor;
    changed.position = previousFeet + Vec3{0.12F, -0.51F, 0.0F};
    auto jump = sweep;
    jump.position = changed.position;
    jump.requestedDisplacement = changed.position - previousFeet;
    expect(travel(jump, changed).lengthSquared() == 0.0F, "airborne warp uses the current pose");
}

void testTakeoffAndLandingWithChangingRenderIntervals() {
    using namespace nemisis;
    player::CameraRigState state{};
    player::CameraRigInput input{};
    const auto standing = player::updateCameraRig(state, input);
    input.playerPosition.y = 0.10F;
    input.playerVelocity.y = 6.0F;
    input.movementMode = movement::MovementMode::Airborne;
    input.authoredView.yawDegrees = 42.0F;
    const auto takeoff = player::updateCameraRig(state, input);

    movement::PlayerMovementState motor;
    motor.mode = input.movementMode;
    motor.position = input.playerPosition;
    dev::GreyboxCollisionResult sweep;
    sweep.swept = true;
    sweep.position = motor.position;
    sweep.requestedDisplacement = motor.position;
    const auto travel = player::confirmedCameraTravel(sweep, {}, motor, 0.0F);
    float previousEye = takeoff.position.y + player::cameraTravelRenderOffset(travel, 0.0).y;
    expectNear(previousEye, standing.position.y, 0.005F, "takeoff starts near the preceding presented height");
    for (const double alpha : {0.25, 0.68, 0.93, 1.0}) {
        const float eye = takeoff.position.y + player::cameraTravelRenderOffset(travel, alpha).y;
        expect(eye > previousEye, "takeoff progresses between fixed ticks with irregular render intervals");
        previousEye = eye;
    }
    expectNear(previousEye, takeoff.position.y, 0.00001F, "takeoff ends at the current solved camera");
    expectNear(takeoff.view.yawDegrees, 42.0F, 0.00001F, "look responds on the takeoff tick");

    input.playerPosition.y = 0.03F;
    input.playerVelocity.y = -7.0F;
    (void)player::updateCameraRig(state, input);
    const auto previousFeet = input.playerPosition;
    input.playerPosition = {};
    input.playerVelocity = {};
    input.movementMode = movement::MovementMode::Grounded;
    input.landingSpeed = 7.0F;
    const auto landed = player::updateCameraRig(state, input);
    motor.position = input.playerPosition;
    motor.mode = input.movementMode;
    motor.landedThisTick = true;
    sweep = {};
    sweep.swept = sweep.sweepHit = sweep.grounded = true;
    sweep.sweepStartPosition = previousFeet;
    sweep.requestedDisplacement.y = -7.0F * input.fixedDeltaSeconds;
    const auto contactTravel = player::confirmedCameraTravel(sweep, previousFeet, motor, 0.0F);
    expectNear(landed.position.y + player::cameraTravelRenderOffset(contactTravel, 0.0).y,
        standing.position.y, 0.00001F, "landing presents the solved eye at the first contact sample");
    expect(landed.weaponSwayOffset.y < 0.0F, "confirmed contact still drives the first-person landing response");
}

void testCameraInitializesAtEyeHeight() {
    nemisis::player::CameraRigState state{};
    nemisis::player::CameraRigInput input{};
    input.playerPosition = {2.0F, 0.0F, 3.0F};
    input.authoredView.yawDegrees = 45.0F;
    input.authoredView.pitchDegrees = -5.0F;

    const auto frame = nemisis::player::updateCameraRig(state, input);

    expect(state.initialized, "camera rig initializes on first update");
    expectNear(frame.position.x, 2.0F, 0.001F, "camera x starts at player x");
    expect(frame.position.y > 1.6F && frame.position.y < 1.7F, "camera starts at eye height");
    expectNear(frame.view.yawDegrees, 45.0F, 0.001F, "camera starts at authored yaw");
    for (const bool crouch : {false, true}) {
        input.crouchFraction = crouch ? 1.0F : 0.0F;
        input.movementMode = crouch ? nemisis::movement::MovementMode::Grounded : nemisis::movement::MovementMode::Sliding;
        nemisis::player::resetCameraRig(state);
        const auto aim = nemisis::player::gameplayEyePosition(input.playerPosition, input.movementMode, crouch);
        const auto lowered = nemisis::player::updateCameraRig(state, input);
        expect(aim.y < frame.position.y - 0.4F, "crouch and slide lower the shot below standing cover");
        expectNear(lowered.position.y, aim.y, 0.001F, "camera and shot origin share the stance height");
    }
    const auto halfway = nemisis::player::gameplayEyePosition(input.playerPosition,
        nemisis::movement::MovementMode::Grounded, 0.5F);
    expectNear(halfway.y, (1.65F + 1.18F) * 0.5F, 0.001F, "eye height follows the resolved capsule transition");
}

void testSprintExpandsFovAndBob() {
    nemisis::player::CameraRigState state{};
    nemisis::player::CameraRigInput input{};
    input.fixedDeltaSeconds = 1.0F / 60.0F;

    auto frame = nemisis::player::updateCameraRig(state, input);
    const float baseFov = frame.verticalFovDegrees;

    input.playerVelocity = {0.0F, 0.0F, 8.6F};
    input.sprintHeld = true;
    for (int i = 0; i < 30; ++i) {
        frame = nemisis::player::updateCameraRig(state, input);
    }

    expect(frame.verticalFovDegrees > baseFov, "sprint expands visual FOV");
    expect(frame.speed01 > 0.9F, "camera rig reports high speed fraction");
    expect(frame.headBobOffset.y > 0.0F, "grounded sprint produces head bob");
}

void testCameraFollowsSolvedTravelAndJumpOnTheSameTick() {
    using namespace nemisis;
    player::CameraRigState state{};
    player::CameraRigInput input{};
    input.visualMotionScale = 0.0F;
    (void)player::updateCameraRig(state, input);

    input.playerVelocity.z = 8.6F;
    for (int tick = 0; tick < 30; ++tick) {
        input.playerPosition.z += input.playerVelocity.z * input.fixedDeltaSeconds;
        (void)player::updateCameraRig(state, input);
    }
    expectNear(state.position.z, input.playerPosition.z, 0.0001F,
        "the running eye reaches the solved feet on the current tick");
    const auto stopped = state.position;
    input.playerVelocity = {};
    (void)player::updateCameraRig(state, input);
    expectNear(state.position.z, stopped.z, 0.0001F, "the camera stops when the player stops");

    input.movementMode = movement::MovementMode::Airborne;
    input.playerVelocity.y = 6.0F;
    input.playerPosition.y = 0.10F;
    const auto rising = player::updateCameraRig(state, input);
    expectNear(rising.position.y, 1.75F, 0.0001F, "takeoff moves the eye with the capsule");
    input.playerVelocity.y = -4.8F;
    input.playerPosition.y = 0.02F;
    const auto falling = player::updateCameraRig(state, input);
    expectNear(falling.position.y, 1.67F, 0.0001F, "descent follows the solved height");
    input.movementMode = movement::MovementMode::Grounded;
    input.playerVelocity.y = 0.0F;
    input.playerPosition.y = 0.0F;
    const auto landed = player::updateCameraRig(state, input);
    expectNear(landed.position.y, 1.65F, 0.0001F, "the eye reaches the ground on the contact tick");

    input.playerPosition.y = 0.20F;
    const auto stepped = player::updateCameraRig(state, input);
    expect(stepped.position.y > 1.65F && stepped.position.y < 1.85F,
        "stepping onto a stair retains gradual vertical camera travel");
}

void testSupportTravelAndAim() {
    using namespace nemisis;
    using Mode = movement::MovementMode;
    for (float direction : {-1.F, 1.F}) {
        player::CameraRigInput input;
        input.playerVelocity.z = 7.F;
        input.sprintHeld = true;
        player::CameraRigState state;
        (void)player::updateCameraRig(state, input);
        for (int tick = 1; tick <= 6; ++tick) {
            input.playerPosition.y += direction * .28F;
            input.authoredView.yawDegrees = (tick % 2 ? 179.F : -179.F) * direction;
            input.authoredView.pitchDegrees = direction * tick;
            const auto eye = player::gameplayEyePosition(input.playerPosition, Mode::Grounded, 0);
            const auto frame = player::updateCameraRig(state, input);
            const float residual = frame.position.y - eye.y - frame.headBobOffset.y;
            expect(residual * direction < 0 && std::abs(residual) < .15F, "repeated steps stay within headroom");
            expectNear(residual, state.airEyeOffset, .00001F, "socket and fallback receive the same support travel");
            expectNear(frame.view.yawDegrees, input.authoredView.yawDegrees, .00001F, "instant yaw through wrap");
            expectNear(frame.view.pitchDegrees, input.authoredView.pitchDegrees, .00001F, "stride does not aim the shot");
        }
        auto takeoff = input;
        takeoff.movementMode = Mode::Airborne;
        takeoff.playerVelocity.y = 7.F;
        auto flight = state;
        (void)player::updateCameraRig(flight, takeoff);
        expect(std::abs(flight.airEyeOffset) <= player::CameraRigTuning{}.airTravelMeters,
               "a step cannot be carried into flight");
        input.playerPosition.y += 6 * direction;
        const auto corrected = player::updateCameraRig(state, input);
        expectNear(corrected.position.y - corrected.headBobOffset.y, input.playerPosition.y + 1.65F, .00001F,
                   "correction outside step range resets support lag");
        expect(state.airEyeOffset == 0.F, "warp clears socket offset");
        input.movementMode = Mode::WallRunning;
        input.wallRunNormal.x = direction;
        player::resetCameraRig(state);
        float previous = 0;
        for (int yaw = 85; yaw <= 95; ++yaw) {
            input.authoredView.yawDegrees = static_cast<float>(yaw);
            const auto frame = player::updateCameraRig(state, input);
            expect(std::abs(frame.rollDegrees - previous) < 2.F, "camera crosses the wall normal continuously");
            expectNear(frame.view.yawDegrees, input.authoredView.yawDegrees, .00001F, "wall stride preserves yaw");
            previous = frame.rollDegrees;
        }
        expect(previous * direction < 0, "bank follows the wall after crossing");
        input.visualMotionScale = 0.F;
        expect(player::updateCameraRig(state, input).rollDegrees == 0.F, "disabling bank clears it immediately");
    }
}

void testWallExitKeepsAim() {
    using namespace nemisis;
    for (float side : {-1.F, 1.F}) {
        for (bool detach : {false, true}) {
            player::CameraRigInput input;
            input.movementMode = movement::MovementMode::WallRunning;
            input.wallRunNormal.x = side;
            input.playerVelocity.z = 8.F;
            player::CameraRigState state;
            float previous = 0, largest = 0;
            for (float yaw : {87.F, 89.F, 90.F, 91.F, 93.F}) {
                input.authoredView.yawDegrees = yaw;
                if (detach && yaw >= 90.F) {
                    input.movementMode = movement::MovementMode::Airborne;
                    input.playerVelocity = {side * 6.2F, 6.78F, 5.4F};
                }
                const auto frame = player::updateCameraRig(state, input);
                const auto aim = player::viewVectors(input.authoredView).forward;
                expect((player::viewVectors(frame.view).forward - aim).lengthSquared() == 0.F,
                    "wall release leaves the authored aiming vector untouched");
                if (yaw != 87.F) largest = std::max(largest, std::abs(previous - frame.rollDegrees));
                previous = frame.rollDegrees;
            }
            std::cout << "WALL_LOOK side=" << side << " detach=" << detach << " largest_roll_delta=" << largest << '\n';
            expect(largest < 1.F, "wall release and crossing stay below one degree per sample");
        }
    }
}

void testWeaponRecoilAffectsVisualView() {
    nemisis::player::CameraRigState state{};
    nemisis::player::CameraRigInput input{};
    input.weapon.recoilPitchOffsetDegrees = 1.0F;
    input.weapon.recoilYawOffsetDegrees = 0.5F;

    const auto frame = nemisis::player::updateCameraRig(state, input);

    expect(nemisis::player::viewVectors(frame.view).forward.y > 0.0F, "positive recoil raises the view in world space");
    expect(frame.view.yawDegrees > 0.0F, "recoil nudges visual yaw");
}

void testAdsNarrowsVisualFov() {
    nemisis::player::CameraRigState state{};
    nemisis::player::CameraRigInput input{};
    input.fixedDeltaSeconds = 1.0F / 60.0F;

    auto frame = nemisis::player::updateCameraRig(state, input);
    const float baseFov = frame.verticalFovDegrees;

    input.adsHeld = true;
    input.weapon.adsAlpha = 1.0F;
    for (int i = 0; i < 30; ++i) {
        frame = nemisis::player::updateCameraRig(state, input);
    }

    expect(frame.verticalFovDegrees < baseFov - 4.0F, "ADS narrows visual FOV clearly");
    expect(frame.adsAlpha > 0.90F, "camera rig exposes ADS alpha");
}

void testFastLookProducesBoundedWeaponInertia() {
    nemisis::player::CameraRigState state{};
    nemisis::player::CameraRigInput input{};
    input.fixedDeltaSeconds = 1.0F / 60.0F;
    (void)nemisis::player::updateCameraRig(state, input);

    input.authoredView.yawDegrees = -28.0F;
    const auto hip = nemisis::player::updateCameraRig(state, input);
    expectNear(hip.view.yawDegrees, -28.0F, 0.001F, "camera follows mouse yaw in the same tick");
    expect(hip.weaponSwayOffset.x < -0.01F, "fast right look lags the weapon left");
    expect(hip.weaponSwayOffset.x >= -0.061F, "look inertia remains inside the viewmodel clipping budget");

    nemisis::player::CameraRigState adsState{};
    input.authoredView = {};
    input.weapon.adsAlpha = 1.0F;
    (void)nemisis::player::updateCameraRig(adsState, input);
    input.authoredView.yawDegrees = -28.0F;
    const auto ads = nemisis::player::updateCameraRig(adsState, input);
    expectNear(ads.view.yawDegrees, -28.0F, 0.001F, "ADS preserves immediate aim");
    expect(-ads.weaponSwayOffset.x < -hip.weaponSwayOffset.x, "ADS damps look inertia for sight stability");
}

void testLandingKickStartsAndRecovers() {
    nemisis::player::CameraRigState state{};
    nemisis::player::CameraRigInput input{};
    input.fixedDeltaSeconds = 1.0F / 60.0F;
    input.movementMode = nemisis::movement::MovementMode::Airborne;
    input.playerVelocity.y = -9.0F;
    (void)nemisis::player::updateCameraRig(state, input);

    input.movementMode = nemisis::movement::MovementMode::Grounded;
    input.playerVelocity.y = 0.0F;
    const auto landed = nemisis::player::updateCameraRig(state, input);
    expect(landed.weaponSwayOffset.y < 0.0F, "landing impulse settles the held weapon downward");

    for (int i = 0; i < 30; ++i) {
        (void)nemisis::player::updateCameraRig(state, input);
    }
    expectNear(state.weaponSwayOffset.y, 0.0F, 0.003F, "the held weapon settles promptly after impact");
}

void testLandingCompressionFollowsImpactAndMotionSettings() {
    using namespace nemisis::player;
    CameraRigState firm, soft, ads, reduced;
    CameraRigInput input;
    input.authoredView = {-36.0F, 8.0F};
    input.movementMode = nemisis::movement::MovementMode::Airborne;
    input.playerVelocity.y = -10.0F;
    (void)updateCameraRig(firm, input);
    (void)updateCameraRig(ads, input);
    (void)updateCameraRig(reduced, input);
    input.playerVelocity.y = -2.0F;
    (void)updateCameraRig(soft, input);

    input.movementMode = nemisis::movement::MovementMode::Grounded;
    input.playerVelocity.y = 0.0F;
    const auto eye = gameplayEyePosition(input.playerPosition, input.movementMode, 0.0F);
    float firmPeak = 0.0F;
    float softPeak = 0.0F;
    float adsPeak = 0.0F;
    float previousCompression = 0.0F;
    int firmPeakTick = 0;
    for (int tick = 0; tick < 32; ++tick) {
        input.visualMotionScale = 1.0F;
        input.weapon.adsAlpha = 0.0F;
        const auto firmFrame = updateCameraRig(firm, input);
        const float compression = eye.y - firmFrame.position.y;
        if (tick == 0) {
            expectNear(compression, 0.0F, 0.00001F, "contact follows the solved eye before visible compression");
        }
        expect(compression >= -0.00001F, "the eyes recover without overshooting the stance");
        expectNear(compression, previousCompression, 0.009F, "compression stays continuous across the contact frames");
        previousCompression = compression;
        if (compression > firmPeak) {
            firmPeak = compression;
            firmPeakTick = tick;
        }
        expectNear(firmFrame.view.pitchDegrees, input.authoredView.pitchDegrees, 0.00001F,
                   "landing compression preserves pitch");
        expectNear(firmFrame.view.yawDegrees, input.authoredView.yawDegrees, 0.00001F,
                   "landing compression preserves yaw");
        softPeak = std::max(softPeak, eye.y - updateCameraRig(soft, input).position.y);
        input.weapon.adsAlpha = 1.0F;
        adsPeak = std::max(adsPeak, eye.y - updateCameraRig(ads, input).position.y);
        input.weapon.adsAlpha = 0.0F;
        input.visualMotionScale = 0.0F;
        const auto reducedFrame = updateCameraRig(reduced, input);
        expectNear(reducedFrame.position.y, eye.y, 0.00001F, "zero motion scale removes the landing compression");
        expectNear(reducedFrame.weaponSwayOffset.y, 0.0F, 0.00001F, "zero motion scale removes landing weapon sway");
    }
    expect(firmPeak >= 0.012F && firmPeak <= 0.018F, "a firm landing has bounded visible compression");
    expect(firmPeakTick >= 2 && firmPeakTick <= 6, "compression peaks after contact within 100 ms");
    expect(softPeak > 0.0F && softPeak < firmPeak * 0.25F, "a light landing has less compression");
    expect(adsPeak > 0.0F && adsPeak < firmPeak * 0.35F, "ADS dampens visible compression");
    expectNear(firm.position.y, eye.y, 0.0003F, "camera recovers to the solved eye within half a second");
}

void testStrafePresentationUsesCameraRightAtEveryHeading() {
    using namespace nemisis::player;
    for (float yaw : {-120.F, 0.F, 90.F}) {
        CameraRigState rightState, leftState;
        CameraRigInput input;
        input.authoredView.yawDegrees = yaw;
        const auto right = viewVectors(input.authoredView).horizontalRight;
        input.playerVelocity = right * 5;
        const auto rightFrame = updateCameraRig(rightState, input);
        input.playerVelocity = right * -5;
        const auto leftFrame = updateCameraRig(leftState, input);
        expect(rightFrame.weaponSwayOffset.x < 0 && leftFrame.weaponSwayOffset.x > 0,
               "lateral weapon inertia opposes human strafe direction at every world yaw");
        expect(rightFrame.rollDegrees > 0 && leftFrame.rollDegrees < 0,
               "camera roll uses view-relative lateral motion rather than fixed world X");
        expectNear(rightFrame.weaponSwayOffset.x, -leftFrame.weaponSwayOffset.x, .00001F,
                   "left/right camera sway remains symmetric without changing movement state");
    }
}

void testWallContactAndReducedMotion() {
    using namespace nemisis::player;
    CameraRigInput input{};
    input.movementMode = nemisis::movement::MovementMode::WallRunning;
    input.playerVelocity = {0.0F, 0.0F, 8.0F};
    input.wallRunNormal = {1.0F, 0.0F, 0.0F};
    input.weapon.recoilPitchOffsetDegrees = 2.0F;
    CameraRigState rightState{};
    const auto right = updateCameraRig(rightState, input);

    input.wallRunNormal.x = -1.0F;
    CameraRigState leftState{};
    const auto left = updateCameraRig(leftState, input);
    const auto cameraUp = [](float roll) {
        return novacore::render::cameraFrame({.rollDegrees = roll}).up;
    };
    expect(cameraUp(right.rollDegrees).x > 0.0F && cameraUp(left.rollDegrees).x < 0.0F,
           "camera up points away from each wall in the renderer's coordinate frame");
    input.visualMotionScale = .65F;
    CameraRigState normalState{};
    const auto normal = updateCameraRig(normalState, input);
    expect(normal.rollDegrees < -14.0F && normal.rollDegrees >= left.rollDegrees,
           "default shake keeps a clear, bounded bank on the left wall");

    input.visualMotionScale = 0.0F;
    input.authoredView = {30.0F, -10.0F};
    CameraRigState reducedState{};
    const auto reduced = updateCameraRig(reducedState, input);
    expectNear(reduced.rollDegrees, 0.0F, 0.001F, "motion scale zero disables presentation roll");
    expectNear(reduced.headBobOffset.y, 0.0F, 0.001F, "motion scale zero disables head bob");
    expectNear(reduced.view.pitchDegrees, input.authoredView.pitchDegrees, 0.001F,
               "reduced motion keeps immediate aim and omits visual recoil");
    expectNear(reduced.verticalFovDegrees, left.verticalFovDegrees, 0.001F,
               "reduced motion preserves the wallrun FOV");
}

void testGroundedStrideCadence() {
    using namespace nemisis::player;
    CameraRigState state{};
    CameraRigInput input{};
    input.playerVelocity = {0, 0, 8.6F};
    input.sprintHeld = true;
    input.authoredView.yawDegrees = 90.0F;
    float previous = 0.0F;
    bool rising = false;
    int peaks = 0;
    for (int tick = 0; tick < 120; ++tick) {
        const auto frame = updateCameraRig(state, input);
        const bool nextRising = frame.headBobOffset.y > previous;
        if (rising && !nextRising) ++peaks;
        rising = nextRising;
        previous = frame.headBobOffset.y;
        expectNear(frame.headBobOffset.x, 0.0F, 0.00001F, "walking sway follows camera right after a quarter turn");
    }
    expect(peaks == 6 || peaks == 7, "two seconds of sprint contains six to seven foot contacts");
    input.movementMode = nemisis::movement::MovementMode::Sliding;
    for (int tick = 0; tick < 60; ++tick) (void)updateCameraRig(state, input);
    expect(state.headBobOffset.lengthSquared() < 1e-8F, "a sustained glide releases the footstep oscillation");
}

void testGroundedCrouchBlendsCameraStrideAndSprintFov() {
    using namespace nemisis::player;
    CameraRigInput input{};
    // Sample identical speed and gait phases to isolate the effect of posture.
    // A held sprint request can persist while the collision capsule stays low.
    input.playerVelocity = {0, 0, 2.8F};
    CameraRigState walk, sprint, lowering, crouch, crouchSprint, reduced;
    float walkPeak = 0.0F, crouchPeak = 0.0F;
    for (int tick = 0; tick < 120; ++tick) {
        input.sprintHeld = false;
        input.crouchFraction = 0.0F;
        input.visualMotionScale = 1.0F;
        const auto standingWalk = updateCameraRig(walk, input);
        input.crouchFraction = 1.0F;
        const auto lowWalk = updateCameraRig(crouch, input);
        input.sprintHeld = true;
        const auto lowSprintRequest = updateCameraRig(crouchSprint, input);
        expectNear(lowSprintRequest.headBobOffset.y, lowWalk.headBobOffset.y, 0.00001F,
                   "held sprint cannot amplify crouched bob");
        expectNear(lowSprintRequest.verticalFovDegrees, standingWalk.verticalFovDegrees, 0.0001F,
                   "held sprint cannot widen FOV while still crouched");

        input.crouchFraction = 0.5F;
        const auto partial = updateCameraRig(lowering, input);
        input.crouchFraction = 0.0F;
        const auto standingSprint = updateCameraRig(sprint, input);
        expect(partial.verticalFovDegrees > lowSprintRequest.verticalFovDegrees &&
                   partial.verticalFovDegrees < standingSprint.verticalFovDegrees,
               "sprint FOV blends through the resolved stance");
        expect(partial.headBobOffset.y >= lowSprintRequest.headBobOffset.y &&
                   partial.headBobOffset.y <= standingSprint.headBobOffset.y,
               "stride amplitude blends through the resolved stance");

        input.crouchFraction = 1.0F;
        input.visualMotionScale = 0.0F;
        const auto reducedMotion = updateCameraRig(reduced, input);
        const auto eye = gameplayEyePosition(input.playerPosition, input.movementMode, 1.0F);
        expectNear(reducedMotion.position.y, eye.y, 0.00001F, "reduced motion follows the solved crouched eye");
        expectNear(reducedMotion.view.pitchDegrees, input.authoredView.pitchDegrees, 0.00001F,
                   "reduced motion preserves authored aim");
        walkPeak = std::max(walkPeak, standingWalk.headBobOffset.y);
        crouchPeak = std::max(crouchPeak, lowWalk.headBobOffset.y);
    }
    expect(crouchPeak > 0.0F && crouchPeak < walkPeak * 0.75F, "crouched gait retains a quieter stride");
}

void testTraversalViewEnvelopes() {
    using namespace nemisis;
    player::CameraRigInput input{};
    input.playerVelocity = {0, 0, 8.6F};
    input.sprintHeld = true;
    const auto sample = [&](movement::MovementMode mode) {
        player::CameraRigState state{};
        input.movementMode = mode;
        return player::updateCameraRig(state, input);
    };
    const auto running = sample(movement::MovementMode::Grounded);
    const auto sliding = sample(movement::MovementMode::Sliding);
    input.wallRunNormal = {1, 0, 0};
    const auto wall = sample(movement::MovementMode::WallRunning);
    expect(wall.rollDegrees >= 14 && wall.rollDegrees < 19, "full wall bank stays legible");
    expect(running.verticalFovDegrees < sliding.verticalFovDegrees &&
        sliding.verticalFovDegrees < wall.verticalFovDegrees && wall.verticalFovDegrees <= 83,
        "distinct speed envelopes do not stack held sprint with traversal");
    input.sprintHeld = false;
    expectNear(sample(movement::MovementMode::Sliding).verticalFovDegrees, sliding.verticalFovDegrees,
        .001F, "slide owns the lens even with sprint released");
    input.weapon.adsAlpha = 1.0F;
    expectNear(sample(movement::MovementMode::Grounded).verticalFovDegrees,
        sample(movement::MovementMode::WallRunning).verticalFovDegrees, .001F,
        "settled aim preserves its visual magnification");
    input = {};
    player::CameraRigState state{};
    (void)player::updateCameraRig(state, input);
    input.movementMode = movement::MovementMode::Airborne;
    input.playerVelocity.y = 6.0F;
    for (int i = 0; i < 10; ++i) (void)player::updateCameraRig(state, input);
    expect(state.airEyeOffset < -.007F && state.airEyeOffset > -.017F, "bounded inertial takeoff");
    input.playerVelocity.y = -7.0F;
    for (int i = 0; i < 10; ++i) (void)player::updateCameraRig(state, input);
    expect(state.airEyeOffset > .006F && state.airEyeOffset < .017F, "descent leads into compression");
    input.movementMode = movement::MovementMode::Grounded;
    input.landingSpeed = 0;
    (void)player::updateCameraRig(state, input);
    expect(state.landingKick == 0 && state.airEyeOffset == 0, "no impact from a corrected mode alone");
    input.landingSpeed = 9;
    (void)player::updateCameraRig(state, input);
    expect(state.landingKick > 0, "a confirmed landing is consumed independently of the preview mode edge");
}

void testCameraLoad() {
    using namespace nemisis;
    using namespace nemisis::player;
    CameraRigState state{};
    CameraRigInput input{};
    input.movementMode = movement::MovementMode::Airborne;
    (void)updateCameraRig(state, input);
    input.playerVelocity = {-5,0,0};
    for (int tick = 0; tick < 5; ++tick) (void)updateCameraRig(state, input);
    expect(state.loadRollDegrees > .22F && state.loadRollDegrees < .32F, "lateral load is bounded and camera relative");
    const auto peak = state;
    for (float scale : {0.F, 1.F}) {
        state = peak;
        input.visualMotionScale = scale;
        input.weapon.adsAlpha = scale;
        auto reference = state;
        reference.rollDegrees -= reference.loadRollDegrees;
        reference.loadRollDegrees = 0.F;
        reference.inertia = {};
        const auto actual = updateCameraRig(state, input);
        const auto base = updateCameraRig(reference, input);
        expect(state.loadRollDegrees == 0.F && std::abs(actual.rollDegrees - base.rollDegrees) < 1.e-6F,
               "reduced motion or full ADS removes the load on this tick");
        expect((actual.position - base.position).lengthSquared() == 0.F &&
               actual.view.yawDegrees == base.view.yawDegrees && actual.view.pitchDegrees == base.view.pitchDegrees &&
               actual.verticalFovDegrees == base.verticalFovDegrees,
               "the extra bank never alters eye, look or FOV");
    }

    // Exact integration at the same physical time with different subdivisions.
    // These are direct samples of the camera response, not changes to game Hz.
    for (int hz : {60, 120, 165, 240, 0}) {
        resetCameraRig(state);
        input = {};
        input.movementMode = movement::MovementMode::Airborne;
        (void)updateCameraRig(state, input);
        input.playerVelocity = {-5,0,0};
        constexpr double irregular[] = {.005, .012, .027, .003, .008};
        double remaining = 5. / 60.;
        for (int i = 0; remaining > 1.e-9 && i < 40; ++i) {
            const double dt = std::min(remaining, hz ? 1. / hz : irregular[i % 5]);
            input.fixedDeltaSeconds = static_cast<float>(dt);
            (void)updateCameraRig(state, input);
            remaining -= dt;
        }
        expectNear(state.loadRollDegrees, peak.loadRollDegrees, 2.e-6F, "same load at the same physical instant");
        input.fixedDeltaSeconds = 1.F / 60.F;
        for (int i = 0; i < 60; ++i) (void)updateCameraRig(state, input);
        expectNear(state.loadRollDegrees, 0.F, .00001F, "coasting damps the impulse completely");
    }
}

void testPresentedLoadAndCuts() {
    using namespace nemisis;
    using namespace nemisis::player;
    using novacore::math::Vec3;
    novacore::physics::PhysicsWorld world;
    CameraRigState state;
    CameraTravel travel;
    CameraRigInput input;
    input.authoredView = {90, 12};
    dev::GreyboxCollisionResult hit;
    hit.swept = true;
    const auto sample = [&](bool reduced = false, double alpha = 1.) {
        movement::PlayerMovementState m;
        m.mode = input.movementMode;
        m.crouchFraction = input.crouchFraction;
        m.hasWallRunContact = hit.nearWallRunSurface = m.mode == movement::MovementMode::WallRunning;
        m.wallRunNormal = hit.wallNormal = input.wallRunNormal;
        travel.beginTick();
        travel.confirm(hit, {}, m);
        const auto frame = travel.updateRig(state, input, reduced);
        // A new animated eye and a late mouse sample arrive after the tick.
        const Vec3 socket{0, input.crouchFraction == 1.F ? 1.18F : 1.65F, .03F};
        novacore::render::RenderCamera3D camera;
        camera.position = socket + travel.renderOffset(world, {}, socket, alpha);
        camera.pitchDegrees = frame.view.pitchDegrees + 2.F;
        camera.yawDegrees = frame.view.yawDegrees + 1.F;
        travel.applyLens(camera, {91,14}, alpha);
        return camera;
    };
    (void)sample();
    input.playerVelocity = {7,0,5};
    input.sprintHeld = true;
    for (int i = 0; i < 4; ++i) (void)sample();
    const auto push = sample();
    expect(push.position.x < -.014F && push.position.z < .023F && push.pitchDegrees > 14.4F,
        "forward and lateral loads oppose acceleration in the current camera basis");
    input.playerVelocity = {-7,0,-5};
    for (int i = 0; i < 4; ++i) (void)sample();
    const auto brake = sample();
    expect(brake.position.x > .014F && brake.position.z > .037F && brake.pitchDegrees < 13.6F,
        "reversing direction reverses both loads without a mode change");
    input.visualMotionScale = 0.F;
    const auto muted = sample();
    expect(muted.pitchDegrees == 14 && muted.rollDegrees == 0 && muted.verticalFovDegrees > 74 &&
           muted.position.x == 0, "shake mute leaves the sprint field of view available");
    input.visualMotionScale = 2.F;
    input.weapon.recoilPitchOffsetDegrees = 2.F;
    input.movementMode = movement::MovementMode::WallRunning;
    input.wallRunNormal = {0,0,1};
    const auto quiet = sample(true);
    expect(quiet.pitchDegrees == 14 && quiet.yawDegrees == 91 && quiet.rollDegrees == 0 &&
           quiet.verticalFovDegrees == 74 && quiet.position.z == 0 && state.view.pitchDegrees > 12,
        "reduce motion keeps late look while cancelling socket gait, roll, pitch and speed zoom");
    const auto active = sample();
    expect(std::abs(active.rollDegrees) > 2.F, "restoring full movement restores the bank");
    resetCameraRig(state);
    input = {};
    input.authoredView = {90,12};
    const auto respawn = sample(false, 0.);
    expect(respawn.pitchDegrees == 14 && respawn.rollDegrees == 0 && respawn.verticalFovDegrees == 74 &&
           (respawn.position - Vec3{0,1.65F,.03F}).lengthSquared() == 0.F,
        "same-position respawn does not inherit lens or travel history");

    input.movementMode = movement::MovementMode::Sliding;
    input.crouchFraction = 1.F;
    const auto slide = sample();
    expectNear(slide.pitchDegrees, 14.F, .00001F, "first slide frame preserves late look");
    input.movementMode = movement::MovementMode::Airborne;
    input.playerVelocity.y = 6.F;
    const auto interrupted = sample();
    expectNear(interrupted.pitchDegrees, 14.F, .00001F, "immediate jump preserves late look");
    expect(slide.position.y > 1.54F && interrupted.position.y < slide.position.y &&
           interrupted.position.y > slide.position.y - .1F, "jump on the next tick cannot drop the entire stance");
    world.addStaticCollider({"lintel", novacore::physics::SurfaceKind::Wall, {0,1.44F,0}, {2,.04F,2}, true});
    expect(sample(false, 0.).position.y < 1.32F, "a low roof immediately cancels slide descent lag");
    input.movementMode = movement::MovementMode::Grounded;
    input.playerVelocity = {};
    input.landingSpeed = 11.F;
    (void)sample();
    input.movementMode = movement::MovementMode::Airborne;
    input.landingSpeed = 0;
    input.playerVelocity.y = 6.F;
    const auto again = sample();
    expect(again.pitchDegrees < 13.8F && again.rollDegrees > -4.F, "jump retains a bounded landing response");
    input.playerVelocity = {};
    input.movementMode = movement::MovementMode::Grounded;
    for (int i = 0; i < 90; ++i) (void)sample();
    const auto still = sample();
    expectNear(still.pitchDegrees, 14.F, .00001F, "no pitch drift after the interrupted landing");
    expectNear(still.rollDegrees, 0.F, .00001F, "no remaining slide bank");
    expectNear(still.verticalFovDegrees, 74.F, .0001F, "no remaining speed zoom");

    input.movementMode = movement::MovementMode::Sliding;
    input.playerVelocity = {0,0,9};
    for (int tick = 0; tick < 10; ++tick) (void)sample();
    input.playerVelocity = {4,0,6};
    for (int tick = 0; tick < 5; ++tick) (void)sample();
    expect(std::abs(sample().rollDegrees) > .3F, "slide has a load before the comfort cut");
    const auto reduced = sample(true, 0.);
    expect(reduced.pitchDegrees == 14 && reduced.rollDegrees == 0 && reduced.verticalFovDegrees == 74 &&
           reduced.position.x == 0 && reduced.position.z == 0, "reduce motion clears a loaded slide on this tick");
    input.weapon.adsAlpha = 1.F;
    input.playerVelocity = {-4,0,6};
    const auto aimed = sample();
    expect(aimed.rollDegrees == 0 && aimed.pitchDegrees == 14, "full ADS prevents a new slide bank");
    expectNear(aimed.verticalFovDegrees, 74.F * (1.F - .18F * state.adsAlpha), .00001F,
        "braking never changes the ADS target");
    resetCameraRig(state);
    input = {};
    input.authoredView = {90,12};
    const auto clean = sample(false, 0.);
    expect(clean.pitchDegrees == 14 && clean.rollDegrees == 0 && clean.verticalFovDegrees == 74,
           "new life clears slide and braking history");
}

void testSlideLens() {
    using namespace nemisis;
    using namespace nemisis::player;
    using Mode = movement::MovementMode;
    using novacore::math::Vec3;
    novacore::physics::PhysicsWorld world;
    for (int hz : {60, 120, 165, 240}) {
        // Same physical curve on both sides, including the same abrupt
        // mouse turn. Sample at the display rate, advance at 60 Hz only.
        std::array<float, 75 * 4> rightRoll{};
        float rate = 0.F, mirrorError = 0.F, horizontalError = 0.F, aimError = 0.F;
        for (int side : {1, -1}) {
            CameraTravel path;
            CameraRigState state;
            movement::PlayerMovementState m;
            int sample = 0;
            float previous = 0.F, first = 0.F, opposite = 0.F, priorEye = 0.F;
            for (int tick = 0; tick < 75; ++tick) {
                const bool slide = tick > 0 && tick <= 42;
                const bool landed = tick == 74;
                const auto before = m.position;
                const int curve = std::clamp(tick - 10, 0, 12) - std::clamp(tick - 22, 0, 20);
                const float angle = side * (.03F * curve + .012F * std::clamp(tick - 59, 0, 12));
                const float speed = 11.5F - .25F * std::min(tick, 10) - .09F * std::clamp(tick - 10, 0, 32);
                m.mode = slide ? Mode::Sliding : (landed ? Mode::Grounded : Mode::Airborne);
                m.crouchFraction = slide ? 1.F : 0.F;
                const float flight = tick == 0 ? -8.F : 6.F - .4F * (tick - 43);
                m.velocity = {-std::sin(angle) * speed, slide || landed ? 0.F : flight, std::cos(angle) * speed};
                m.position = tick == 0 ? Vec3{0,.13F,0} : before + m.velocity * (1.F / 60.F);
                if (slide || landed) m.position.y = 0.F;
                dev::GreyboxCollisionResult hit;
                hit.swept = true;
                hit.grounded = slide || landed;
                hit.position = m.position;
                hit.sweepStartPosition = before;
                hit.appliedDisplacement = m.position - before;
                path.beginTick();
                path.confirm(hit, before, m, true);
                CameraRigInput input;
                input.playerPosition = m.position;
                input.playerVelocity = m.velocity;
                input.movementMode = m.mode;
                input.crouchFraction = m.crouchFraction;
                input.landingSpeed = tick == 1 ? 8.F : (landed ? 6.F : 0.F);
                input.authoredView = {tick < 7 ? 0.F : 155.F, 6.F};
                input.weapon.adsAlpha = std::clamp(std::min(tick - 42, 66 - tick) * .1F, 0.F, 1.F);
                input.weapon.recoilPitchOffsetDegrees = 1.5F;
                input.weapon.recoilYawOffsetDegrees = -.75F;
                const auto pose = path.updateRig(state, input, false);
                const auto socket = tick == 0 ? pose.position : pose.position + Vec3{.015F,0,-.025F};
                while (sample * 60 < (tick + 1) * hz) {
                    const double alpha = double((sample * 60) % hz) / hz;
                    novacore::render::RenderCamera3D camera;
                    camera.position = socket + path.renderOffset(world, m.position, socket, alpha);
                    camera.pitchDegrees = pose.view.pitchDegrees + 1.F;
                    camera.yawDegrees = pose.view.yawDegrees - 3.F;
                    const auto aim = novacore::render::cameraFrame(camera).forward;
                    path.applyLens(camera, input.authoredView, alpha);
                    aimError = std::max(aimError, (novacore::render::cameraFrame(camera).forward - aim).lengthSquared());
                    if (tick > 0) {
                        const auto expected = before + (m.position - before) * static_cast<float>(alpha);
                        horizontalError = std::max({horizontalError, std::abs(camera.position.x - expected.x),
                                                     std::abs(camera.position.z - expected.z)});
                    }
                    const float roll = camera.rollDegrees;
                    if (side > 0) rightRoll[sample] = roll;
                    else mirrorError = std::max(mirrorError, std::abs(rightRoll[sample] + roll));
                    rate = std::max(rate, std::abs(roll - previous) * hz);
                    previous = roll;
                    if (tick <= 10) expectNear(roll, 0.F, .0001F, "straight braking and a fast look cannot bank");
                    if (tick == 22) first = roll;
                    if (tick == 42) opposite = roll;
                    ++sample;
                }
                const auto finalEye = socket + path.renderOffset(world, m.position, socket, 1.);
                horizontalError = std::max({horizontalError, std::abs(finalEye.x - m.position.x),
                                            std::abs(finalEye.z - m.position.z)});
                const float eye = finalEye.y;
                if (tick >= 43) expect(eye - priorEye <= 8.01F / 60.F, "standing up cannot add a second takeoff");
                priorEye = eye;
                if (tick == 10) {
                    novacore::render::RenderCamera3D stop;
                    path.applyLens(stop, input.authoredView, 1.);
                    expect(stop.verticalFovDegrees < pose.verticalFovDegrees - .15F,
                           "braking compresses the lens even above the sprint FOV speed limit");
                }
            }
            expect(first * side < -.8F && opposite * side > .8F, "slide tracks the turn and countersteer");
            expectNear(previous, 0.F, .002F, "slide jump levels without a residual bank");
        }
        std::cout << "SLIDE_LENS hz=" << hz << " peak_deg_s=" << rate << " mirror=" << mirrorError
                  << " horizontal_m=" << horizontalError << " aim_error_sq=" << aimError << '\n';
        expect(rate < 22.F && mirrorError < .0001F, "slide roll has a bounded and symmetric reversal");
        expect(horizontalError < .00001F && aimError < 1.e-12F, "slide and jump preserve eye path, late look and recoil");
    }
}

void testSweptWallLens() {
    using namespace nemisis;
    using namespace nemisis::player;
    using Mode = movement::MovementMode;
    using novacore::math::Vec3;
    using namespace novacore::physics;
    PhysicsWorld world;
    world.addStaticCollider({"east", SurfaceKind::WallRun, {.7F, 3, 5}, {.2F, 3, 14}, true});
    world.addStaticCollider({"west", SurfaceKind::WallRun, {-1.5F, 3, 5}, {.2F, 3, 14}, true});
    for (int hz : {60, 120, 165, 240}) {
        CameraTravel path;
        CameraRigState rig;
        movement::PlayerMovementState m;
        m.position = {0, 1, 0};
        int sample = 0;
        float last = 0, rate = 0, first = 0, opposite = 0, aimError = 0, residual = 0;
        for (int tick = 1; tick <= 115; ++tick) {
            const bool crossing = tick >= 21 && tick <= 28;
            CharacterSweepQuery query;
            query.startPosition = m.position;
            query.radius = dev::kPlayerCapsuleRadius;
            query.height = dev::kPlayerStandingHeight;
            query.wallProbeDistance = .12F;
            query.enableStepUp = query.enableGroundSnap = false;
            query.desiredDisplacement = {crossing ? -.1F : 0.F, 0, .13F};
            const auto sweep = world.sweepCharacter(query);
            dev::GreyboxCollisionResult hit;
            hit.swept = true;
            hit.position = sweep.resolve.position;
            hit.appliedDisplacement = sweep.appliedDisplacement;
            hit.sweepStartPosition = sweep.startPosition;
            hit.wallNormal = sweep.resolve.wallNormal;
            hit.nearWallRunSurface = sweep.resolve.nearWallRunSurface;
            m.position = hit.position;
            m.velocity = hit.appliedDisplacement * 60.F;
            m.hasWallRunContact = hit.nearWallRunSurface && tick >= 4 && !crossing && tick < 52;
            m.mode = m.hasWallRunContact ? Mode::WallRunning : Mode::Airborne;
            if (m.hasWallRunContact) m.wallRunNormal = hit.wallNormal;
            m.tech.wallJumpDetachTriggered = tick == 21;
            // Stale movement state after losing support must not sustain
            // the bank. Leave the old normal and mode in the rig input.
            if (tick >= 52 && tick < 110) m.mode = Mode::WallRunning;
            path.beginTick();
            path.confirm(hit, query.startPosition, m, true);
            CameraRigInput input;
            input.playerPosition = m.position;
            input.playerVelocity = m.velocity;
            input.movementMode = m.mode;
            input.wallRunNormal = m.wallRunNormal;
            input.authoredView = {5.F, -3.F};
            input.weapon.adsAlpha = std::clamp((tick - 31) * .1F, 0.F, 1.F);
            if (tick >= 30) input.weapon.recoilPitchOffsetDegrees = 2.F;
            const auto pose = path.updateRig(rig, input, false);
            while (sample * 60 < tick * hz) {
                const double alpha = double((sample * 60) % hz) / hz;
                novacore::render::RenderCamera3D camera;
                camera.position = pose.position + path.renderOffset(world, m.position, pose.position, alpha);
                camera.pitchDegrees = pose.view.pitchDegrees + 1.F;
                camera.yawDegrees = pose.view.yawDegrees - 2.F;
                const auto before = novacore::render::cameraFrame(camera).forward;
                path.applyLens(camera, {3.F, -2.F}, alpha);
                if (tick >= 4 && tick < 52) {
                    const auto delta = novacore::render::cameraFrame(camera).forward - before;
                    aimError = std::max(aimError, delta.lengthSquared());
                }
                rate = std::max(rate, std::abs(camera.rollDegrees - last) * hz);
                last = camera.rollDegrees;
                if (tick == 20) first = last;
                if (tick == 51) opposite = last;
                if (tick == 109) residual = last;
                if (tick >= 110) expect(std::abs(last) < .05F, "clearing stale mode cannot revive the old bank");
                ++sample;
            }
        }
        std::cout << "WALL_LENS hz=" << hz << " peak_deg_s=" << rate << " bank=" << first << "/"
                  << opposite << " aim_error_sq=" << aimError << " residual=" << residual << '\n';
        expect(first < -13.F && opposite > 13.F, "swept contact steers the lens through both banks");
        expect(rate < 113.F, "contact reversal keeps a bounded angular speed");
        expect(aimError < 1.e-12F, "wall approach, push-off and opposite catch preserve late look and recoil");
        expectNear(residual, 0.F, .001F, "a stale normal cannot sustain a wall bank");
    }
}

void testCameraTravelHistory() {
    using namespace nemisis;
    using novacore::math::Vec3;
    novacore::physics::PhysicsWorld world;
    movement::PlayerMovementState motion;
    player::CameraTravel path;
    const auto publish = [&](float previous, float start, float end, bool predicted = true) {
        motion.position.x = end;
        dev::GreyboxCollisionResult hit;
        hit.swept = hit.grounded = true;
        hit.sweepStartPosition.x = start;
        hit.position = motion.position;
        hit.requestedDisplacement = hit.appliedDisplacement = hit.position - hit.sweepStartPosition;
        path.beginTick();
        path.confirm(hit, {previous,0,0}, motion, predicted);
    };
    const auto sample = [&](double alpha, float socket = 0.F) {
        const auto eye = motion.position + Vec3{socket, 1.65F, 0};
        return eye + path.renderOffset(world, motion.position, eye, alpha);
    };
    publish(0,0,0);
    (void)sample(1);
    publish(0, .1F, .2F);
    expectNear(sample(0).x, 0, .00001F, "correction starts at the last displayed tick endpoint");
    const auto halfway = sample(.5);
    const auto end = sample(1);
    expect(end.x > .1F && end.x < .2F, "prediction correction is spread over several ticks");
    expectNear(halfway.x, .5F * end.x, .00001F, "interpolate the corrected endpoint");
    expectNear(sample(.5).x, halfway.x, .00001F, "sampling order cannot advance correction time");
    expectNear(motion.position.x, .2F, 0, "camera never writes to the corrected motor");
    for (int tick = 0; tick < 30; ++tick) {
        publish(.2F,.2F,.2F);
        (void)sample(.25);
    }
    expectNear(sample(1).x, .2F, .00001F, "small corrections settle at the predicted position");
    publish(.2F, 7.F, 7.1F);
    expectNear(sample(0).x, 7.1F, .00001F, "large correction cuts the camera path");
    publish(7.1F, 7.2F, 7.3F, false);
    expectNear(sample(0).x, 7.3F, .00001F, "a local depenetration cannot become a network correction");
    publish(7.4F, 7.4F, 7.5F);
    expectNear(sample(0).x, 7.5F, .00001F, "teleport before a short sweep breaks continuity");
    path = {};
    publish(7.5F, 7.5F, 7.6F);
    expectNear(sample(0).x, 7.6F, .00001F, "same-position respawn starts with a new socket");
    publish(7.6F, 7.6F, 7.7F);
    publish(7.7F, 7.7F, 7.8F);
    expectNear(sample(0).x, 7.8F, .00001F, "catch-up without an intervening socket never replays a stale pose");
    path.beginTick();
    expectNear(sample(0).x, 7.8F, .00001F, "missing sweep clears the previous path");

    // A ground hit may arrive in the same sweep as a hard obstruction.
    // Only the walkable contact alone may keep the replay interpolation.
    for (int obstruction : {0, 1, 2}) {
        path = {};
        publish(0, 0, 0);
        (void)sample(1);
        dev::GreyboxCollisionResult hit;
        hit.swept = hit.grounded = hit.sweepHit = hit.blocked = true;
        hit.sweepNormal = {0, 1, 0};
        hit.sweepStartPosition.x = .12F;
        motion.position = hit.position = {.22F, 0, 0};
        hit.appliedDisplacement.x = .10F;
        hit.ceilingHit = obstruction == 1;
        if (obstruction == 2) {
            dev::GreyboxContact wall;
            wall.normal = {-1, 0, 0};
            wall.blocking = true;
            hit.sweepContacts.push_back(wall);
        }
        path.beginTick();
        path.confirm(hit, {}, motion, true);
        expectNear(sample(0).x, obstruction ? .22F : 0.F, .00001F,
            "only a clear landing can bridge a small owner correction");
        expectNear(sample(1).x, obstruction ? .22F : .136F, .00001F,
            "a wall or ceiling discards the correction residual");
    }
}

void testCatchUpCameraSafety() {
    using namespace nemisis;
    using novacore::math::Vec3;
    using novacore::physics::SurfaceKind;
    novacore::physics::PhysicsWorld world;
    movement::PlayerMovementState motion;
    player::CameraTravel path;
    player::CameraRigState state;
    auto tick = [&](float x, bool low, float yaw = 0.F) {
        const auto prior = motion.position;
        motion.position.x = x;
        motion.crouchFraction = low ? 1.F : 0.F;
        dev::GreyboxCollisionResult hit;
        hit.swept = hit.grounded = true;
        hit.sweepStartPosition = prior;
        hit.position = motion.position;
        hit.appliedDisplacement = hit.position - prior;
        path.beginTick();
        path.confirm(hit, prior, motion, true);
        player::CameraRigInput input;
        input.playerPosition = motion.position;
        input.crouchFraction = motion.crouchFraction;
        input.authoredView.yawDegrees = yaw;
        return path.updateRig(state, input, false).position;
    };
    const auto at = [&](Vec3 eye, double alpha) {
        return eye + path.renderOffset(world, motion.position, eye, alpha);
    };
    // Two intervening sweeps and no socket. The first point on screen
    // must use the last simulated pose, never the older visible pose.
    (void)at(tick(0, false), 1.);
    (void)tick(.1F, false);
    const auto intermediate = tick(.2F, false);
    auto eye = tick(.3F, false);
    expect((at(eye, 0.) - intermediate).lengthSquared() < 1.e-10F,
           "catch-up begins at the preceding fixed pose");
    expectNear(at(eye, .5).x, .25F, .00001F, "catch-up interpolates only the last segment");

    // A real socket can sit off the rig axis. Its offset turns with
    // the body during the skipped tick, even across a yaw wrap.
    path = {};
    player::resetCameraRig(state);
    (void)at(tick(.3F, false, 135.F) + Vec3{.03F, -.02F, 0}, 1.);
    const auto turn = tick(.35F, false, -135.F);
    eye = tick(.38F, false, -45.F) + Vec3{-.03F, -.02F, 0};
    expect((at(eye, 0.) - (turn + Vec3{0, -.02F, -.03F})).lengthSquared() < 1.e-10F,
           "the missed pose uses a body-relative socket offset");
    (void)tick(.4F, false);
    world.addStaticCollider({"beam", SurfaceKind::Wall, {0,1.46F,0}, {2,.04F,2}, true});
    eye = tick(.5F, true);
    for (double alpha : {0., .25, .5, .75, 1.}) {
        expect(at(eye, alpha).y < 1.34F, "a skipped socket cannot interpolate through a beam");
    }

    (void)tick(.6F, true);
    eye = tick(7.F, true);
    expectNear(at(eye, 0.).x, 7.F, .00001F, "teleport discards an unpresented pose");
    (void)tick(7.1F, true);
    path = {};
    player::resetCameraRig(state);
    eye = tick(7.1F, false);
    expectNear(at(eye, 0.).y, 1.65F, .00001F, "same-position respawn clears unpresented crouch");
}

void testCameraTravelObstructions() {
    using namespace nemisis;
    using novacore::math::Vec3;
    using novacore::physics::SurfaceKind;
    novacore::physics::PhysicsWorld world;
    player::CameraTravel path;
    movement::PlayerMovementState motion;
    dev::GreyboxCollisionResult hit;
    hit.swept = hit.grounded = true;
    const auto publish = [&] {
        path.beginTick();
        path.confirm(hit, {}, motion);
    };
    const auto eyeAt = [&](Vec3 eye, double alpha) {
        return eye + path.renderOffset(world, motion.position, eye, alpha);
    };
    publish();
    (void)eyeAt({0,1.65F,0}, 1);
    // Drop into a passage in one tick. The old eye lies above the new
    // beam and the whole chord must be rejected, even with clear ends.
    world.addStaticCollider({"beam", SurfaceKind::Wall, {0,1.46F,0}, {2,.04F,2}, true});
    motion.crouchFraction = 1;
    publish();
    for (double alpha : {0., .25, .5, .75, 1.}) {
        const auto eye = eyeAt({0,1.18F,0}, alpha);
        expect(eye.y < 1.34F, "no interpolation through a newly obstructed ceiling");
    }
    publish();
    expect(eyeAt({0,1.75F,0}, 1).y < 1.34F, "animated socket cannot pass above the ceiling");
    world.addStaticCollider({"stop", SurfaceKind::Wall, {.46F,1,0}, {.03F,1,2}, true});
    publish();
    for (double alpha : {0., .25, .5, .75, 1.}) {
        expect(eyeAt({.62F,1.18F,0}, alpha).x < .35F, "socket on far side of the stop is constrained");
    }
    // A respawn has no sweep to replay. Seed only the current pose, as the
    // match client does before presenting the first frame of the new life.
    path = {};
    player::CameraRigState fresh;
    player::CameraRigInput spawn;
    spawn.playerPosition = motion.position;
    spawn.crouchFraction = motion.crouchFraction;
    (void)path.updateRig(fresh, spawn, false);
    for (double alpha : {0., .5, 1.}) {
        const auto eye = eyeAt({.62F,1.18F,0}, alpha);
        expect(eye.x < .35F && eye.y < 1.34F, "respawn constrains the eye before the first sweep");
    }
}

} // namespace

int main() {
    testSlideLens();
    testSweptWallLens();
    testPresentedLoadAndCuts();
    testCameraTravelHistory();
    testCatchUpCameraSafety();
    testCameraTravelObstructions();
    testWallExitKeepsAim();
    testSupportTravelAndAim();
    testCameraLoad();
    testTraversalViewEnvelopes();
    testRenderCameraTravelReplaysOnlyConfirmedGroundMotion();
    testRenderCameraTravelResamplesClearFlight();
    testFlightCameraTravelRejectsSupportAndCorrections();
    testTakeoffAndLandingWithChangingRenderIntervals();
    testCameraInitializesAtEyeHeight();
    testSprintExpandsFovAndBob();
    testCameraFollowsSolvedTravelAndJumpOnTheSameTick();
    testWeaponRecoilAffectsVisualView();
    testAdsNarrowsVisualFov();
    testFastLookProducesBoundedWeaponInertia();
    testLandingKickStartsAndRecovers();
    testLandingCompressionFollowsImpactAndMotionSettings();
    testStrafePresentationUsesCameraRightAtEveryHeading();
    testWallContactAndReducedMotion();
    testGroundedStrideCadence();
    testGroundedCrouchBlendsCameraStrideAndSprintFov();

    if (failures > 0) {
        std::cerr << failures << " player camera rig test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis player camera rig tests passed\n";
    return EXIT_SUCCESS;
}
