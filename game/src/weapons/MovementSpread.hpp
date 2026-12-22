#pragma once

#include "nemisis/weapons/WeaponTypes.hpp"

#include <algorithm>

namespace nemisis::weapons {

// Both the fire sample and trace use the blend reached on this fixed tick,
// including while ADS is releasing or a reload is in progress.
[[nodiscard]] inline float movementSpread(const WeaponDefinition& definition,
    float speed, float adsAlpha, bool airborne, bool sprinting) {
    const float alpha = std::clamp(adsAlpha, 0.0F, 1.0F);
    float spread = speed * ((definition.hipMovementSpreadPerMeter * (1.0F - alpha)) +
                            (definition.adsMovementSpreadPerMeter * alpha));
    if (airborne) spread += definition.airborneSpreadPenaltyDegrees;
    if (sprinting) spread += definition.sprintSpreadPenaltyDegrees;
    return std::clamp(spread, 0.0F, 2.25F);
}

} // namespace nemisis::weapons
