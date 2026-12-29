#include "nemisis/world/AuthoredWorld.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "novacore/world/WorldJson.hpp"
#include "novacore/assets/WorldSurface.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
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

void checkAureliaHeadroom(const std::filesystem::path& project) {
    using nemisis::world::kAuthoredPlaytestObjectLimit;
    static_assert(kAuthoredPlaytestObjectLimit == 8192, "Studio playtest capacity contract");
    // Measure authored objects directly. Textured boxes also appear in the mesh list.
    std::ifstream file(project / nemisis::net::kAureliaMatchMapPath, std::ios::binary);
    require(file.is_open(), "open Aurelia for the playtest capacity check");
    const std::string bytes{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    WorldDocument study;
    require(!deserializeWorldJson(bytes, study) && study.id == "aurelia-study", "read Aurelia object count");
    const auto used = study.objects.size();
    require(used <= kAuthoredPlaytestObjectLimit, "Aurelia exceeds playtest capacity");
    const auto remaining = kAuthoredPlaytestObjectLimit - used;
    std::cout << "Aurelia objects=" << used << " limit=" << kAuthoredPlaytestObjectLimit
              << " remaining=" << remaining << '\n';

    // Exercise the same admission failure as --check-map, before any asset imports.
    for (auto i = used; i < kAuthoredPlaytestObjectLimit + 2; ++i) {
        study.objects.push_back({"capacity-probe-" + std::to_string(i), "Trim", {8,1,1},
                                 WorldBox{{1,1,1},false}});
    }
    GreyboxWorld current;
    current.id = "previous";
    const nemisis::assets::GameAssetCatalog empty;
    const auto error = nemisis::world::buildAuthoredWorld(study, empty, current, project);
    require(error && error->find(std::to_string(study.objects.size()) + " objects") != std::string::npos &&
            error->find("maximum " + std::to_string(kAuthoredPlaytestObjectLimit)) != std::string::npos &&
            error->find("Remove at least 2 ") != std::string::npos && current.id == "previous",
            "report actual size, limit and excess without replacing the active world");
}
}
int checkAurelia(const char* root);

int main(int argc, char** argv) {
    if (argc == 3 && std::string_view{argv[1]} == "--aurelia") {
        checkAureliaHeadroom(argv[2]);
        return checkAurelia(argv[2]);
    }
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
    auto explicitlySolid=meshMap;
    explicitlySolid.schemaVersion=kWorldMeshCollisionSchemaVersion;
    auto& solidMesh=explicitlySolid.objects.back();
    solidMesh.position={6,0,5};
    std::get<WorldMeshInstance>(solidMesh.data).blocksMovement=true;
    GreyboxWorld solidWorld;
    require(!nemisis::world::buildAuthoredWorld(explicitlySolid,catalog,solidWorld,projectRoot)&&
        buildGreyboxPhysicsWorld(solidWorld).findStaticCollider(solidMesh.id+"/box"),"explicit solid mesh enters the actual movement physics world");
    {
        auto fitted=explicitlySolid;
        for (auto& obj:fitted.objects) if (auto* mesh=std::get_if<WorldMeshInstance>(&obj.data)) {
            mesh->blocksMovement=false;
            obj.position={obj.id=="mesh-a"?-2.F:2.F,0,0};
        }
        fitted.objects.insert(fitted.objects.begin(),{"mesh-b.collider.1","Tread one",{2,.075F,-.5F},WorldBox{{.8F,.075F,.5F},true}});
        fitted.objects.push_back({"mesh-b.collider.2","Tread two",{2,.15F,.5F},WorldBox{{.8F,.15F,.5F},true}});
        fitted.objects.push_back({"mesh-a.collider.1","Obstacle",{-2,.8F,0},WorldBox{{.8F,.8F,.75F},true}});
        fitted.objects.push_back({"other.collider.1","Ordinary box",{9,.1F,6},WorldBox{{1,.1F,.5F},true}});
        GreyboxWorld stairs;
        require(!nemisis::world::buildAuthoredWorld(fitted,catalog,stairs,projectRoot),"custom WorldBox import");
        const auto kcc=buildGreyboxPhysicsWorld(stairs);
        require(!kcc.findStaticCollider("mesh-b/box")&&kcc.findStaticCollider("mesh-b.collider.1")&&
            kcc.findStaticCollider("mesh-b.collider.2"),"only the two authored treads block the player");
        auto stairDesc=desc;
        stairDesc.greyboxWorld=&stairs;
        novacore::render::RenderFrameInfo stairFrame;
        const auto stairStats=DevRangeRenderSceneBuilder{}.append(stairFrame,stairDesc);
        require(stairFrame.worldMeshes.size()==2&&stairStats.worldBoxCount==stairs.primitives.size()-3&&
            !stairs.primitives.back().rendersAsMesh,"linked bodies use model artwork, orphan stays visible");
        GreyboxCollisionQuery walk;
        walk.useSweep=true;
        walk.previousPosition={-2,0,-2};
        walk.position={-2,0,2};
        const auto rock=resolveGreyboxPlayerCollision(stairs,kcc,walk);
        require(rock.sweepHit&&rock.sweepPrimitiveId=="mesh-a.collider.1","fitted obstacle blocks actual capsule");
        for (const int dir:{1,-1}) {
            Vec3 feet{2,0,-2.F*dir};
            const auto first=dir==1?"mesh-b.collider.1":"mesh-b.collider.2";
            const auto second=dir==1?"mesh-b.collider.2":"mesh-b.collider.1";
            bool a=false,b=false,grounded=true;
            for (int step=0;step<100;++step) {
                walk.previousPosition=feet;
                walk.position=feet+Vec3{0,0,.04F*dir};
                const auto hit=resolveGreyboxPlayerCollision(stairs,kcc,walk);
                feet=hit.position;
                grounded&=hit.grounded;
                if (hit.groundPrimitiveId==first&&!b) a=true;
                if (hit.groundPrimitiveId==second&&a) b=true;
            }
            require(grounded&&a&&b&&same(feet,{2,0,2.F*dir}),"both fitted treads support continuous walking");
        }
    }
    // One append exercises a hit, a miss and a shorter key with a different handle.
    auto& instances=world.authoredMeshes.instances;
    const auto shortHandle=renderer.registerMeshResource("authored:b",cpu);
    require(shortHandle.isValid()&&shortHandle!=handle,"distinct second draw resource");
    meshes["authored:b"]=shortHandle;
    const auto second=instances.back();
    std::get<WorldMeshInstance>(instances.back().data).assetId="absent_asset_with_a_much_longer_name";
    instances.push_back(second);
    std::get<WorldMeshInstance>(instances.back().data).assetId="b";
    frame={};
    const auto mixedKeys=DevRangeRenderSceneBuilder{}.append(frame,desc);
    require(mixedKeys.meshInstanceCount==2&&mixedKeys.skippedMeshInstanceCount==meshStats.skippedMeshInstanceCount+1&&
        frame.worldMeshes.size()==2&&frame.worldMeshes.front().mesh==handle&&
        frame.worldMeshes.back().mesh==shortHandle,"miss and shorter key preserve handle order");
    instances.pop_back();
    instances.back()=second;
    meshes.erase("authored:b");
    auto badMesh=meshMap;
    std::get<WorldMeshInstance>(badMesh.objects.back().data).assetId="missing_asset";
    require(nemisis::world::buildAuthoredWorld(badMesh,catalog,world,projectRoot).has_value()&&
        world.authoredMeshes.instances.size()==2,"unknown mesh transactional failure");

    auto grassMap=doc;
    grassMap.id="aurelia-study";
    grassMap.schemaVersion=kWorldMeshSchemaVersion;
    grassMap.objects.insert(grassMap.objects.end(), {
        {"aur-erba-00001","Near",{0,0.022F,20},WorldMeshInstance{"env_aur_erba_1m",{}, {1,1,1}}},
        {"aur-erba-00002","Shadow limit",{0,0.022F,30},WorldMeshInstance{"env_aur_erba_1m",{}, {1,1,1}}},
        {"aur-erba-00003","Fading",{0,0.022F,43},WorldMeshInstance{"env_aur_erba_1m",{}, {1,1,1}}},
        {"aur-erba-00004","Far",{0,0.022F,60},WorldMeshInstance{"env_aur_erba_1m",{}, {1,1,1}}},
        {"studio-grass","Manual",{0,0.022F,61},WorldMeshInstance{"env_aur_erba_1m",{}, {1,1,1}}},
        {"aur-erba-00008","Coincident",{0,0.022F,61},WorldMeshInstance{"env_aur_erba_1m",{}, {1,1,1}}},
        {"aur-erba-00005","Tilted",{0,0.022F,62},WorldMeshInstance{"env_aur_erba_1m",{6,0,0}, {1,1,1}}},
        {"aur-erba-00006","Other asset",{0,0.022F,63},WorldMeshInstance{"map_cover_crate_01",{}, {1,1,1}}},
        {"aur-erba-00007","Wide",{0,0.022F,34},WorldMeshInstance{"env_aur_erba_4m",{}, {1,1,2}}},
        {"aur-erba-00009","Trimmed near",{0,0.022F,8},WorldMeshInstance{"env_aur_erba_4m",{}, {1,0.025F,1}}},
        {"aur-erba-00010","Trimmed far",{0,0.022F,65},WorldMeshInstance{"env_aur_erba_4m",{}, {1,0.025F,1}}}
    });
    GreyboxWorld grassWorld;
    require(!nemisis::world::buildAuthoredWorld(grassMap,catalog,grassWorld,projectRoot),"load real Erba mats");
    MeshResourceLookup grassMeshes;
    for (const auto& [id, data] : grassWorld.authoredMeshes.assets) {
        const auto key=nemisis::world::authoredMeshResourceId(id);
        const auto grassHandle=id=="map_cover_crate_01" ? handle : renderer.registerMeshResource(key,*data);
        require(grassHandle.isValid(),"Erba and unrelated resources stay registered");
        grassMeshes.emplace(key,grassHandle);
    }
    DevRangeRenderSceneDesc grassDesc;
    grassDesc.greyboxWorld=&grassWorld;
    grassDesc.meshResources=&grassMeshes;
    grassDesc.verticalFovDegrees=70;
    novacore::render::RenderFrameInfo grassFrame;
    const auto grassStats=DevRangeRenderSceneBuilder{}.append(grassFrame,grassDesc);
    const auto atDistance=[&](float z) -> const novacore::render::RenderMesh3D* {
        const auto found=std::ranges::find_if(grassFrame.worldMeshes,[&](const auto& draw) { return draw.position.z==z; });
        return found==grassFrame.worldMeshes.end() ? nullptr : &*found;
    };
    const auto full=[&](float z, bool shadow) {
        const auto* draw=atDistance(z);
        return draw && draw->scale.y==1.0F && draw->castsShadow==shadow;
    };
    require(full(20,true)&&full(30,false)&&full(34,false),"Erba near geometry and nearest scaled edge");
    const auto* fading=atDistance(43);
    require(fading && fading->scale.y>0.45F && fading->scale.y<0.6F && !fading->castsShadow &&
        fading->geometryLodFromBounds,"Erba smooth fade preserves regular index LOD path");
    require(!atDistance(60)&&full(61,true)&&full(62,true)&&full(63,true),
        "only eligible distant Erba omits its draw");
    require(atDistance(8) && atDistance(8)->scale.y==0.025F && !atDistance(65),
        "trimmed bridge grass retains authored height up close and omits the distant draw");
    require(grassStats.meshInstanceCount==8 && grassStats.skippedMeshInstanceCount==0 &&
        grassWorld.authoredMeshes.instances.size()==11 && buildGreyboxPhysicsWorld(grassWorld).staticColliders().size()==1,
        "distance omission preserves instances, resource diagnostics and collision");
    grassFrame={};
    grassDesc.verticalFovDegrees=40;
    (void)DevRangeRenderSceneBuilder{}.append(grassFrame,grassDesc);
    require(atDistance(60),"camera zoom extends visible Erba distance");
    grassFrame={};
    grassDesc.verticalFovDegrees=0;
    (void)DevRangeRenderSceneBuilder{}.append(grassFrame,grassDesc);
    require(full(60,true),"invalid projection keeps authored grass draw");
    require(atDistance(65) && atDistance(65)->scale.y==0.025F,"invalid projection keeps trimmed grass draw");

    constexpr auto textureId = "tex_frontier_service_deck_basecolor";
    auto surfaces = meshMap;
    surfaces.schemaVersion = kWorldSurfaceSchemaVersion;
    surfaces.objects[0].textureAssetId = textureId;
    surfaces.objects[0].textureTiling = 3;
    auto panel = surfaces.objects[0];
    panel.id = "panel";
    panel.position = {3, 1, 3};
    panel.data = WorldBox{{0.25F, 1, 0.5F}, false};
    surfaces.objects.push_back(panel);
    surfaces.objects[2].textureAssetId = textureId;
    surfaces.objects[2].textureTiling = 2;
    require(!nemisis::world::buildAuthoredWorld(surfaces,catalog,world,projectRoot),
        "import textured meshes and differently sized boxes from the actual game catalog");
    {
        auto tiled = surfaces;
        constexpr auto paving = "tex_thd_aur_patterned_cobblestone_02_basecolor";
        tiled.objects.front().textureAssetId = paving;
        tiled.objects.back().textureAssetId = paving;
        tiled.objects.back().textureTiling = 4;
        tiled.objects[2].textureAssetId = paving;
        GreyboxWorld market;
        require(!nemisis::world::buildAuthoredWorld(tiled,catalog,market,projectRoot),
                "build textured floor, panel and overridden crate using the shipped Aurelia set");
        const auto& set = market.authoredMeshes;
        const auto& material = *set.surfaces.at(paving);
        require(set.surfaces.size()==1 && material.layers && set.surfaceImageBytes==material.encodedSize(),
                "all variants share one complete surface within the encoded budget");
        const auto basePath = projectRoot / catalog.find(paving)->cookedPath;
        require(set.surfaceImageBytes==std::filesystem::file_size(basePath) +
                std::filesystem::file_size(basePath.parent_path() / (std::string(paving)+".normal.png")) +
                std::filesystem::file_size(basePath.parent_path() / (std::string(paving)+".orm.png")),
                "count both PNG companions and the JPEG exactly once");
        const auto asset = [&](std::size_t i) -> const auto& {
            return *set.assets.at(std::get<WorldMeshInstance>(set.instances.at(i).data).assetId);
        };
        for (const auto i : {0U,3U}) {
            const auto& box = asset(i);
            const auto& m = box.materials.at(0);
            require(box.images.at(1).encodedBytes==material.layers->normal.encodedBytes &&
                    box.images.at(2).encodedBytes==material.layers->orm.encodedBytes &&
                    m.normalTextureIndex==1 && m.occlusionTextureIndex==2 && m.metallicRoughnessTextureIndex==2 &&
                    near(m.baseColorTiling,1) && near(box.primitives.at(0).texcoords.at(0).y,i==0?3.0F:4.0F),
                    "normal, AO and roughness follow the floor and wall repeats");
        }
        const auto& originalMesh = *set.assets.at("map_cover_crate_01");
        const auto& overrideMesh = asset(1);
        require(set.instances.at(1).id=="mesh-a" && overrideMesh.images.size()==originalMesh.images.size()+1 &&
                overrideMesh.images.back().encodedBytes==material.baseColor.encodedBytes &&
                overrideMesh.materials.at(0).normalTextureIndex==originalMesh.materials.at(0).normalTextureIndex &&
                overrideMesh.materials.at(0).metallicRoughnessTextureIndex==
                    originalMesh.materials.at(0).metallicRoughnessTextureIndex,
                "imported models retain their authored data maps");
        require(buildGreyboxPhysicsWorld(market).staticColliders().size()==
                buildGreyboxPhysicsWorld(world).staticColliders().size(), "new layers preserve colliders");
    }
    const auto& resources = world.authoredMeshes;
    require(resources.instances.size()==4 && resources.assets.size()==3 && resources.surfaces.size()==1,
        "two box placements share geometry, while original and overridden crates remain distinct");
    const auto& surfaceImage = resources.surfaces.at(textureId)->baseColor;
    const auto* textureRecord = catalog.find(textureId);
    require(surfaceImage.encodedBytes && textureRecord && textureRecord->estimatedBytes==resources.surfaceImageBytes &&
        resources.surfaceImageBytes==std::filesystem::file_size(projectRoot/textureRecord->cookedPath),
        "count the real encoded PNG once across material variants");
    for (const auto& [key,asset] : resources.assets) {
        meshes[nemisis::world::authoredMeshResourceId(key)] = renderer.registerMeshResource(key,*asset);
    }
    const auto& boxId = std::get<WorldMeshInstance>(resources.instances[0].data).assetId;
    const auto& cube = *resources.assets.at(boxId);
    float maxUv = 0;
    for (const auto& primitive : cube.primitives) {
        for (auto uv : primitive.texcoords) maxUv = std::max({maxUv,uv.x,uv.y});
    }
    require(cube.vertexCount()==24 && cube.indexCount()==36 && near(maxUv,1), "unit box has six independently mapped quad faces");
    const auto& crateKey = std::get<WorldMeshInstance>(resources.instances[1].data).assetId;
    const auto& crate = *resources.assets.at(crateKey);
    const auto& original = *resources.assets.at("map_cover_crate_01");
    require(crateKey!="map_cover_crate_01" && crate.vertexCount()==original.vertexCount() &&
        crate.indexCount()==original.indexCount(), "mesh override retains source geometry");
    for (const auto* variant : {&cube,&crate}) {
        for (const auto& primitive : variant->primitives) {
            const auto& material = variant->materials.at(primitive.materialIndex);
            const auto& texture = variant->textures.at(material.baseColorTextureIndex);
            require(variant->images.at(texture.imageIndex).encodedBytes==surfaceImage.encodedBytes &&
                near(material.baseColorTiling, variant==&cube ? 3.0F : 2.0F),
                "each primitive references the shared PNG with its own base-color tiling");
        }
    }
    frame={};
    const auto surfaceStats = DevRangeRenderSceneBuilder{}.append(frame,desc);
    require(surfaceStats.meshInstanceCount==4 && frame.worldBoxes.empty() && frame.worldMeshes.size()==4,
        "a textured authored box submits only its mesh");
    require(frame.worldMeshes.front().mesh==frame.worldMeshes.back().mesh &&
        same(frame.worldMeshes.front().scale,{8,0.2F,8}) && same(frame.worldMeshes.back().scale,{0.5F,2,1}),
        "shared unit cube draws at each box's authored dimensions");
    const auto surfacePhysics=buildGreyboxPhysicsWorld(world);
    const auto* floor=surfacePhysics.findStaticCollider("floor");
    require(floor && same(floor->halfExtents,{4,0.1F,4}) && surfacePhysics.staticColliders().size()==1,
        "textured floor keeps its collider and the nonblocking panel stays traversable");
    surfaces.objects[0].textureAssetId = "map_cover_crate_01";
    require(nemisis::world::buildAuthoredWorld(surfaces,catalog,world,projectRoot).has_value() &&
        world.authoredMeshes.assets.size()==3, "invalid texture type preserves the current playable world");
    renderer.releaseMeshResource(handle);
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state;
    state.mode=nemisis::movement::MovementMode::Airborne; state.position={0,-1,0};
    const auto legacy=movement.simulate(state,{},1.0F/60);
    const auto authored=movement.simulate(state,{},1.0F/60,{0,0,1},false);
    require(near(legacy.position.y,0) && authored.position.y < -1,"authored movement does not clamp to hidden ground");
    std::cout<<"Authored world: "<<checks<<" checks passed\n";
}
