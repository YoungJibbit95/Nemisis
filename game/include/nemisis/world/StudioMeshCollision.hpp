#pragma once
#include "novacore/assets/StaticWorldMesh.hpp"
#include "novacore/physics/AuthoredCollision.hpp"
#include "novacore/world/WorldDocument.hpp"
#include <cmath>
#include <limits>
#include <numbers>

namespace nemisis::world {
// A fitted WorldBox is rendered by its owning mesh. Require the exact
// editor link in either document order. An orphan or a textured box stays
// visible, and the mesh's default box must be explicitly switched off.
inline bool studioCollisionBody(const novacore::world::WorldDocument& doc,
                                const novacore::world::WorldObject& object) {
    using namespace novacore::world;
    const auto* box=std::get_if<WorldBox>(&object.data);
    if (!box||!box->blocksMovement||!object.textureAssetId.empty()) return false;
    const std::string_view id=object.id;
    for (const std::string_view end:{".collider.1",".collider.2"}) if (id.ends_with(end)) {
        const auto* owner=findWorldObject(doc,id.substr(0,id.size()-end.size()));
        const auto* mesh=owner?std::get_if<WorldMeshInstance>(&owner->data):nullptr;
        return mesh&&mesh->blocksMovement==false;
    }
    return false;
}

// KCC boxes have yaw. Enclose pitch/roll in the yaw-local frame; upright panels
// retain their exact oriented footprint, including nonuniform and offset meshes.
inline std::optional<std::string> appendStudioCollider(const novacore::world::WorldObject& object,
    const novacore::assets::AssetRecord& record,const novacore::assets::StaticMeshBounds& bounds,
    std::vector<novacore::physics::StaticCollider>& out) {
    using namespace novacore;
    const auto& mesh=std::get<novacore::world::WorldMeshInstance>(object.data);
    const auto radians=[](float angle){return angle*std::numbers::pi_v<float>/180.0F;};
    const double pitch=radians(mesh.rotationDegrees.x),roll=radians(mesh.rotationDegrees.z);
    const double cp=std::cos(pitch),sp=std::sin(pitch),cr=std::cos(roll),sr=std::sin(roll);
    const auto orient=[&](math::Vec3 p) -> math::Vec3 {
        const double x=p.x*static_cast<double>(mesh.scale.x),y=p.y*static_cast<double>(mesh.scale.y),z=p.z*static_cast<double>(mesh.scale.z);
        const auto v=sr*x+cr*y;
        return {static_cast<float>(cr*x-sr*y),static_cast<float>(cp*v-sp*z),static_cast<float>(sp*v+cp*z)};
    };
    const auto x=orient({bounds.halfExtents.x,0,0}),y=orient({0,bounds.halfExtents.y,0}),z=orient({0,0,bounds.halfExtents.z});
    const auto half=[](float a,float b,float c){return std::max(0.001F,std::abs(a)+std::abs(b)+std::abs(c));};
    const auto kind=std::ranges::find(record.tags,"wallrun")!=record.tags.end()?physics::SurfaceKind::WallRun:physics::SurfaceKind::Wall;
    const physics::AuthoredMeshBoxProxy proxy{"box",orient(bounds.center),
        {half(x.x,y.x,z.x),half(x.y,y.y,z.y),half(x.z,y.z,z.z)},kind};
    novacore::world::WorldObject upright{"instance","Instance",object.position,
        novacore::world::WorldMeshInstance{mesh.assetId,{0,mesh.rotationDegrees.y,0}}};
    std::vector<physics::StaticCollider> collider;
    if (auto error=physics::buildAuthoredMeshBoxColliders(upright,{&proxy,1},collider)) return object.id+": "+*error;
    collider.front().id=object.id+"/box";
    out.push_back(std::move(collider.front()));
    return {};
}
} // namespace nemisis::world
