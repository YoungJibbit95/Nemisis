#pragma once

#include "nemisis/assets/GameAssetCatalog.hpp"

#include "novacore/render/Mesh.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nemisis::assets {

using RequiredDevAssetIds = std::array<std::string_view, 39>;

struct DevAssetBindingSummary final {
    std::size_t requiredAssetCount = 0;
    std::size_t renderableAssetCount = 0;
    std::size_t metadataAssetCount = 0;
    std::size_t importedAssetCount = 0;
    std::size_t totalMeshCount = 0;
    std::size_t totalNodeCount = 0;
    std::size_t totalMaterialCount = 0;
    std::size_t skinnedAssetCount = 0;
    std::size_t animatedAssetCount = 0;
    std::size_t totalSkinCount = 0;
    std::size_t totalAnimationCount = 0;
    std::size_t extractedAssetCount = 0;
    std::size_t totalPrimitiveCount = 0;
    std::size_t totalVertexCount = 0;
    std::size_t totalIndexCount = 0;
    std::uint64_t totalBinaryBytes = 0;
    std::size_t missingAssetCount = 0;
    std::vector<std::string> errors;

    // Accumulate disjoint asset batches, retaining every diagnostic.
    void include(const DevAssetBindingSummary& batch);

    [[nodiscard]] bool ready() const {
        return missingAssetCount == 0 &&
            errors.empty() &&
            renderableAssetCount == requiredAssetCount &&
            metadataAssetCount == requiredAssetCount &&
            importedAssetCount == requiredAssetCount &&
            extractedAssetCount == requiredAssetCount;
    }
};

[[nodiscard]] const RequiredDevAssetIds& requiredDevSandboxRenderableAssetIds();
[[nodiscard]] std::span<const std::string_view> outerFacilityRenderableAssetIds();
void selectFirstPersonArmPrimitives(novacore::assets::GltfMeshData& meshData);

class DevAssetBindings final {
public:
    void clear();

    [[nodiscard]] DevAssetBindingSummary bindRequiredAssets(
        const GameAssetCatalog& catalog,
        const std::filesystem::path& runtimeRoot);

    [[nodiscard]] DevAssetBindingSummary bindAssets(
        const GameAssetCatalog& catalog,
        std::span<const std::string_view> assetIds,
        const std::filesystem::path& runtimeRoot,
        bool append = false);

    // Retryable import: already bound IDs are left untouched and not counted.
    [[nodiscard]] DevAssetBindingSummary bindMissingAssets(
        const GameAssetCatalog& catalog,
        std::span<const std::string_view> assetIds,
        const std::filesystem::path& runtimeRoot);

    [[nodiscard]] const novacore::render::MeshCatalog& meshCatalog() const;
    [[nodiscard]] std::size_t meshCount() const;

private:
    novacore::render::MeshCatalog meshes_;
};

} // namespace nemisis::assets
