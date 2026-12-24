#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "novacore/render/CameraProjection.hpp"

#include <algorithm>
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

} // namespace

int main() {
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
