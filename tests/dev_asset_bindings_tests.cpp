#include "nemisis/assets/DevAssetBindings.hpp"
#include "nemisis/net/MatchDeployment.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {

int failures = 0;

struct AssetSpec final {
    std::string id;
    std::string kind;
    std::string category;
    std::string source;
    std::string cooked;
    std::string collision = "none";
};

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

std::vector<AssetSpec> requiredSpecs() {
    return {
        {"map_facility_grove_01", "mesh", "environment", "tools/assets/cook_outer_facility_grove.py", "assets/generated/outer_facility/map_facility_grove_01.glb"},
        {"map_facility_trim_01", "mesh", "environment", "tools/assets/cook_outer_facility_trim.py", "assets/generated/outer_facility/map_facility_trim_01.glb"},
        {"prop_range_foliage_01", "mesh", "prop", "tools/assets/cook_dev_range_foliage.py", "assets/generated/dev_range/prop_range_foliage_01.glb"},
        {"prop_target_dummy_01", "mesh", "prop", "assets/source/blender/props/prop_target_dummy_01.blend", "assets/export/gltf/props/prop_target_dummy_01.glb", "col_prop_target_dummy_01"},
        {"wpn_ar_01", "mesh", "weapon", "assets/source/blender/weapons/wpn_ar_01.blend", "assets/export/gltf/weapons/wpn_ar_01.glb"},
        {"wpn_smg_01", "mesh", "weapon", "assets/source/blender/weapons/wpn_smg_01.blend", "assets/export/gltf/weapons/wpn_smg_01.glb"},
        {"wpn_sidearm_01", "mesh", "weapon", "assets/source/blender/weapons/wpn_sidearm_01.blend", "assets/export/gltf/weapons/wpn_sidearm_01.glb"},
        {"env_test_arena_kit_01", "scene", "environment", "assets/source/blender/environments/env_test_arena_kit_01.blend", "assets/export/gltf/environments/env_test_arena_kit_01.glb", "per_piece_col_prefix"},
        {"chr_player_capsule_proxy_01", "mesh", "character", "assets/source/blender/characters/chr_player_capsule_proxy_01.blend", "assets/export/gltf/characters/chr_player_capsule_proxy_01.glb", "col_chr_player_capsule_proxy_01"},
        {"chr_dev_arms_a", "mesh", "character", "assets/source/blender/characters/chr_dev_arms_a.blend", "assets/export/gltf/characters/chr_dev_arms_a.glb"},
        {"chr_dev_soldier_a", "mesh", "character", "assets/source/blender/characters/chr_dev_soldier_a.blend", "assets/export/gltf/characters/chr_dev_soldier_a.glb", "col_chr_dev_soldier_a_capsule"},
        {"wpn_proto_smg_01", "mesh", "weapon", "tools/blender/make_prototype_pack.py", "assets/generated/prototype_pack/wpn_proto_smg_01.glb"},
        {"chr_proto_humanoid_01", "mesh", "character", "tools/blender/make_prototype_pack.py", "assets/generated/prototype_pack/chr_proto_humanoid_01.glb", "col_chr_proto_humanoid_01_capsule"},
        {"map_wall_panel_01", "mesh", "environment", "tools/blender/make_prototype_pack.py", "assets/generated/prototype_pack/map_wall_panel_01.glb", "box"},
        {"map_floor_tile_01", "mesh", "environment", "tools/blender/make_prototype_pack.py", "assets/generated/prototype_pack/map_floor_tile_01.glb", "walkable_box"},
        {"map_cover_crate_01", "mesh", "environment", "tools/blender/make_prototype_pack.py", "assets/generated/prototype_pack/map_cover_crate_01.glb", "box"},
        {"map_ramp_01", "mesh", "environment", "tools/blender/make_prototype_pack.py", "assets/generated/prototype_pack/map_ramp_01.glb", "ramp_wedge"},
        {"map_target_stand_01", "mesh", "prop", "tools/blender/make_prototype_pack.py", "assets/generated/prototype_pack/map_target_stand_01.glb", "box"},
        {"wpn_a1_compact_rifle_01", "mesh", "weapon", "assets/source/blender/weapons/wpn_a1_compact_rifle_01.blend", "assets/export/gltf/weapons/wpn_a1_compact_rifle_01.glb"},
        {"wpn_a1_modern_rifle_01", "mesh", "weapon", "assets/source/blender/weapons/wpn_a1_modern_rifle_01.blend", "assets/export/gltf/weapons/wpn_a1_modern_rifle_01.glb"},
        {"wpn_a1_compact_sidearm_01", "mesh", "weapon", "assets/source/blender/weapons/wpn_a1_compact_sidearm_01.blend", "assets/export/gltf/weapons/wpn_a1_compact_sidearm_01.glb"},
        {"chr_a1_stylized_operator_01", "mesh", "character", "assets/source/blender/characters/chr_a1_stylized_operator_01.blend", "assets/export/gltf/characters/chr_a1_stylized_operator_01.glb", "col_chr_a1_stylized_operator_01_capsule"},
        {"chr_a1_fp_arms_01", "mesh", "character", "assets/source/blender/characters/chr_a1_fp_arms_01.blend", "assets/export/gltf/characters/chr_a1_fp_arms_01.glb"},
        {"wpn_a2_blackout_carbine_01", "mesh", "weapon", "assets/source/blender/a2_visual_pack/wpn_a2_blackout_carbine_01.blend", "assets/generated/a2_visual_pack/wpn_a2_blackout_carbine_01.glb"},
        {"wpn_a2_modular_rifle_01", "mesh", "weapon", "assets/source/blender/a2_visual_pack/wpn_a2_modular_rifle_01.blend", "assets/generated/a2_visual_pack/wpn_a2_modular_rifle_01.glb"},
        {"wpn_a2_striker_sidearm_01", "mesh", "weapon", "assets/source/blender/a2_visual_pack/wpn_a2_striker_sidearm_01.blend", "assets/generated/a2_visual_pack/wpn_a2_striker_sidearm_01.glb"},
        {"chr_a2_pilot_operator_01", "mesh", "character", "assets/source/blender/a2_visual_pack/chr_a2_pilot_operator_01.blend", "assets/generated/a2_visual_pack/chr_a2_pilot_operator_01.glb", "col_chr_a2_pilot_operator_01_capsule"},
        {"map_a2_wallrun_panel_01", "mesh", "environment", "assets/source/blender/a2_visual_pack/map_a2_wallrun_panel_01.blend", "assets/generated/a2_visual_pack/map_a2_wallrun_panel_01.glb", "visual_only_use_simple_wall_collision"},
        {"map_a2_slide_ramp_01", "mesh", "environment", "assets/source/blender/a2_visual_pack/map_a2_slide_ramp_01.blend", "assets/generated/a2_visual_pack/map_a2_slide_ramp_01.glb", "visual_only_use_simple_ramp_collision"},
        {"map_a2_cover_crate_01", "mesh", "environment", "assets/source/blender/a2_visual_pack/map_a2_cover_crate_01.blend", "assets/generated/a2_visual_pack/map_a2_cover_crate_01.glb", "visual_only_use_box_collision"},
        {"prop_a2_range_hero_01", "mesh", "prop", "assets/source/blender/a2_visual_pack/prop_a2_range_hero_01.blend", "assets/generated/a2_visual_pack/prop_a2_range_hero_01.glb", "visual_only_use_simple_cylinder_or_box_collision"},
        {"chr_project_male1", "mesh", "character", "assets/project_assets/character_male1.glb", "assets/processed/normalized/project_assets/chr_project_male1.glb"},
        {"wpn_project_rifle_m4a1", "mesh", "weapon", "assets/project_assets/weapon_rifle_m4a1.glb", "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb"},
        {"wpn_project_rifle_afr120", "mesh", "weapon", "assets/project_assets/weapon_rifle_afr120.glb", "assets/processed/normalized/project_assets/wpn_project_rifle_afr120.glb"},
        {"wpn_project_rifle_ncar", "mesh", "weapon", "assets/project_assets/weapon_rifle_ncar.glb", "assets/processed/normalized/project_assets/wpn_project_rifle_ncar.glb"},
        {"wpn_project_smg_fr17", "mesh", "weapon", "assets/project_assets/weapon_smg_fr17.glb", "assets/processed/normalized/project_assets/wpn_project_smg_fr17.glb"},
        {"wpn_project_sidearm_glock19", "mesh", "weapon", "assets/project_assets/weapon_sidearm_glock19.glb", "assets/processed/normalized/project_assets/wpn_project_sidearm_glock19.glb"},
        {"wpn_project_sidearm_p320", "mesh", "weapon", "assets/project_assets/weapon_sidearm_p320.glb", "assets/processed/normalized/project_assets/wpn_project_sidearm_p320.glb"},
        {"env_project_skybox1", "mesh", "environment", "assets/project_assets/skybox1.glb", "assets/project_assets/skybox1.glb"},
    };
}

void writeManifest(const std::filesystem::path& path, std::span<const AssetSpec> specs) {
    std::ofstream file(path);
    file << R"({
        "manifest": { "name": "dev_asset_bindings_test", "root": "assets" },
        "assets": [
)";
    for (std::size_t index = 0; index < specs.size(); ++index) {
        const auto& spec = specs[index];
        file << R"({
                "id": ")" << spec.id << R"(",
                "kind": ")" << spec.kind << R"(",
                "source": ")" << spec.source << R"(",
                "cooked": ")" << spec.cooked << R"(",
                "streamable": true,
                "priority": 90,
                "estimated_bytes": 1024,
                "tags": ["dev_sandbox"]
            })";
        if (index + 1 < specs.size()) {
            file << ',';
        }
        file << '\n';
    }
    file << R"(]
    })";
}

void writeMetadata(const std::filesystem::path& root, const AssetSpec& spec) {
    auto metadataPath = root / spec.cooked;
    metadataPath.replace_extension(".metadata.json");
    std::filesystem::create_directories(metadataPath.parent_path());

    std::ofstream file(metadataPath);
    file << R"({
        "id": ")" << spec.id << R"(",
        "source": ")" << spec.source << R"(",
        "export": ")" << spec.cooked << R"(",
        "category": ")" << spec.category << R"(",
        "scale_meters": true,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "sockets": ["socket_root"],
        "collision": ")" << spec.collision << R"(",
        "lods": [")" << spec.id << R"(_lod0"],
        "license": "original_project_asset",
        "generated_by": "dev_asset_bindings_tests"
    })";
}

void appendU32(std::string& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<char>(value & 0xFFU));
    bytes.push_back(static_cast<char>((value >> 8U) & 0xFFU));
    bytes.push_back(static_cast<char>((value >> 16U) & 0xFFU));
    bytes.push_back(static_cast<char>((value >> 24U) & 0xFFU));
}

void appendU16(std::string& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<char>(value & 0xFFU));
    bytes.push_back(static_cast<char>((value >> 8U) & 0xFFU));
}

void appendF32(std::string& bytes, float value) {
    char raw[sizeof(float)]{};
    std::memcpy(raw, &value, sizeof(float));
    bytes.append(raw, sizeof(float));
}

void appendPaddedChunk(std::string& bytes, std::string chunk, std::uint32_t chunkType, char padding) {
    while ((chunk.size() % 4U) != 0U) {
        chunk.push_back(padding);
    }
    appendU32(bytes, static_cast<std::uint32_t>(chunk.size()));
    appendU32(bytes, chunkType);
    bytes += chunk;
}

void writeTinyGlb(const std::filesystem::path& path, std::string_view assetId) {
    constexpr std::uint32_t kGlbMagic = 0x46546C67U;
    constexpr std::uint32_t kGlbJsonChunk = 0x4E4F534AU;
    constexpr std::uint32_t kGlbBinaryChunk = 0x004E4942U;

    std::filesystem::create_directories(path.parent_path());
    const std::string json = std::string(R"({
        "asset": { "version": "2.0", "generator": "dev_asset_bindings_tests" },
        "scene": 0,
        "scenes": [{ "nodes": [0] }],
        "nodes": [{ "name": ")") + std::string(assetId) + R"(_node", "mesh": 0 }],
        "meshes": [{ "name": ")" + std::string(assetId) + R"(_mesh", "primitives": [{ "attributes": { "POSITION": 0 }, "indices": 1, "material": 0 }] }],
        "materials": [{ "name": ")" + std::string(assetId) + R"(_mat" }],
        "buffers": [{ "byteLength": 42 }],
        "bufferViews": [
            { "buffer": 0, "byteOffset": 0, "byteLength": 36 },
            { "buffer": 0, "byteOffset": 36, "byteLength": 6 }
        ],
        "accessors": [
            { "bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3" },
            { "bufferView": 1, "componentType": 5123, "count": 3, "type": "SCALAR" }
        ]
    })";
    std::string bin;
    appendF32(bin, 0.0F);
    appendF32(bin, 0.0F);
    appendF32(bin, 0.0F);
    appendF32(bin, 1.0F);
    appendF32(bin, 0.0F);
    appendF32(bin, 0.0F);
    appendF32(bin, 0.0F);
    appendF32(bin, 1.0F);
    appendF32(bin, 0.0F);
    appendU16(bin, 0);
    appendU16(bin, 1);
    appendU16(bin, 2);

    std::string chunks;
    appendPaddedChunk(chunks, json, kGlbJsonChunk, ' ');
    appendPaddedChunk(chunks, bin, kGlbBinaryChunk, '\0');

    std::string glb;
    appendU32(glb, kGlbMagic);
    appendU32(glb, 2);
    appendU32(glb, static_cast<std::uint32_t>(12U + chunks.size()));
    glb += chunks;

    std::ofstream file(path, std::ios::binary);
    file.write(glb.data(), static_cast<std::streamsize>(glb.size()));
}

void testRequiredDevAssetsBindToMeshCatalog() {
    const auto root = std::filesystem::temp_directory_path() / "nemisis_dev_asset_bindings_ready";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);

    const auto specs = requiredSpecs();
    const auto manifestPath = root / "assets.json";
    writeManifest(manifestPath, specs);
    for (const auto& spec : specs) {
        writeMetadata(root, spec);
        writeTinyGlb(root / spec.cooked, spec.id);
    }

    nemisis::assets::GameAssetCatalog catalog;
    const auto loadResult = catalog.loadFromJson(manifestPath);
    expect(loadResult.ok(), "asset catalog loads required dev assets");

    nemisis::assets::DevAssetBindings bindings;
    const auto summary = bindings.bindRequiredAssets(catalog, root);
    expect(summary.ready(), "required dev assets bind cleanly");
    expect(summary.requiredAssetCount == nemisis::assets::requiredDevSandboxRenderableAssetIds().size(), "summary counts required assets");
    expect(summary.renderableAssetCount == summary.requiredAssetCount, "all required assets become mesh handles");
    expect(summary.metadataAssetCount == summary.requiredAssetCount, "all required assets load metadata");
    expect(summary.importedAssetCount == summary.requiredAssetCount, "all required assets load glb scene info");
    expect(summary.extractedAssetCount == summary.requiredAssetCount, "all required assets extract glb mesh data");
    expect(summary.totalMeshCount == summary.requiredAssetCount, "summary counts imported glb meshes");
    expect(summary.totalNodeCount == summary.requiredAssetCount, "summary counts imported glb nodes");
    expect(summary.totalMaterialCount == summary.requiredAssetCount, "summary counts imported glb materials");
    expect(summary.totalPrimitiveCount == summary.requiredAssetCount, "summary counts imported glb primitives");
    expect(summary.totalVertexCount == summary.requiredAssetCount * 3U, "summary counts imported glb vertices");
    expect(summary.totalIndexCount == summary.requiredAssetCount * 3U, "summary counts imported glb indices");
    expect(summary.totalBinaryBytes == summary.requiredAssetCount * 44U, "summary totals glb binary payload bytes");
    expect(bindings.meshCatalog().contains("wpn_ar_01"), "mesh catalog contains AR handle");
    expect(bindings.meshCatalog().contains("env_test_arena_kit_01"), "mesh catalog contains arena scene handle");
    const auto* ar = bindings.meshCatalog().findByAssetId("wpn_ar_01");
    expect(ar != nullptr && ar->sceneInfo.has_value(), "mesh catalog keeps imported glb scene info");
    expect(ar != nullptr && ar->meshData.has_value(), "mesh catalog keeps imported glb mesh data");

    std::filesystem::remove_all(root);
}

void testMissingMetadataIsReported() {
    const auto root = std::filesystem::temp_directory_path() / "nemisis_dev_asset_bindings_missing";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);

    const std::array<AssetSpec, 1> specs{
        AssetSpec{"wpn_ar_01", "mesh", "weapon", "assets/source/blender/weapons/wpn_ar_01.blend", "assets/export/gltf/weapons/wpn_ar_01.glb"},
    };
    const auto manifestPath = root / "assets.json";
    writeManifest(manifestPath, specs);

    nemisis::assets::GameAssetCatalog catalog;
    const auto loadResult = catalog.loadFromJson(manifestPath);
    expect(loadResult.ok(), "asset catalog loads incomplete dev asset fixture");

    const std::array<std::string_view, 1> ids{"wpn_ar_01"};
    nemisis::assets::DevAssetBindings bindings;
    const auto summary = bindings.bindAssets(catalog, ids, root);
    expect(!summary.ready(), "missing metadata prevents ready state");
    expect(summary.renderableAssetCount == 0, "missing metadata is not registered");
    expect(!summary.errors.empty(), "missing metadata reports error");

    std::filesystem::remove_all(root);
}

void testRepresentativeCookedWeaponContract() {
    const std::filesystem::path sourceRoot{NEMISIS_SOURCE_ROOT};
    nemisis::assets::GameAssetCatalog catalog;
    const auto catalogLoad = catalog.loadFromJson(sourceRoot / "configs/assets/nemisis_assets.json");
    expect(catalogLoad.ok(), "real asset catalog loads for canonical weapon contract");
    const auto* record = catalog.find("wpn_project_rifle_m4a1");
    expect(record != nullptr, "representative weapon is selected through the actual catalog");
    if (record == nullptr) {
        return;
    }
    novacore::assets::GltfAssetMetadata metadata{};
    const auto metadataLoad = novacore::assets::loadGltfAssetMetadataFromJson(
        sourceRoot / novacore::assets::metadataPathForCookedAsset(*record), metadata);
    expect(metadataLoad.ok(), "representative weapon metadata loads");
    expect(novacore::assets::validateGltfAssetMetadata(*record, metadata).empty(), "representative metadata agrees with catalog");
    expect(metadata.scaleMeters && metadata.runtimeUpAxis == "Y" && metadata.gameplayForwardAxis == "+Z", "cooked weapon declares metre Y-up/+Z-forward convention");
    novacore::assets::GltfMeshData mesh{};
    const auto meshLoad = novacore::assets::loadGltfMeshData(sourceRoot / record->cookedPath, mesh);
    expect(meshLoad.ok() && mesh.vertexCount() > 0U, "representative cooked GLB contains valid geometry");
    if (!meshLoad.ok() || mesh.vertexCount() == 0U) {
        return;
    }
    const auto marker = [&](std::string_view name) {
        return std::ranges::find_if(mesh.nodeMarkers, [name](const auto& value) { return value.name == name; });
    };
    for (const auto name : {"socket_muzzle", "socket_grip_r", "socket_grip_l"}) {
        expect(std::ranges::count(metadata.sockets, name) == 1, "required weapon socket is declared once in metadata");
        expect(std::ranges::count_if(mesh.nodeMarkers, [name](const auto& value) { return value.name == name; }) == 1,
            "required weapon socket name is unique in the cooked scene");
        const auto socket = marker(name);
        expect(socket != mesh.nodeMarkers.end(), "required weapon socket exists in actual GLB hierarchy");
        if (socket != mesh.nodeMarkers.end()) {
            expect(socket->worldForward.z > 0.999F && socket->worldUp.y > 0.999F, "canonical weapon socket frame faces +Z with +Y up");
            expect(std::isfinite(socket->worldPosition.x) && std::isfinite(socket->worldPosition.y) && std::isfinite(socket->worldPosition.z), "weapon socket position is finite");
        }
    }
    const auto muzzle = marker("socket_muzzle");
    const auto grip = marker("socket_grip_r");
    if (muzzle != mesh.nodeMarkers.end() && grip != mesh.nodeMarkers.end()) {
        expect(grip->worldPosition.lengthSquared() < 0.000001F, "cooked weapon origin is firing grip");
        expect(muzzle->worldPosition.z > grip->worldPosition.z + 0.1F, "muzzle is ahead of firing grip in canonical local space");
    }
    auto minimum = novacore::math::Vec3{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
    auto maximum = minimum * -1.0F;
    for (const auto& primitive : mesh.primitives) {
        expect(primitive.nodeTransformBaked && primitive.skinIndex < 0, "representative rigid weapon has static baked geometry");
        for (const auto position : primitive.positions) {
            expect(std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z), "cooked weapon vertex is finite");
            minimum = {std::min(minimum.x, position.x), std::min(minimum.y, position.y), std::min(minimum.z, position.z)};
            maximum = {std::max(maximum.x, position.x), std::max(maximum.y, position.y), std::max(maximum.z, position.z)};
        }
    }
    const auto dimensions = maximum - minimum;
    expect(dimensions.z > dimensions.x && dimensions.z > dimensions.y, "rifle's long axis is runtime forward");
    expect(dimensions.z > 0.5F && dimensions.z < 1.5F, "rifle is metre-scale, not centimetre or authoring-unit scale");

    // Marker axes alone accepted the old upside-down mesh. Check named physical
    // parts and the actual front barrel ring independently of generated sockets.
    const auto part = [&](std::string_view name) -> const novacore::assets::GltfPrimitiveData* {
        for (const auto& primitive : mesh.primitives) {
            const auto node = std::ranges::find_if(mesh.nodes, [&](const auto& n) {
                return primitive.nodeIndex >= 0 && n.nodeIndex == static_cast<std::size_t>(primitive.nodeIndex);
            });
            if (node != mesh.nodes.end() && node->name == name) { return &primitive; }
        }
        return nullptr;
    };
    const auto* magazine = part("Magazine");
    const auto* sight = part("Sight_2");
    // The normalizer names its largest mesh (source Barrel) as the LOD0 node.
    const auto* barrel = part("wpn_project_rifle_m4a1_lod0");
    expect(magazine != nullptr && sight != nullptr && barrel != nullptr, "real M4 exposes audited named geometry");
    if (magazine && sight && barrel && muzzle != mesh.nodeMarkers.end()) {
        float magazineTop = -100.0F, magazineBottom = 100.0F, sightBottom = 100.0F, front = -100.0F;
        for (const auto v : magazine->positions) { magazineTop = std::max(magazineTop, v.y); magazineBottom = std::min(magazineBottom, v.y); }
        for (const auto v : sight->positions) { sightBottom = std::min(sightBottom, v.y); }
        for (const auto v : barrel->positions) { front = std::max(front, v.z); }
        expect(magazineTop < sightBottom && magazineBottom < -0.08F && sightBottom > 0.10F,
               "physical magazine hangs below the sights in runtime +Y up");
        novacore::math::Vec3 capMin{100.0F, 100.0F, front}, capMax{-100.0F, -100.0F, front};
        for (const auto v : barrel->positions) {
            if (front - v.z <= 0.0001F) {
                capMin.x = std::min(capMin.x, v.x); capMin.y = std::min(capMin.y, v.y);
                capMax.x = std::max(capMax.x, v.x); capMax.y = std::max(capMax.y, v.y);
            }
        }
        const auto capCenter = (capMin + capMax) * 0.5F;
        expect((capCenter - muzzle->worldPosition).lengthSquared() < 0.000001F,
               "muzzle is within 1mm of the actual front barrel ring, not a guessed metadata axis");
        const auto support = marker("socket_grip_l");
        if (support != mesh.nodeMarkers.end()) {
            float underside = 100.0F;
            for (const auto v : barrel->positions) {
                if (std::abs(v.z - support->worldPosition.z) <= 0.0051F) { underside = std::min(underside, v.y); }
            }
            expect(std::abs(underside - support->worldPosition.y) < 0.001F,
                   "provisional support anchor touches the real handguard underside");
        }
    }
}

void testFR17PhysicalGripOwnership() {
    using namespace novacore;
    assets::GltfMeshData mesh;
    expect(assets::loadGltfMeshData(std::filesystem::path(NEMISIS_SOURCE_ROOT) /
               "assets/processed/normalized/project_assets/wpn_project_smg_fr17.glb", mesh).ok(),
           "actual FR17 cooked geometry imports");
    const auto part = [&](std::string_view name) -> const assets::GltfPrimitiveData* {
        for (const auto& primitive : mesh.primitives) {
            const auto node = std::ranges::find_if(mesh.nodes, [&](const auto& n) {
                return primitive.nodeIndex >= 0 && n.nodeIndex == static_cast<std::size_t>(primitive.nodeIndex);
            });
            if (node != mesh.nodes.end() && node->name == name) { return &primitive; }
        }
        return nullptr;
    };
    const auto marker = [&](std::string_view name) -> const assets::GltfNodeMarker* {
        const auto found = std::ranges::find(mesh.nodeMarkers, name, &assets::GltfNodeMarker::name);
        return found == mesh.nodeMarkers.end() ? nullptr : &*found;
    };
    const auto bounds = [](const assets::GltfPrimitiveData& p) {
        std::array<math::Vec3, 2> result{math::Vec3{100, 100, 100}, math::Vec3{-100, -100, -100}};
        for (auto v : p.positions) {
            result[0] = {std::min(result[0].x, v.x), std::min(result[0].y, v.y), std::min(result[0].z, v.z)};
            result[1] = {std::max(result[1].x, v.x), std::max(result[1].y, v.y), std::max(result[1].z, v.z)};
        }
        return result;
    };
    const auto *handle = part("Plane.010"), *trigger = part("Plane.009"), *foreEnd = part("Plane.003"),
               *barrel = part("Cylinder.010"), *stock = part("Plane.024");
    const auto *firing = marker("socket_grip_r"), *support = marker("socket_grip_l"), *muzzle = marker("socket_muzzle");
    expect(handle && trigger && foreEnd && barrel && stock && firing && support && muzzle,
           "FR17 exposes independently audited physical parts and unique sockets");
    if (!handle || !trigger || !foreEnd || !barrel || !stock || !firing || !support || !muzzle) { return; }
    const auto h = bounds(*handle), t = bounds(*trigger), b = bounds(*barrel), s = bounds(*stock);
    const auto r = firing->worldPosition, l = support->worldPosition;
    expect(r.x > h[0].x && r.x < h[1].x && r.y > h[0].y && r.y < h[1].y && r.z > h[0].z && r.z < h[1].z,
           "firing anchor is inside the actual pistol handle, independent of socket naming");
    float handleLeft = 100, handleRight = -100;
    for (std::size_t i = 0; i + 2 < handle->indices.size(); i += 3) {
        const auto a = handle->positions[handle->indices[i]],
                   v = handle->positions[handle->indices[i + 1]] - a,
                   w = handle->positions[handle->indices[i + 2]] - a;
        const float denominator = v.y * w.z - w.y * v.z;
        if (std::abs(denominator) < 1.e-10F) { continue; }
        const float u = ((r.y - a.y) * w.z - (r.z - a.z) * w.y) / denominator;
        const float q = (v.y * (r.z - a.z) - v.z * (r.y - a.y)) / denominator;
        if (u >= 0 && q >= 0 && u + q <= 1) {
            const float x = a.x + u * v.x + q * w.x;
            handleLeft = std::min(handleLeft, x); handleRight = std::max(handleRight, x);
        }
    }
    expect(handleLeft < r.x && handleRight > r.x && handleRight - handleLeft < .03F,
           "firing anchor lies between actual upper pistol-grip side surfaces, not its lower extension or empty bounds");
    expect(t[0].z > r.z && t[0].y > r.y && h[0].y < b[0].y,
           "pistol grip lies below the barrel and behind actual trigger geometry");
    expect(s[1].z < r.z && b[1].z > l.z && l.z > r.z + .15F && b[1].z - l.z > .07F,
           "physical stock/firing/support/muzzle order follows actual weapon +Z, with support clearance");
    math::Vec3 capMin{100, 100, b[1].z}, capMax{-100, -100, b[1].z};
    for (auto v : barrel->positions) {
        if (b[1].z - v.z < .0001F) {
            capMin.x = std::min(capMin.x, v.x); capMin.y = std::min(capMin.y, v.y);
            capMax.x = std::max(capMax.x, v.x); capMax.y = std::max(capMax.y, v.y);
        }
    }
    expect(((capMin + capMax) * .5F - muzzle->worldPosition).lengthSquared() < 1.e-6F,
           "FR17 muzzle meets actual front barrel ring within 1mm, never the rear stock");
    // Intersect the real fore-end triangles at support X/Z. This independent
    // surface test rejects a plausible-looking but empty-space socket proposal.
    float underside = 100;
    for (std::size_t i = 0; i + 2 < foreEnd->indices.size(); i += 3) {
        const auto a = foreEnd->positions[foreEnd->indices[i]],
                   v = foreEnd->positions[foreEnd->indices[i + 1]] - a,
                   w = foreEnd->positions[foreEnd->indices[i + 2]] - a;
        const float denominator = v.x * w.z - w.x * v.z;
        if (std::abs(denominator) < 1.e-10F) { continue; }
        const float u = ((l.x - a.x) * w.z - (l.z - a.z) * w.x) / denominator;
        const float q = (v.x * (l.z - a.z) - v.z * (l.x - a.x)) / denominator;
        if (u >= 0 && q >= 0 && u + q <= 1) { underside = std::min(underside, a.y + u * v.y + q * w.y); }
    }
    expect(std::abs(underside - l.y) < .001F, "support anchor touches physical forward fore-end underside within 1mm");
    for (const auto* socket : {firing, support, muzzle}) {
        expect(socket->worldForward.z > .999F && socket->worldUp.y > .999F,
               "FR17 physical anchors retain canonical +Z forward/+Y up frames");
    }
}

void testGlockPhysicalPistolGripAndMuzzle() {
    using namespace novacore;
    assets::GltfMeshData mesh;
    expect(assets::loadGltfMeshData(std::filesystem::path(NEMISIS_SOURCE_ROOT) /
               "assets/processed/normalized/project_assets/wpn_project_sidearm_glock19.glb", mesh).ok(),
           "actual Glock cooked geometry imports");
    expect(mesh.primitives.size() == 1 && !mesh.animationData,
           "Glock remains one rigid primitive; separate slide/magazine motion is not fabricated");
    if (mesh.primitives.size() != 1) { return; }
    const auto& geometry = mesh.primitives.front();
    const auto marker = [&](std::string_view name) -> const assets::GltfNodeMarker* {
        const auto found = std::ranges::find(mesh.nodeMarkers, name, &assets::GltfNodeMarker::name);
        return found == mesh.nodeMarkers.end() ? nullptr : &*found;
    };
    const auto *firing = marker("socket_grip_r"), *support = marker("socket_grip_l"), *muzzle = marker("socket_muzzle");
    expect(firing && support && muzzle, "actual pistol supplies firing, nearby support and physical muzzle markers");
    if (!firing || !support || !muzzle) { return; }
    const auto r = firing->worldPosition, l = support->worldPosition;
    const auto sideSurfaces = [&](math::Vec3 point) {
        std::array<float, 2> sides{100, -100};
        for (std::size_t i = 0; i + 2 < geometry.indices.size(); i += 3) {
            const auto a = geometry.positions[geometry.indices[i]],
                       v = geometry.positions[geometry.indices[i + 1]] - a,
                       w = geometry.positions[geometry.indices[i + 2]] - a;
            const float determinant = v.y * w.z - w.y * v.z;
            if (std::abs(determinant) < 1.e-10F) { continue; }
            const float u = ((point.y - a.y) * w.z - (point.z - a.z) * w.y) / determinant;
            const float q = (v.y * (point.z - a.z) - v.z * (point.y - a.y)) / determinant;
            if (u >= 0 && q >= 0 && u + q <= 1) {
                const float x = a.x + u * v.x + q * w.x;
                sides[0] = std::min(sides[0], x); sides[1] = std::max(sides[1], x);
            }
        }
        return sides;
    };
    const auto firingSides = sideSurfaces(r), supportSides = sideSurfaces(l);
    expect(firingSides[0] < r.x && firingSides[1] > r.x && firingSides[1] - firingSides[0] < .025F,
           "pistol primary anchor lies inside real upper-handle side surfaces, not empty space");
    expect(l.x > r.x && std::abs(l.x - supportSides[1]) < .0005F && (l - r).lengthSquared() < .03F * .03F,
           "pistol support touches the opposite grip side within30mm of primary, rather than a rifle fore-end");
    math::Vec3 low{100, 100, 100}, high{-100, -100, -100};
    for (auto p : geometry.positions) {
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    expect(std::abs((high.z - low.z) - .187F) < .0001F,
           "existing187mm pistol length is preserved with positive uniform normalization");
    math::Vec3 capLow{100, 100, high.z}, capHigh{-100, -100, high.z};
    for (auto p : geometry.positions) {
        if (high.z - p.z < .0001F) {
            capLow.x = std::min(capLow.x, p.x); capLow.y = std::min(capLow.y, p.y);
            capHigh.x = std::max(capHigh.x, p.x); capHigh.y = std::max(capHigh.y, p.y);
        }
    }
    const auto bore = (capLow + capHigh) * .5F;
    expect((bore - muzzle->worldPosition).lengthSquared() < .0005F * .0005F,
           "pistol muzzle is centered on actual front barrel ring within0.5mm, never rear slide/backstrap");
    expect(bore.z > r.z + .14F && bore.z > l.z + .13F && bore.y > r.y + .04F &&
               low.y < r.y - .05F && high.y > bore.y + .005F,
           "physical barrel is ahead/above firing grip, magazine hangs down and sights stand above bore");
    for (const auto* socket : {firing, support, muzzle}) {
        expect(socket->worldForward.z > .999F && socket->worldUp.y > .999F,
               "Glock physical markers retain proper canonical forward/up frames");
    }
}

void testWorldPresentationAssets() {
    const std::filesystem::path root{NEMISIS_SOURCE_ROOT};
    nemisis::assets::GameAssetCatalog catalog;
    expect(catalog.loadFromJson(root / "configs/assets/nemisis_assets.json").ok(), "world asset catalog loads");
    nemisis::assets::DevAssetBindings bindings;
    const std::array<std::string_view, 4> ids{"env_test_arena_kit_01", "prop_range_foliage_01", "map_facility_trim_01", "map_facility_grove_01"};
    expect(bindings.bindAssets(catalog, ids, root).ready(), "packaged arena and foliage bind through runtime path");
    const auto* arena = bindings.meshCatalog().findByAssetId(ids[0]);
    const auto* foliage = bindings.meshCatalog().findByAssetId(ids[1]);
    if (!arena || !arena->meshData || !foliage || !foliage->meshData) {
        expect(false, "world mesh data is available");
        return;
    }
    novacore::assets::GltfMeshData original;
    expect(novacore::assets::loadGltfMeshData(arena->meshData->path, original).ok(), "original arena GLB loads");
    expect(arena->meshData->primitiveCount() < original.primitiveCount() && !arena->meshData->primitives.empty(),
           "arena removes collision helpers while preserving visible geometry");
    for (const auto& primitive : arena->meshData->primitives) {
        const auto node = std::ranges::find_if(arena->meshData->nodes, [&](const auto& value) {
            return primitive.nodeIndex >= 0 && value.nodeIndex == static_cast<std::size_t>(primitive.nodeIndex);
        });
        expect(node != arena->meshData->nodes.end() && !node->name.starts_with("col_"), "collision helper is not rendered");
    }
    const auto* trim = bindings.meshCatalog().findByAssetId(ids[2]);
    expect(trim && trim->meshData, "Helion cargo yard is staged and imported");
    if (trim && trim->meshData) {
        const auto& yard = *trim->meshData;
        expect(yard.primitiveCount() <= 7 && yard.indexCount() <= 9000,
               "yard skyline, buildings and floor fit seven material draws and 3000 triangles");
        for (const auto name : {"station_enamel", "cargo_deck"}) {
            const auto it = std::ranges::find(yard.materials, name, &novacore::assets::GltfMaterialData::name);
            expect(it != yard.materials.end() && it->baseColorTextureIndex >= 0 &&
                   it->normalTextureIndex >= 0 && it->metallicRoughnessTextureIndex >= 0,
                   "housing and deck each bind color, normal and surface response");
        }
        const auto signs = std::ranges::find(yard.materials, "station_lightboxes", &novacore::assets::GltfMaterialData::name);
        expect(signs != yard.materials.end() && signs->emissiveTextureIndex >= 0,
               "freight, customs and transit signs bind the lightbox artwork");
        expect(yard.images.size() == 7 && std::ranges::all_of(yard.images, [](const auto& image) {
            return image.encodedBytes && !image.encodedBytes->empty();
        }), "Helion images have no external runtime file dependencies");
    }
    const auto* grove = bindings.meshCatalog().findByAssetId(ids[3]);
    expect(grove && grove->meshData && grove->meshData->primitiveCount() == 2 &&
           grove->meshData->indexCount() == 648 && grove->meshData->materials.size() == 2,
           "packaged grove batches six trees into two material primitives");
    const auto& mesh = *foliage->meshData;
    expect(mesh.primitiveCount() == 1 && mesh.indexCount() == 504, "foliage uses one primitive and 168 triangles");
    expect(mesh.materials.size() == 1, "foliage has a packaged matte material");
    for (const auto& primitive : mesh.primitives) {
        for (const auto& point : primitive.positions) {
            expect(point.x >= -1.4F && point.x <= 1.4F && point.y >= 0.0F && point.y <= 1.1F &&
                   point.z >= -0.7F && point.z <= 0.7F, "foliage bounds stay within its edge placement");
        }
    }
}

void testMissingBatchCanRetryAfterPartialImport() {
    const auto root = std::filesystem::temp_directory_path() / "nemisis_dev_asset_bindings_retry";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    const std::array<AssetSpec, 2> specs{{
        {"first", "mesh", "prop", "source/first", "assets/first.glb"},
        {"second", "mesh", "prop", "source/second", "assets/second.glb"},
    }};
    writeManifest(root / "assets.json", specs);
    writeMetadata(root, specs[0]);
    writeTinyGlb(root / specs[0].cooked, specs[0].id);
    writeTinyGlb(root / specs[1].cooked, specs[1].id);
    nemisis::assets::GameAssetCatalog catalog;
    expect(catalog.loadFromJson(root / "assets.json").ok(), "retry fixture catalog loads");
    nemisis::assets::DevAssetBindings bindings;
    const std::array<std::string_view, 2> ids{"first", "second"};
    const auto first = bindings.bindMissingAssets(catalog, ids, root);
    expect(!first.ready() && bindings.meshCount() == 1, "failed later asset leaves earlier import available");
    writeMetadata(root, specs[1]);
    const auto retry = bindings.bindMissingAssets(catalog, ids, root);
    expect(retry.ready() && retry.requiredAssetCount == 1 && bindings.meshCount() == 2,
           "retry skips existing mesh and imports only repaired missing asset");
    const auto noOp = bindings.bindMissingAssets(catalog, ids, root);
    expect(noOp.ready() && noOp.requiredAssetCount == 0 && bindings.meshCount() == 2,
           "repeating complete batch is an idempotent no-op");
    std::filesystem::remove_all(root);
}

void testFacilityAssetBatchAndSummary() {
    using namespace nemisis::assets;
    const auto facility = outerFacilityRenderableAssetIds();
    const auto& all = requiredDevSandboxRenderableAssetIds();
    expect(facility.size() == 17 && facility.size() < all.size(), "facility loads a strict subset");
    for (const auto id : facility) {
        expect(std::ranges::count(all, id) == 1 && std::ranges::count(facility, id) == 1,
               "facility ID appears once in both facility and complete lists");
    }
    GameAssetCatalog catalog;
    const std::filesystem::path root{NEMISIS_SOURCE_ROOT};
    expect(catalog.loadFromJson(root / "configs/assets/nemisis_assets.json").ok(), "actual asset catalog loads");
    DevAssetBindings bindings;
    const auto first = bindings.bindAssets(catalog, facility.first(8), root);
    const auto second = bindings.bindAssets(catalog, facility.subspan(8), root, true);
    expect(first.ready() && second.ready(), "both real facility batches import successfully");
    auto total = first;
    total.include(second);
    expect(total.ready() && total.requiredAssetCount == facility.size() && bindings.meshCount() == facility.size(),
           "aggregated batches retain correct readiness and count");
    DevAssetBindingSummary unit{};
    unit.requiredAssetCount = unit.renderableAssetCount = unit.metadataAssetCount = unit.importedAssetCount = 1;
    unit.totalMeshCount = unit.totalNodeCount = unit.totalMaterialCount = unit.skinnedAssetCount = 1;
    unit.animatedAssetCount = unit.totalSkinCount = unit.totalAnimationCount = unit.extractedAssetCount = 1;
    unit.totalPrimitiveCount = unit.totalVertexCount = unit.totalIndexCount = unit.totalBinaryBytes = 1;
    unit.missingAssetCount = 1;
    unit.errors.push_back("sample error");
    auto sum = unit;
    sum.include(unit);
    expect(sum.requiredAssetCount == 2 && sum.renderableAssetCount == 2 && sum.metadataAssetCount == 2 &&
           sum.importedAssetCount == 2 && sum.totalMeshCount == 2 && sum.totalNodeCount == 2 &&
           sum.totalMaterialCount == 2 && sum.skinnedAssetCount == 2 && sum.animatedAssetCount == 2 &&
           sum.totalSkinCount == 2 && sum.totalAnimationCount == 2 && sum.extractedAssetCount == 2 &&
           sum.totalPrimitiveCount == 2 && sum.totalVertexCount == 2 && sum.totalIndexCount == 2 &&
           sum.totalBinaryBytes == 2 && sum.missingAssetCount == 2 && sum.errors.size() == 2 && !sum.ready(),
           "include accumulates every counter and retains failure diagnostics");
    unit.include(unit);
    expect(unit.errors.size() == 2 && unit.requiredAssetCount == 2, "self-include preserves diagnostics safely");
}

void testFirstPersonArmsExcludeAuthoringHelpers() {
    const std::filesystem::path sourceRoot{NEMISIS_SOURCE_ROOT};
    nemisis::assets::GameAssetCatalog catalog;
    expect(catalog.loadFromJson(sourceRoot / "configs/assets/nemisis_assets.json").ok(), "actual catalog loads for arms presentation selection");
    nemisis::assets::DevAssetBindings bindings;
    const std::array<std::string_view, 1> ids{"chr_a1_fp_arms_01"};
    expect(bindings.bindAssets(catalog, ids, sourceRoot).ready(), "actual FP arms bind after presentation selection");
    const auto* bound = bindings.meshCatalog().findByAssetId(ids.front());
    if (bound == nullptr || !bound->meshData.has_value()) {
        expect(false, "selected arms mesh remains available");
        return;
    }
    novacore::assets::GltfMeshData original;
    expect(novacore::assets::loadGltfMeshData(bound->meshData->path, original).ok(), "unchanged source GLB remains readable");
    std::array<unsigned, 2> glovePrimitives{};
    const auto& visible = bound->meshData->primitives;
    for (const auto& primitive : original.primitives) {
        const auto node = std::ranges::find_if(original.nodes, [&](const auto& value) {
            return primitive.nodeIndex >= 0 && value.nodeIndex == static_cast<std::size_t>(primitive.nodeIndex);
        });
        if (node == original.nodes.end()) {
            expect(false, "A1 primitive references a known source node");
            continue;
        }
        if (node->name.ends_with("glove_l")) ++glovePrimitives[0];
        if (node->name.ends_with("glove_r")) ++glovePrimitives[1];
        const auto selected = std::ranges::find_if(visible, [&](const auto& p) {
            return p.nodeIndex == primitive.nodeIndex && p.meshIndex == primitive.meshIndex &&
                p.primitiveIndex == primitive.primitiveIndex;
        });
        expect(selected != visible.end() && selected->positions.size() == primitive.positions.size() &&
            selected->indices == primitive.indices && selected->joints == primitive.joints &&
            selected->weights == primitive.weights && selected->materialIndex == primitive.materialIndex &&
            selected->skinIndex == primitive.skinIndex, "A1 anatomical material section retains its geometry and skin");
    }
    expect(visible.size() == 14 && glovePrimitives == std::array<unsigned, 2>{4, 4},
        "both welded gloves carry all four material sections alongside the six sleeve and trim sections");
    expect(bound->meshData->nodeMarkers.size() == original.nodeMarkers.size(), "selection preserves authored hierarchy and socket markers");
    if (original.primitives.empty()) return;
    const auto sourceNodeCount = original.nodes.size();
    for (auto name : {"chr_a1_fp_arms_01_lod0_weapon_alignment_bar", "chr_a1_fp_arms_01_lod1_blockout"}) {
        novacore::assets::GltfNodeData guide{};
        guide.name = name;
        guide.nodeIndex = original.nodes.size();
        auto guidePrimitive = original.primitives.front();
        guidePrimitive.nodeIndex = static_cast<int>(guide.nodeIndex);
        original.nodes.push_back(guide);
        original.primitives.push_back(std::move(guidePrimitive));
    }
    nemisis::assets::selectFirstPersonArmPrimitives(original);
    expect(original.nodes.size() == sourceNodeCount + 2 && original.primitives.size() == visible.size() &&
        std::ranges::none_of(original.primitives, [&](const auto& p) {
            return p.nodeIndex >= static_cast<int>(sourceNodeCount);
        }), "legacy guide meshes stay invisible, with their source hierarchy preserved");
}

void testPrototypeMapAssets() {
    const std::filesystem::path root{NEMISIS_SOURCE_ROOT};
    nemisis::assets::GameAssetCatalog catalog;
    expect(catalog.loadFromJson(root / "configs/assets/nemisis_assets.json").ok(),
        "the playable asset manifest opens");
    for (const auto& map : nemisis::dev::kPrototypeMaps) {
        nemisis::assets::DevAssetBindings bindings;
        std::vector<std::string_view> ids{map.core, map.detail, map.propNear, map.propFar, map.sky, map.nightSky,
                                          map.nightFixtures, map.atmosphere, map.salvageNear, map.salvageFar};
        if (map.slug != "orison" && map.slug != "umbra") {
            ids.push_back(map.fieldNear);
            ids.push_back(map.fieldFar);
        }
        const auto loaded = bindings.bindAssets(catalog, ids, root, true);
        for (const auto& error : loaded.errors) std::cerr << error << '\n';
        expect(loaded.ready() && loaded.metadataAssetCount == ids.size(),
            std::string(map.title) + " imports its complete authored map kit and metadata");
        const auto checkLod = [&](std::string_view nearId, std::string_view farId) {
            const auto near = bindings.meshCatalog().sharedMeshData(nearId);
            const auto far = bindings.meshCatalog().sharedMeshData(farId);
            expect(near && far && far->indexCount() > 0 && far->indexCount() < near->indexCount(),
                std::string(farId) + " has fewer indices than its near counterpart");
        };
        checkLod(map.propNear, map.propFar);
        checkLod(map.salvageNear, map.salvageFar);
        if (std::ranges::find(ids, map.fieldNear) != ids.end()) checkLod(map.fieldNear, map.fieldFar);
    }
}

} // namespace

int main() {
    using nemisis::net::sharedMatchAsset;
    expect(sharedMatchAsset("wpn_project_rifle_m4a1", true, false), "join keeps M4");
    expect(sharedMatchAsset("chr_project_male1", false, false) &&
        !sharedMatchAsset("chr_project_male1", true, false), "project preview uses cooked body subset");
    expect(sharedMatchAsset("map_a2_cover_crate_01", false, true) &&
        !sharedMatchAsset("map_a2_cover_crate_01", false, false), "physics can request a crate");
    expect(!sharedMatchAsset("map_facility_grove_01", false, false), "join defers unconfirmed scenery");
    nemisis::net::MatchDeployment deployment;
    expect(deployment.selectRoster(0, 2), "initial roster requires remote preparation");
    expect(!deployment.selectRoster(0, 2), "heartbeat retains prepared roster");
    for (unsigned i = 0; i < 47; ++i) expect(!deployment.submitted(0, true), "warmup before seat transfer");
    expect(deployment.selectRoster(1, 2) && !deployment.submitted(0, true),
        "reassigned seat needs previous local mesh and a new warmup");
    expect(deployment.selectRoster(1, 4), "same map and seat but larger team requires extra operators");
    for (unsigned i = 0; i < 80; ++i)
        expect(!deployment.submitted(1, false), "no lobby ready while geometry is queued");
    expect(!deployment.submitted(0, true) && deployment.submitted(0, false), "first settled world enters");
    deployment = {};
    for (unsigned i = 0; i < 47; ++i) expect(!deployment.submitted(0, true), "texture warmup");
    expect(deployment.submitted(0, true), "persistent image pressure cannot block a slot");
    testPrototypeMapAssets();
    testRequiredDevAssetsBindToMeshCatalog();
    testMissingMetadataIsReported();
    testRepresentativeCookedWeaponContract();
    testFR17PhysicalGripOwnership();
    testGlockPhysicalPistolGripAndMuzzle();
    testMissingBatchCanRetryAfterPartialImport();
    testFacilityAssetBatchAndSummary();
    testFirstPersonArmsExcludeAuthoringHelpers();
    testWorldPresentationAssets();

    if (failures > 0) {
        std::cerr << failures << " dev asset binding test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis dev asset binding tests passed\n";
    return EXIT_SUCCESS;
}
