#include "novacore/editor/ProjectMapFormat.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace novacore;
using namespace novacore::world;
namespace {
void require(bool ok, const std::string& message) { if (!ok) throw std::runtime_error(message); }
std::string read(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    require(in.is_open(),"Missing fixture: " + path.string());
    return {std::istreambuf_iterator<char>(in), {}};
}
void success(const std::optional<std::string>& error) { if (error) throw std::runtime_error(*error); }
WorldObject& object(WorldDocument& doc, std::string_view id) {
    for (auto& obj : doc.objects) if (obj.id == id) return obj;
    throw std::runtime_error("Missing projected object " + std::string(id));
}
}

int main() try {
    constexpr auto mapPath = "assets/maps/prototypes/nysa.map";
    const auto original = read(mapPath);
    const auto& prototype = nemisis::dev::nysaPrototype();
    const auto baseline = nemisis::dev::loadPrototypeWorld(prototype, mapPath);
    WorldDocument doc;
    success(editor::decodeProjectMap(original, doc));
    const auto& placements = baseline.studioObjects.objects;
    require(doc.objects.size() == 414 + placements.size(),
            "Expected native Nysa records and every Studio placement");
    const auto placementCount = std::ranges::count_if(placements, [](const auto& placement) {
        return placement.id.starts_with("tradepost-") && std::holds_alternative<WorldMeshInstance>(placement.data);
    });
    require(placementCount > 0 && std::ranges::none_of(baseline.primitives, [](const auto& primitive) {
        return primitive.id.starts_with("tradepost-");
    }), "Tradepost scenery must be present in the default map and leave collision to the native proxies");
    constexpr std::string_view arrivalId = "tradepost-arrival-wall-panel";
    auto& arrivalPanel = object(doc, arrivalId);
    require(std::get<WorldMeshInstance>(arrivalPanel.data).assetId == "env_acg_steel_tread_tile_2m",
            "The arrival panel must resolve to the shared Studio asset");
    std::string saved;
    success(editor::encodeProjectMap(original,doc,saved));
    require(saved == original, "No-edit round trip changed source bytes");
    arrivalPanel.position.x -= .25F;
    const float editedX = arrivalPanel.position.x;
    object(doc,"nysa.model.4").position.x += 1;
    std::get<WorldMeshInstance>(object(doc,"nysa.model.5").data).rotationDegrees.y = 25;
    object(doc,"nysa.light.3").position.y += 1;
    object(doc,"collision.ground").position.y -= .1F;
    doc.objects.push_back({"new-wall","Studio wall",{10,1,7},WorldBox{{2,1,.5F},true},"",1});
    doc.objects.push_back({"new-vault","Studio vault",{4,0,9},WorldMeshInstance{"env_nysa_sample_vault_01",{0,25,0},{1,2,1}}});
    success(editor::encodeProjectMap(original,doc,saved));
    WorldDocument reopened;
    success(editor::decodeProjectMap(saved,reopened));
    require(object(reopened,"new-wall").position.x == 10 && object(reopened,"nysa.light.3").position.y == object(doc,"nysa.light.3").position.y,
            "Object placement lost on reopen");
    std::istringstream input(saved);
    const auto live = nemisis::dev::readPrototypeWorld(prototype,input,"saved-copy.map",true);
    require(live.prototype && live.primitives.size()==baseline.primitives.size()+1 && live.models.size()==12
        && live.propPositions.size()==5 && live.lights.size()==24 && live.models[4].yawDegrees==25
        && live.primitives.back().studioAddition && live.studioObjects.objects.size()==placements.size()+2,
        "Runtime lost authored or native entities");
    const auto* livePanel = findWorldObject(live.studioObjects, arrivalId);
    require(livePanel && livePanel->position.x == editedX,
            "The game did not read the edited arrival panel from the saved copy");
    std::string stable;
    success(editor::encodeProjectMap(saved,reopened,stable));
    require(stable == saved, "Secondary round trip changed saved content");
    const auto nativeOnly = original.substr(0, original.find("studio-world"));
    WorldDocument panelDoc;
    success(editor::decodeProjectMap(nativeOnly, panelDoc));
    panelDoc.schemaVersion=kWorldMeshCollisionSchemaVersion;
    const WorldObject panel{"panel-test","Wall panel",{-30,0,14.75F},WorldMeshInstance{"map_a2_wallrun_panel_01",{0,-90,0},{1,2,1}}};
    panelDoc.objects.push_back(panel);
    auto duplicate=panel; duplicate.id="panel-copy"; duplicate.position.z-=4; panelDoc.objects.push_back(duplicate);
    auto off=panel; off.id="panel-off"; std::get<WorldMeshInstance>(off.data).blocksMovement=false; panelDoc.objects.push_back(off);
    panelDoc.objects.push_back({"sky-test","Sky",{},WorldMeshInstance{"map_nysa_sky",{},{200,200,200}}});
    std::string panelMap; success(editor::encodeProjectMap(nativeOnly,panelDoc,panelMap));
    const auto path=std::filesystem::temp_directory_path()/("nysa-collision-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".map");
    struct Cleanup { std::filesystem::path path; ~Cleanup(){std::error_code ec;std::filesystem::remove(path,ec);} } cleanup{path};
    std::ofstream(path,std::ios::binary)<<panelMap;
    const auto loaded=nemisis::dev::loadPrototypeWorld(nemisis::dev::nysaPrototype(),path);
    require(loaded.studioColliders.size()==2,"Exactly the two enabled panels get colliders");
    physics::PhysicsWorld physics;
    physics.setImplicitBoundaryCollision(false);
    for(const auto& solid:loaded.studioColliders) physics.addStaticCollider(solid);
    for(const auto& solid:loaded.studioColliders) {
        physics::CharacterSweepQuery query;
        query.startPosition={solid.center.x-2,1,solid.center.z}; query.desiredDisplacement={4,0,0};
        query.enableGroundSnap=false; query.enableStepUp=false;
        const auto hit=physics.sweepCharacter(query);
        require(hit.hit&&hit.firstHitFraction<0.6F&&std::ranges::any_of(hit.sweepContacts,[&](const auto& c){return c.colliderId==solid.id;})&&solid.halfExtents.y>2&&solid.halfExtents.z>1.8F,
            "KCC sweep must hit the independently placed scaled/rotated panel");
    }
    auto promoted = reopened;
    auto& vault = object(promoted,"nysa.model.1");
    vault.textureAssetId = "tex_frontier_ironstone_basecolor";
    vault.textureTiling = 3;
    std::get<WorldMeshInstance>(vault.data).scale = {2,1,1};
    std::string promotedBytes;
    success(editor::encodeProjectMap(saved,promoted,promotedBytes));
    std::istringstream promotedInput(promotedBytes);
    const auto promotedWorld = nemisis::dev::readPrototypeWorld(prototype, promotedInput, "copy.map",true);
    require(promotedWorld.models.size()==11 && promotedWorld.studioObjects.objects.size()==placements.size()+3 &&
            promotedWorld.studioObjects.objects.front().textureTiling==3 && promotedWorld.studioObjects.objects.front().textureAssetId==vault.textureAssetId,
            "Promoted textured model must be present exactly once");
    object(reopened,"nysa.layer.core").position.x = 1;
    require(editor::encodeProjectMap(saved,reopened,stable).has_value() && stable==saved,"Cooked layer transform silently lost");
    require(editor::decodeProjectMap(read("assets/maps/prototypes/helion.map"),reopened).has_value(),"Accepted unsupported project map");
    std::cout << "Nysa editor roundtrip passed: 414 native objects including 4 network slots, " << placements.size()
              << " Studio placements, original source, edited copy and player reader\n";
    return 0;
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
