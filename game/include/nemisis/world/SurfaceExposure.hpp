#pragma once
#include "novacore/assets/StaticWorldMesh.hpp"
#include "novacore/world/WorldDocument.hpp"
#include <cmath>
#include <cstdint>
#include <map>
#include <numbers>
#include <span>
#include <string_view>
#include <vector>

namespace nemisis::world {

namespace exposure {
// Match the static renderer's scale, roll, pitch, yaw order. The projection of
// the three scaled basis vectors gives a conservative footprint, even for an
// off-centre awning or a nonuniformly scaled instance.
[[nodiscard]] inline novacore::assets::StaticMeshBounds projectedBounds(
    novacore::math::Vec3 position, const novacore::world::WorldMeshInstance& mesh,
    const novacore::assets::StaticMeshBounds& bounds) {
    using novacore::math::Vec3;
    const auto angles = mesh.rotationDegrees * (std::numbers::pi_v<float> / 180.F);
    const float cx = std::cos(angles.x), sx = std::sin(angles.x);
    const float cy = std::cos(angles.y), sy = std::sin(angles.y);
    const float cz = std::cos(angles.z), sz = std::sin(angles.z);
    const auto x = Vec3{cy*cz + sy*sx*sz, cx*sz, -sy*cz + cy*sx*sz} * mesh.scale.x;
    const auto y = Vec3{-cy*sz + sy*sx*cz, cx*cz, sy*sz + cy*sx*cz} * mesh.scale.y;
    const auto z = Vec3{sy*cx, -sx, cy*cx} * mesh.scale.z;
    const auto abs = [](Vec3 v) { return Vec3{std::abs(v.x),std::abs(v.y),std::abs(v.z)}; };
    const auto c = bounds.center, h = bounds.halfExtents;
    return {position + x*c.x + y*c.y + z*c.z, abs(x)*h.x + abs(y)*h.y + abs(z)*h.z};
}

[[nodiscard]] inline bool shelter(std::string_view id) {
    return id.starts_with("env_aur_canopy_") || id.starts_with("env_aur_galleria_vault") ||
           id.starts_with("env_aur_isolato_") || id.starts_with("env_aur_casa_") ||
           id == "env_aur_cupola" || id == "env_aur_passeggio_tenda" ||
           id == "env_aur_giardino_pergola";
}
} // namespace exposure

// Build once before material keys replace the author's mesh IDs. One byte
// per emitted object, in the same order as AuthoredMeshes::instances.
[[nodiscard]] inline std::vector<std::uint8_t> outdoorExposure(
    std::span<const novacore::world::WorldObject> objects,
    const std::map<std::string,novacore::assets::StaticMeshBounds>& geometryBounds) {
    using namespace novacore::world;
    struct Deck { novacore::math::Vec3 p, half; float height; };
    std::vector<Deck> cover;
    for (const auto& o : objects) {
        if (const auto* mesh = std::get_if<WorldMeshInstance>(&o.data)) {
            if (!exposure::shelter(mesh->assetId)) continue;
            const auto found = geometryBounds.find(mesh->assetId);
            if (found == geometryBounds.end()) return {}; // Incomplete import, never infer an open sky.
            const auto b = exposure::projectedBounds(o.position, *mesh, found->second);
            cover.push_back({b.center, b.halfExtents, b.center.y + b.halfExtents.y});
            continue;
        }
        const auto* box = std::get_if<WorldBox>(&o.data);
        if (!box) continue;
        const auto h = box->halfExtents;
        // A broad horizontal slab shelters its footprint even when decorative.
        if (h.x > h.y && h.z > h.y) cover.push_back({o.position, h, o.position.y - h.y});
    }
    std::vector<std::uint8_t> result;
    result.reserve(objects.size());
    for (const auto& o : objects) {
        const auto* mesh = std::get_if<WorldMeshInstance>(&o.data);
        if (!mesh) {
            if (const auto* box = std::get_if<WorldBox>(&o.data); box && !o.textureAssetId.empty()) {
                // Continuous terrain spans many roofs. A single awning must
                // not mask an entire street. Exclude walls and upper floors.
                const auto h = box->halfExtents;
                const bool terrain = std::abs(o.position.y + h.y) <= .15F &&
                    h.x > h.y && h.z > h.y && h.x >= 1.F && h.z >= 1.F;
                const bool street = terrain && h.x >= 10.F && h.z >= 10.F;
                bool open = terrain;
                if (terrain && !street) {
                    for (const auto& roof : cover) {
                        if (roof.height > o.position.y + h.y &&
                            std::abs(roof.p.x-o.position.x) <= roof.half.x + h.x &&
                            std::abs(roof.p.z-o.position.z) <= roof.half.z + h.z) {
                            open = false;
                            break;
                        }
                    }
                }
                result.push_back(open ? 1 : 0);
            }
            continue;
        }
        const std::string_view id = mesh->assetId;
        bool exposed = id.starts_with("env_botany_meadow_") ||
            id.starts_with("env_aur_prato_") || id.starts_with("env_aur_bosco_") ||
            id.starts_with("env_aur_erba_") || id.starts_with("env_aur_selva_") ||
            id.starts_with("env_aur_giardino_bridge_") || id == "env_aur_rione_selciato" ||
            id == "env_aur_rione_cordolo" || id == "env_aur_passeggio_panca" ||
            id == "env_aur_cypress" || id == "env_aur_maple";
        if (exposed) {
            const auto found = geometryBounds.find(mesh->assetId);
            if (found == geometryBounds.end()) return {};
            const auto b = exposure::projectedBounds(o.position, *mesh, found->second);
            // Weather is per draw. Keep the whole instance dry on a partial
            // overlap rather than pushing a wet patch through a roof edge.
            for (const auto& roof : cover) {
                if (roof.height > o.position.y &&
                    std::abs(roof.p.x-b.center.x) <= roof.half.x + b.halfExtents.x &&
                    std::abs(roof.p.z-b.center.z) <= roof.half.z + b.halfExtents.z) {
                    exposed = false;
                    break;
                }
            }
        }
        result.push_back(exposed ? 1 : 0);
    }
    return result;
}

} // namespace nemisis::world
