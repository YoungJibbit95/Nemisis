#pragma once

#include "nemisis/settings/GameSettings.hpp"
#include "novacore/core/ConfigDocument.hpp"
#include "novacore/render/Renderer.hpp"

#include <cstdint>
#include <string_view>

namespace nemisis::render {

#if defined(NOVACORE_RENDER_HAS_ADAPTIVE_HDR)
// One instance per game view. Read the process switches once at startup.
class WorldHdr final {
public:
    WorldHdr();
    void reset() { previousScene_ = 0; }
    // An empty world ID excludes menus, including their 3D lobby backdrops.
    void apply(novacore::render::RenderFrameInfo& frame, const settings::VideoSettings& video,
               bool activeHdr, std::string_view playableWorld);

private:
    bool exposure_;
    bool bloom_;
    std::uint64_t previousScene_ = 0;
};
#endif

struct DevRenderTuning final {
    novacore::render::RenderSky sky{
        true,
        {0.07F, 0.18F, 0.36F, 1.0F},
        {0.45F, 0.61F, 0.76F, 1.0F},
        {0.025F, 0.035F, 0.045F, 1.0F},
        0.46F,
        1.45F,
        1.08F,
        1.55F,
        1.65F,
        0.30F,
        0.22F,
    };
    novacore::render::RenderWorldLighting lighting{
        {0.397131F, 0.342020F, 0.851651F},
        0.34F,
        {-0.52F, 0.36F, -0.68F},
        0.22F,
        0.22F,
        0.16F,
        1.12F,
        1.08F,
        true,
        0.46F,
        0.64F,
    };
    float verticalFovDegrees = 74.0F;
    float nearPlane = 0.03F;
    float farPlane = 120.0F;
    bool showWorldDebugLines = false;
    novacore::render::RenderDirectionalShadows directionalShadows{};
    bool materialTexturesEnabled = false;
    bool facilitySkyReflections = false;
    bool facilityDirectionalShadows = false;
    float bloomStrength = 0.0F;
    float bloomThreshold = 0.7F;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    novacore::render::RenderHeightFog facilityHeightFog{};
#endif
    float rainFilm = 0.F;
    float snowCover = 0.F;
};


[[nodiscard]] DevRenderTuning devRenderTuningFromConfig(
    const novacore::core::ConfigDocument& document,
    DevRenderTuning fallback = {});

void applyVideoStartupSettings(novacore::render::RendererCreateInfo& renderer, const settings::VideoSettings& video);
void applyVideoSettings(novacore::render::RenderFrameInfo& frame, const settings::VideoSettings& video,
    bool showWorld, bool localSession, bool activeHdr = false, bool playable = true);

} // namespace nemisis::render
