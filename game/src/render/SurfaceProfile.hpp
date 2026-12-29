#pragma once

#include "novacore/render/Renderer.hpp"
#include <cstdlib>
#include <string_view>

namespace nemisis::render {

#if defined(NOVACORE_RENDER_HAS_SURFACE_PROFILE)
// Texture overrides have a synthetic mesh resource key. Use the retained
// catalog texture ID in that case, never infer a substrate from a map label.
// Only single-substrate sheets qualify. Tree trunks and mixed atlases stay opaque.
[[nodiscard]] constexpr novacore::render::RenderSurfaceProfile authoredSurfaceProfile(
    std::string_view mesh, std::string_view texture) {
    using Profile = novacore::render::RenderSurfaceProfile;
    if (!texture.empty()) {
        if (texture == "tex_thd_meadow_grass_basecolor" || texture == "tex_thd_leafy_grass_basecolor" ||
            texture == "tex_thd_forest_moss_basecolor" || texture == "tex_thd_riverbank_soil_basecolor" ||
            texture == "tex_thd_woodland_path_basecolor" || texture == "tex_acg_dark_gravel_basecolor")
            return Profile::Terrain;
        return Profile::Standard;
    }
    if (mesh.starts_with("env_aur_erba_") || mesh.starts_with("env_aur_prato_") ||
        mesh.starts_with("env_botany_meadow_mat_") || mesh == "env_aur_myrtle" || mesh == "env_aur_vinca" ||
        mesh == "env_aur_shrub_a" || mesh == "env_aur_shrub_c")
        return Profile::ThinFoliage;
    if (mesh == "env_aur_selva_forest_floor" || mesh == "env_aur_selva_forrest_ground_01" ||
        mesh == "env_aur_selva_rocky_terrain_02")
        return Profile::Terrain;
    return Profile::Standard;
}
#endif

#if defined(NOVACORE_RENDER_HAS_TERRAIN_LAYERS)
[[nodiscard]] inline bool terrainLayersEnabled(std::string_view worldId) {
    if (worldId != "aurelia-study") return false;
    static const bool enabled = [] {
#if defined(_MSC_VER)
        char path[4]{};
        std::size_t length{};
        return getenv_s(&length, path, sizeof(path), "NEMISIS_TERRAIN_PATH") != 0 ||
               std::string_view(path) != "r56";
#else
        const auto* path = std::getenv("NEMISIS_TERRAIN_PATH");
        return !path || std::string_view(path) != "r56";
#endif
    }();
    return enabled;
}

// Only known single-substrate surfaces. In particular, leafy_grass is a
// hedge in this park and the stone wall texture is shared by buildings.
inline void assignParkSurface(novacore::render::RenderTerrainContacts& terrain,
                              novacore::render::RenderMesh3D& draw, std::string_view texture,
                              std::string_view placement = {}) {
    using Profile = novacore::render::RenderSurfaceProfile;
    if (!terrain.enabled) return;
    const auto& id = draw.assetId;
    if (!texture.empty()) {
        if (!id.starts_with("world-surface:0::") || draw.yawDegrees != 0.F || draw.pitchDegrees != 0.F ||
            draw.rollDegrees != 0.F || draw.scale.y > 0.1F) return;
        if (texture == "tex_thd_meadow_grass_basecolor") {
            draw.surfaceProfile = Profile::Meadow;
            terrain.meadowHeight = draw.position.y + draw.scale.y * 0.5F;
            terrain.hasMeadow = true;
        } else if (texture == "tex_acg_dark_gravel_basecolor" && placement == "approdo-greto-core") {
            // The collision support sits underneath the irregular gravel fan.
            // It must not project a second, rectangular park edge onto the bank.
            draw.surfaceProfile = Profile::Shingle;
        } else if (texture == "tex_acg_dark_gravel_basecolor" && terrain.pathCount < terrain.paths.size()) {
            draw.surfaceProfile = Profile::GravelPath;
            terrain.paths[terrain.pathCount++] = {draw.position.x, draw.position.z,
                                                    draw.scale.x * 0.5F, draw.scale.z * 0.5F};
        }
    } else if (id == "env_aur_riva_ghiaia" || id == "env_aur_approdo_greto") {
        draw.surfaceProfile = Profile::Shingle;
    } else if (id == "env_aur_approdo_strati" || id == "env_aur_selva_rocky_terrain_02") {
        draw.surfaceProfile = Profile::WeatheredStone;
    } else if (id == "env_aur_selva_forest_floor" || id == "env_aur_selva_forrest_ground_01") {
        draw.surfaceProfile = Profile::ForestFloor;
    }
}
#endif

} // namespace nemisis::render
