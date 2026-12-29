#include "nemisis/player/PlayerAnimation.hpp"
#include "CombatCarryReplay.hpp"
#include "nemisis/net/RemotePoseCadence.hpp"
#include "nemisis/net/RemoteMatchPlayback.hpp"
#include "../game/src/player/locomotion/ObservedLedge.hpp"
#include "../game/src/player/locomotion/TraversalContacts.hpp"
#include "../game/src/player/locomotion/TraversalMotion.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <span>
#include <string_view>
#include <utility>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

bool nearlyEqual(float lhs, float rhs, float epsilon = 0.0001F) {
    return std::abs(lhs - rhs) <= epsilon;
}

void testRemotePoseCadenceSpreadsElevenPeers() {
    using namespace nemisis::net;
    constexpr unsigned presentHz = 165;
    constexpr unsigned seconds = 8;
    for (const bool nearby : {false, true}) {
        std::array<RemotePoseCadence, maxMatchPlayers - 1> schedules;
        std::array<unsigned, schedules.size()> updates{}, lastFrame{};
        for (unsigned slot = 0; slot < schedules.size(); ++slot) {
            expect(schedules[slot].takeSample(0.0, slot, nearby, true), "spawn presents the first observer pose immediately");
        }
        unsigned peak = 0, maxGap = 0;
        for (unsigned frame = 1; frame <= seconds * presentHz; ++frame) {
            unsigned framePoses = 0;
            for (unsigned slot = 0; slot < schedules.size(); ++slot) {
                if (!schedules[slot].takeSample(static_cast<double>(frame) / presentHz, slot, nearby, false)) continue;
                ++updates[slot];
                ++framePoses;
                maxGap = std::max(maxGap, frame - lastFrame[slot]);
                lastFrame[slot] = frame;
            }
            peak = std::max(peak, framePoses);
        }
        for (const auto count : updates) {
            expect(count == seconds * (nearby ? 30 : 15), "each remote retains its target refresh rate without phase drift");
        }
        expect(maxGap <= (nearby ? 6U : 12U) && peak <= (nearby ? 3U : 2U),
               "eleven visible peers distribute regular updates across 165 Hz frames and keep bounded gaps");
    }

    RemotePoseCadence schedule;
    expect(schedule.takeSample(0.01, 0, false, true), "first visible pose can bypass the far cadence");
    expect(!schedule.takeSample(0.02, 0, false, false) && schedule.takeSample(0.02, 0, false, true),
           "a shot or equip update can bypass an already sampled slot");
    expect(!schedule.takeSample(0.04, 0, false, false) && schedule.takeSample(0.04, 0, true, false) &&
           !schedule.takeSample(0.04, 0, false, false), "crossing the near/far threshold cannot duplicate a periodic pose");
    expect(schedule.takeSample(0.5, 0, false, false) && !schedule.takeSample(0.5, 0, false, false),
           "a stalled render coalesces missed animation updates into one visible pose");
}

void testRenderedMatchRootsFollowSharedHostTime() {
    using namespace nemisis::net;
    RemoteMatchPlayback playback;
    expect(!playback.observedTick(), "headless / pre-render input has no displayed target tick");
    MatchFrame frame{};
    frame.tick = 100;
    frame.players[0].view.yawDegrees = 179.0F;
    playback.advance(frame, 0);
    frame.tick = 104;
    frame.players[0].movement.position.x = 4;
    frame.players[0].view.yawDegrees = -179.0F;
    frame.players[1].movement.position.z = 8;
    playback.advance(frame, 2.0F / 60.0F);
    expect(nearlyEqual(playback.sample(0).position.x, 2) && nearlyEqual(playback.sample(0).yaw, 180) &&
           nearlyEqual(playback.sample(1).position.z, 4) && playback.observedTick() == 102,
           "render both actors at the same intermediate host tick and turn across the shortest arc");
    playback.advance(frame, 1);
    expect(nearlyEqual(playback.sample(1).position.z, 8) && playback.observedTick() == 104,
           "delayed or duplicate packets never extrapolate a player past the known pose");
    frame.tick += 2;
    ++frame.players[1].spawnTick;
    frame.players[1].movement.position.z = -80;
    playback.advance(frame, 0);
    expect(nearlyEqual(playback.sample(1).position.z, -80), "respawn snaps without crossing the arena");
    frame.tick += maxRewindTicks + 1;
    frame.players[0].movement.position.x = 16;
    playback.advance(frame, 0);
    expect(nearlyEqual(playback.sample(0).position.x, 16) && playback.observedTick() == frame.tick,
           "a large packet gap resets the render clock to a valid authoritative target");
}

nemisis::player::CharacterAnimationInput baseInput() {
    nemisis::player::CharacterAnimationInput input{};
    input.fixedDeltaSeconds = 1.0F / 60.0F;
    input.weapon.weaponId = "ar_01";
    input.weapon.ammoInMagazine = 30;
    input.weapon.timeSinceLastShotSeconds = 1.0F;
    return input;
}

nemisis::player::CharacterAnimationFrame evaluate(
    nemisis::player::CharacterAnimationState& state,
    nemisis::player::CharacterAnimationInput input,
    int ticks = 1) {
    nemisis::player::CharacterAnimationFrame frame{};
    for (int i = 0; i < ticks; ++i) {
        frame = nemisis::player::updateCharacterAnimation(state, input);
    }
    return frame;
}

void testIdleProducesBreathingViewmodelPose() {
    nemisis::player::CharacterAnimationState state{};
    auto input = baseInput();

    const auto frame = evaluate(state, input, 12);

    expect(frame.locomotionClip == nemisis::player::CharacterAnimationClip::Idle, "idle clip is selected without movement");
    expect(frame.locomotionAlpha > 0.95F, "idle alpha is high while standing still");
    expect(frame.idleBreath01 >= 0.0F && frame.idleBreath01 <= 1.0F, "idle breathing stays normalized");
    expect(frame.firstPersonWeaponOffset.z > -0.02F, "idle weapon pose is not sprint-lowered");
    expect(nemisis::player::characterAnimationClipName(frame.locomotionClip) == "idle", "idle clip has debug name");
}

void testWalkAndSprintAdvanceGaitAndLowerWeapon() {
    nemisis::player::CharacterAnimationState walkState{};
    auto walkInput = baseInput();
    walkInput.velocity = {3.0F, 0.0F, 1.0F};
    walkInput.speed01 = 0.42F;
    const auto walkFrame = evaluate(walkState, walkInput, 8);

    nemisis::player::CharacterAnimationState sprintState{};
    auto sprintInput = baseInput();
    sprintInput.velocity = {7.2F, 0.0F, 0.0F};
    sprintInput.speed01 = 0.92F;
    sprintInput.sprintHeld = true;
    const auto sprintFrame = evaluate(sprintState, sprintInput, 8);

    expect(walkFrame.locomotionClip == nemisis::player::CharacterAnimationClip::Walk, "walk clip is selected at medium speed");
    expect(sprintFrame.locomotionClip == nemisis::player::CharacterAnimationClip::Sprint, "sprint clip is selected at high speed");
    expect(sprintFrame.gaitPhase > walkFrame.gaitPhase, "sprint gait advances faster than walk");
    expect(sprintFrame.firstPersonWeaponOffset.y < walkFrame.firstPersonWeaponOffset.y - 0.02F, "sprint lowers weapon into a run pose");
    expect(sprintFrame.firstPersonWeaponOffset.z < walkFrame.firstPersonWeaponOffset.z - 0.08F, "sprint pulls weapon back");
}

void testAdsDampsFreeWeaponPose() {
    nemisis::player::CharacterAnimationState hipState{};
    auto hipInput = baseInput();
    hipInput.speed01 = 0.94F;
    hipInput.velocity = {7.0F, 0.0F, 0.0F};
    hipInput.sprintHeld = true;
    const auto hipFrame = evaluate(hipState, hipInput, 10);

    nemisis::player::CharacterAnimationState adsState{};
    auto adsInput = hipInput;
    adsInput.adsHeld = true;
    adsInput.weapon.adsAlpha = 1.0F;
    const auto adsFrame = evaluate(adsState, adsInput, 10);

    expect(adsFrame.upperBodyClip == nemisis::player::CharacterAnimationClip::Ads, "ADS selects upper-body ADS clip");
    expect(adsFrame.adsAlpha > 0.95F, "ADS alpha follows weapon state");
    expect(adsFrame.firstPersonWeaponOffset.z > hipFrame.firstPersonWeaponOffset.z, "ADS reduces sprint weapon pullback");
    expect(adsFrame.firstPersonWeaponRollAddDegrees < hipFrame.firstPersonWeaponRollAddDegrees, "ADS damps sprint roll");
}

void testObservedRifleAdsAfterSprint() {
    using namespace nemisis::player;
    for (int step : {1, 2, 4}) {
        CharacterAnimationState state{};
        auto input = baseInput();
        input.fixedDeltaSeconds = step / 60.F;
        input.useObservedShotAge = true;
        for (int cycle = 0; cycle < 10; ++cycle) {
            float previousAds = 0.F;
            ProjectWeaponMotion lastMotion{};
            for (int tick = -60; tick <= 84; tick += step) {
                input.sprintHeld = tick > -48 && tick <= 0;
                input.speed01 = input.sprintHeld ? 1.F : 0.F;
                input.velocity = {0, 0, 8.F * input.speed01};
                // The M4 crosses the codec's half-ADS threshold on the sixth 60 Hz tick.
                input.adsHeld = tick >= 6 && tick < 32;
                input.weapon.adsAlpha = input.adsHeld ? 1.F : 0.F;
                input.weaponFired = tick == 20;
                input.weapon.timeSinceLastShotSeconds = tick < 20 ? 1.F : (tick - 20) / 60.F;
                if (input.weaponFired) {
                    ++input.weapon.shotIndex;
                    recordObservedRifleShot(state, 1.F);
                }
                prepareObservedRifleAds(state, input);
                const auto pose = updateCharacterAnimation(state, input);
                const auto motion = evaluateProjectWeaponMotion(pose, input.weapon,
                    nemisis::weapons::WeaponClass::AssaultRifle, pose.adsAlpha, 0.F);
                expect(std::isfinite(motion.position.lengthSquared()) && std::isfinite(motion.pitchDegrees) &&
                       std::isfinite(motion.yawDegrees) && std::isfinite(motion.rollDegrees),
                       "the observed weapon transform stays finite");
                const bool entering = tick >= 6 && tick - step < 6;
                if (entering && cycle == 0) {
                    std::cout << 60 / step << " Hz ads=" << pose.adsAlpha << " carry=" << pose.sprintCarryAlpha
                              << " mm=" << 1000.F * std::sqrt((motion.position - lastMotion.position).lengthSquared())
                              << " pitch=" << std::abs(motion.pitchDegrees - lastMotion.pitchDegrees) << '\n';
                }
                if (tick == 0) expect(pose.sprintCarryAlpha == 1.F, "the observed rifle reaches full sprint");
                if (entering) expect(pose.adsAlpha > 0.F && pose.sprintCarryAlpha > 0.F,
                                     "the observed rifle raises without cutting the remaining sprint carry");
                expect(std::abs(pose.adsAlpha - previousAds) <= 10.F * input.fixedDeltaSeconds,
                       "an observed ADS bit cannot snap the rifle into or out of aim");
                expect(hasCharacterAnimationEvent(pose, CharacterAnimationEvent::AdsEnter) == entering &&
                       hasCharacterAnimationEvent(pose, CharacterAnimationEvent::AdsExit) == (tick == 32) &&
                       hasCharacterAnimationEvent(pose, CharacterAnimationEvent::Fire) == input.weaponFired,
                       "ADS and shot markers fire once at the received edge");
                if (input.weaponFired) expect(pose.adsAlpha == 1.F && pose.rifleShot.trigger > 0.F,
                                              "the held rifle fires immediately in full aim");
                if (tick == 84) expect(pose.locomotionClip == CharacterAnimationClip::Idle &&
                    pose.adsAlpha == 0.F && pose.sprintCarryAlpha == 0.F && pose.rifleShot.trigger == 0.F,
                    "the observer returns to idle after each shot");
                previousAds = pose.adsAlpha;
                lastMotion = motion;
            }
        }
    }
}

void testObservedRifleAdsEdges() {
    using namespace nemisis::player;
    CharacterAnimationState state{};
    auto input = baseInput();
    input.useObservedShotAge = true;
    const auto observe = [&](bool held) {
        input.adsHeld = held;
        input.weapon.adsAlpha = held ? 1.F : 0.F;
        prepareObservedRifleAds(state, input);
        return updateCharacterAnimation(state, input);
    };
    (void)observe(false);
    const auto tap = observe(true);
    expect(tap.adsAlpha > 0.F && tap.adsAlpha < .2F && observe(false).adsAlpha == 0.F,
           "a one-sample aim tap releases immediately without a full sight pose");
    resetCharacterAnimation(state);
    expect(observe(true).adsAlpha == 1.F && observe(false).adsAlpha > .8F,
           "a newly visible aiming rifle starts shouldered and releases smoothly");
    resetCharacterAnimation(state);
    input.weapon.weaponId = "sidearm_01";
    (void)observe(false);
    expect(observe(true).adsAlpha == 1.F, "the observed sidearm retains its own ADS pose");
    resetCharacterAnimation(state);
    input = baseInput();
    input.weapon.adsAlpha = .72F;
    input.adsHeld = true;
    expect(updateCharacterAnimation(state, input).adsAlpha == .72F, "local ADS still follows the weapon");
}

void testSlideWallRunAndMantleProduceDistinctPoses() {
    nemisis::player::CharacterAnimationState slideState{};
    auto slideInput = baseInput();
    slideInput.movementMode = nemisis::movement::MovementMode::Sliding;
    slideInput.velocity = {6.0F, 0.0F, 0.0F};
    slideInput.speed01 = 0.80F;
    const auto slideFrame = evaluate(slideState, slideInput, 10);

    nemisis::player::CharacterAnimationState wallState{};
    auto wallInput = baseInput();
    wallInput.movementMode = nemisis::movement::MovementMode::WallRunning;
    wallInput.velocity = {7.8F, 0.0F, 0.0F};
    wallInput.speed01 = 0.85F;
    wallInput.cameraRollDegrees = 12.0F;
    wallInput.hasWallRunContact = true;
    const auto wallFrame = evaluate(wallState, wallInput, 10);

    nemisis::player::CharacterAnimationState mantleState{};
    auto mantleInput = baseInput();
    mantleInput.movementMode = nemisis::movement::MovementMode::Mantling;
    mantleInput.mantleProgress01 = 0.55F;
    mantleInput.movementTech.mantleReachSeconds = nemisis::movement::kMantleReachCueSeconds;
    const auto mantleFrame = evaluate(mantleState, mantleInput, 10);

    expect(slideFrame.locomotionClip == nemisis::player::CharacterAnimationClip::Slide, "slide clip is selected");
    expect(slideFrame.slideAlpha > 0.95F, "slide alpha blends in quickly");
    expect(slideFrame.firstPersonWeaponPitchAddDegrees < -4.0F, "slide pitches weapon down");
    expect(wallFrame.locomotionClip == nemisis::player::CharacterAnimationClip::WallRun, "wallrun clip is selected");
    expect(wallFrame.wallRunAlpha > 0.95F, "wallrun alpha blends in quickly");
    expect(wallFrame.wallRunLean > 0.70F, "wallrun lean follows camera roll");
    expect(wallFrame.firstPersonBodyRollDegrees < 0 && wallFrame.thirdPersonBodyRollDegrees < 0,
           "both fallback body poses lean away from a right wall");
    expect(mantleFrame.locomotionClip == nemisis::player::CharacterAnimationClip::Mantle, "mantle clip is selected");
    expect(mantleFrame.mantleAlpha > 0.50F, "mantle alpha respects progress");
    expect(mantleFrame.mantleReachAlpha > 0.95F, "mantle reach cue drives left-hand animation");
}

void testReloadFireAndEnergyPlatformDriveUpperBody() {
    nemisis::player::CharacterAnimationState reloadState{};
    auto reloadInput = baseInput();
    reloadInput.weapon.reloading = true;
    reloadInput.weapon.reloadProgress = 0.50F;
    const auto reloadFrame = evaluate(reloadState, reloadInput, 10);

    nemisis::player::CharacterAnimationState fireState{};
    auto fireInput = baseInput();
    (void)evaluate(fireState, fireInput, 1);
    fireInput.weapon.shotIndex = 1;
    fireInput.weapon.timeSinceLastShotSeconds = 0.0F;
    fireInput.weaponFired = true;
    const auto fireFrame = evaluate(fireState, fireInput, 1);

    nemisis::player::CharacterAnimationState jumpState{};
    auto jumpInput = baseInput();
    jumpInput.movementMode = nemisis::movement::MovementMode::Airborne;
    jumpInput.movementTech.energyPlatformSeconds = nemisis::movement::kEnergyPlatformCueSeconds;
    const auto jumpFrame = evaluate(jumpState, jumpInput, 2);

    expect(reloadFrame.upperBodyClip == nemisis::player::CharacterAnimationClip::Reload, "reload selects reload upper-body clip");
    expect(reloadFrame.reloadAlpha > 0.95F, "reload blends in quickly");
    expect(reloadFrame.firstPersonArmsOffset.y < -0.08F, "reload lowers support arms");
    expect(fireFrame.upperBodyClip == nemisis::player::CharacterAnimationClip::Fire, "the shot selects fire upper-body clip");
    expect(fireFrame.fireAlpha > 0.90F, "fire kick starts immediately on a new shot");
    expect(jumpFrame.locomotionClip == nemisis::player::CharacterAnimationClip::Airborne, "airborne clip selected during double jump cue");
    expect(jumpFrame.energyPlatformAlpha > 0.95F, "energy platform cue exposes double jump animation alpha");
    expect(jumpFrame.leftHandLocalOffset.x < -0.22F, "energy platform cue pushes left hand out for lore throw");
}

void testResetClearsTransientAnimationState() {
    nemisis::player::CharacterAnimationState state{};
    auto input = baseInput();
    input.weapon.shotIndex = 7;
    input.weapon.timeSinceLastShotSeconds = 0.0F;
    input.weaponFired = true;
    const auto activeFrame = evaluate(state, input, 1);
    expect(activeFrame.fireAlpha > 0.0F, "fire frame is active before reset");

    nemisis::player::resetCharacterAnimation(state);
    const auto resetFrame = nemisis::player::evaluateCharacterAnimation(state, baseInput());
    expect(resetFrame.fireAlpha == 0.0F, "reset clears fire alpha");
    expect(resetFrame.reloadAlpha == 0.0F, "reset clears reload alpha");
    expect(resetFrame.wallRunAlpha == 0.0F, "reset clears wallrun alpha");
}

void testDeterministicTransitionsAndNormalizedClipTime() {
    nemisis::player::CharacterAnimationState firstState{};
    nemisis::player::CharacterAnimationState secondState{};
    auto input = baseInput();
    input.velocity = {6.5F, 0.0F, 1.0F};
    input.speed01 = 0.84F;
    input.sprintHeld = true;

    float previousTransition = 0.0F;
    for (int tick = 0; tick < 16; ++tick) {
        const auto first = nemisis::player::updateCharacterAnimation(firstState, input);
        const auto second = nemisis::player::updateCharacterAnimation(secondState, input);
        expect(first.locomotionClip == second.locomotionClip, "identical fixed-tick input selects identical clips");
        expect(nearlyEqual(first.gaitPhase, second.gaitPhase), "identical fixed-tick input advances identical gait phase");
        expect(nearlyEqual(first.locomotionTransitionAlpha, second.locomotionTransitionAlpha),
            "identical fixed-tick input advances identical transition alpha");
        expect(first.locomotionNormalizedTime >= 0.0F && first.locomotionNormalizedTime < 1.0F,
            "looping locomotion time remains normalized");
        expect(first.locomotionTransitionAlpha >= previousTransition,
            "locomotion transition advances monotonically");
        previousTransition = first.locomotionTransitionAlpha;
    }

    expect(firstState.locomotionClip == nemisis::player::CharacterAnimationClip::Sprint,
        "deterministic state transition reaches sprint");
    expect(firstState.locomotionTransitionAlpha > 0.99F, "sprint transition reaches full weight");
}

void testJumpFallLandStateAndEvents() {
    nemisis::player::CharacterAnimationState state{};
    auto grounded = baseInput();
    (void)evaluate(state, grounded, 2);

    auto jumping = grounded;
    jumping.movementMode = nemisis::movement::MovementMode::Airborne;
    jumping.velocity = {1.0F, 5.5F, 0.0F};
    const auto jumpFrame = evaluate(state, jumping);
    expect(jumpFrame.locomotionClip == nemisis::player::CharacterAnimationClip::Jump,
        "positive airborne velocity selects jump clip");
    expect(jumpFrame.jumpAlpha > 0.95F, "jump alpha follows upward velocity");
    expect(nemisis::player::hasCharacterAnimationEvent(
        jumpFrame, nemisis::player::CharacterAnimationEvent::JumpStart),
        "ground-to-air transition emits jump marker");

    auto falling = jumping;
    falling.velocity.y = -4.0F;
    const auto fallFrame = evaluate(state, falling);
    expect(fallFrame.locomotionClip == nemisis::player::CharacterAnimationClip::Fall,
        "negative airborne velocity selects fall clip");
    expect(fallFrame.fallAlpha > 0.70F, "fall alpha follows downward velocity");
    expect(nemisis::player::hasCharacterAnimationEvent(
        fallFrame, nemisis::player::CharacterAnimationEvent::Apex),
        "vertical velocity sign change emits apex marker");

    auto landed = grounded;
    landed.velocity = {1.0F, 0.0F, 0.0F};
    const auto landFrame = evaluate(state, landed);
    expect(landFrame.locomotionClip == nemisis::player::CharacterAnimationClip::Land,
        "air-to-ground transition selects land clip");
    expect(landFrame.landAlpha > 0.20F, "landing pose starts blending on contact");
    expect(nemisis::player::hasCharacterAnimationEvent(
        landFrame, nemisis::player::CharacterAnimationEvent::Land),
        "air-to-ground transition emits land marker");
    expect(landFrame.locomotionPhase == nemisis::player::CharacterClipPhase::Enter,
        "new land clip reports enter phase");
}

void testLandingBlendReleasesOnNewJump() {
    using namespace nemisis::player;
    using nemisis::movement::MovementMode;

    CharacterAnimationState state{};
    auto grounded = baseInput();
    auto air = grounded;
    air.movementMode = MovementMode::Airborne;
    air.velocity.y = -7.0F;
    (void)evaluate(state, air);
    auto frame = evaluate(state, grounded, 3);
    expect(frame.locomotionClip == CharacterAnimationClip::Land && frame.landAlpha > 0.7F,
        "preceding landing has a visible weight");

    air.velocity.y = 7.0F;
    for (int tick = 0; tick < 4; ++tick) {
        const float previousWeight = frame.landAlpha;
        frame = evaluate(state, air);
        expect(frame.locomotionClip == CharacterAnimationClip::Jump && frame.landAlpha < previousWeight,
            "jump interrupts the landing hold and releases its pose on every tick");
        if (tick == 0) {
            expect(hasCharacterAnimationEvent(frame, CharacterAnimationEvent::JumpStart) && frame.landAlpha > 0.0F,
                "new jump publishes its marker and blends out the prior pose smoothly");
        }
    }
    expect(nearlyEqual(frame.landAlpha, 0.0F), "landing weight is absent by the fourth airborne tick");

    air.velocity.y = -7.0F;
    (void)evaluate(state, air);
    frame = evaluate(state, grounded);
    expect(frame.locomotionClip == CharacterAnimationClip::Land &&
        hasCharacterAnimationEvent(frame, CharacterAnimationEvent::Land) && frame.landAlpha > 0.2F,
        "the next contact starts a fresh landing");
}

void testCrouchDirectionAndTurnLean() {
    nemisis::player::CharacterAnimationState state{};
    auto input = baseInput();
    input.crouchHeld = true;
    input.velocity = {2.5F, 0.0F, 0.0F};
    input.speed01 = 0.35F;
    input.facingForward = {0.0F, 0.0F, 1.0F};
    input.facingRight = {1.0F, 0.0F, 0.0F};
    input.turnDeltaDegrees = 28.0F;
    const auto frame = evaluate(state, input, 12);

    expect(frame.locomotionClip == nemisis::player::CharacterAnimationClip::Crouch,
        "grounded crouch selects crouch clip");
    expect(frame.crouchAlpha > 0.95F, "crouch pose blends to full weight");
    expect(frame.locomotionRight > 0.99F && std::abs(frame.locomotionForward) < 0.01F,
        "world velocity resolves into local strafe direction");
    expect(frame.movementAngleDegrees > 89.0F && frame.movementAngleDegrees < 91.0F,
        "local strafe direction exposes a stable movement angle");
    expect(frame.turnLean > 0.70F, "turn delta drives deterministic turn lean");
    expect(frame.thirdPersonBodyOffset.y < -0.05F, "crouch lowers the third-person body pose");
}

void testConcurrentUpperBodyAdditivesAndMarkers() {
    nemisis::player::CharacterAnimationState state{};
    auto input = baseInput();
    (void)evaluate(state, input, 1);
    input.adsHeld = true;
    input.weapon.adsAlpha = 1.0F;
    input.weapon.shotIndex = 1U;
    input.weapon.timeSinceLastShotSeconds = 0.0F;
    input.weaponFired = true;
    input.weapon.reloading = true;
    input.weapon.reloadProgress = 0.40F;
    const auto layered = evaluate(state, input, 1);

    expect(layered.upperBodyClip == nemisis::player::CharacterAnimationClip::Reload,
        "reload remains the dominant upper-body state");
    expect(layered.additiveLayerCount == 3U, "ADS, fire, and reload coexist as additive layers");
    expect(layered.additiveLayers[0].clip == nemisis::player::CharacterAnimationClip::Ads,
        "ADS additive layer has stable ordering");
    expect(layered.additiveLayers[1].clip == nemisis::player::CharacterAnimationClip::Fire,
        "fire additive layer has stable ordering");
    expect(layered.additiveLayers[2].clip == nemisis::player::CharacterAnimationClip::Reload,
        "reload additive layer has stable ordering");
    expect(nemisis::player::hasCharacterAnimationEvent(
        layered, nemisis::player::CharacterAnimationEvent::Fire),
        "simulation shot emits fire marker");
    expect(nemisis::player::hasCharacterAnimationEvent(
        layered, nemisis::player::CharacterAnimationEvent::ReloadStart),
        "reload edge emits reload-start marker");
    expect(nemisis::player::hasCharacterAnimationEvent(
        layered, nemisis::player::CharacterAnimationEvent::AdsEnter),
        "ADS edge emits enter marker");

    input.weaponFired = false;
    input.weapon.reloadProgress = 0.60F;
    const auto insert = evaluate(state, input, 1);
    expect(nemisis::player::hasCharacterAnimationEvent(
        insert, nemisis::player::CharacterAnimationEvent::ReloadInsert),
        "reload midpoint emits insert marker once crossed");

    input.weapon.reloading = false;
    input.weapon.reloadProgress = 1.0F;
    input.weapon.timeSinceLastShotSeconds = 1.0F;
    const auto completed = evaluate(state, input, 1);
    expect(nemisis::player::hasCharacterAnimationEvent(
        completed, nemisis::player::CharacterAnimationEvent::ReloadComplete),
        "reload falling edge emits completion marker");
}

void testWeaponSwapDoesNotFireFromHolsteredHistory() {
    using namespace nemisis::player;
    CharacterAnimationState state{};
    auto input = baseInput();
    input.weapon.shotIndex = 4U;
    input.weaponFired = true;
    expect(hasCharacterAnimationEvent(evaluate(state, input), CharacterAnimationEvent::Fire),
           "the rifle fires before swapping");

    input.weapon.weaponId = "sidearm_01";
    input.weapon.shotIndex = 2U;
    input.weapon.timeSinceLastShotSeconds = 0.0F;
    input.weaponFired = false;
    const auto equipped = evaluate(state, input);
    expect(equipped.fireAlpha == 0.0F && equipped.upperBodyClip != CharacterAnimationClip::Fire &&
           !hasCharacterAnimationEvent(equipped, CharacterAnimationEvent::Fire),
           "the saved sidearm shot index and previous rifle kick do not fire on equip");

    input.weapon.weaponId = "ar_01";
    input.weapon.shotIndex = 5U;
    input.weaponFired = true;
    expect(hasCharacterAnimationEvent(evaluate(state, input), CharacterAnimationEvent::Fire),
           "a real shot on the same tick as a swap still fires");
    input.weaponFired = false;
    expect(!hasCharacterAnimationEvent(evaluate(state, input), CharacterAnimationEvent::Fire),
           "another tick with the same weapon sample does not repeat the event");
}

void testProjectWeaponActionContinuity() {
    using namespace nemisis::player;
    using nemisis::weapons::WeaponClass;
    CharacterAnimationState state{};
    auto input = baseInput();
    const auto spawned = evaluate(state, input);
    expect(spawned.equipLowerAlpha == 0.0F, "spawn starts at the ready pose");

    input.weapon.reloading = true;
    input.weapon.reloadProgress = 0.50F;
    const auto reload = evaluate(state, input, 9);
    const auto rifle = evaluateProjectWeaponMotion(reload, input.weapon, WeaponClass::AssaultRifle, 0, 0);
    const auto pistol = evaluateProjectWeaponMotion(reload, input.weapon, WeaponClass::Sidearm, 0, 0);
    expect(rifle.position.y < -.04F && rifle.supportTravel.z < -.10F,
        "rifle reload opens the firing silhouette and brings the support palm back");
    expect(pistol.supportTravel.z > rifle.supportTravel.z + .06F && pistol.rollDegrees < rifle.rollDegrees,
        "pistol reload follows the shorter support-hand path with its own cant");

    input.weapon.reloading = false;
    const auto interrupted = evaluate(state, input);
    const auto recovering = evaluateProjectWeaponMotion(interrupted, input.weapon, WeaponClass::AssaultRifle, 0, 0);
    expect(!hasCharacterAnimationEvent(interrupted, CharacterAnimationEvent::ReloadComplete) &&
           recovering.supportTravel.z > rifle.supportTravel.z && recovering.supportTravel.z < 0,
        "an interrupted reload releases the contact smoothly without emitting a completion");
    expect(evaluateProjectWeaponMotion(evaluate(state, input, 10), input.weapon, WeaponClass::AssaultRifle, 0, 0)
               .supportTravel.lengthSquared() == 0.0F,
        "the support hand returns to its exact normal contact");

    input.weapon.weaponId = "sidearm_01";
    const auto switching = evaluate(state, input);
    expect(switching.equipLowerAlpha == 1.0F,
        "the incoming weapon starts low after a switch");
    const auto raising = evaluate(state, input, 3);
    expect(raising.equipLowerAlpha > 0 && raising.equipLowerAlpha < switching.equipLowerAlpha,
        "the equip raise settles continuously over subsequent ticks");
    input.weaponFired = true;
    const auto shot = evaluate(state, input);
    const auto sidearmKick = evaluateProjectWeaponMotion(shot, input.weapon, WeaponClass::Sidearm, 0, 0);
    const auto shotgunKick = evaluateProjectWeaponMotion(shot, input.weapon, WeaponClass::Shotgun, 0, 0);
    expect(shot.equipLowerAlpha == 0.0F && sidearmKick.pitchDegrees < -4.0F &&
        shotgunKick.position.z < sidearmKick.position.z - .02F,
        "a real shot cancels the incoming raise and yields the weapon class kick immediately");
    const auto ads = evaluateProjectWeaponMotion(switching, input.weapon, WeaponClass::Sidearm, 1, 0);
    expect(ads.position.lengthSquared() == 0 && ads.pitchDegrees == 0 && ads.rollDegrees == 0,
        "settled ADS preserves the physical sight alignment through locomotion and equip offsets");

    input.weaponFired = false;
    const auto next = evaluateProjectWeaponMotion(evaluate(state, input), input.weapon, WeaponClass::Sidearm, 0, 0);
    expect(next.position.z > sidearmKick.position.z && next.pitchDegrees < sidearmKick.pitchDegrees,
        "the firing hand begins returning while the muzzle is still rising");
    const auto catchPose = evaluateProjectWeaponMotion(evaluate(state, input, 4), input.weapon, WeaponClass::Sidearm, 0, 0);
    expect(catchPose.position.z > 0 && catchPose.position.z < .002F,
        "the hands catch the return with a small forward overshoot");
    const auto settled = evaluateProjectWeaponMotion(evaluate(state, input, 2), input.weapon, WeaponClass::Sidearm, 0, 0);
    expect(settled.position.lengthSquared() == 0 && settled.pitchDegrees == 0,
        "a completed impulse returns to exact rest before the next shot");

    input = baseInput();
    input.speed01 = 1.0F;
    input.velocity.z = 8.6F;
    input.sprintHeld = true;
    const auto running = evaluateProjectWeaponMotion(evaluate(state, input, 20), input.weapon, WeaponClass::AssaultRifle, 0, 0);
    input.weaponFired = true;
    const auto interruptedSprint = evaluateProjectWeaponMotion(evaluate(state, input), input.weapon, WeaponClass::AssaultRifle, 0, 0);
    expect(running.pitchDegrees > 15.0F && interruptedSprint.pitchDegrees > 8.0F &&
           interruptedSprint.pitchDegrees < running.pitchDegrees,
        "a running shot raises the rifle from its low carry without snapping straight to ready");
}

void testFootstepAndMovementTechMarkers() {
    nemisis::player::CharacterAnimationState walkState{};
    auto walk = baseInput();
    walk.velocity = {0.0F, 0.0F, 4.5F};
    walk.speed01 = 0.55F;
    int leftFootsteps = 0;
    int rightFootsteps = 0;
    for (int tick = 0; tick < 180; ++tick) {
        const auto frame = evaluate(walkState, walk);
        leftFootsteps += nemisis::player::hasCharacterAnimationEvent(
            frame, nemisis::player::CharacterAnimationEvent::FootstepLeft) ? 1 : 0;
        rightFootsteps += nemisis::player::hasCharacterAnimationEvent(
            frame, nemisis::player::CharacterAnimationEvent::FootstepRight) ? 1 : 0;
    }
    expect(leftFootsteps > 0 && rightFootsteps > 0, "loop phase crossings emit alternating footstep markers");
    expect(std::abs(leftFootsteps - rightFootsteps) <= 1, "footstep marker counts remain balanced");

    nemisis::player::CharacterAnimationState mantleState{};
    auto mantle = baseInput();
    mantle.movementMode = nemisis::movement::MovementMode::Mantling;
    mantle.mantleProgress01 = 0.20F;
    const auto reach = evaluate(mantleState, mantle);
    expect(nemisis::player::hasCharacterAnimationEvent(
        reach, nemisis::player::CharacterAnimationEvent::MantleReach),
        "mantle entry emits reach marker");
    mantle.mantleProgress01 = 0.55F;
    const auto pull = evaluate(mantleState, mantle);
    expect(nemisis::player::hasCharacterAnimationEvent(
        pull, nemisis::player::CharacterAnimationEvent::MantlePull),
        "mantle phase crossing emits pull marker");
}

void testSkeletonPoseAndSocketsAreQueryable() {
    nemisis::player::CharacterAnimationState state{};
    auto input = baseInput();
    input.velocity = {2.0F, 0.0F, 4.0F};
    input.speed01 = 0.60F;
    input.adsHeld = true;
    input.weapon.adsAlpha = 1.0F;
    input.aimPitchDegrees = 25.0F;
    input.aimYawDegrees = -18.0F;
    const auto frame = evaluate(state, input, 8);

    const auto* root = nemisis::player::findCharacterBonePose(frame.pose, nemisis::player::CharacterBone::Root);
    const auto* chest = nemisis::player::findCharacterBonePose(frame.pose, nemisis::player::CharacterBone::Chest);
    const auto* hand = nemisis::player::findCharacterBonePose(frame.pose, nemisis::player::CharacterBone::HandRight);
    const auto* muzzle = nemisis::player::findCharacterSocketPose(frame.pose, nemisis::player::CharacterSocket::Muzzle);
    expect(root != nullptr && root->parent == nemisis::player::CharacterBone::Invalid,
        "semantic skeleton pose exposes a root bone");
    expect(chest != nullptr && chest->parent == nemisis::player::CharacterBone::SpineUpper,
        "semantic skeleton pose exposes hierarchy links");
    expect(hand != nullptr && hand->parent == nemisis::player::CharacterBone::ForearmRight,
        "semantic skeleton pose exposes hand bone for weapon attachment");
    expect(muzzle != nullptr && muzzle->parentBone == nemisis::player::CharacterBone::HandRight,
        "muzzle socket is parented to the weapon hand");
    expect(chest != nullptr && std::abs(chest->local.rotation.x) > 0.001F,
        "ADS aim offset is present in upper-body bone rotation");
    expect(nemisis::player::characterBoneName(nemisis::player::CharacterBone::HandRight) == "hand_r",
        "bone semantics expose stable binding names");
    expect(nemisis::player::characterSocketName(nemisis::player::CharacterSocket::Muzzle) == "muzzle",
        "socket semantics expose stable binding names");
    expect(nemisis::player::characterAnimationEventName(nemisis::player::CharacterAnimationEvent::ReloadInsert) ==
            "reload_insert",
        "event markers expose stable debug names");
}

void testWallAndCastTiming() {
    using namespace nemisis;
    player::CharacterAnimationState state{};
    auto input = baseInput();
    input.movementMode = movement::MovementMode::WallRunning;
    input.facingRight = {-1, 0, 0};
    input.movementTech.wallRunNormal = {-1, 0, 0};
    input.cameraRollDegrees = 0.0F;
    const auto wall = evaluate(state, input, 10);
    expect(wall.wallRunLean < -.99F, "wall side comes from contact even for observers without camera roll");
    expect(wall.firstPersonBodyRollDegrees > 0 && wall.thirdPersonBodyRollDegrees > 0,
           "both fallback body poses lean away from a left wall");
    input.movementMode = movement::MovementMode::Airborne;
    const auto detach = evaluate(state, input);
    expect(detach.wallRunLean > wall.wallRunLean && detach.wallRunLean < -.5F,
           "the torso releases the last wall over several ticks");
    (void)evaluate(state, input, 10);
    movement::triggerDoubleJumpPlatform(input.movementTech, {});
    const auto start = evaluate(state, input);
    input.movementTech.doubleJumpPlatformThrown = false;
    const auto release = evaluate(state, input, 3);
    input.movementTech.energyPlatformInFlight = false;
    input.movementTech.energyPlatformSeconds = movement::kEnergyPlatformCueSeconds;
    const auto follow = evaluate(state, input, 7);
    expect(start.platformThrowAlpha > 0 && start.platformThrowAlpha < .5F &&
        release.platformThrowAlpha > .95F && std::abs(release.platformThrowPhase - .48F) < .001F &&
        follow.platformThrowPhase > release.platformThrowPhase,
        "the hand casts at boot crossing and the platform flash cannot restart it");
    const auto settled = evaluate(state, input, 15);
    expect(settled.platformThrowAlpha == 0.0F && settled.energyPlatformAlpha > 0,
        "gesture completion is independent of the platform lifetime");
}

void testWallJumpAimAndLandingContinuity() {
    using namespace nemisis;
    using namespace nemisis::player;
    using movement::MovementMode;
    CharacterAnimationState state{};
    auto input = baseInput();
    input.velocity = {0, 0, 8};
    input.speed01 = 0.9F;
    (void)evaluate(state, input, 10);
    input.movementMode = MovementMode::Airborne;
    input.velocity.y = 6.0F;
    (void)evaluate(state, input, 5);
    input.movementMode = MovementMode::WallRunning;
    input.velocity.y = 0.0F;
    input.movementTech.wallRunNormal = {-1, 0, 0};
    const auto wall = evaluate(state, input, 14);
    PlayerHandTargets targets{};
    applyTraversalContacts(targets, wall, input.weapon, SupportWall{{}, {0.1F, 2, 4}, {-1, 0, 0}, 1});
    expect(targets.supportWall && nearlyEqual(targets.supportWall->weight, 1.0F),
           "wall run reaches its full contact before push-off");

    input.movementMode = MovementMode::Airborne;
    input.velocity = {-4, 6, 6};
    float elapsed = 0.0F;
    float previousWeight = 1.0F;
    int wallEnds = 0;
    for (int tick = 0; tick < 10; ++tick) {
        // Interrupt a partial aim, then request it again while the hand is returning.
        input.adsHeld = tick != 2;
        input.weapon.adsAlpha = std::clamp(input.weapon.adsAlpha +
            (input.adsHeld ? 1.F : -1.F) * input.fixedDeltaSeconds / .18F, 0.F, 1.F);
        const auto frame = evaluate(state, input);
        wallEnds += hasCharacterAnimationEvent(frame, CharacterAnimationEvent::WallRunEnd);
        applyTraversalContacts(targets, frame, input.weapon);
        elapsed = advanceWallWithdrawal(elapsed, input.fixedDeltaSeconds, frame, WallHand::Support);
        const float weight = targets.allowWallWithdrawal ? remainingWallBraceWeight(elapsed) : 0.0F;
        expect(!targets.supportWall && weight <= previousWeight && previousWeight - weight < .26F,
               "aiming on detach releases the cached hand monotonically without a new contact");
        if (tick == 0) {
            expect(weight > .9F && weight < 1.F, "the first aim tick keeps the incoming wrist pose");
            expect(hasCharacterAnimationEvent(frame, CharacterAnimationEvent::AdsEnter),
                   "the aim marker is immediate during push-off");
            const auto carry = evaluateProjectWeaponMotion(frame, input.weapon, weapons::WeaponClass::AssaultRifle, 0, 0);
            expect(carry.pitchDegrees > 0.F && carry.pitchDegrees < .65F, "push-off eases into the rising carry");
            const auto aimed = evaluateProjectWeaponMotion(frame, input.weapon, weapons::WeaponClass::AssaultRifle, 1, 0);
            expect(frame.wallRunAlpha > .9F && aimed.position.lengthSquared() == 0.F &&
                   aimed.pitchDegrees == 0.F && aimed.yawDegrees == 0.F && aimed.rollDegrees == 0.F,
                   "full sight alignment wins while wall bank is still releasing");
            auto firingState = state;
            auto firing = input;
            firing.weaponFired = true;
            const auto shot = evaluate(firingState, firing);
            const auto kick = evaluateProjectWeaponMotion(shot, firing.weapon, weapons::WeaponClass::AssaultRifle, 1, 0);
            expect(hasCharacterAnimationEvent(shot, CharacterAnimationEvent::Fire) &&
                   shot.fireAlpha == 1.F && kick.pitchDegrees < -2.F && kick.position.z < -.015F,
                   "a shot during withdrawal has its marker and recoil on the firing tick");
            applyTraversalContacts(targets, shot, firing.weapon);
            expect(targets.allowWallWithdrawal &&
                   advanceWallWithdrawal(elapsed, input.fixedDeltaSeconds, shot, WallHand::Support) < kWallWithdrawalSeconds &&
                   advanceWallWithdrawal(elapsed, input.fixedDeltaSeconds, shot, WallHand::Trigger) >= kWallWithdrawalSeconds,
                   "recoil retains a detached support hand's return but immediately closes the firing grip");
        }
        previousWeight = weight;
    }
    expect(previousWeight == 0.F && wallEnds == 1, "the hand returns to the grip and wall exit fires once");

    input.adsHeld = false;
    input.weapon.adsAlpha = 0;
    input.velocity.y = -7;
    const auto fall = evaluate(state, input, 18);
    const auto rifle = [&](const CharacterAnimationFrame& frame, float ads = 0.F) {
        return evaluateProjectWeaponMotion(frame, input.weapon, weapons::WeaponClass::AssaultRifle, ads, 0);
    };
    const auto descending = rifle(fall);
    expect(descending.pitchDegrees < -1.F, "sustained descent retains the falling carry");
    input.movementMode = MovementMode::Grounded;
    input.velocity = {5, 0, 0};
    const auto contact = evaluate(state, input);
    const auto landed = rifle(contact);
    expect(hasCharacterAnimationEvent(contact, CharacterAnimationEvent::Land) && contact.locomotionRight > .9F,
           "a landing with a direction reversal keeps its marker and new heading");
    expect(landed.pitchDegrees > descending.pitchDegrees && landed.pitchDegrees - descending.pitchDegrees < 1.F &&
           std::abs(landed.position.y - descending.position.y) < .006F,
           "first landing step carries the outgoing descent into compression");
    const auto sight = rifle(contact, 1.F);
    expect(sight.position.lengthSquared() == 0.F && sight.pitchDegrees == 0.F && sight.rollDegrees == 0.F,
           "settled aim suppresses the complete traversal offset");
    input.movementMode = MovementMode::Airborne;
    input.velocity.y = 6.F;
    const auto rebound = evaluate(state, input);
    expect(hasCharacterAnimationEvent(rebound, CharacterAnimationEvent::JumpStart) &&
           std::abs(rifle(rebound).pitchDegrees - landed.pitchDegrees) < .7F,
           "a fresh jump continues from the interrupted landing pose");
}

void testSlideLoad() {
    using namespace nemisis::player;
    using Mode = nemisis::movement::MovementMode;
    for (const int hz : {30, 60, 120}) {
        for (const float side : {-1.F, 1.F}) {
            CharacterAnimationState local{}, remote{};
            CharacterAnimationInput in{};
            in.fixedDeltaSeconds = 1.F / hz;
            in.facingRight = {-1, 0, 0};
            in.weapon.weaponId = "ar_01";
            float lead = 0.F;
            for (int tick = 1; tick <= hz; ++tick) {
                const int t = tick - hz / 5;
                const float progress = std::clamp(float(t) / hz, 0.F, .6F);
                const float angle = side * (.4F + .8F * (std::min(.2F, progress) -
                                                    std::clamp(progress - .2F, 0.F, .3F)));
                in.movementMode = t > 0 && t <= hz * 3 / 5 ? Mode::Sliding : Mode::Airborne;
                in.velocity = {-8.F * std::sin(angle), t <= 0 ? -9.F : t > hz * 3 / 5 ? 5.F : 0.F,
                               8.F * std::cos(angle)};
                in.landingSpeed = t == 1 ? 9.F : 0.F;
                const auto pose = updateCharacterAnimation(local, in);
                in.landingSpeed = -1.F;
                const auto seen = updateCharacterAnimation(remote, in);
                const auto& load = pose.slideLoad;
                expect(nearlyEqual(load.drift, seen.slideLoad.drift) && nearlyEqual(load.turn, seen.slideLoad.turn) &&
                       nearlyEqual(load.impact, seen.slideLoad.impact), "observed slide follows the same landing and carve");
                if (t == 1) {
                    lead = pose.step.lead;
                    expect(load.impact > .5F && load.settle < .01F, "slide catches the fall on contact");
                }
                if (t > 0 && t <= hz * 3 / 5) {
                    expect(load.drift * side > .2F && pose.step.lead == lead, "hold the lead through countersteer");
                    if (t == hz / 5) expect(load.turn * side > .25F, "body banks into the turn");
                    if (t == hz / 2) expect(load.turn * side < -.25F && load.impact == 0.F &&
                                            load.settle == 1.F, "braking load reverses before lateral travel");
                }
                if (t == hz * 3 / 5 + 1)
                    expect(load.exit > 0.F && pose.slideAlpha > 0.F, "release the loaded leg on takeoff");
                if (tick == hz)
                    expect(load.speed == 0.F && pose.slideAlpha == 0.F, "no support left in free flight");
            }
        }
    }
}

void testRifleShotCycle() {
    using namespace nemisis::player;
    std::array<RifleShot, 25> reference{};
    for (int hz : {30, 60, 120}) {
        CharacterAnimationState state{};
        auto in = baseInput();
        in.weapon.weaponId = "ar_01";
        in.fixedDeltaSeconds = 1.F / hz;
        in.weapon.shotIndex = 5;
        const auto quiet = [](const RifleShot& shot) {
            return shot.trigger == 0.F && shot.squeeze == 0.F && shot.shoulder == 0.F &&
                   shot.rebound == 0.F && shot.burst == 0.F;
        };
        expect(quiet(updateCharacterAnimation(state, in).rifleShot), "a stored counter does not fire");
        for (int tick = 0; tick <= hz * 4 / 5; ++tick) {
            in.weaponFired = tick <= 3 * hz / 10 && tick % (hz / 10) == 0;
            if (in.weaponFired) ++in.weapon.shotIndex;
            const auto pose = updateCharacterAnimation(state, in);
            const auto shot = pose.rifleShot;
            if (tick == 0) {
                expect(shot.trigger > shot.squeeze && shot.squeeze > shot.shoulder && !shot.burst,
                       "one confirmed shot leads with the trigger");
            }
            if (tick == 3 * hz / 10)
                expect(shot.burst > .99F && shot.trigger > .9F, "automatic fire retains grip pressure");
            if (tick >= 6 * hz / 10) expect(quiet(shot), "shoulder and grip fully released");
            if (tick % (hz / 30) != 0) continue;
            auto& at = reference[tick / (hz / 30)];
            if (hz == 30) at = shot;
            expect(nearlyEqual(at.trigger, shot.trigger) && nearlyEqual(at.squeeze, shot.squeeze) &&
                   nearlyEqual(at.shoulder, shot.shoulder) && nearlyEqual(at.rebound, shot.rebound) &&
                   nearlyEqual(at.burst, shot.burst), "common shot times agree at 30, 60 and 120 Hz");
        }
        in.weaponFired = true;
        (void)updateCharacterAnimation(state, in);
        in.weaponFired = false;
        in.weapon.weaponId = "sidearm_01";
        expect(quiet(updateCharacterAnimation(state, in).rifleShot), "weapon swap drops rifle pressure");
        resetCharacterAnimation(state);
        in.weapon.weaponId = "ar_01";
        expect(quiet(updateCharacterAnimation(state, in).rifleShot), "respawn has no old fire pose");
    }
}

void testReadyRifleWallContacts() {
    using namespace nemisis;
    using namespace nemisis::player;
    auto weapon = baseInput().weapon;
    CharacterAnimationFrame pose{};
    pose.wallRunAlpha = 1.F;
    PlayerHandTargets targets{};
    targets.projectRifleGrip = true;
    for (bool turned : {false, true}) {
        // A quick change of wall can leave the outgoing lean on the other side.
        pose.wallRunLean = -1.F;
        const novacore::math::Vec3 left = turned ? novacore::math::Vec3{0, 0, -1} :
                                                    novacore::math::Vec3{1, 0, 0};
        targets.armsWorld.at(0, 0) = left.x;
        targets.armsWorld.at(2, 0) = left.z;
        targets.armsWorld.at(0, 2) = -left.z;
        targets.armsWorld.at(2, 2) = left.x;
        const SupportWall rightWall{{}, {1, 2, 1}, left, 1.F};
        const SupportWall leftWall{{}, {1, 2, 1}, left * -1.F, 1.F};
        applyTraversalContacts(targets, pose, weapon, rightWall);
        expect(!targets.supportWall, "the firing hand stays on the ready rifle before the trigger is pulled");
        applyTraversalContacts(targets, pose, weapon, leftWall);
        expect(targets.supportWall && targets.supportWall->weight == 1.F,
               "the left hand still reaches a confirmed support wall");
        pose.fireAlpha = 1.F;
        applyTraversalContacts(targets, pose, weapon, leftWall);
        expect(targets.allowWallWithdrawal && targets.supportWall && targets.supportWall->weight == 0.F,
               "a shot on the last wall tick preserves the support hand return without adding a contact");
        pose.fireAlpha = 0.F;
        targets.projectRifleGrip = false;
        applyTraversalContacts(targets, pose, weapon, rightWall);
        expect(targets.supportWall && targets.supportWall->weight == 1.F,
               "the existing two-sided wall pose remains available to other rigs");
        targets.projectRifleGrip = true;
    }

    for (float side : {-1.F, 1.F}) {
        pose.wallRunLean = side;
        const auto atRest = evaluateProjectWeaponMotion(pose, weapon, weapons::WeaponClass::AssaultRifle, 0, 0);
        const auto fired = evaluateProjectWeaponMotion(pose, weapon, weapons::WeaponClass::AssaultRifle, 0, 1);
        expect(nearlyEqual(atRest.position.x, fired.position.x) && nearlyEqual(atRest.position.y, fired.position.y) &&
               nearlyEqual(atRest.rollDegrees, fired.rollDegrees) && nearlyEqual(atRest.yawDegrees, fired.yawDegrees) &&
               fired.position.z < atRest.position.z && fired.pitchDegrees < atRest.pitchDegrees,
               "recoil starts immediately without unbanking the rifle or stepping sideways");
        const auto smg = evaluateProjectWeaponMotion(pose, weapon, weapons::WeaponClass::Smg, 0, 0);
        expect(nearlyEqual(atRest.rollDegrees, -4.F * side) && nearlyEqual(smg.rollDegrees, -12.F * side) &&
               nearlyEqual(atRest.position.x, side > 0.F ? .084F : -.006F) &&
               nearlyEqual(atRest.yawDegrees, 5.F * side),
               "only the rifle loses the second wrist roll, with its clearance and yaw intact");
    }
}

void testSlideShotDuringAimRelease() {
    using namespace nemisis::player;
    auto input = baseInput();
    input.movementMode = nemisis::movement::MovementMode::Sliding;
    input.adsHeld = true;
    input.weapon.adsAlpha = 1.F;
    CharacterAnimationState state{};
    (void)evaluate(state, input, 10);
    input.adsHeld = false;
    PlayerHandTargets hand{};
    hand.projectRifleGrip = true;
    for (int tick = 0; tick < 14; ++tick) {
        input.weaponFired = tick == 0;
        input.weapon.adsAlpha = std::max(0.F, input.weapon.adsAlpha - 1.F / 10.8F);
        const auto pose = evaluate(state, input);
        applyTraversalContacts(hand, pose, input.weapon);
        expect(hand.slideAlpha == 0.F, "releasing aim on a shot cannot reopen a solved support grip");
    }
    resetCharacterAnimation(state);
    input.weaponFired = false;
    const auto fresh = evaluate(state, input, 10);
    applyTraversalContacts(hand, fresh, input.weapon);
    expect(hand.slideAlpha == 1.F && fresh.wallReachAlpha == 1.F, "reset clears both combat returns");
}

void testBurstCannotReacquireTheWallBetweenRounds() {
    using namespace nemisis::player;
    for (const bool pushOff : {false, true}) {
        auto input = baseInput();
        input.movementMode = nemisis::movement::MovementMode::WallRunning;
        input.movementTech.wallRunNormal = {-1, 0, 0};
        input.hasWallRunContact = true;
        CharacterAnimationState state{};
        const SupportWall panel{{}, {1, 2, 1}, {-1, 0, 0}, 1.F};
        PlayerHandTargets hand{};
        hand.projectRifleGrip = true;
        hand.armsWorld.at(0, 0) = 1.F;
        applyTraversalContacts(hand, evaluate(state, input, 10), input.weapon, panel);
        expect(hand.supportWall && hand.supportWall->weight == 1.F, "a real brace precedes the burst");
        float previous = 0.F;
        for (int tick = 0; tick <= 30; ++tick) {
            input.weaponFired = tick == 0 || tick == 6 || tick == 12;
            if (input.weaponFired) {
                ++input.weapon.shotIndex;
                --input.weapon.ammoInMagazine;
                input.weapon.timeSinceLastShotSeconds = 0.F;
            } else input.weapon.timeSinceLastShotSeconds += input.fixedDeltaSeconds;
            if (pushOff && tick == 12) {
                input.movementMode = nemisis::movement::MovementMode::Airborne;
                input.velocity.y = 6.F;
                input.hasWallRunContact = false;
            }
            const auto pose = evaluate(state, input);
            applyTraversalContacts(hand, pose, input.weapon,
                input.hasWallRunContact ? std::optional{panel} : std::nullopt);
            expect(hasCharacterAnimationEvent(pose, CharacterAnimationEvent::Fire) == input.weaponFired,
                   "the burst keeps each shot marker on its input tick");
            if (!input.hasWallRunContact) {
                expect(!hand.supportWall, "wall push-off cannot reacquire an absent panel");
                continue;
            }
            const float contact = hand.supportWall ? hand.supportWall->weight : -1.F;
            if (tick <= 18) expect(contact == 0.F && hand.allowWallWithdrawal,
                                   "the support palm cannot reverse between burst pulses");
            else expect(contact >= previous && contact - previous < .17F,
                        "restored wall contact accelerates and brakes after recoil");
            previous = contact;
        }
        if (!pushOff) expect(previous == 1.F, "the release cannot permanently disable a live panel");
    }
}

void testSupportHandAcrossGroupedAim() {
    using namespace nemisis::player;
    constexpr float dt = 1.F / 60.F;
    for (const bool interrupt : {false, true}) {
        CharacterAnimationState state{};
        auto input = baseInput();
        input.movementMode = nemisis::movement::MovementMode::WallRunning;
        input.movementTech.wallRunNormal = {-1, 0, 0};
        const auto wall = evaluate(state, input, 6);
        PlayerHandTargets targets{};
        targets.projectRifleGrip = true;
        input.movementMode = nemisis::movement::MovementMode::Airborne;
        input.velocity = {-6, 6, 6};
        float support = 0.F, grouped = 0.F, legacy = 0.F;
        float before = 0.F, beforeLegacy = 0.F;
        for (int tick = 30; tick <= 40; ++tick) {
            input.adsHeld = !interrupt || tick != 33;
            input.weapon.adsAlpha = std::clamp(input.weapon.adsAlpha + (input.adsHeld ? dt : -dt) / .18F, 0.F, 1.F);
            input.weaponFired = tick == 31;
            const auto pose = evaluate(state, input);
            applyTraversalContacts(targets, pose, input.weapon);
            const float previous = remainingWallBraceWeight(support);
            support = advanceWallWithdrawal(support, dt, pose, WallHand::RifleSupport);
            const float weight = remainingWallBraceWeight(support);
            expect(weight <= previous && previous - weight < .137F,
                   "support travel is bounded per tick even while leaving ADS or firing");
            if (tick != 32 && tick != 33) {
                const float sampleTime = tick == 34 ? 3.F * dt : dt;
                grouped = advanceWallWithdrawal(grouped, sampleTime, pose, WallHand::RifleSupport);
                legacy = advanceWallWithdrawal(legacy, sampleTime, pose, WallHand::Support);
                expect(nearlyEqual(weight, remainingWallBraceWeight(grouped)),
                       "grouping a three-tick ADS interruption cannot retime the palm");
            }
            if (tick == 31) {
                before = weight;
                beforeLegacy = remainingWallBraceWeight(legacy);
                expect(pose.fireAlpha == 1.F && targets.allowWallWithdrawal && !targets.supportWall,
                       "shot starts with a returning support hand and no new anchor");
            }
            if (tick == 34) {
                const float legacyDrop = beforeLegacy - remainingWallBraceWeight(legacy);
                expect(before - weight < .41F && before - weight > .40F &&
                       legacyDrop > (interrupt ? .50F : .57F), "grouped wrist return avoids the fast ADS floor");
                std::cout << "WALL_RETURN interrupt=" << interrupt << " brace=" << wall.wallRunAlpha
                          << " priorDrop=" << legacyDrop << " supportDrop=" << before - weight << '\n';
            }
            if (tick == 36 && !interrupt) {
                expect(pose.adsAlpha == 1.F && input.weapon.adsAlpha < .66F && targets.allowWallWithdrawal &&
                       weight > .15F, "upper-body aim finishes without throwing away the final two support ticks");
            }
            if (tick >= 38) expect(weight < .00001F, "support is home before the weapon finishes aiming");
            if (tick == 40 && !interrupt) expect(!targets.allowWallWithdrawal, "full weapon ADS owns both hands");
        }
    }

    for (const auto action : {&CharacterAnimationFrame::reloadAlpha, &CharacterAnimationFrame::mantleAlpha,
                              &CharacterAnimationFrame::equipLowerAlpha, &CharacterAnimationFrame::slideAlpha,
                              &CharacterAnimationFrame::platformThrowAlpha}) {
        CharacterAnimationFrame pose{};
        pose.*action = 1.F;
        expect(advanceWallWithdrawal(.02F, dt, pose, WallHand::RifleSupport) >= kWallWithdrawalSeconds,
               "a competing action immediately owns the rifle support hand");
    }
}

void testCancelledPlatformShotRecovery() {
    using namespace nemisis;
    using namespace nemisis::player;
    // PLAY30: a cast starts two fixed ticks before support. The ground wins
    // and the new jump leaves no grounded animation frame between flights.
    for (const bool lift : {false, true}) for (const int fire : {0, 68, 69, 71}) {
        CharacterAnimationState state{};
        auto input = baseInput();
        input.movementMode = movement::MovementMode::Airborne;
        input.velocity = {6, -8.8F, 0};
        (void)evaluate(state, input, 15);
        bool observedRecovery = false;
        for (int tick = 68; tick <= 92; ++tick) {
            auto& tech = input.movementTech;
            tech.doubleJumpPlatformThrown = false;
            if (tick == 69) movement::triggerDoubleJumpPlatform(tech, {});
            if (tick == 71) {
                tech.energyPlatformInFlight = false;
                tech.energyPlatformSeconds = lift ? movement::kEnergyPlatformCueSeconds : 0.F;
                input.velocity = {-6, 7.35F, 0};
            }
            input.weaponFired = tick == fire;
            input.weapon.timeSinceLastShotSeconds += input.fixedDeltaSeconds;
            if (input.weaponFired) {
                ++input.weapon.shotIndex;
                --input.weapon.ammoInMagazine;
                input.weapon.timeSinceLastShotSeconds = 0.F;
            }
            const auto frame = evaluate(state, input);
            if (tick == fire) expect(hasCharacterAnimationEvent(frame, CharacterAnimationEvent::Fire) &&
                frame.fireAlpha == 1.F, "the interruption never delays the fire marker");
            if (tick < 71 || frame.platformThrowAlpha <= .01F) continue;
            PlayerHandTargets targets{};
            targets.projectRifleGrip = true;
            applyTraversalContacts(targets, frame, input.weapon);
            const auto motion = [&](const CharacterAnimationFrame& pose) {
                return evaluateProjectWeaponMotion(pose, input.weapon, weapons::WeaponClass::AssaultRifle, .2F, 0);
            };
            const auto actual = motion(frame);
            auto noCast = frame;
            noCast.platformThrowAlpha = 0.F;
            const auto reference = motion(noCast);
            if (!lift && fire >= 69) {
                expect(targets.platformThrowAlpha == 0.F &&
                       (actual.position - reference.position).lengthSquared() < 1.e-10F &&
                       nearlyEqual(actual.pitchDegrees, reference.pitchDegrees) &&
                       nearlyEqual(actual.yawDegrees, reference.yawDegrees) &&
                       nearlyEqual(actual.rollDegrees, reference.rollDegrees),
                       "a cancelled cast cannot pull the hand or sights away again after the shot");
            } else if (lift && frame.fireAlpha > 0.F) {
                expect(nearlyEqual(targets.platformThrowAlpha, frame.platformThrowAlpha) &&
                       nearlyEqual(actual.rollDegrees - reference.rollDegrees, 9.F * .8F * frame.platformThrowAlpha),
                       "recoil overlays the live cast without snapping the palm or rolling the rifle back");
            } else if (frame.fireAlpha == 0.F && frame.platformThrowAlpha > .5F) {
                expect(targets.platformThrowAlpha > .5F && std::abs(actual.rollDegrees - reference.rollDegrees) > 3.F,
                       "a real platform or a cast without a new shot preserves its recovery");
            }
            observedRecovery |= frame.fireAlpha == 0.F && frame.platformThrowAlpha > .5F;
        }
        expect(observedRecovery, "the fixture samples the original cast after recoil has ended");
    }
}

void testMeasuredLandingAndRelaunch() {
    using namespace nemisis;
    using namespace nemisis::player;
    using Mode = movement::MovementMode;
    const auto run = [](float impact, bool ads) {
        CharacterAnimationState state{};
        auto input = baseInput();
        input.weapon.adsAlpha = ads ? 1.F : 0.F;
        input.movementMode = Mode::Airborne;
        input.landingSpeed = 0.F;
        input.velocity = {0, -6, 3};
        (void)evaluate(state, input, 12);
        input.movementMode = Mode::Grounded;
        input.velocity.y = 0.F;
        input.landingSpeed = impact;
        auto frame = evaluate(state, input);
        const auto begin = frame;
        float peak = frame.landAlpha;
        unsigned events = hasCharacterAnimationEvent(frame, CharacterAnimationEvent::Land);
        input.landingSpeed = 0.F;
        for (int tick = 0; tick < 14; ++tick) {
            frame = evaluate(state, input);
            peak = std::max(peak, frame.landAlpha);
            events += hasCharacterAnimationEvent(frame, CharacterAnimationEvent::Land);
        }
        expect(events == (impact > 0.F ? 1U : 0U), "movement support publishes one landing edge");
        expect(frame.landAlpha == 0.F, "the measured impact releases after the catch without a second dip");
        return std::pair{begin, peak};
    };
    const auto [empty, emptyPeak] = run(0.F, false);
    const auto [soft, softPeak] = run(2.4F, false);
    const auto [hard, hardPeak] = run(10.8F, false);
    const auto [steady, unusedPeak] = run(10.8F, true);
    expect(emptyPeak == 0.F && empty.locomotionClip == CharacterAnimationClip::Walk &&
           soft.locomotionClip == CharacterAnimationClip::Walk && hard.locomotionClip == CharacterAnimationClip::Land,
           "only the hard measured contact selects the full authored catch");
    const auto event = std::ranges::find(std::span(hard.events).first(hard.eventCount), CharacterAnimationEvent::Land,
                                         &CharacterAnimationEventMarker::event);
    expect(event != std::span(hard.events).first(hard.eventCount).end() && nearlyEqual(event->weight, .9F),
           "impact marker strength uses the actual 10.8 m/s, not the previous 6 m/s sample");
    expect(softPeak > 0.F && hardPeak > softPeak * 2.F && steady.landAlpha == hard.landAlpha,
           "impact differentiates drops while aim leaves the physical weight transfer");
    expect(hard.firstPersonArmsOffset.y < soft.firstPersonArmsOffset.y &&
           steady.firstPersonArmsOffset.y > hard.firstPersonArmsOffset.y,
           "held arms settle in proportion to impact and ease off while aimed");

    CharacterAnimationState state{};
    auto input = baseInput();
    input.movementMode = Mode::Airborne;
    input.landingSpeed = 0.F;
    input.velocity.y = -4.F;
    (void)evaluate(state, input);
    input.velocity.y = 7.F;
    const auto rebound = evaluate(state, input);
    expect(rebound.locomotionClip == CharacterAnimationClip::Jump &&
           hasCharacterAnimationEvent(rebound, CharacterAnimationEvent::JumpStart) &&
           !hasCharacterAnimationEvent(rebound, CharacterAnimationEvent::Land),
           "a same-tick buffered contact launch has a single immediate takeoff cue");
    expect(!hasCharacterAnimationEvent(evaluate(state, input), CharacterAnimationEvent::JumpStart),
           "following ascent does not replay the takeoff cue");
}

void testLandingLoadTransfer() {
    using namespace nemisis;
    using namespace nemisis::player;
    CharacterAnimationState state{};
    auto input = baseInput();
    input.movementMode = movement::MovementMode::Airborne;
    input.velocity = {0, -6, 3};
    (void)evaluate(state, input, 15);
    input.movementMode = movement::MovementMode::Grounded;
    input.velocity = {5, 0, 0};
    const auto contact = evaluate(state, input);
    expect(hasCharacterAnimationEvent(contact, CharacterAnimationEvent::Land) &&
           landingCompression(contact) > 0.F && landingCompression(contact) < .7F * contact.landAlpha,
           "impact is immediate while the upper body retains part of its incoming motion");
    const auto rifleHeight = [&](const CharacterAnimationFrame& pose) {
        return evaluateProjectWeaponMotion(pose, input.weapon, weapons::WeaponClass::AssaultRifle, 0, 0).position.y;
    };
    auto withoutLoad = contact;
    withoutLoad.landAlpha = 0.F;
    const float impact = rifleHeight(withoutLoad) - rifleHeight(contact);
    expect(impact > .001F && impact < .0025F, "the first tick transfers part of the load to the rifle");
    const auto settled = evaluate(state, input, 8);
    expect(nearlyEqual(landingCompression(settled), 1.F), "the hip-fire landing still reaches full compression");
    input.adsHeld = true;
    input.velocity.x = -5.F;
    const auto reverse = evaluate(state, input);
    expect(reverse.locomotionRight < -.9F && landingCompression(reverse) < reverse.landAlpha,
           "the new heading takes effect immediately while aiming steadies the torso");
    input.movementMode = movement::MovementMode::Airborne;
    input.velocity.y = 6.F;
    const auto leap = evaluate(state, input);
    expect(hasCharacterAnimationEvent(leap, CharacterAnimationEvent::JumpStart) &&
           landingCompression(leap) < landingCompression(reverse), "a new jump interrupts weight transfer");
}

void testTraversalTimingAndGripPriority() {
    using namespace nemisis::player;
    for (const int hz : {60, 120, 165, 240, 0}) {
        CharacterAnimationState state{};
        auto input = baseInput();
        input.movementMode = nemisis::movement::MovementMode::Airborne;
        input.velocity.y = 6.F;
        constexpr std::array irregular{.007F, .023F, .011F, .019F, 1.F / 15.F - .060F};
        const int steps = hz ? hz / 15 : static_cast<int>(irregular.size());
        float age = 0.F, rifleAge = 0.F;
        CharacterAnimationFrame frame{};
        for (int step = 0; step < steps; ++step) {
            input.fixedDeltaSeconds = hz ? 1.F / hz : irregular[step];
            frame = evaluate(state, input);
            age = advanceWallWithdrawal(age, input.fixedDeltaSeconds, frame, WallHand::Support);
            auto aiming = frame;
            aiming.adsAlpha = aiming.fireAlpha = 1.F;
            rifleAge = advanceWallWithdrawal(rifleAge, input.fixedDeltaSeconds, aiming, WallHand::RifleSupport);
        }
        const auto motion = evaluateProjectWeaponMotion(frame, input.weapon,
            nemisis::weapons::WeaponClass::AssaultRifle, 0, 0);
        expect(nearlyEqual(motion.pitchDegrees, 1.8F * (1.F - std::exp(-20.F / 15.F))),
               "equal elapsed flight has the same equipment response across sample rates");
        expect(nearlyEqual(remainingWallBraceWeight(age), remainingWallBraceWeight(1.F / 15.F)),
               "the hand returns at the same rate on regular and uneven samples");
        expect(nearlyEqual(remainingWallBraceWeight(rifleAge), .56775F),
               "aim and shot layers do not change the rifle's support weight after 66.67 ms");
    }

    CharacterAnimationFrame frame{};
    float elapsed = 0.F;
    for (const float dt : {.007F, .023F, .011F, .019F}) {
        elapsed = advanceWallWithdrawal(elapsed, dt, frame, WallHand::Support);
    }
    expect(nearlyEqual(remainingWallBraceWeight(elapsed), .5F), "elapsed time drives irregular withdrawal samples");
    constexpr float halfGap = 1.5F / 60.F;
    const float before = remainingWallBraceWeight(elapsed - halfGap);
    const float after = remainingWallBraceWeight(elapsed + halfGap);
    expect(before - after < .52F && before > after, "a three-tick catch-up bounds the middle of the hand return");
    for (auto action : {&CharacterAnimationFrame::adsAlpha, &CharacterAnimationFrame::fireAlpha,
                        &CharacterAnimationFrame::reloadAlpha, &CharacterAnimationFrame::mantleAlpha,
                        &CharacterAnimationFrame::equipLowerAlpha, &CharacterAnimationFrame::platformThrowAlpha,
                        &CharacterAnimationFrame::slideAlpha}) {
        frame = {};
        frame.*action = 1.F;
        expect(remainingWallBraceWeight(advanceWallWithdrawal(elapsed, .01F, frame, WallHand::Trigger)) == 0.F,
               "full aim or an exclusive hand action cancels a cached brace");
    }
}

// Compare identical fixed commands with repeated rendering, catch-up ticks
// and late pose queries. The sample path must have no mutable history.
void testCarryReplay() {
    using namespace nemisis;
    using namespace nemisis::player;
    using Mode = movement::MovementMode;
    constexpr int ticks = 150;
    constexpr double irregular[] = {.003, .011, .044, .008, .016};
    using Sample = std::array<float, 12>;
    std::array<Sample, ticks> reference{};
    for (int hz : {60, 120, 165, 240, 0}) {
        CharacterAnimationState state{};
        auto input = baseInput();
        double credits = 0.;
        int tick = 0;
        int fire = 0;
        int land = 0;
        int wall = 0;
        for (int frame = 0; frame < 750 && tick < ticks; ++frame) {
            credits += 60. * (hz ? 1. / hz : irregular[frame % 5]);
            while (credits >= 1. && tick < ticks) {
                credits -= 1.;
                input.velocity = tick < 10 ? novacore::math::Vec3{} :
                    tick < 30 ? novacore::math::Vec3{0,0,4} : novacore::math::Vec3{0,0,8};
                input.sprintHeld = tick >= 30 && tick < 50;
                input.movementMode = Mode::Grounded;
                if (tick >= 50 && tick < 60) {
                    input.movementMode = Mode::Airborne;
                    input.velocity.y = 6.F;
                } else if (tick >= 60 && tick < 82) {
                    input.movementMode = Mode::WallRunning;
                } else if (tick >= 82 && tick < 111) {
                    input.movementMode = Mode::Airborne;
                    input.velocity = {-6, tick < 95 ? 6.F : -9.F, 6};
                } else if (tick >= 111 && tick < 128) {
                    input.movementMode = Mode::Sliding;
                    input.velocity = {6,0,8};
                } else if (tick >= 128) {
                    input.velocity = {};
                }
                input.hasWallRunContact = input.movementMode == Mode::WallRunning;
                input.landingSpeed = tick == 111 ? 9.F : 0.F;
                input.movementTech.wallRunNormal = input.hasWallRunContact
                    ? novacore::math::Vec3{-1,0,0} : novacore::math::Vec3{};
                input.speed01 = std::min(1.F, std::hypot(input.velocity.x, input.velocity.z) / 8.6F);
                input.adsHeld = tick >= 82 && tick <= 95;
                input.weapon.adsAlpha = std::clamp(input.weapon.adsAlpha + (input.adsHeld ? .125F : -.125F), 0.F, 1.F);
                input.weaponFired = tick == 89;
                const auto f = updateCharacterAnimation(state, input);
                const auto rifle = evaluateProjectWeaponMotion(f, input.weapon, weapons::WeaponClass::AssaultRifle,
                                                               input.weapon.adsAlpha, 0.F);
                const auto& chest = f.pose.bones[static_cast<std::size_t>(CharacterBone::Chest)].local.rotation;
                const auto& arm = f.pose.bones[static_cast<std::size_t>(CharacterBone::ClavicleLeft)].local.rotation;
                const Sample sample{rifle.position.x, rifle.position.y, rifle.position.z, rifle.pitchDegrees,
                    rifle.yawDegrees, rifle.rollDegrees, chest.x, chest.y, arm.z, f.firstPersonArmsOffset.x,
                    f.firstPersonBodyRollDegrees, projectWeaponChestFollowWeight(f, f.adsAlpha, 0.F)};
                if (hz == 60) reference[tick] = sample;
                expect(sample == reference[tick], "all carry, shoulder and mount channels replay at the same tick");
                expect(f.simulationTick == static_cast<unsigned>(tick + 1), "one pose advance per command");
                expect(f.carry.position.lengthSquared() < .05F * .05F && std::abs(f.carry.rollDegrees) < 5.F,
                       "compound motion remains bounded through takeoff and reversal");
                fire += hasCharacterAnimationEvent(f, CharacterAnimationEvent::Fire);
                land += hasCharacterAnimationEvent(f, CharacterAnimationEvent::Land);
                wall += hasCharacterAnimationEvent(f, CharacterAnimationEvent::WallRunStart);
                if (tick == 78) expect(state.carry.wallLoad > .8F, "confirmed contact carries the wall-side shoulder");
                if (tick == 89) expect(rifle.position.z < -.01F && rifle.pitchDegrees < -2.F &&
                    rifle.rollDegrees == 0.F && rifle.yawDegrees == 0.F, "full ADS keeps immediate recoil only");
                if (tick == 122) expect(state.carry.slideLoad > .95F && state.carry.wallLoad < .001F,
                    "the slide takes the load after the wall hand releases");
                ++tick;
            }
            const auto render = evaluateCharacterAnimation(state, input);
            const auto again = evaluateCharacterAnimation(state, input);
            expect(render.simulationTick == again.simulationTick &&
                   (render.carry.position - again.carry.position).lengthSquared() == 0.F,
                   "repeat sampling does not pump the weapon spring");
        }
        expect(tick == ticks && fire == 1 && land == 1 && wall == 1, "fixed route preserves event counts");
    }
}

void testCarryInertia() {
    using namespace nemisis;
    using namespace nemisis::player;
    CharacterAnimationState state{};
    auto input = baseInput();
    input.movementMode = movement::MovementMode::Airborne;
    const auto rest = evaluate(state, input);
    input.velocity = {5,0,6};
    const auto accelerating = evaluate(state, input, 5);
    expect(accelerating.carry.position.x < -.012F && accelerating.carry.position.z < -.015F,
           "the fore-end trails both lateral and forward acceleration");
    const auto displaced = evaluateProjectWeaponMotion(accelerating, input.weapon, weapons::WeaponClass::AssaultRifle, 0, 0);
    auto noLoad = accelerating;
    noLoad.carry = {};
    const auto neutral = evaluateProjectWeaponMotion(noLoad, input.weapon, weapons::WeaponClass::AssaultRifle, 0, 0);
    expect(nearlyEqual(displaced.position.x - neutral.position.x, -accelerating.carry.position.x) &&
           nearlyEqual(displaced.position.z - neutral.position.z, accelerating.carry.position.z),
           "the Project mount converts the camera axis exactly once");
    expect(projectWeaponChestFollowWeight(accelerating, 0, 0) > projectWeaponChestFollowWeight(noLoad, 0, 0) &&
           projectWeaponChestFollowWeight(accelerating, 1, 0) == 1.F,
           "sampled shoulder catches a hip load without changing full aim");
    CharacterAnimationFrame transfer{};
    transfer.sprintCarryAlpha = .4F;
    transfer.slideAlpha = .5F;
    auto single = transfer;
    single.sprintCarryAlpha = .9F;
    single.slideAlpha = 0.F;
    expect(nearlyEqual(projectWeaponChestFollowWeight(transfer, 0, -6),
                       projectWeaponChestFollowWeight(single, 0, -6)) &&
           projectWeaponChestFollowWeight(transfer, 1, -6) == 1.F,
           "the shoulder retains the incoming load while sprint hands over to slide");
    const auto spine = static_cast<std::size_t>(CharacterBone::Chest);
    const auto clavicle = static_cast<std::size_t>(CharacterBone::ClavicleRight);
    expect(std::abs(accelerating.pose.bones[spine].local.rotation.y - rest.pose.bones[spine].local.rotation.y) > .001F &&
           std::abs(accelerating.pose.bones[clavicle].local.rotation.y - rest.pose.bones[clavicle].local.rotation.y) > .001F,
           "local chest and clavicle rotate with the load");
    (void)evaluate(state, input, 55);
    input.facingForward = {1,0,0};
    input.facingRight = {0,0,-1};
    const auto turn = evaluate(state, input);
    expect(turn.carry.position.lengthSquared() < 1.e-10F, "looking around during coasting adds no fake acceleration");
    input.velocity = {};
    const auto brake = evaluate(state, input, 5);
    const float forward = .021F * std::tanh(5.F / 6.F) - .006F * std::tanh(6.F / 5.F);
    expect(brake.carry.position.x < -.012F && nearlyEqual(brake.carry.position.z, forward),
           "braking resolves in the new view axes at the analytic peak");
    resetCharacterAnimation(state);
    input.velocity = {5,0,6};
    const auto respawn = evaluate(state, input);
    expect(respawn.carry.position.lengthSquared() == 0.F, "initial velocity seeds history after a reset");

    // A render-time shot cue can precede the next fixed animation tick.
    // Hold that tick fixed and compare the actual Project rifle mount.
    input.movementMode = movement::MovementMode::Sliding;
    const auto slide = evaluate(state, input, 15);
    const auto pose = [&](float shot) {
        return evaluateProjectWeaponMotion(slide, input.weapon, weapons::WeaponClass::AssaultRifle, 0.F, shot);
    };
    const auto riding = pose(0.F);
    const auto firing = pose(1.F);
    expect(riding.yawDegrees > 7.9F && nearlyEqual(riding.yawDegrees, firing.yawDegrees) &&
           nearlyEqual(riding.rollDegrees, firing.rollDegrees) && nearlyEqual(riding.position.x, firing.position.x) &&
           firing.pitchDegrees < riding.pitchDegrees && firing.position.z < riding.position.z,
           "slide recoil starts immediately without releasing the barrel orientation");
}

} // namespace

int main() {
    testSlideLoad();
    testRifleShotCycle();
    testCarryReplay();
    testCarryInertia();
    expect(nemisis::combat_tests::checkCombatCarry(), "reload and slide carry agree at every presentation cadence");
    testReadyRifleWallContacts();
    testBurstCannotReacquireTheWallBetweenRounds();
    testSlideShotDuringAimRelease();
    testSupportHandAcrossGroupedAim();
    testCancelledPlatformShotRecovery();
    testLandingLoadTransfer();
    testMeasuredLandingAndRelaunch();
    testWallJumpAimAndLandingContinuity();
    testTraversalTimingAndGripPriority();
    testWallAndCastTiming();
    testRemotePoseCadenceSpreadsElevenPeers();
    testRenderedMatchRootsFollowSharedHostTime();
    testIdleProducesBreathingViewmodelPose();
    testWalkAndSprintAdvanceGaitAndLowerWeapon();
    testAdsDampsFreeWeaponPose();
    testObservedRifleAdsAfterSprint();
    testObservedRifleAdsEdges();
    testSlideWallRunAndMantleProduceDistinctPoses();
    testReloadFireAndEnergyPlatformDriveUpperBody();
    testResetClearsTransientAnimationState();
    testWeaponSwapDoesNotFireFromHolsteredHistory();
    testProjectWeaponActionContinuity();
    testDeterministicTransitionsAndNormalizedClipTime();
    testJumpFallLandStateAndEvents();
    testLandingBlendReleasesOnNewJump();
    testCrouchDirectionAndTurnLean();
    testConcurrentUpperBodyAdditivesAndMarkers();
    testFootstepAndMovementTechMarkers();
    testSkeletonPoseAndSocketsAreQueryable();

    if (failures > 0) {
        std::cerr << failures << " player animation test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "player animation tests passed\n";
    return EXIT_SUCCESS;
}
