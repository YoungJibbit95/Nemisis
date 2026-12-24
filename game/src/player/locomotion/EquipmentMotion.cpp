#include "nemisis/player/PlayerAnimation.hpp"
#include "TraversalMotion.hpp"
#include "CarryMotion.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::player {

namespace {

struct ProjectWeaponProfile {
    float kickDepth;
    float kickPitch;
    float carryScale;
    float reloadRoll;
    novacore::math::Vec3 supportTravel;
};

[[nodiscard]] constexpr ProjectWeaponProfile projectWeaponProfile(weapons::WeaponClass weaponClass) {
    switch (weaponClass) {
    case weapons::WeaponClass::Smg: return {.018F, 2.4F, 0.82F, -9.0F, {0.035F, -0.065F, -0.10F}};
    case weapons::WeaponClass::Shotgun: return {.047F, 5.8F, 1.12F, -4.0F, {0.028F, -0.047F, -0.08F}};
    case weapons::WeaponClass::Sidearm: return {.014F, 4.2F, 0.66F, -11.0F, {0.035F, -0.060F, -0.028F}};
    case weapons::WeaponClass::AssaultRifle: return {.024F, 3.0F, 1.0F, -7.0F, {0.038F, -0.065F, -0.12F}};
    }
    return {};
}

[[nodiscard]] float finiteOr(float value, float fallback = 0.0F) {
    return std::isfinite(value) ? value : fallback;
}

[[nodiscard]] float clamp01(float value) {
    return std::clamp(finiteOr(value), 0.0F, 1.0F);
}

[[nodiscard]] float smoothstep01(float value) {
    value = clamp01(value);
    return value * value * (3.0F - (2.0F * value));
}

[[nodiscard]] float ease(float value, float start, float end) {
    return smoothstep01((value - start) / (end - start));
}

} // namespace

ProjectWeaponMotion projectShotMotion(weapons::WeaponClass weaponClass, float ads, float shot) {
    const auto profile = projectWeaponProfile(weaponClass);
    const float phase = 1.0F - clamp01(shot);
    const float strength = 1.0F - 0.30F * clamp01(ads);
    // The prop compresses first. Rotation peaks a tick later, then the hands
    // catch a small fraction of the return before the sights settle.
    const float catchWeight = ease(phase, 0.62F, 0.80F) * (1.0F - ease(phase, 0.80F, 1.0F));
    const float compression = 1.0F - ease(phase, 0.0F, 0.72F) - 0.055F * catchWeight;
    const float lift = (1.0F + 0.12F * ease(phase, 0.0F, 0.16F))
        * (1.0F - ease(phase, 0.16F, 0.83F)) - 0.035F * catchWeight;
    ProjectWeaponMotion result{};
    result.position.z = -profile.kickDepth * compression * strength;
    result.pitchDegrees = -profile.kickPitch * lift * strength;
    return result;
}

ProjectWeaponMotion evaluateProjectWeaponMotion(
    const CharacterAnimationFrame& frame,
    const weapons::WeaponRuntimeState& weapon,
    weapons::WeaponClass weaponClass,
    float ads,
    float shotCue) {
    const auto profile = projectWeaponProfile(weaponClass);
    const float shot = weapon.weaponId.empty() ? 0.0F : clamp01(std::max(shotCue, frame.fireAlpha));
    const auto kick = projectShotMotion(weaponClass, ads, shot);
    const float free = 1.0F - clamp01(ads);
    const bool breachRifle = weaponClass == weapons::WeaponClass::Shotgun;
    const float carryOverlap = breachRifle ? smoothstep01(std::max(frame.sprintCarryAlpha, frame.slideAlpha)) : 0.0F;
    const float equip = smoothstep01(frame.equipLowerAlpha) * free * (1.0F - shot) * (1.0F - .68F * carryOverlap);
    const float sprint = smoothstep01(frame.sprintCarryAlpha) * free;
    const float lowRifleCarry = weaponClass == weapons::WeaponClass::AssaultRifle ? sprint : 0.0F;
    const float gait = frame.stride01 * free * (1.0F - frame.airborneAlpha) * (1.0F - frame.slideAlpha);
    const float slide = frame.slideAlpha * free;
    const float jump = (frame.simulationTick ? frame.airborneCarry : airborneCarryTarget(frame)) * free;
    const float land = landingCompression(frame) * free;
    const float mantle = frame.mantleReachAlpha * free;
    const float wall = frame.wallRunLean * free;
    // The NCAR's authored support contact is 41 cm ahead of the firing grip.
    // Bring its long fore-end across the chest when moving at hip so the
    // support arm can stay on that contact through the stride.
    const float breachCarry = breachRifle ? frame.breachCarryAlpha * free : 0.0F;
    const float progress = clamp01(weapon.reloading ? weapon.reloadProgress : frame.reloadActionTime);
    const float reloadWeight = weapon.reloading ? 1.0F :
        (weapon.weaponId.empty() ? 0.0F : frame.reloadAlpha * (1.0F - shot));
    const float reload = ease(progress, 0.0F, 0.19F) * (1.0F - ease(progress, 0.69F, 1.0F)) * reloadWeight;
    const float release = ease(progress, 0.18F, 0.38F) * (1.0F - ease(progress, 0.66F, 0.94F)) * reloadWeight;
    const float seat = (ease(progress, 0.50F, 0.62F) - ease(progress, 0.62F, 0.76F)) * reloadWeight;
    // Slow modulation of the secondary carry keeps the feet on their
    // authored markers. Sliding trades the gait for low, irregular vibration.
    const float drift = 0.63F * std::sin(frame.variationPhase * 3.0F) +
                        0.37F * std::sin(frame.variationPhase * 7.0F);
    const float phase = frame.gaitPhase + 0.085F * drift;
    const float side = std::sin(phase) * gait;
    const float footfall = std::cos(2.0F * phase + 0.14F * std::sin(phase)) * gait;
    const float available = 1.0F - std::max({shot, reloadWeight, equip});
    const float cast = frame.platformThrowAlpha * free * available;
    // Recoil is additive to the rifle's wall carry. Cancelling the bank on
    // the shot tick would move both grips sideways and roll the sights.
    const float bank = wall * (weaponClass == weapons::WeaponClass::AssaultRifle
        ? 1.0F - std::max(reloadWeight, equip) : available);
    // Keep the rifle indexed through a burst. Recoil already has its
    // own pitch and depth. Dropping the slide pose on each shot would
    // swing both grips by eight degrees of yaw and nine degrees of roll.
    const float glide = slide * (weaponClass == weapons::WeaponClass::AssaultRifle
        ? 1.F - std::max(reloadWeight, equip) : available);
    const float vibration = glide * frame.stride01 *
        (0.65F * std::sin(4.0F * phase) + 0.35F * std::sin(5.0F * phase + drift));
    ProjectWeaponMotion result{};
    result.position = {
        .004F * side - .012F * equip - .012F * wall + .017F * breachCarry,
        .003F * footfall - (.041F * equip + .045F * sprint) * profile.carryScale -
            .045F * reload - .008F * seat - .009F * jump - .012F * land - .023F * slide - .022F * mantle - .020F * lowRifleCarry,
        kick.position.z - .022F * reload -
            (.036F * equip + .024F * sprint) * profile.carryScale - .018F * slide - .018F * mantle -
            .055F * breachCarry,
    };
    result.pitchDegrees = kick.pitchDegrees + 7.0F * reload - 2.0F * seat + 7.0F * lowRifleCarry +
        (9.0F * equip + 12.0F * sprint) * profile.carryScale +
        1.8F * jump + 2.0F * land + 4.0F * slide + 4.0F * mantle;
    result.yawDegrees = .7F * side + 2.5F * equip - 2.0F * sprint + 12.0F * lowRifleCarry + 26.0F * breachCarry;
    result.rollDegrees = .9F * side + 8.0F * equip + 8.0F * sprint +
        profile.reloadRoll * reload - 5.0F * slide - 4.0F * wall;
    // Clear the gesturing arm. Keep a single mount so that the retained
    // palm, equipment mesh and its attachments travel as one rigid group.
    result.position.x += .018F * bank - .030F * cast + .009F * glide;
    // On the right wall the left hand carries the prop across the body.
    // Leave the near forearm a clear path between the chest and panel.
    const float rightBrace = std::max(0.0F, bank);
    result.position.x += .078F * rightBrace;
    result.position.y -= .028F * rightBrace;
    result.position.y += .002F * vibration - .012F * cast;
    result.position.z -= .016F * glide + .009F * cast;
    result.pitchDegrees += .32F * vibration + 4.0F * cast - 1.6F * glide;
    result.yawDegrees += 8.0F * glide - 6.0F * cast + 5.0F * bank;
    result.rollDegrees += -9.0F * glide + 9.0F * cast - 8.0F * bank + .55F * drift * gait;
    // A Project rifle replaces the generic first-person mount with the
    // sampled chest attachment. Apply the same load there exactly once.
    // Model +X points left for a +Z camera. Both palm markers, muzzle
    // and magazine are evaluated from the resulting rigid transform.
    if (weaponClass == weapons::WeaponClass::AssaultRifle) {
        const auto carry = motion::mountCarry(frame, ads);
        result.position.x -= carry.position.x;
        result.position.y += carry.position.y;
        result.position.z += carry.position.z;
        result.pitchDegrees += carry.pitchDegrees;
        // A planted slide already has a two-hand barrel orientation.
        // Carving can displace the mount, never fight that orientation.
        result.yawDegrees += carry.yawDegrees * (1.F - frame.slideAlpha);
        result.rollDegrees += carry.rollDegrees * (1.F - frame.slideAlpha);
    }
    result.supportTravel = profile.supportTravel * release + novacore::math::Vec3{0.0F, .018F * seat, .01F * seat};
    result.supportReloadAlpha = release;
    result.magazineExtractionAlpha = ease(progress, 0.32F, 0.51F) *
        (1.0F - ease(progress, 0.60F, 0.79F)) * reloadWeight;
    return result;
}

float projectWeaponChestFollowWeight(
    const CharacterAnimationFrame& frame, float ads, float viewPitchDegrees, bool cameraMountedWeapon) {
    // Guide the actual shoulder frame when locomotion pulls the weapon off screen.
    const float carry = smoothstep01(std::max(frame.sprintCarryAlpha, frame.slideAlpha));
    const float look = ease(std::abs(viewPitchDegrees), 8.0F, 60.0F);
    const float gait = cameraMountedWeapon
        ? std::max(ease(frame.stride01, 0.10F, 0.46F), frame.breachCarryAlpha) : 0.0F;
    const float follow = std::max({projectRifleAimWeight(ads), .95F * carry, .75F * look, .82F * gait});
    if (cameraMountedWeapon) return follow;
    // Let the two sampled Project chest branches catch the moving rifle.
    // Use only the remaining range, preserving the root, feet and full aim.
    const auto offset = motion::mountCarry(frame, ads).position;
    const float tension = 2.F * std::abs(offset.x) + 3.F * std::max(0.F, -offset.y) +
        1.5F * std::max(0.F, -offset.z);
    return std::lerp(follow, 1.F, std::min(.08F, tension));
}

} // namespace nemisis::player
