#pragma once

#include "nemisis/movement/HoloStepCue.hpp"
#include <optional>

namespace novacore::render { struct RenderFrameInfo; }

namespace nemisis::dev {

struct HoloStepImage final {
    novacore::math::Vec3 center{}, tail{}, normal{};
    float ageSeconds = 0.F;
    bool flying = false;
};

// Signed time from the supplied fixed-tick endpoint, shared by local
// interpolation and delayed authoritative observation.
[[nodiscard]] std::optional<HoloStepImage> sampleHoloStep(
    const movement::MovementTechState& cue, float offsetSeconds);
void appendHoloStep(novacore::render::RenderFrameInfo& frame,
    const movement::MovementTechState& cue, float offsetSeconds);

} // namespace nemisis::dev
