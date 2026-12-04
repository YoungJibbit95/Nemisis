#pragma once

#include "nemisis/movement/MovementTuning.hpp"
#include "novacore/math/Types.hpp"

namespace nemisis::movement {

void applySlideGravity(novacore::math::Vec3& velocity, novacore::math::Vec3 supportNormal,
                       const MovementTuning& tuning, float dt);

} // namespace nemisis::movement
