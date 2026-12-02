#include "nemisis/world/AuthoredWorld.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/movement/MovementSystem.hpp"
#include "novacore/world/WorldJson.hpp"
#include "novacore/assets/GltfDocument.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
using namespace nemisis::dev;
using namespace novacore::world;
using novacore::math::Vec3;
int checks=0;
void require(bool condition, std::string_view message) {
    ++checks;
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
bool near(float a,float b) { return std::abs(a-b)<0.01F; }
bool same(Vec3 a,Vec3 b) { return near(a.x,b.x)&&near(a.y,b.y)&&near(a.z,b.z); }
}
int main(int argc, char** argv) {
    require(argc==3, "map and catalog paths required");
    nemisis::assets::GameAssetCatalog catalog;
    require(catalog.loadFromJson(argv[2]).ok(), "actual game asset catalog");
    GreyboxWorld world;
    require(!nemisis::world::loadAuthoredWorld(argv[1],catalog,world), "load authored room file");
    require(world.authored && world.id=="editor-room" && world.playerSpawnId=="spawn" &&
        same(world.playerSpawn,{0,0,-2}), "world identity and spawn ID/position");
    require(world.primitives.size()==7, "only authored geometry");
    const auto physics=buildGreyboxPhysicsWorld(world);
    require(!physics.implicitBoundaryCollision() && physics.staticColliders().size()==6, "only blocking authored geometry becomes colliders");
    for (const auto& primitive:world.primitives) {
        const auto* collider=physics.findStaticCollider(primitive.id);
        require(primitive.blocksMovement == (collider!=nullptr), "blocking flag parity");
        if (collider) require(same(collider->center,primitive.center)&&same(collider->halfExtents,primitive.halfExtents), "collider transform parity");
    }
    novacore::render::RenderFrameInfo frame;
    MeshResourceLookup meshes;
    DevRangeRenderSceneDesc desc;
    desc.greyboxWorld=&world;
    desc.meshResources=&meshes;
    desc.showWorldDebugLines=false;
    const auto stats=DevRangeRenderSceneBuilder{}.append(frame,desc);
    require(stats.worldBoxCount==world.primitives.size() && frame.worldBoxes.size()==world.primitives.size()
        && frame.worldMeshes.empty(), "no legacy scenery or targets in authored render extraction");
    for (std::size_t i=0;i<world.primitives.size();++i) {
        require(same(frame.worldBoxes[i].center,world.primitives[i].center)&&
            same(frame.worldBoxes[i].halfExtents,world.primitives[i].halfExtents),"render transform parity");
    }
    GreyboxCollisionQuery q;
    q.useSweep=true; q.enableStepUp=false;
    q.previousPosition=world.playerSpawn; q.position={0,0,3};
    auto result=resolveGreyboxPlayerCollision(world,physics,q);
    require(result.grounded && result.groundPrimitiveId=="floor", "authored floor supports player");
    require(result.position.z>2.8F, "door and nonblocking box traversable");
    q.previousPosition={3,0,0}; q.position={3,0,3};
    result=resolveGreyboxPlayerCollision(world,physics,q);
    require(result.position.z<1.5F && result.sweepHit, "closed wall stops capsule");
    q.previousPosition={6,1,0}; q.position={6,-1,0};
    result=resolveGreyboxPlayerCollision(world,physics,q);
    require(!result.grounded && result.position.y<0, "no hidden floor outside authored room");
    WorldDocument doc{kWorldSchemaVersion,"test",{
        {"floor","Floor",{0,-0.1F,0},WorldBox{{4,0.1F,4},true}},
        {"spawn","Spawn",{0,0,0},WorldMarker{"spawn"}}
    }};
    auto changed=doc;
    changed.objects.push_back({"wall","Wall",{0,1.5F,2},WorldBox{{3,1.5F,0.15F},true}});
    std::string encoded;
    require(!serializeWorldJson(changed,encoded), "encode modified map");
    WorldDocument decoded;
    require(!deserializeWorldJson(encoded,decoded) && !nemisis::world::buildAuthoredWorld(decoded,catalog,world),"reopen modified map without code changes");
    require(world.id=="test" && world.primitives.size()==2 && world.primitives[1].id=="wall", "modified authored IDs");
    // Exact dimensions of the first Studio construction fixture: from
    // (-1,0,1) to (3,0,1), height 3, thickness .25. Same authored runtime
    // adapter, render extraction and actual character sweep.
    auto construction=doc;
    construction.objects[1].position={-3,0,-3};
    construction.objects.push_back({"constructed-wall","Wall",{1,1.5F,1},WorldBox{{2,1.5F,0.125F},true}});
    GreyboxWorld built;
    require(!nemisis::world::buildAuthoredWorld(construction,catalog,built),"construction wall runtime");
    const auto builtPhysics=buildGreyboxPhysicsWorld(built);
    const auto* builtWall=builtPhysics.findStaticCollider("constructed-wall");
    require(builtWall&&same(builtWall->center,{1,1.5F,1})&&same(builtWall->halfExtents,{2,1.5F,0.125F}),
        "construction collision dimensions");
    GreyboxCollisionQuery wallQuery;
    wallQuery.useSweep=true; wallQuery.enableStepUp=false;
    wallQuery.previousPosition={1,0,-1}; wallQuery.position={1,0,3};
    const auto wallHit=resolveGreyboxPlayerCollision(built,builtPhysics,wallQuery);
    require(wallHit.sweepHit&&wallHit.sweepPrimitiveId=="constructed-wall"&&wallHit.position.z<0.875F,
        "constructed wall blocks actual character sweep");
    wallQuery.previousPosition={-2.5F,0,-1}; wallQuery.position={-2.5F,0,3};
    const auto clear=resolveGreyboxPlayerCollision(built,builtPhysics,wallQuery);
    require(clear.position.z>2.8F,"space beside constructed wall remains walkable");

    // Exact seven-piece geometry of the native room fixture. The runtime
    // must not fill the 1.2 m doorway or ignore its adjoining wall.
    WorldDocument room{kWorldSchemaVersion,"room-construction",{
        {"spawn","Spawn",{0,0,1},WorldMarker{"spawn"}},
        {"room-floor","Room floor",{0,-0.1F,1},WorldBox{{2,0.1F,2},true}},
        {"room-left","Room left wall",{-1.875F,1.5F,1},WorldBox{{0.125F,1.5F,1.75F},true}},
        {"room-right","Room right wall",{1.875F,1.5F,1},WorldBox{{0.125F,1.5F,1.75F},true}},
        {"room-rear","Room rear wall",{0,1.5F,2.875F},WorldBox{{2,1.5F,0.125F},true}},
        {"door-left","Door left wall",{-1.3F,1.5F,-0.875F},WorldBox{{0.7F,1.5F,0.125F},true}},
        {"door-right","Door right wall",{1.3F,1.5F,-0.875F},WorldBox{{0.7F,1.5F,0.125F},true}},
        {"lintel","Door lintel",{0,2.6F,-0.875F},WorldBox{{0.6F,0.4F,0.125F},true}}
    }};
    GreyboxWorld builtRoom;
    require(!nemisis::world::buildAuthoredWorld(room,catalog,builtRoom),"constructed room runtime");
    const auto roomPhysics=buildGreyboxPhysicsWorld(builtRoom);
    require(roomPhysics.staticColliders().size()==7,"one collider per room part");
    GreyboxCollisionQuery doorQuery;
    doorQuery.useSweep=true; doorQuery.enableStepUp=false;
    doorQuery.previousPosition={0,0,1}; doorQuery.position={0,0,-2};
    const auto doorClear=resolveGreyboxPlayerCollision(builtRoom,roomPhysics,doorQuery);
    require(doorClear.position.z<-1.5F,"constructed doorway traversable by character");
    doorQuery.previousPosition={1.3F,0,1}; doorQuery.position={1.3F,0,-2};
    const auto doorBlocked=resolveGreyboxPlayerCollision(builtRoom,roomPhysics,doorQuery);
    require(doorBlocked.sweepHit&&doorBlocked.sweepPrimitiveId=="door-right"&&doorBlocked.position.z>-0.75F,
        "constructed doorway adjoining wall blocks character");
    auto invalid=doc; invalid.objects.pop_back();
    require(nemisis::world::buildAuthoredWorld(invalid,catalog,world).has_value() && world.primitives.size()==2, "missing spawn fails transactionally");
    invalid=doc; invalid.objects[0].data=WorldBox{{4,0.1F,4},false};
    require(nemisis::world::buildAuthoredWorld(invalid,catalog,world).has_value(),"nonblocking floor cannot support spawn");
    invalid=doc; invalid.objects[1].position={0,1,0};
    require(nemisis::world::buildAuthoredWorld(invalid,catalog,world).has_value(),"floating spawn rejected");
    invalid=doc; invalid.objects.push_back({"second","Second",{1,0,1},WorldMarker{"spawn"}});
    require(nemisis::world::buildAuthoredWorld(invalid,catalog,world).has_value(),"multiple spawns rejected");
    invalid=doc; invalid.objects.push_back({"asset","Unknown",{},WorldAssetReference{"missing_asset"}});
    auto err=nemisis::world::buildAuthoredWorld(invalid,catalog,world);
    require(err && err->find("Unknown catalog asset")!=std::string::npos,"unknown asset diagnosed");
    invalid.objects.back().data=WorldAssetReference{"map_cover_crate_01"};
    err=nemisis::world::buildAuthoredWorld(invalid,catalog,world);
    require(err && err->find("not supported")!=std::string::npos,"known unsupported asset diagnosed");
    invalid=doc; invalid.objects.push_back({"marker","Marker",{},WorldMarker{"unsupported"}});
    require(nemisis::world::buildAuthoredWorld(invalid,catalog,world).has_value(),"unsupported marker rejected");
    // Use the actual tracked project crate and two instances with one import.
    auto meshMap=doc;
    meshMap.schemaVersion=kWorldMeshSchemaVersion;
    meshMap.objects.push_back({"mesh-a","Crate A",{1,0,1},WorldMeshInstance{"map_cover_crate_01",{10,45,0},{1,2,1}}});
    meshMap.objects.push_back({"mesh-b","Crate B",{-1,0,2},WorldMeshInstance{"map_cover_crate_01",{0,-20,0},{0.5F,1,1}}});
    const auto projectRoot=std::filesystem::path(argv[2]).parent_path().parent_path().parent_path();
    require(!nemisis::world::buildAuthoredWorld(meshMap,catalog,world,projectRoot),"schema 2 actual GLB");
    require(world.authoredMeshes.instances.size()==2&&world.authoredMeshes.assets.size()==1,"one CPU asset shared by two instances");
    const auto& cpu=*world.authoredMeshes.assets.begin()->second;
    require(cpu.vertexCount()>0&&cpu.indexCount()>0,"actual mesh geometry");
    require(buildGreyboxPhysicsWorld(world).staticColliders().size()==1,"decorative meshes add no collider");
    novacore::render::Renderer renderer;
    const auto handle=renderer.registerMeshResource("authored:map_cover_crate_01",cpu);
    require(handle.isValid(),"shared CPU renderer resource");
    meshes[nemisis::world::authoredMeshResourceId("map_cover_crate_01")]=handle;
    frame={};
    const auto meshStats=DevRangeRenderSceneBuilder{}.append(frame,desc);
    require(frame.worldMeshes.size()==2&&meshStats.meshInstanceCount==2,"runtime draws both instances");
    require(frame.worldMeshes[0].mesh==frame.worldMeshes[1].mesh&&
        same(frame.worldMeshes[0].position,{1,0,1})&&same(frame.worldMeshes[0].scale,{1,2,1})&&
        frame.worldMeshes[0].yawDegrees==45&&frame.worldMeshes[0].pitchDegrees==10,"runtime shared draw/TRS");
    auto badMesh=meshMap;
    std::get<WorldMeshInstance>(badMesh.objects.back().data).assetId="missing_asset";
    require(nemisis::world::buildAuthoredWorld(badMesh,catalog,world,projectRoot).has_value()&&
        world.authoredMeshes.instances.size()==2,"unknown mesh transactional failure");
    renderer.releaseMeshResource(handle);
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state;
    state.mode=nemisis::movement::MovementMode::Airborne; state.position={0,-1,0};
    const auto legacy=movement.simulate(state,{},1.0F/60);
    const auto authored=movement.simulate(state,{},1.0F/60,{0,0,1},false);
    require(near(legacy.position.y,0) && authored.position.y < -1,"authored movement does not clamp to hidden ground");
    std::cout<<"Authored world: "<<checks<<" checks passed\n";
}
