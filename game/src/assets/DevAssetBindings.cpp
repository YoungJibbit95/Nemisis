#include "nemisis/assets/DevAssetBindings.hpp"

#include "novacore/assets/GltfDocument.hpp"
#include "novacore/assets/GltfMetadata.hpp"

#include <filesystem>
#include <algorithm>
#include <string>
#include <utility>

namespace nemisis::assets {

namespace {

constexpr RequiredDevAssetIds kRequiredDevAssets{
    "map_facility_grove_01",
    "map_facility_trim_01",
    "prop_range_foliage_01",
    "prop_target_dummy_01",
    "wpn_ar_01",
    "wpn_smg_01",
    "wpn_sidearm_01",
    "env_test_arena_kit_01",
    "chr_player_capsule_proxy_01",
    "chr_dev_arms_a",
    "chr_dev_soldier_a",
    "wpn_proto_smg_01",
    "chr_proto_humanoid_01",
    "map_wall_panel_01",
    "map_floor_tile_01",
    "map_cover_crate_01",
    "map_ramp_01",
    "map_target_stand_01",
    "wpn_a1_compact_rifle_01",
    "wpn_a1_modern_rifle_01",
    "wpn_a1_compact_sidearm_01",
    "chr_a1_stylized_operator_01",
    "chr_a1_fp_arms_01",
    "wpn_a2_blackout_carbine_01",
    "wpn_a2_modular_rifle_01",
    "wpn_a2_striker_sidearm_01",
    "chr_a2_pilot_operator_01",
    "map_a2_wallrun_panel_01",
    "map_a2_slide_ramp_01",
    "map_a2_cover_crate_01",
    "prop_a2_range_hero_01",
    "chr_project_male1",
    "wpn_project_rifle_m4a1",
    "wpn_project_rifle_afr120",
    "wpn_project_rifle_ncar",
    "wpn_project_smg_fr17",
    "wpn_project_sidearm_glock19",
    "wpn_project_sidearm_p320",
    "env_project_skybox1",
};

// Facility world, target and sky fallback, physics crate, all four selectable
// viewmodels plus their fallback assets, and the A1 first-person arms. Cooked
// Project FPS / Rifle Ready preview assets are mounted separately.
constexpr std::array<std::string_view, 17> kOuterFacilityAssets{
    "map_facility_grove_01", "map_facility_trim_01", "prop_range_foliage_01",
    "chr_project_male1", "chr_dev_soldier_a", "prop_target_dummy_01", "map_target_stand_01",
    "map_a2_cover_crate_01", "chr_a1_fp_arms_01",
    "wpn_project_rifle_m4a1", "wpn_project_smg_fr17", "wpn_project_rifle_ncar",
    "wpn_project_sidearm_glock19", "wpn_a2_modular_rifle_01", "wpn_a2_blackout_carbine_01",
    "wpn_a2_striker_sidearm_01", "env_project_skybox1",
};

[[nodiscard]] std::filesystem::path resolveRuntimeAssetPath(
    const std::filesystem::path& runtimeRoot,
    const std::filesystem::path& assetPath) {
    const auto direct = runtimeRoot / assetPath;
#if !defined(NEMISIS_PACKAGED_GAME)
    if (std::filesystem::exists(direct)) {
        return direct;
    }

    const auto filename = assetPath.filename();
    if (filename.empty()) {
        return direct;
    }

    auto cursor = std::filesystem::absolute(runtimeRoot);
    while (true) {
        const auto siblingProjectAsset = cursor / "Assets" / filename;
        if (std::filesystem::exists(siblingProjectAsset)) {
            return siblingProjectAsset;
        }

        const auto parent = cursor.parent_path();
        if (parent == cursor || parent.empty()) {
            break;
        }
        cursor = parent;
    }
#endif

    return direct;
}

void appendErrors(
    DevAssetBindingSummary& summary,
    std::string_view assetId,
    const std::vector<std::string>& errors) {
    for (const auto& error : errors) {
        summary.errors.push_back(std::string(assetId) + ": " + error);
    }
}

} // namespace

void selectFirstPersonArmPrimitives(novacore::assets::GltfMeshData& meshData) {
    // Older exports include two tooling meshes. Keep their node indices intact
    // because the skin and socket hierarchy still uses the source indices.
    std::erase_if(meshData.primitives, [&meshData](const auto& primitive) {
        const auto node = std::ranges::find_if(meshData.nodes, [&](const auto& value) {
            return primitive.nodeIndex >= 0 && value.nodeIndex == static_cast<std::size_t>(primitive.nodeIndex);
        });
        return node != meshData.nodes.end() &&
            (node->name.ends_with("lod0_weapon_alignment_bar") || node->name.ends_with("lod1_blockout"));
    });
}

const RequiredDevAssetIds& requiredDevSandboxRenderableAssetIds() {
    return kRequiredDevAssets;
}

std::span<const std::string_view> outerFacilityRenderableAssetIds() {
    return kOuterFacilityAssets;
}

void DevAssetBindingSummary::include(const DevAssetBindingSummary& batch) {
    if (this == &batch) {
        const auto copy = batch;
        include(copy);
        return;
    }
    requiredAssetCount += batch.requiredAssetCount;
    renderableAssetCount += batch.renderableAssetCount;
    metadataAssetCount += batch.metadataAssetCount;
    importedAssetCount += batch.importedAssetCount;
    totalMeshCount += batch.totalMeshCount;
    totalNodeCount += batch.totalNodeCount;
    totalMaterialCount += batch.totalMaterialCount;
    skinnedAssetCount += batch.skinnedAssetCount;
    animatedAssetCount += batch.animatedAssetCount;
    totalSkinCount += batch.totalSkinCount;
    totalAnimationCount += batch.totalAnimationCount;
    extractedAssetCount += batch.extractedAssetCount;
    totalPrimitiveCount += batch.totalPrimitiveCount;
    totalVertexCount += batch.totalVertexCount;
    totalIndexCount += batch.totalIndexCount;
    totalBinaryBytes += batch.totalBinaryBytes;
    missingAssetCount += batch.missingAssetCount;
    errors.insert(errors.end(), batch.errors.begin(), batch.errors.end());
}

void DevAssetBindings::clear() {
    meshes_.clear();
}

DevAssetBindingSummary DevAssetBindings::bindRequiredAssets(
    const GameAssetCatalog& catalog,
    const std::filesystem::path& runtimeRoot) {
    return bindAssets(catalog, kRequiredDevAssets, runtimeRoot);
}

DevAssetBindingSummary DevAssetBindings::bindAssets(
    const GameAssetCatalog& catalog,
    std::span<const std::string_view> assetIds,
    const std::filesystem::path& runtimeRoot,
    bool append) {
    if (!append) { clear(); }
    const auto initialMeshCount = meshes_.meshCount();

    DevAssetBindingSummary summary{};
    summary.requiredAssetCount = assetIds.size();

    for (const auto assetId : assetIds) {
        const auto* record = catalog.find(assetId);
        if (record == nullptr) {
            ++summary.missingAssetCount;
            summary.errors.push_back("Missing required dev asset: " + std::string(assetId));
            continue;
        }

        const auto recordErrors = novacore::render::validateRenderableAssetRecord(*record);
        if (!recordErrors.empty()) {
            appendErrors(summary, assetId, recordErrors);
            continue;
        }

        novacore::assets::GltfAssetMetadata metadata{};
        const auto metadataPath = resolveRuntimeAssetPath(
            runtimeRoot,
            novacore::assets::metadataPathForCookedAsset(*record));
        const auto metadataResult = novacore::assets::loadGltfAssetMetadataFromJson(metadataPath, metadata);
        if (!metadataResult.ok()) {
            appendErrors(summary, assetId, metadataResult.errors);
            continue;
        }

        const auto validationErrors = novacore::assets::validateGltfAssetMetadata(*record, metadata);
        if (!validationErrors.empty()) {
            appendErrors(summary, assetId, validationErrors);
            continue;
        }
        ++summary.metadataAssetCount;

        novacore::assets::GltfMeshData meshData{};
        const auto meshDataPath = resolveRuntimeAssetPath(runtimeRoot, record->cookedPath);
        const auto meshDataResult = novacore::assets::loadGltfMeshData(meshDataPath, meshData);
        if (!meshDataResult.ok()) {
            appendErrors(summary, assetId, meshDataResult.errors);
            continue;
        }

        if (assetId == "env_test_arena_kit_01" || assetId == "chr_a1_stylized_operator_01") {
            // Collision proxies are authored in this GLB for tooling. The
            // playable greybox supplies its own collision; never render these.
            const bool operatorGuides = assetId == "chr_a1_stylized_operator_01";
            std::erase_if(meshData.primitives, [&meshData, operatorGuides](const auto& primitive) {
                const auto node = std::ranges::find_if(meshData.nodes, [&](const auto& value) {
                    return primitive.nodeIndex >= 0 && value.nodeIndex == static_cast<std::size_t>(primitive.nodeIndex);
                });
                return node != meshData.nodes.end() &&
                    (node->name.starts_with("col_") || (operatorGuides && node->name.starts_with("hitbox_")));
            });
        }

        if (assetId == "chr_a1_fp_arms_01") {
            selectFirstPersonArmPrimitives(meshData);
        }

        const auto meshCount = meshData.sceneInfo.meshCount;
        const auto nodeCount = meshData.sceneInfo.nodeCount;
        const auto materialCount = meshData.sceneInfo.materialCount;
        const auto skinCount = meshData.sceneInfo.skinCount;
        const auto animationCount = meshData.sceneInfo.animationCount;
        const auto binaryBytes = meshData.sceneInfo.binaryBytes;
        const auto primitiveCount = meshData.primitiveCount();
        const auto vertexCount = meshData.vertexCount();
        const auto indexCount = meshData.indexCount();

        const auto handle = meshes_.registerImportedGltfAsset(*record, std::move(metadata), std::move(meshData));
        if (!handle.isValid()) {
            summary.errors.push_back("Failed to register dev mesh asset: " + std::string(assetId));
            continue;
        }

        ++summary.importedAssetCount;
        ++summary.extractedAssetCount;
        summary.totalMeshCount += meshCount;
        summary.totalNodeCount += nodeCount;
        summary.totalMaterialCount += materialCount;
        summary.totalSkinCount += skinCount;
        summary.totalAnimationCount += animationCount;
        summary.skinnedAssetCount += skinCount > 0U ? 1U : 0U;
        summary.animatedAssetCount += animationCount > 0U ? 1U : 0U;
        summary.totalBinaryBytes += binaryBytes;
        summary.totalPrimitiveCount += primitiveCount;
        summary.totalVertexCount += vertexCount;
        summary.totalIndexCount += indexCount;
    }

    summary.renderableAssetCount = meshes_.meshCount() - initialMeshCount;
    return summary;
}

DevAssetBindingSummary DevAssetBindings::bindMissingAssets(
    const GameAssetCatalog& catalog,
    std::span<const std::string_view> assetIds,
    const std::filesystem::path& runtimeRoot) {
    std::vector<std::string_view> missing;
    for (const auto id : assetIds) {
        if (!meshes_.contains(id) && std::ranges::find(missing, id) == missing.end()) missing.push_back(id);
    }
    return bindAssets(catalog, missing, runtimeRoot, true);
}

const novacore::render::MeshCatalog& DevAssetBindings::meshCatalog() const {
    return meshes_;
}

std::size_t DevAssetBindings::meshCount() const {
    return meshes_.meshCount();
}

} // namespace nemisis::assets
