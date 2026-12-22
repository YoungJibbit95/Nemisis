#pragma once
#include "novacore/world/WorldDocument.hpp"
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace nemisis::world {

// Build once before material keys replace the author's mesh IDs. One byte
// per emitted object, in the same order as AuthoredMeshes::instances.
[[nodiscard]] inline std::vector<std::uint8_t> outdoorExposure(
    std::span<const novacore::world::WorldObject> objects) {
    using namespace novacore::world;
    struct Deck { novacore::math::Vec3 p, half; };
    std::vector<Deck> cover;
    for (const auto& o : objects) {
        const auto* box = std::get_if<WorldBox>(&o.data);
        if (!box) continue;
        const auto h = box->halfExtents;
        // A broad horizontal slab shelters its footprint even when decorative.
        if (h.x > h.y && h.z > h.y) cover.push_back({o.position, h});
    }
    std::vector<std::uint8_t> result;
    result.reserve(objects.size());
    for (const auto& o : objects) {
        const auto* mesh = std::get_if<WorldMeshInstance>(&o.data);
        if (!mesh) {
            if (std::holds_alternative<WorldBox>(o.data) && !o.textureAssetId.empty())
                result.push_back(0); // Mixed-exposure street slabs need a finer mask.
            continue;
        }
        const std::string_view id = mesh->assetId;
        bool exposed = id.starts_with("env_aur_prato_") || id.starts_with("env_aur_bosco_") ||
            id.starts_with("env_aur_erba_") || id.starts_with("env_aur_selva_") ||
            id.starts_with("env_aur_giardino_bridge_") || id == "env_aur_rione_selciato" ||
            id == "env_aur_rione_cordolo" || id == "env_aur_passeggio_panca" ||
            id == "env_aur_cypress" || id == "env_aur_maple";
        // Pivot-level shelter only. Never infer exposure from screen visibility.
        if (exposed) for (const auto& roof : cover) {
            if (roof.p.y - roof.half.y > o.position.y &&
                std::abs(roof.p.x-o.position.x) <= roof.half.x &&
                std::abs(roof.p.z-o.position.z) <= roof.half.z) {
                exposed = false;
                break;
            }
        }
        result.push_back(exposed ? 1 : 0);
    }
    return result;
}

} // namespace nemisis::world
