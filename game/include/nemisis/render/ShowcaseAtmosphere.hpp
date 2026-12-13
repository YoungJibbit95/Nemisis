#pragma once

#include <span>
#include <string_view>

namespace novacore::render { struct RenderFrameInfo; }
namespace novacore::world { struct WorldObject; }

namespace nemisis::render {
inline constexpr std::string_view sundownWorld = "cedarwatch-sundown";

// Visual policy for local authored walkthroughs. No map format or tick state changes.
void applyShowcaseAtmosphere(novacore::render::RenderFrameInfo& frame, std::string_view worldId,
    std::span<const novacore::world::WorldObject> objects, float seconds, bool effects);
} // namespace nemisis::render
