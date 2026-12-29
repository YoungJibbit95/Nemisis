#pragma once

#include "../game/src/player/locomotion/TraversalContacts.hpp"
#include "novacore/core/FixedStep.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <optional>

namespace nemisis::combat_tests {

// This is a fixed animation-input fixture. The separate weapon simulation
// test exercises the real ammunition boundary, including fractional ticks.
inline bool checkCombatCarry() {
    using namespace player;
    using movement::MovementMode;
    constexpr auto rifle = weapons::WeaponClass::AssaultRifle;
    constexpr float dt = 1.F / 60.F;
    constexpr int end = 176;
    constexpr std::array gaps{.004, .011, .038, .006, .015};
    using Sample = std::array<float, 16>;
    for (const float side : {-1.F, 1.F}) {
        std::array<Sample, end> reference{};
        bool capture = true;
        for (const int hz : {60, 120, 165, 240, 0, 60}) {
            novacore::core::FixedStepAccumulator clock({60., .25});
            CharacterAnimationState state{};
            CharacterAnimationInput in{};
            in.fixedDeltaSeconds = dt;
            in.weapon.weaponId = "ar_01";
            in.weapon.ammoInMagazine = 15;
            in.weapon.timeSinceLastShotSeconds = 1.F;
            in.weapon.shotIndex = 15;
            in.speed01 = .84F;
            PlayerHandTargets targets{};
            targets.projectRifleGrip = true;
            targets.armsWorld.at(0, 0) = 1.F;
            const SupportWall wall{{.64F * side, 1.F, 0}, {.1F, 2.F, 3.F}, {-side, 0, 0}, 1.F};
            int tick = 0, starts = 0, inserts = 0, completions = 0, shots = 0, lands = 0;
            int polls = 0, maxGroup = 0;
            float lateral = 0.F, previousWeight = 1.F, peakExchangeStep = 0.F;
            float lastExchange = 0.F, lastGrip = 0.F;
            float wallStep = 0.F, maxDisplayedDrop = 0.F;
            std::optional<float> displayedGrip;
            bool ok = true;
            while (tick < end && polls < 1000) {
                clock.advance(hz ? 1. / hz : gaps[polls % gaps.size()]);
                ++polls;
                const int before = tick;
                while (clock.shouldStep() && tick < end) {
                    clock.consumeStep();
                    ++tick;
                    const bool running = tick <= 13 || (tick >= 86 && tick <= 108);
                    const bool flying = (tick >= 14 && tick <= 31) || (tick >= 109 && tick <= 121);
                    const bool sliding = (tick >= 32 && tick <= 51) || (tick >= 122 && tick <= 143) ||
                                         (tick >= 153 && tick <= 175);
                    in.movementMode = running ? MovementMode::WallRunning : flying ? MovementMode::Airborne :
                        sliding ? MovementMode::Sliding : MovementMode::Grounded;
                    in.hasWallRunContact = running;
                    in.movementTech.wallRunNormal = wall.normal;
                    in.velocity = {side * 3.F, flying ? (tick == 14 || tick == 109 ? 5.F : -8.F) : 0.F, 6.F};
                    in.crouchHeld = sliding;
                    in.weapon.reloading = tick >= 13 && tick < 127;
                    in.weapon.reloadProgress = std::clamp((tick - 13) / 114.F, 0.F, 1.F);
                    in.adsHeld = tick >= 126 && tick <= 140;
                    in.weapon.adsAlpha = std::clamp(in.weapon.adsAlpha +
                        ((in.adsHeld && tick > 127) ? dt : -dt) / .18F, 0.F, 1.F);
                    in.weaponFired = tick == 127 || tick == 133 || tick == 160 || tick == 166;
                    if (tick == 127) in.weapon.ammoInMagazine = 30;
                    if (in.weaponFired) {
                        ++in.weapon.shotIndex;
                        --in.weapon.ammoInMagazine;
                        in.weapon.timeSinceLastShotSeconds = 0.F;
                    } else in.weapon.timeSinceLastShotSeconds += dt;

                    const auto pose = updateCharacterAnimation(state, in);
                    const auto action = evaluateProjectWeaponMotion(pose, in.weapon, rifle, in.weapon.adsAlpha, 0.F);
                    targets.projectSupportRelease = action.supportReloadAlpha;
                    applyTraversalContacts(targets, pose, in.weapon, running ? std::optional{wall} : std::nullopt);
                    const auto marker = [&](CharacterAnimationEvent event) {
                        return hasCharacterAnimationEvent(pose, event);
                    };
                    starts += marker(CharacterAnimationEvent::ReloadStart);
                    inserts += marker(CharacterAnimationEvent::ReloadInsert);
                    completions += marker(CharacterAnimationEvent::ReloadComplete);
                    shots += marker(CharacterAnimationEvent::Fire);
                    lands += marker(CharacterAnimationEvent::Land);
                    ok &= marker(CharacterAnimationEvent::Fire) == in.weaponFired;
                    if (in.weaponFired) ok &= pose.fireAlpha == 1.F;
                    if (tick == 12) {
                        lateral = action.position.x;
                        ok &= side > 0.F ? targets.supportWall && targets.supportWall->weight == 1.F
                                        : !targets.supportWall;
                    }
                    if (tick == 13) {
                        // The old positive bank dropped 96 mm in one step.
                        wallStep = std::abs(lateral - action.position.x);
                        ok &= wallStep < .004F;
                        ok &= targets.allowWallWithdrawal && (!targets.supportWall || targets.supportWall->weight == 0.F);
                        ok &= marker(CharacterAnimationEvent::ReloadStart);
                    }
                    if (tick >= 13 && tick <= 21) {
                        const float elapsed = advanceWallWithdrawal((tick - 13) * dt *
                            kWallWithdrawalSeconds / kRifleSupportReturnSeconds, dt, pose, WallHand::RifleSupport);
                        const float weight = remainingWallBraceWeight(elapsed);
                        ok &= targets.allowWallWithdrawal && weight <= previousWeight && previousWeight - weight < .14F;
                        previousWeight = weight;
                    }
                    if (tick == 21) ok &= previousWeight < .00001F;
                    if (tick == 70) ok &= marker(CharacterAnimationEvent::ReloadInsert) &&
                        action.supportReloadAlpha == 1.F && action.magazineExtractionAlpha > .98F &&
                        pose.reloadAlpha == 1.F && !targets.allowWallWithdrawal;
                    if (tick >= 104 && tick <= 127) {
                        const float step = lastExchange - pose.reloadAlpha;
                        peakExchangeStep = std::max(peakExchangeStep, step);
                        ok &= step >= 0.F && step < .043F && action.magazineExtractionAlpha == 0.F;
                    }
                    lastExchange = pose.reloadAlpha;
                    if (tick == 127) ok &= marker(CharacterAnimationEvent::ReloadComplete) &&
                        pose.reloadAlpha == 0.F && action.supportReloadAlpha == 0.F &&
                        in.weapon.ammoInMagazine == 29 && action.pitchDegrees < 4.F;
                    if (tick == 140) ok &= in.weapon.adsAlpha == 1.F && action.position.lengthSquared() == 0.F &&
                        action.yawDegrees == 0.F && action.rollDegrees == 0.F && action.pitchDegrees == 0.F;
                    if (tick == 159) ok &= targets.slideAlpha > .999F && action.yawDegrees > 7.99F;
                    if (tick >= 160 && tick <= 174) {
                        ok &= targets.slideAlpha <= lastGrip && lastGrip - targets.slideAlpha < .17F;
                        if (tick == 160) ok &= action.yawDegrees > 7.7F && action.rollDegrees < -13.6F &&
                            action.position.z < -.055F && targets.slideAlpha > .96F;
                        if (tick >= 168) ok &= targets.slideAlpha < .00001F && std::abs(action.yawDegrees) < .0001F;
                    }
                    lastGrip = targets.slideAlpha;
                    const Sample sample{action.position.x, action.position.y, action.position.z,
                        action.pitchDegrees, action.yawDegrees, action.rollDegrees, targets.slideAlpha,
                        action.supportReloadAlpha, action.magazineExtractionAlpha, pose.reloadAlpha,
                        pose.slideGripAlpha, pose.fireAlpha, pose.landAlpha, pose.wallRunLean,
                        float(pose.eventCount), float(in.weapon.ammoInMagazine)};
                    if (capture) reference[tick - 1] = sample;
                    else ok &= reference[tick - 1] == sample;
                    if (!ok) {
                        std::cerr << "carry side=" << side << " hz=" << hz << " tick=" << tick
                                  << " exchange=" << pose.reloadAlpha << " slide=" << targets.slideAlpha
                                  << " yaw=" << action.yawDegrees << '\n';
                        return false;
                    }
                }
                maxGroup = std::max(maxGroup, tick - before);
                // A draw consumes only the last pose of a catch-up group.
                // Bound that visible gap as well as each individual tick.
                if (tick >= 159 && tick <= 174) {
                    if (displayedGrip) {
                        if (targets.slideAlpha > *displayedGrip) return false;
                        maxDisplayedDrop = std::max(maxDisplayedDrop, *displayedGrip - targets.slideAlpha);
                    }
                    displayedGrip = targets.slideAlpha;
                }
            }
            if (tick != end || starts != 1 || inserts != 1 || completions != 1 || shots != 4 ||
                lands != 2 || in.weapon.ammoInMagazine != 26 || (hz == 0 && maxGroup != 3) ||
                !(maxDisplayedDrop > 0.F && maxDisplayedDrop < (hz ? .17F : .49F))) return false;
            capture = false;
            if (hz == 0) std::cout << "PLAY35 side=" << side << " group=" << maxGroup
                << " wallStep=" << wallStep << " slideDrop=" << maxDisplayedDrop
                << " exchangeStep=" << peakExchangeStep << " fire=" << shots << " land=" << lands << '\n';
        }
    }
    return true;
}

} // namespace nemisis::combat_tests
