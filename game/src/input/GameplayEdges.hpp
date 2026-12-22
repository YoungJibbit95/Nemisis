#pragma once

#include "nemisis/input/GameplayInputBuffer.hpp"
#include "nemisis/input/InputBindings.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace nemisis::input {

struct MovementSample final {
    novacore::math::Vec2 held{};
    novacore::math::Vec2 chord{};
    bool pressed = false;
};

[[nodiscard]] inline MovementSample sampleMovement(const novacore::platform::InputActionMap& map) {
    struct Component { float held, chord; };
    MovementSample sample{};
    const auto value = [&](std::string_view action) {
        const auto axis = map.stateOrDefault(action);
        sample.pressed = sample.pressed || axis.pressed;
        const float held = axis.down && std::isfinite(axis.value) ? std::max(0.0F, axis.value) : 0.0F;
        const bool tap = !axis.down && axis.pressed && axis.released;
        return Component{held, tap ? 1.0F : held};
    };
    const auto right = value(actions::MoveRight);
    const auto left = value(actions::MoveLeft);
    const auto forward = value(actions::MoveForward);
    const auto backward = value(actions::MoveBackward);
    const auto limit = [](float v) { return std::clamp(v, -1.0F, 1.0F); };
    sample.held = {limit(right.held - left.held), limit(forward.held - backward.held)};
    sample.chord = {limit(right.chord - left.chord), limit(forward.chord - backward.chord)};
    return sample;
}

inline void sampleGameplayLevels(const novacore::platform::InputActionMap& map, player::PlayerInputCommand& command) {
    const auto down = [&](std::string_view name) { return map.stateOrDefault(name).down; };
    command.move = sampleMovement(map).held;
    command.jumpHeld = down(actions::Jump);
    command.crouchHeld = command.slideHeld = down(actions::Slide);
    command.sprintHeld = down(actions::Sprint);
    command.tacticalSprintHeld = down(actions::TacticalSprint);
    command.mantleHeld = down(actions::Mantle);
    command.fireHeld = down(actions::Fire);
    command.adsHeld = down(actions::Ads);
    command.reloadHeld = down(actions::Reload);
}

[[nodiscard]] inline bool hasTraversalEdge(const GameplayInputBufferState& pending) {
    return pending.jumpPressed || pending.doubleJumpPressed || pending.slidePressed ||
        pending.dashPressed || pending.mantlePressed;
}

inline void captureGameplayEdges(GameplayInputBufferState& pending,
    const novacore::platform::InputActionMap& map, WeaponSlots slots) {
    const auto pressed = [&](std::string_view name) { return map.stateOrDefault(name).pressed; };
    const bool jump = pressed(actions::Jump);
    const bool doubleJump = pressed(actions::DoubleJump);
    const bool slide = pressed(actions::Slide);
    const bool dash = pressed(actions::Dash);
    const bool mantle = pressed(actions::Mantle);
    const bool newTraversal = jump || doubleJump || slide || dash || mantle;
    if (newTraversal || hasTraversalEdge(pending)) {
        const auto sample = sampleMovement(map);
        // A held W must not erase a short D + dash when a second poll
        // precedes the tick. A new press (including cancellation) or an
        // actively changing stick replaces the whole vector.
        const bool steering = (sample.held.x != 0.F && sample.held.x != pending.lastHeldMove.x) ||
                              (sample.held.y != 0.F && sample.held.y != pending.lastHeldMove.y);
        // A later jump, mantle or slide can share this tick without
        // retargeting the dash. A second dash samples its own direction.
        const bool captureDirection = dash || (newTraversal && !pending.dashPressed);
        if (captureDirection || sample.pressed || steering) pending.traversalMove = sample.chord;
        pending.lastHeldMove = sample.held;
    }
    pending.jumpPressed = pending.jumpPressed || jump;
    pending.doubleJumpPressed = pending.doubleJumpPressed || doubleJump;
    pending.slidePressed = pending.slidePressed || slide;
    pending.dashPressed = pending.dashPressed || dash;
    pending.mantlePressed = pending.mantlePressed || mantle;
    pending.firePressed = pending.firePressed || pressed(actions::Fire);
    pending.reloadPressed = pending.reloadPressed || pressed(actions::Reload);
    pending.pickupWeaponPressed = pending.pickupWeaponPressed || pressed(actions::PickupWeapon);

    const auto slot = player::requestedWeaponSlot(pressed(actions::SwitchWeaponPrimary),
        slots == WeaponSlots::All && pressed(actions::SwitchWeaponSmg), pressed(actions::SwitchWeaponSidearm));
    if (slot != player::WeaponSelection::Unchanged) {
        pending.switchWeaponPrimaryPressed = slot == player::WeaponSelection::Primary;
        pending.switchWeaponSmgPressed = slot == player::WeaponSelection::Smg;
        pending.switchWeaponSidearmPressed = slot == player::WeaponSelection::Sidearm;
    }
}

// Replace frame edges, even when false. Several fixed ticks can sample one
// action map. Holds (including ADS) remain live on all of them.
inline void consumeGameplayEdges(GameplayInputBufferState& pending, player::PlayerInputCommand& command) {
    if (hasTraversalEdge(pending)) command.move = pending.traversalMove;
    command.fireHeld = command.fireHeld || pending.firePressed;
    command.jumpPressed = pending.jumpPressed;
    command.doubleJumpPressed = pending.doubleJumpPressed;
    command.slidePressed = pending.slidePressed;
    command.dashPressed = pending.dashPressed;
    command.mantlePressed = pending.mantlePressed;
    command.reloadPressed = pending.reloadPressed;
    command.pickupWeaponPressed = pending.pickupWeaponPressed;
    command.switchWeaponPrimaryPressed = pending.switchWeaponPrimaryPressed;
    command.switchWeaponSmgPressed = pending.switchWeaponSmgPressed;
    command.switchWeaponSidearmPressed = pending.switchWeaponSidearmPressed;
    pending = {};
}

} // namespace nemisis::input
