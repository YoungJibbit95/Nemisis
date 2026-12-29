#include "nemisis/dev/GreyboxWorld.hpp"

#include "novacore/world/WorldJson.hpp"
#include "nemisis/world/StudioMeshCollision.hpp"
#include "novacore/assets/AssetManifest.hpp"
#include "novacore/assets/GltfDocument.hpp"
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace nemisis::dev {

namespace {

using novacore::math::Vec3;

void addPrimitive(
    GreyboxWorld& world,
    std::string id,
    GreyboxPrimitiveKind kind,
    Vec3 center,
    Vec3 halfExtents,
    std::array<float, 4> color,
    bool blocksMovement,
    GreyboxRampDirection rampDirection = GreyboxRampDirection::None,
    float stepOverrideHeight = 0.0F) {
    world.primitives.push_back(GreyboxPrimitive{
        std::move(id),
        kind,
        center,
        halfExtents,
        color,
        blocksMovement,
        rampDirection,
        stepOverrideHeight,
    });
}

} // namespace

const PrototypeMap& nysaPrototype() {
    return *std::ranges::find(kPrototypeMaps, std::string_view{"nysa"}, &PrototypeMap::slug);
}

GreyboxWorld loadPrototypeWorld(const PrototypeMap& map, const std::filesystem::path& layout) {
    const auto path = layout.empty() ? std::filesystem::path("assets/maps/prototypes") / (std::string(map.slug) + ".map") : layout;
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Missing prototype layout: " + path.string());
    auto world=readPrototypeWorld(map,file,path.string(),!layout.empty());
    const auto& objects=world.studioObjects.objects;
    if (std::ranges::none_of(objects,[](const auto& obj){return std::holds_alternative<novacore::world::WorldMeshInstance>(obj.data);})) return world;
    novacore::assets::AssetManifest catalog;
    const auto loaded=novacore::assets::loadAssetManifestFromJson("configs/assets/nemisis_assets.json",catalog);
    if (!loaded.ok()) throw std::runtime_error(loaded.errors.front());
    std::unordered_map<std::string,novacore::assets::StaticMeshBounds> bounds;
    for (const auto& obj:objects) {
        const auto* mesh=std::get_if<novacore::world::WorldMeshInstance>(&obj.data);
        if (!mesh) continue;
        const auto* record=catalog.find(mesh->assetId);
        if (!record) throw std::runtime_error(obj.id+": unknown Studio mesh: "+mesh->assetId);
        if (!mesh->blocksMovement.value_or(novacore::assets::hasWorldCollisionBox(*record))) continue;
        auto [it,inserted]=bounds.try_emplace(mesh->assetId);
        if (inserted) {
            novacore::assets::GltfMeshData data;
            if (auto error=novacore::assets::loadStaticWorldMesh(*record,".",data,it->second))
                throw std::runtime_error(obj.id+" / "+mesh->assetId+" ("+record->cookedPath.generic_string()+"): "+*error);
        }
        if (auto error=nemisis::world::appendStudioCollider(obj,*record,it->second,world.studioColliders))
            throw std::runtime_error(*error);
    }
    return world;
}

GreyboxWorld readPrototypeWorld(const PrototypeMap& map, std::istream& file, const std::string& path, bool requireIdentity) {
    GreyboxWorld world{};
    world.id = map.slug;
    world.prototype = &map;
    bool identity = false;
    bool hasSpawn = false, hasBounds = false;
    std::unordered_set<std::string> ids;
    std::string line;
    std::size_t number = 0;
    while (std::getline(file, line)) {
        ++number;
        if (line == "# nemisis-prototype nysa" || line == "# nemisis-prototype nysa\r") identity = map.slug == "nysa";
        if (const auto comment = line.find('#'); comment != std::string::npos) line.resize(comment);
        std::istringstream row(line);
        std::string key;
        if (!(row >> key)) continue;
        const auto invalid = [&] { throw std::runtime_error(path + ":" + std::to_string(number) + ": invalid " + key); };
        const auto vec = [&](Vec3& v) {
            if (!(row >> v.x >> v.y >> v.z) || !std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) invalid();
        };
        const auto rgb = [&](std::array<float, 4>& c) {
            Vec3 v{};
            vec(v);
            if (std::min({v.x,v.y,v.z}) < 0 || std::max({v.x,v.y,v.z}) > 1) invalid();
            c = {v.x,v.y,v.z,1};
        };
        if (key == "studio-world") {
            if (row >> key || map.slug != "nysa") invalid();
            std::string json;
            while (std::getline(file, line)) {
                if (line.size() + 1 > novacore::world::kWorldJsonByteLimit - json.size()) invalid();
                json += line + '\n';
            }
            if (auto error = novacore::world::deserializeWorldJson(json, world.studioObjects))
                throw std::runtime_error(path + ": " + *error);
            for (const auto& obj : world.studioObjects.objects) {
                if (ids.contains(obj.id) || obj.id.starts_with("nysa.") || obj.id.starts_with("collision.")) invalid();
                if (const auto* box = std::get_if<novacore::world::WorldBox>(&obj.data)) {
                    world.primitives.push_back({obj.id, GreyboxPrimitiveKind::Cover, obj.position, box->halfExtents,
                        {0.56F,0.62F,0.68F,1}, box->blocksMovement});
                    world.primitives.back().rendersAsMesh = !obj.textureAssetId.empty();
                    world.primitives.back().studioAddition = true;
                } else if (!std::holds_alternative<novacore::world::WorldMeshInstance>(obj.data)) invalid();
            }
            break;
        } else if (key == "spawn") {
            if (hasSpawn) invalid();
            vec(world.playerSpawn);
            hasSpawn = true;
        } else if (key == "bounds") {
            if (hasBounds) invalid();
            vec(world.boundsHalfExtents);
            if (std::min({world.boundsHalfExtents.x,world.boundsHalfExtents.y,world.boundsHalfExtents.z}) <= 0) invalid();
            hasBounds = true;
        } else if (key == "sky") {
            rgb(world.zenith);
            rgb(world.horizon);
        } else if (key == "model") {
            std::string kind;
            PrototypeModel model;
            if (!(row >> kind)) invalid();
            if (kind == "field") {
                model.nearAsset = map.fieldNear;
                model.farAsset = map.fieldFar;
            } else if (kind == "salvage") {
                model.nearAsset = map.salvageNear;
                model.farAsset = map.salvageFar;
            } else if (map.slug == "nysa" && kind == kNysaSampleVaultAsset) {
                model.nearAsset = model.farAsset = kNysaSampleVaultAsset;
                model.geometryLodHeightMeters = 2.5F;
            } else if (map.slug == "nysa" && kind == kNysaLabPortalAsset) {
                model.nearAsset = model.farAsset = kNysaLabPortalAsset;
                model.geometryLodHeightMeters = 3.88F;
            } else if (map.slug == "nysa" && kind == kNysaSpectrometerAsset) {
                model.nearAsset = model.farAsset = kNysaSpectrometerAsset;
                model.geometryLodHeightMeters = 2.24F;
            } else {
                invalid();
            }
            vec(model.position);
            if (!(row >> std::ws).eof() && (!(row >> model.yawDegrees) || !std::isfinite(model.yawDegrees))) {
                invalid();
            }
            if (map.slug == "nysa" && kind == kNysaSampleVaultAsset) identity = true;
            world.models.push_back(model);
        } else if (key == "light") {
            PrototypeLight light;
            vec(light.position);
            if (!(row >> light.radius) || !std::isfinite(light.radius) || light.radius <= 0) invalid();
            std::array<float,4> linear{};
            rgb(linear);
            light.color = {linear[0], linear[1], linear[2]};
            if (!(row >> light.intensity) || !std::isfinite(light.intensity) || light.intensity < 0) invalid();
            world.lights.push_back(light);
        } else if (key == "prop") {
            Vec3 base{};
            vec(base);
            world.propPositions.push_back(base);
        } else if (key == "box") {
            GreyboxPrimitive primitive;
            std::string kind;
            int solid;
            if (!(row >> primitive.id >> kind) || !ids.insert(primitive.id).second) invalid();
            if (kind == "floor") primitive.kind = GreyboxPrimitiveKind::Floor;
            else if (kind == "cover") primitive.kind = GreyboxPrimitiveKind::Cover;
            else if (kind == "wallrun") primitive.kind = GreyboxPrimitiveKind::WallRunPanel;
            else if (kind == "wall") primitive.kind = GreyboxPrimitiveKind::Wall;
            else if (kind == "ledge") primitive.kind = GreyboxPrimitiveKind::Ledge;
            else if (kind == "detail") primitive.kind = GreyboxPrimitiveKind::RangeMarker;
            else invalid();
            vec(primitive.center);
            vec(primitive.halfExtents);
            if (std::min({primitive.halfExtents.x,primitive.halfExtents.y,primitive.halfExtents.z}) <= 0) invalid();
            rgb(primitive.color);
            if (!(row >> solid) || (solid != 0 && solid != 1)) invalid();
            primitive.blocksMovement = solid == 1;
            world.primitives.push_back(std::move(primitive));
        } else invalid();
        if (row >> key) invalid();
    }
    if (file.bad()) throw std::runtime_error("Error reading prototype layout: " + path);
    if (requireIdentity && !identity) throw std::runtime_error("Expected a Nysa-3 prototype layout: " + path);
    if (!hasSpawn || !hasBounds || world.primitives.empty()) throw std::runtime_error("Incomplete prototype layout: " + path);
    return world;
}

GreyboxWorld createDevRangeGreyboxWorld() {
    GreyboxWorld world{};
    world.id = "dev_range_greybox_01";
    world.boundsHalfExtents = Vec3{24.0F, 5.0F, 20.0F};
    world.playerSpawn = Vec3{0.0F, 0.0F, -12.0F};

    addPrimitive(world, "floor_main", GreyboxPrimitiveKind::Floor, Vec3{0.0F, -0.05F, 0.0F}, Vec3{24.0F, 0.05F, 20.0F}, {0.13F, 0.18F, 0.22F, 1.0F}, true);
    addPrimitive(world, "wall_back", GreyboxPrimitiveKind::Wall, Vec3{0.0F, 1.5F, 20.0F}, Vec3{24.0F, 1.5F, 0.25F}, {0.25F, 0.32F, 0.36F, 1.0F}, true);
    addPrimitive(world, "wall_left", GreyboxPrimitiveKind::Wall, Vec3{-24.0F, 1.5F, 0.0F}, Vec3{0.25F, 1.5F, 20.0F}, {0.19F, 0.27F, 0.32F, 1.0F}, true);
    addPrimitive(world, "wall_right", GreyboxPrimitiveKind::Wall, Vec3{24.0F, 1.5F, 0.0F}, Vec3{0.25F, 1.5F, 20.0F}, {0.19F, 0.27F, 0.32F, 1.0F}, true);

    addPrimitive(world, "cover_left_mid", GreyboxPrimitiveKind::Cover, Vec3{-8.0F, 0.8F, 4.0F}, Vec3{2.0F, 0.8F, 1.0F}, {0.43F, 0.47F, 0.45F, 1.0F}, true);
    addPrimitive(world, "cover_right_mid", GreyboxPrimitiveKind::Cover, Vec3{8.0F, 0.8F, 4.0F}, Vec3{2.0F, 0.8F, 1.0F}, {0.43F, 0.47F, 0.45F, 1.0F}, true);
    addPrimitive(world, "cover_center_low", GreyboxPrimitiveKind::Cover, Vec3{0.0F, 0.45F, 7.5F}, Vec3{2.8F, 0.45F, 0.8F}, {0.47F, 0.49F, 0.44F, 1.0F}, true);
    addPrimitive(world, "step_training_low", GreyboxPrimitiveKind::Cover, Vec3{-3.5F, 0.18F, -7.0F}, Vec3{1.4F, 0.18F, 1.0F}, {0.31F, 0.46F, 0.43F, 1.0F}, true, GreyboxRampDirection::None, 0.36F);
    addPrimitive(world, "ledge_training_mid", GreyboxPrimitiveKind::Ledge, Vec3{3.8F, 0.65F, -6.5F}, Vec3{1.5F, 0.65F, 1.0F}, {0.36F, 0.38F, 0.46F, 1.0F}, true);

    addPrimitive(world, "ramp_left_slide", GreyboxPrimitiveKind::Ramp, Vec3{-13.5F, 0.45F, -1.0F}, Vec3{3.0F, 0.45F, 4.0F}, {0.20F, 0.46F, 0.43F, 1.0F}, true, GreyboxRampDirection::PositiveZ);
    addPrimitive(world, "ramp_right_slide", GreyboxPrimitiveKind::Ramp, Vec3{13.5F, 0.45F, -1.0F}, Vec3{3.0F, 0.45F, 4.0F}, {0.20F, 0.46F, 0.43F, 1.0F}, true, GreyboxRampDirection::PositiveZ);
    addPrimitive(world, "asset_a2_slide_ramp_collision", GreyboxPrimitiveKind::Ramp, Vec3{-5.65F, 0.36F, -5.80F}, Vec3{1.75F, 0.36F, 1.75F}, {0.24F, 0.58F, 0.48F, 0.68F}, true, GreyboxRampDirection::PositiveZ);
    addPrimitive(world, "wallrun_left_panel_a", GreyboxPrimitiveKind::WallRunPanel, Vec3{-18.5F, 1.45F, -5.5F}, Vec3{0.18F, 1.45F, 3.4F}, {0.08F, 0.56F, 0.68F, 1.0F}, true);
    addPrimitive(world, "wallrun_right_panel_a", GreyboxPrimitiveKind::WallRunPanel, Vec3{18.5F, 1.45F, -5.5F}, Vec3{0.18F, 1.45F, 3.4F}, {0.08F, 0.56F, 0.68F, 1.0F}, true);
    addPrimitive(world, "wallrun_left_panel_b", GreyboxPrimitiveKind::WallRunPanel, Vec3{-18.5F, 1.45F, 2.5F}, Vec3{0.18F, 1.45F, 3.4F}, {0.12F, 0.62F, 0.76F, 1.0F}, true);
    addPrimitive(world, "wallrun_right_panel_b", GreyboxPrimitiveKind::WallRunPanel, Vec3{18.5F, 1.45F, 2.5F}, Vec3{0.18F, 1.45F, 3.4F}, {0.12F, 0.62F, 0.76F, 1.0F}, true);
    addPrimitive(world, "asset_a2_wallrun_panel_collision", GreyboxPrimitiveKind::WallRunPanel, Vec3{5.35F, 1.45F, -5.20F}, Vec3{0.18F, 1.45F, 2.20F}, {0.10F, 0.68F, 0.78F, 0.74F}, true);

    addPrimitive(world, "asset_stage_backboard_collision", GreyboxPrimitiveKind::Wall, Vec3{0.0F, 0.42F, -5.45F}, Vec3{4.95F, 0.38F, 0.08F}, {0.05F, 0.28F, 0.34F, 0.78F}, true);
    addPrimitive(world, "asset_stage_operator_plinth_collision", GreyboxPrimitiveKind::Cover, Vec3{-2.75F, 0.08F, -5.15F}, Vec3{0.62F, 0.08F, 0.44F}, {0.18F, 0.32F, 0.34F, 0.58F}, true, GreyboxRampDirection::None, 0.16F);
    addPrimitive(world, "asset_stage_carbine_plinth_collision", GreyboxPrimitiveKind::Cover, Vec3{-1.25F, 0.88F, -6.65F}, Vec3{0.70F, 0.08F, 0.38F}, {0.18F, 0.32F, 0.34F, 0.58F}, true, GreyboxRampDirection::None, 0.16F);
    addPrimitive(world, "asset_stage_rifle_plinth_collision", GreyboxPrimitiveKind::Cover, Vec3{0.95F, 0.90F, -6.65F}, Vec3{0.74F, 0.08F, 0.38F}, {0.18F, 0.32F, 0.34F, 0.58F}, true, GreyboxRampDirection::None, 0.16F);
    addPrimitive(world, "asset_stage_sidearm_plinth_collision", GreyboxPrimitiveKind::Cover, Vec3{2.55F, 0.80F, -6.72F}, Vec3{0.42F, 0.07F, 0.30F}, {0.18F, 0.32F, 0.34F, 0.58F}, true, GreyboxRampDirection::None, 0.14F);
    addPrimitive(world, "asset_a2_cover_crate_collision", GreyboxPrimitiveKind::Cover, Vec3{3.60F, 0.45F, -3.95F}, Vec3{0.65F, 0.45F, 0.65F}, {0.38F, 0.45F, 0.40F, 0.72F}, true);
    addPrimitive(world, "asset_a2_range_hero_collision", GreyboxPrimitiveKind::Cover, Vec3{0.0F, 0.60F, -3.65F}, Vec3{0.92F, 0.60F, 0.62F}, {0.58F, 0.36F, 0.16F, 0.62F}, true);

    addPrimitive(world, "spawn_player", GreyboxPrimitiveKind::Spawn, world.playerSpawn, Vec3{1.2F, 0.05F, 1.2F}, {0.10F, 0.55F, 0.70F, 1.0F}, false);
    addPrimitive(world, "spawn_enemy_proxy", GreyboxPrimitiveKind::Spawn, Vec3{0.0F, 0.0F, 15.0F}, Vec3{1.2F, 0.05F, 1.2F}, {0.70F, 0.20F, 0.14F, 1.0F}, false);

    addPrimitive(world, "marker_10m", GreyboxPrimitiveKind::RangeMarker, Vec3{0.0F, 0.0F, -2.0F}, Vec3{18.0F, 0.02F, 0.08F}, {0.68F, 0.57F, 0.34F, 1.0F}, false);
    addPrimitive(world, "marker_20m", GreyboxPrimitiveKind::RangeMarker, Vec3{0.0F, 0.0F, 8.0F}, Vec3{18.0F, 0.02F, 0.08F}, {0.68F, 0.57F, 0.34F, 1.0F}, false);
    addPrimitive(world, "marker_30m", GreyboxPrimitiveKind::RangeMarker, Vec3{0.0F, 0.0F, 18.0F}, Vec3{18.0F, 0.02F, 0.08F}, {0.68F, 0.57F, 0.34F, 1.0F}, false);

    addPrimitive(world, "target_debug_dummy", GreyboxPrimitiveKind::Target, Vec3{0.0F, 1.65F, 18.0F}, Vec3{0.85F, 1.65F, 0.85F}, {0.82F, 0.18F, 0.14F, 1.0F}, false);
    return world;
}

const GreyboxPrimitive* findPrimitive(const GreyboxWorld& world, const std::string& id) {
    const auto it = std::find_if(
        world.primitives.begin(),
        world.primitives.end(),
        [&id](const GreyboxPrimitive& primitive) {
            return primitive.id == id;
        });
    return it == world.primitives.end() ? nullptr : &(*it);
}

std::size_t countPrimitivesByKind(const GreyboxWorld& world, GreyboxPrimitiveKind kind) {
    return static_cast<std::size_t>(std::count_if(
        world.primitives.begin(),
        world.primitives.end(),
        [kind](const GreyboxPrimitive& primitive) {
            return primitive.kind == kind;
        }));
}

} // namespace nemisis::dev
