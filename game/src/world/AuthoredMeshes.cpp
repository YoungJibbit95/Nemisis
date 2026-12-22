#include "nemisis/world/AuthoredMeshes.hpp"
#include "nemisis/assets/GameAssetCatalog.hpp"
#include "novacore/assets/GltfDocument.hpp"
#include "novacore/assets/StaticWorldMesh.hpp"
#include "novacore/assets/WorldSurface.hpp"
#include <utility>

namespace nemisis::world {
namespace {

std::optional<std::string> applySurface(AuthoredMeshes& set, novacore::assets::GltfMeshData& mesh,
    const novacore::world::WorldObject& object, const assets::GameAssetCatalog& catalog,
    const std::filesystem::path& projectRoot) {
    auto surface = set.surfaces.find(object.textureAssetId);
    if (surface == set.surfaces.end()) {
        const auto* record = catalog.find(object.textureAssetId);
        if (!record) return "Unknown surface texture '" + object.textureAssetId + "'";
        auto loaded = std::make_shared<novacore::assets::WorldSurfaceMaterial>();
        if (auto error = novacore::assets::loadWorldSurfaceMaterial(*record, projectRoot, *loaded)) return error;
        constexpr std::size_t imageBudget = 256U * 1024U * 1024U;
        const auto bytes = loaded->encodedSize();
        if (set.surfaceImageBytes > imageBudget || bytes > imageBudget - set.surfaceImageBytes)
            return "Authored map exceeds shared surface image budget";
        set.surfaceImageBytes += bytes;
        surface = set.surfaces.emplace(object.textureAssetId, std::move(loaded)).first;
    }
    if (std::holds_alternative<novacore::world::WorldBox>(object.data))
        return novacore::assets::makeTexturedWorldBox(*surface->second, object.textureTiling, mesh);
    return novacore::assets::applyWorldSurfaceTexture(mesh, surface->second->baseColor, object.textureTiling);
}

}

std::optional<std::string> addAuthoredMesh(AuthoredMeshes& set,
    const novacore::world::WorldObject& object,const assets::GameAssetCatalog& catalog,
    const std::filesystem::path& projectRoot,
    std::map<std::string,novacore::assets::StaticMeshBounds>* geometryBounds) {
    const auto* instance = std::get_if<novacore::world::WorldMeshInstance>(&object.data);
    const auto* box = std::get_if<novacore::world::WorldBox>(&object.data);
    if (!instance && !(box && !object.textureAssetId.empty())) return "Expected static mesh or textured box: " + object.id;
    const std::string geometryId = instance ? instance->assetId : std::string{};
    const auto key = object.textureAssetId.empty() ? geometryId
        : novacore::assets::worldSurfaceResourceKey(geometryId, object.textureAssetId, object.textureTiling);
    if (!set.assets.contains(key)) {
        if (set.assets.size()>=256) return "Authored map exceeds 256 distinct static mesh assets";
        novacore::assets::GltfMeshData mesh;
        if (instance) {
            const auto* record = catalog.find(geometryId);
            if (!record) return "Unknown static mesh asset '" + geometryId + "' on " + object.id;
            novacore::assets::StaticMeshBounds bounds;
            if (auto error = novacore::assets::loadStaticWorldMesh(*record, projectRoot, mesh, bounds))
                return object.id + ": " + *error;
            if (geometryBounds) geometryBounds->try_emplace(geometryId, bounds);
        }
        if (!object.textureAssetId.empty()) {
            if (auto error = applySurface(set, mesh, object, catalog, projectRoot)) return object.id + ": " + *error;
        }
        const auto vertices=mesh.vertexCount(),indices=mesh.indexCount();
        if (vertices>2000000-set.vertices||indices>6000000-set.indices)
            return "Authored map exceeds shared static mesh geometry budget";
        set.assets.emplace(key,std::make_shared<const novacore::assets::GltfMeshData>(std::move(mesh)));
        set.vertices+=vertices; set.indices+=indices;
    }
    auto draw = object;
    if (box) draw.data = novacore::world::WorldMeshInstance{key, {}, box->halfExtents * 2.0F};
    else std::get<novacore::world::WorldMeshInstance>(draw.data).assetId = key;
    set.instances.push_back(std::move(draw));
    return {};
}

std::optional<std::string> loadStudioMeshInstances(const novacore::world::WorldDocument& doc,
    const assets::GameAssetCatalog& catalog, AuthoredMeshes& out) {
    AuthoredMeshes meshes;
    for (const auto& obj : doc.objects) {
        if (!std::holds_alternative<novacore::world::WorldMeshInstance>(obj.data) && obj.textureAssetId.empty()) continue;
        if (auto error = addAuthoredMesh(meshes, obj, catalog, ".")) return error;
    }
    out = std::move(meshes);
    return {};
}
} // namespace nemisis::world
