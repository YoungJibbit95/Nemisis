#pragma once

#include "novacore/math/Types.hpp"
#include "novacore/platform/Input.hpp"

#include <cstdint>

namespace nemisis::player {

enum class WeaponSelection { Unchanged, Primary, Smg, Sidearm };

// A poll has no ordering among its keys. Match the training slot priority
// before comparing to the currently equipped weapon, including on replay.
[[nodiscard]] constexpr WeaponSelection requestedWeaponSlot(bool primary, bool smg, bool sidearm) {
    if (primary) return WeaponSelection::Primary;
    if (smg) return WeaponSelection::Smg;
    if (sidearm) return WeaponSelection::Sidearm;
    return WeaponSelection::Unchanged;
}

struct PlayerInputCommand final {
    std::uint64_t tick = 0;
    novacore::math::Vec2 move{};
    novacore::math::Vec2 look{};

    bool jumpPressed = false;
    bool jumpHeld = false;
    bool doubleJumpPressed = false;
    bool crouchHeld = false;
    bool slidePressed = false;
    bool slideHeld = false;
    bool sprintHeld = false;
    bool tacticalSprintHeld = false;
    bool dashPressed = false;
    bool mantlePressed = false;
    bool mantleHeld = false;

    bool fireHeld = false;
    bool adsHeld = false;
    bool reloadPressed = false;
    bool reloadHeld = false;
    bool pickupWeaponPressed = false;
    bool switchWeaponPrimaryPressed = false;
    bool switchWeaponSmgPressed = false;
    bool switchWeaponSidearmPressed = false;

    novacore::platform::InputDeviceKind device = novacore::platform::InputDeviceKind::KeyboardMouse;
};

} // namespace nemisis::player
