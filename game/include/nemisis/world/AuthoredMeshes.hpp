#pragma once

#include "novacore/assets/StaticWorldMesh.hpp"
#include "novacore/world/WorldDocument.hpp"
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace novacore::assets { struct GltfMeshData; struct WorldSurfaceMaterial; }
namespace novacore::render { class Renderer; struct MeshResourceHandle; }
namespace nemisis::assets { class GameAssetCatalog; }
namespace nemisis::world {

// CPU import data shared across instances. No GPU handle in an authored
// world; the actual game renderer and its existing resource map own handles.
struct AuthoredMeshes {
    std::vector<novacore::world::WorldObject> instances;
    std::map<std::string,std::shared_ptr<const novacore::assets::GltfMeshData>> assets;
    std::map<std::string,std::shared_ptr<const novacore::assets::WorldSurfaceMaterial>> surfaces;
    std::map<std::string,novacore::assets::StaticMeshBounds> geometryBounds;
    std::size_t surfaceImageBytes = 0;
    std::size_t vertices=0,indices=0;
    std::vector<std::uint8_t> outdoor;
    bool hasOutdoorReceivers = false;
};
inline constexpr std::string_view kAuthoredMeshPrefix = "authored:";
inline std::string authoredMeshResourceId(std::string_view id) {
    std::string key{kAuthoredMeshPrefix};
    key.append(id);
    return key;
}
[[nodiscard]] std::optional<std::string> addAuthoredMesh(
    AuthoredMeshes& set,const novacore::world::WorldObject& object,
    const assets::GameAssetCatalog& catalog,const std::filesystem::path& projectRoot,
    std::map<std::string,novacore::assets::StaticMeshBounds>* geometryBounds = nullptr);

[[nodiscard]] std::optional<std::string> loadStudioMeshInstances(const novacore::world::WorldDocument& doc,
    const assets::GameAssetCatalog& catalog, AuthoredMeshes& out);
} // namespace nemisis::world
