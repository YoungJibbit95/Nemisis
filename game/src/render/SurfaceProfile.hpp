#pragma once

#include "novacore/render/Renderer.hpp"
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

} // namespace nemisis::render
