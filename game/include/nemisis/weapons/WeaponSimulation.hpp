#pragma once

#include "nemisis/weapons/WeaponTypes.hpp"

#include <vector>

namespace nemisis::weapons {

void equipWeapon(WeaponRuntimeState& active, std::vector<WeaponRuntimeState>& holstered,
    const WeaponDefinition& weapon);

[[nodiscard]] FireResult simulateWeaponTick(
    const WeaponDefinition& definition,
    WeaponRuntimeState& state,
    FireRequest request);

} // namespace nemisis::weapons
