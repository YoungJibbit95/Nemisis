#pragma once

#include "nemisis/audio/GameAudio.hpp"
#include "nemisis/player/PlayerInputCommand.hpp"
#include "nemisis/weapons/WeaponTypes.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

namespace nemisis::game {

using MatchMuzzleFlash = std::optional<std::pair<std::string, std::uint32_t>>;

struct MatchWeaponStep {
    bool simulated = false;
    bool sameLife = false;
    bool canShowFlash = false;
};

// Audio ticks keep advancing even if the prediction window is full. Both
// the motor and animation can report Land. Confirmations remain independent.
inline void filterMatchMotionAudio(audio::TickAudio& input, bool simulated) {
    if (simulated) return;
    input.movement = nullptr;
    input.animationEvents = {};
}

// FacilityMatchClient supplies a sweep only for a newly simulated local
// command. Reconciliation may change either counter before that command.
// On each admitted 60 Hz step simulateWeaponTick first advances the active
// weapon clock, then resets it to exactly zero only on a real shot.
[[nodiscard]] inline weapons::FireResult presentMatchWeapon(
    MatchMuzzleFlash& flash, const weapons::WeaponRuntimeState& previous,
    const weapons::WeaponRuntimeState& active, const player::PlayerInputCommand& command,
    MatchWeaponStep step) {
    weapons::FireResult cues{};
    cues.fired = step.simulated && command.fireHeld && active.shotIndex != 0 &&
        active.timeSinceLastShotSeconds == 0.F;
    // A resumed holstered reload advances before processing this command.
    // Only a new start leaves a live reload at zero progress.
    cues.startedReload = step.simulated && (command.reloadPressed || command.reloadHeld) &&
        active.reloading && active.reloadProgress == 0.F && active.reloadTimeRemaining > 0.F;

    if (!step.canShowFlash) {
        flash.reset();
    } else if (cues.fired) {
        flash.emplace(active.weaponId, active.shotIndex);
    } else if (flash && (!step.simulated || !step.sameLife ||
        previous.weaponId != active.weaponId || previous.shotIndex != active.shotIndex ||
        flash->first != active.weaponId || flash->second != active.shotIndex ||
        !(active.timeSinceLastShotSeconds > previous.timeSinceLastShotSeconds))) {
        // Never re-light an old muzzle when a correction brings the same
        // index back into the renderer's flash window or rewinds its age.
        flash.reset();
    }
    return cues;
}

} // namespace nemisis::game
