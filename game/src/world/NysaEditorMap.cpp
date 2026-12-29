#include "novacore/editor/ProjectMapFormat.hpp"
#include "novacore/world/WorldJson.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
#include "nemisis/net/LoreMatchLayout.hpp"
#include <algorithm>
#include <charconv>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace novacore::editor {
namespace {
using namespace world;
using math::Vec3;
using nemisis::dev::nysaPrototype;

struct Line {
    std::string_view bytes;
    std::string kind;
    std::string object;
};

struct Projection {
    WorldDocument document{kWorldSurfaceSchemaVersion, "nysa", {}};
    std::vector<Line> lines;
};

bool same(Vec3 a, Vec3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

Projection project(std::string_view original) {
    std::istringstream input{std::string(original)};
    const auto& map = nysaPrototype();
    const auto layout = nemisis::dev::readPrototypeWorld(map, input, "Nysa-3", true);
    Projection p;
    auto& objects = p.document.objects;
    objects.push_back({"nysa.layer.core", "Cooked architecture", {}, WorldMeshInstance{std::string(map.core)}});
    objects.push_back({"nysa.layer.detail", "Cooked detail", {}, WorldMeshInstance{std::string(map.detail)}});
    objects.push_back({"nysa.sky", "Day sky panorama", {}, WorldAssetReference{std::string(map.sky)}});
    objects.push_back({"nysa.night-sky", "Night sky panorama", {}, WorldAssetReference{std::string(map.nightSky)}});
    objects.push_back({"nysa.night-fixtures", "Night light fixtures", {}, WorldAssetReference{std::string(map.nightFixtures)}});
    const auto match = nemisis::net::loadLoreMatchLayout(map);
    for (std::size_t slot = 0; slot < match.spawns.size(); ++slot) {
        objects.push_back({"nysa.match." + std::to_string(slot), "Match team " + std::to_string(slot % 2 + 1)
            + " / slot " + std::to_string(slot / 2 + 1), match.spawns[slot].position, WorldMarker{"match-spawn"}});
    }
    std::size_t box = 0, prop = 0, model = 0, light = 0;
    for (std::size_t offset = 0; offset < original.size();) {
        const auto newline = original.find('\n', offset);
        const auto end = newline == original.npos ? original.size() : newline + 1;
        const auto bytes = original.substr(offset, end - offset);
        std::istringstream row{std::string(bytes.substr(0, bytes.find('#')))};
        std::string key;
        row >> key;
        if (key == "studio-world") break;
        p.lines.push_back({bytes, key, {}});
        const auto add = [&](WorldObject object) {
            p.lines.back().object = object.id;
            objects.push_back(std::move(object));
        };
        if (key == "box") {
            const auto& prim = layout.primitives.at(box++);
            add({"collision." + prim.id, "Collision | " + prim.id, prim.center, WorldBox{prim.halfExtents, prim.blocksMovement}});
        } else if (key == "spawn") {
            add({"nysa.spawn", "Player start", layout.playerSpawn, WorldMarker{"spawn"}});
        } else if (key == "light") {
            const auto& lamp = layout.lights.at(light++);
            add({"nysa.light." + std::to_string(light), "Point light " + std::to_string(light), lamp.position, WorldMarker{"light"}});
        } else if (key == "model") {
            const auto& m = layout.models.at(model++);
            add({"nysa.model." + std::to_string(model), std::string(m.nearAsset), m.position,
                 WorldMeshInstance{std::string(m.nearAsset), {0,m.yawDegrees,0}}});
        } else if (key == "prop") {
            const auto position = layout.propPositions.at(prop++);
            add({"nysa.prop." + std::to_string(prop), "Field instrument " + std::to_string(prop),
                 position, WorldMeshInstance{std::string(map.propNear)}});
        }
        offset = end;
    }
    p.document.schemaVersion=std::max(p.document.schemaVersion,layout.studioObjects.schemaVersion);
    objects.insert(objects.end(), layout.studioObjects.objects.begin(), layout.studioObjects.objects.end());
    if (auto error = validateWorldDocument(p.document)) throw std::runtime_error(*error);
    return p;
}

using Replacements = std::unordered_map<unsigned, std::string>;
std::string number(float n) {
    char text[64];
    const auto result = std::to_chars(text, text + sizeof(text), n);
    if (result.ec != std::errc{}) throw std::runtime_error("Cannot encode coordinate");
    return {text, result.ptr};
}

void vectorChanges(Replacements& changes, unsigned first, Vec3 old, Vec3 value) {
    if (old.x != value.x) changes[first] = number(value.x);
    if (old.y != value.y) changes[first + 1] = number(value.y);
    if (old.z != value.z) changes[first + 2] = number(value.z);
}

std::string updateLine(const Line& line, const WorldObject& old, const WorldObject& obj) {
    const auto fail = [&]() { throw std::runtime_error("Unsupported change to native Nysa record: " + obj.id); };
    if (obj.name != old.name || !obj.textureAssetId.empty() || obj.textureTiling != 1 || obj.data.index() != old.data.index()) fail();
    Replacements changes;
    const auto& kind = line.kind;
    vectorChanges(changes, kind == "box" ? 3 : kind == "model" ? 2 : 1, old.position, obj.position);
    if (const auto* box = std::get_if<WorldBox>(&obj.data)) {
        const auto& before = std::get<WorldBox>(old.data);
        vectorChanges(changes, 6, before.halfExtents, box->halfExtents);
        if (before.blocksMovement != box->blocksMovement) changes[12] = box->blocksMovement ? "1" : "0";
    } else if (const auto* mesh = std::get_if<WorldMeshInstance>(&obj.data)) {
        const auto& before = std::get<WorldMeshInstance>(old.data);
        if (mesh->assetId != before.assetId || !same(mesh->scale, before.scale) ||
            mesh->rotationDegrees.x != 0 || mesh->rotationDegrees.z != 0) fail();
        if (before.rotationDegrees.y != mesh->rotationDegrees.y) {
            if (kind != "model") fail();
            changes[5] = number(mesh->rotationDegrees.y);
        }
    } else if (std::get<WorldMarker>(old.data).type != std::get<WorldMarker>(obj.data).type) fail();
    if (changes.empty()) return std::string(line.bytes);
    std::string out;
    unsigned token = 0;
    std::size_t offset = 0, lastTokenEnd = 0;
    while (offset < line.bytes.size()) {
        const char c = line.bytes[offset];
        if (c == '#') break;
        if (std::isspace(static_cast<unsigned char>(c))) { ++offset; continue; }
        const auto start = offset++;
        while (offset < line.bytes.size() && line.bytes[offset] != '#' &&
               !std::isspace(static_cast<unsigned char>(line.bytes[offset]))) ++offset;
        out += line.bytes.substr(lastTokenEnd, start - lastTokenEnd);
        if (auto it = changes.find(token++); it != changes.end()) out += it->second;
        else out += line.bytes.substr(start, offset - start);
        lastTokenEnd = offset;
    }
    if (kind == "model" && token == 5 && changes.contains(5)) out += " " + changes.at(5);
    out += line.bytes.substr(lastTokenEnd);
    return out;
}

bool sameFixedObject(const WorldObject& original, const WorldObject& edited) {
    // Includes marker types and catalog IDs in addition to the complete transform.
    WorldDocument a{kWorldSurfaceSchemaVersion,"compare",{original}}, b{kWorldSurfaceSchemaVersion,"compare",{edited}};
    std::string left, right;
    return !serializeWorldJson(a,left) && !serializeWorldJson(b,right) && left == right;
}
}

bool isProjectCollisionProxy(const world::WorldObject& object) { return object.id.starts_with("collision."); }

std::optional<std::string> decodeProjectMap(std::string_view original,world::WorldDocument& out) {
    try { out = project(original).document; return {}; }
    catch (const std::exception& e) { return e.what(); }
}

std::optional<std::string> encodeProjectMap(std::string_view original,const world::WorldDocument& edited,std::string& out) {
    try {
        if (auto error = world::validateWorldDocument(edited)) return error;
        if (edited.id != "nysa") return "Nysa-3 document identity changed";
        const auto base = project(original);
        std::unordered_map<std::string,const WorldObject*> originals, edits;
        for (const auto& obj : base.document.objects) originals.emplace(obj.id, &obj);
        for (const auto& obj : edited.objects) edits.emplace(obj.id, &obj);
        std::unordered_set<std::string> native;
        WorldDocument overlay{edited.schemaVersion, "nysa_studio_objects", {}};
        std::string data;
        bool removedIdentity = false;
        for (const auto& line : base.lines) {
            if (line.object.empty()) { data += line.bytes; continue; }
            native.insert(line.object);
            const auto* old = originals.at(line.object);
            const auto it = edits.find(line.object);
            if (it != edits.end()) {
                const auto& obj = *it->second;
                if (line.kind == "model" || line.kind == "prop") {
                    const auto* mesh = std::get_if<WorldMeshInstance>(&obj.data);
                    if (!mesh) return "Expected a mesh: " + obj.id;
                    if (mesh->blocksMovement.has_value() || !obj.textureAssetId.empty() || !same(mesh->scale,{1,1,1}) ||
                        mesh->rotationDegrees.x != 0 || mesh->rotationDegrees.z != 0 ||
                        (line.kind == "prop" && mesh->rotationDegrees.y != 0) ||
                        mesh->assetId != std::get<WorldMeshInstance>(old->data).assetId) {
                        auto placed = obj;
                        placed.id = "studio." + obj.id;
                        // Each promotion receives an ID distinct from earlier promotions and manual placements.
                        while (edits.contains(placed.id)) placed.id += "_";
                        overlay.objects.push_back(std::move(placed));
                        removedIdentity |= line.bytes.find(nemisis::dev::kNysaSampleVaultAsset) != std::string_view::npos;
                        continue;
                    }
                }
                data += updateLine(line,*old,obj);
            } else {
                if (line.kind == "spawn") return "The player start is required";
                removedIdentity |= line.bytes.find(nemisis::dev::kNysaSampleVaultAsset) != std::string_view::npos;
            }
        }
        for (const auto& obj : base.document.objects) {
            if (!obj.id.starts_with("nysa.") || native.contains(obj.id)) continue;
            const auto it = edits.find(obj.id);
            if (it == edits.end() || !sameFixedObject(obj, *it->second)) return "Read-only project reference: " + obj.name;
            native.insert(obj.id);
        }
        for (const auto& obj : edited.objects) {
            if (native.contains(obj.id)) continue;
            if (obj.id.starts_with("nysa.") || isProjectCollisionProxy(obj)) return "Reserved project object ID: " + obj.id;
            if (!std::holds_alternative<WorldBox>(obj.data) && !std::holds_alternative<WorldMeshInstance>(obj.data))
                return "Place a box or a catalog mesh in the Nysa-3 layout";
            overlay.objects.push_back(obj);
        }
        if (!overlay.objects.empty()) {
            std::string json;
            if (auto error = serializeWorldJson(overlay, json)) return error;
            if (!data.empty() && data.back() != '\n') data += '\n';
            data += "studio-world\n" + json;
        }
        if (removedIdentity && !data.starts_with("# nemisis-prototype nysa"))
            data.insert(0, "# nemisis-prototype nysa\n");
        // Validate the same bytes Play Map consumes before replacing any file.
        std::istringstream check(data);
        (void)nemisis::dev::readPrototypeWorld(nysaPrototype(), check, "Nysa-3", true);
        out = std::move(data);
        return {};
    } catch (const std::exception& e) { return e.what(); }
}
} // namespace novacore::editor
