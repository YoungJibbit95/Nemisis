#pragma once

#include "nemisis/movement/MovementTuning.hpp"
#include "novacore/math/Types.hpp"

namespace nemisis::movement {

// Once per confirmed landing slide. Supply the positive downward speed
// before clipping and resolve any simultaneous wall contacts afterwards.
void applySlideLanding(novacore::math::Vec3& velocity, novacore::math::Vec3 supportNormal,
                       float impactSpeed, const MovementTuning& tuning);

void applySlideGravity(novacore::math::Vec3& velocity, novacore::math::Vec3 supportNormal,
                       const MovementTuning& tuning, float dt);

} // namespace nemisis::movement
