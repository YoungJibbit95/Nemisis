#pragma once

#include <span>
#include <string_view>

namespace novacore::render { struct RenderFrameInfo; struct DaylightSample; }
namespace novacore::world { struct WorldObject; }

namespace nemisis::render {
inline constexpr std::string_view sundownWorld = "cedarwatch-sundown";

inline constexpr std::string_view pondWorld = "terrain-hd-pond-study";
inline constexpr std::string_view meadowWorld = "cedarwatch-meadow";
inline constexpr std::string_view terraceWorld = "cedarwatch-terrace";

[[nodiscard]] constexpr bool isStreetStudy(std::string_view id) noexcept {
    return id == "architecture-study" || id == "nysa-service-yard";
}

[[nodiscard]] constexpr bool isLandscapeStudy(std::string_view id) noexcept {
    return id == sundownWorld || id == pondWorld || id == meadowWorld || id == terraceWorld || isStreetStudy(id);
}

// These catalog entries are camera-centred panorama layers in the playable map.
[[nodiscard]] constexpr bool isNysaPanorama(std::string_view id) noexcept {
    return id == "map_nysa_sky" || id == "map_nysa_sky_night";
}

// Called only for a local project-map preview, after Nysa has supplied its
// day/night lighting and before the player's graphics overrides.
void applyNysaWalkthrough(novacore::render::RenderFrameInfo& frame,
    std::span<const novacore::world::WorldObject> objects, float seconds, bool night, bool effects);

// Visual policy for local authored walkthroughs. No map format or tick state changes.
void applyShowcaseAtmosphere(novacore::render::RenderFrameInfo& frame, std::string_view worldId,
    std::span<const novacore::world::WorldObject> objects, float seconds, bool effects);

// After the local solar preview, before video/debug overrides. Null means
// the authored afternoon. Never drive gameplay or persist a video setting.
void applyAureliaTwilight(novacore::render::RenderFrameInfo&, std::string_view worldId,
    std::span<const novacore::world::WorldObject>, const novacore::render::DaylightSample*);
} // namespace nemisis::render
