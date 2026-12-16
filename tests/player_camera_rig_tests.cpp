#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "novacore/render/CameraProjection.hpp"

#include <algorithm>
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

} // namespace

int main() {
    testTraversalViewEnvelopes();
    testRenderCameraTravelReplaysOnlyConfirmedGroundMotion();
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
