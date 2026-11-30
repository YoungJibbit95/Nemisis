#include "nemisis/world/AuthoredMeshes.hpp"
#include "nemisis/assets/GameAssetCatalog.hpp"
#include "novacore/assets/GltfDocument.hpp"
#include "novacore/assets/StaticWorldMesh.hpp"
#include <utility>

namespace nemisis::world {

std::optional<std::string> addAuthoredMesh(AuthoredMeshes& set,
    const novacore::world::WorldObject& object,const assets::GameAssetCatalog& catalog,
    const std::filesystem::path& projectRoot) {
    const auto* instance=std::get_if<novacore::world::WorldMeshInstance>(&object.data);
    if (!instance) return "Expected static mesh instance: "+object.id;
    if (!set.assets.contains(instance->assetId)) {
        if (set.assets.size()>=256) return "Authored map exceeds 256 distinct static mesh assets";
        const auto* record=catalog.find(instance->assetId);
        if (!record) return "Unknown static mesh asset '"+instance->assetId+"' on "+object.id;
        novacore::assets::GltfMeshData mesh;
        novacore::assets::StaticMeshBounds bounds;
        if (auto error=novacore::assets::loadStaticWorldMesh(*record,projectRoot,mesh,bounds))
            return object.id+": "+*error;
        const auto vertices=mesh.vertexCount(),indices=mesh.indexCount();
        if (vertices>2000000-set.vertices||indices>6000000-set.indices)
            return "Authored map exceeds shared static mesh geometry budget";
        set.assets.emplace(instance->assetId,std::make_shared<const novacore::assets::GltfMeshData>(std::move(mesh)));
        set.vertices+=vertices; set.indices+=indices;
    }
    set.instances.push_back(object);
    return {};
}

} // namespace nemisis::world
