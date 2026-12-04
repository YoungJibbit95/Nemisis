#include "novacore/editor/ProjectMapFormat.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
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
    const auto original = read("assets/maps/prototypes/nysa.map");
    WorldDocument doc;
    success(editor::decodeProjectMap(original, doc));
    require(doc.objects.size() == 414, "Expected 363 proxies, 17 props/models, 24 lights, spawn, 5 layers and 4 network slots");
    std::string saved;
    success(editor::encodeProjectMap(original,doc,saved));
    require(saved == original, "No-edit round trip changed source bytes");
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
    const auto live = nemisis::dev::readPrototypeWorld(nemisis::dev::nysaPrototype(),input,"saved-copy.map",true);
    require(live.prototype && live.primitives.size()==364 && live.models.size()==12 && live.propPositions.size()==5 && live.lights.size()==24
        && live.models[4].yawDegrees==25 && live.primitives.back().studioAddition && live.studioObjects.objects.size()==2,
        "Runtime lost authored or native entities");
    std::string stable;
    success(editor::encodeProjectMap(saved,reopened,stable));
    require(stable == saved, "Secondary round trip changed saved content");
    auto promoted = reopened;
    auto& vault = object(promoted,"nysa.model.1");
    vault.textureAssetId = "tex_frontier_ironstone_basecolor";
    vault.textureTiling = 3;
    std::get<WorldMeshInstance>(vault.data).scale = {2,1,1};
    std::string promotedBytes;
    success(editor::encodeProjectMap(saved,promoted,promotedBytes));
    std::istringstream promotedInput(promotedBytes);
    const auto promotedWorld = nemisis::dev::readPrototypeWorld(nemisis::dev::nysaPrototype(), promotedInput, "copy.map",true);
    require(promotedWorld.models.size()==11 && promotedWorld.studioObjects.objects.size()==3 &&
            promotedWorld.studioObjects.objects.front().textureTiling==3 && promotedWorld.studioObjects.objects.front().textureAssetId==vault.textureAssetId,
            "Promoted textured model must be present exactly once");
    object(reopened,"nysa.layer.core").position.x = 1;
    require(editor::encodeProjectMap(saved,reopened,stable).has_value() && stable==saved,"Cooked layer transform silently lost");
    require(editor::decodeProjectMap(read("assets/maps/prototypes/helion.map"),reopened).has_value(),"Accepted unsupported project map");
    std::cout << "Nysa editor roundtrip passed: 414 projected objects, 4 network slots, cooked layers, original source, edited copy and player reader\n";
    return 0;
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
