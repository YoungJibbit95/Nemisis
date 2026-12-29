#pragma once

#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/world/AuthoredMeshes.hpp"
#include "novacore/render/Mesh.hpp"
#include "novacore/render/Renderer.hpp"

#include <algorithm>
#include <span>
#include <string_view>

namespace nemisis::game {

// A transition owns no GPU data. Catalog meshes remain CPU-resident and
// the renderer defers destruction of handles still referenced by frames.
struct PlayableMeshTransition final {
    std::span<const std::string_view> requested;
    bool samePrototype;
    bool leavingGallery;
    bool refreshPreview;

    [[nodiscard]] std::size_t retireUnused(dev::MeshResourceLookup& meshes,
            const novacore::render::MeshCatalog& catalog, novacore::render::Renderer& renderer) const {
        const auto studioPrefix = world::authoredMeshResourceId("");
        return std::erase_if(meshes, [&](const auto& entry) {
            const auto& [id, handle] = entry;
            if (id.starts_with(studioPrefix)) {
                if (samePrototype) return false;
            } else if (id == dev::kProjectFPSArmsResourceId || id == dev::kProjectFPSBodyResourceId ||
                       id == dev::kProjectReadyWeaponAssetId || id == dev::kProjectReadyMagazineResourceId ||
                       id == dev::kProjectReadyTriggerResourceId) {
                // Recreate the preview as a complete set. Otherwise its
                // full-resolution range images can crowd out the new scene.
                if (!refreshPreview) return false;
            } else {
                // Keep derived rig handles and the shared field kit. The range
                // displays every static choice. Re-register those on demand so
                // only the visible subset allocates images in the new scene.
                if (id == dev::kVesperAssetId || !catalog.findByAssetId(id)) return false;
                if (!(leavingGallery && id.starts_with("wpn_")) &&
                    std::ranges::find(requested, id) != requested.end()) return false;
            }
            renderer.releaseMeshResource(handle);
            return true;
        });
    }
};

} // namespace nemisis::game
