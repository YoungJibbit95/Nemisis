#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/dev/DevRangeSession.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
#include "nemisis/dev/OuterFacility.hpp"
#include "nemisis/player/PlayerFirstPersonRig.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/player/VesperCellPose.hpp"
#include "nemisis/render/GrassMotion.hpp"
#if defined(NEMISIS_PROJECT_FPS_CANDIDATE_ROOT)
#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "../game/src/player/PlayerPoseMath.hpp"
#endif

#include "novacore/assets/GltfDocument.hpp"
#include "novacore/animation/AnimationTypes.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

namespace {
namespace render = novacore::render;

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
void testGrassContacts() {
    using Mode = nemisis::movement::MovementMode;
    nemisis::render::GrassMotion grass;
    auto sample = [&](int tick, float x, Mode mode, unsigned life = 0) {
        grass.begin(tick * .01, {0, 1.65F, .12F}, 2);
        grass.observe(0, {x,0,0}, mode, life);
        grass.observe(9, {x,0,2}, mode, life);
        grass.observe(7, {x,0,35}, mode, life);
        return grass.finish();
    };
    expect(!sample(0,0,Mode::Grounded).count, "no initial stamp");
    const auto step = sample(1,.03F,Mode::Grounded);
    expect(step.count == 2 && step.contacts[0].feet.z == 0 && step.contacts[1].feet.z == 2 &&
           step.contacts[0].pressure == step.contacts[1].pressure, "nearby remote and local feet");
    const auto slide = sample(2,.13F,Mode::Sliding);
    expect(slide.count == 2 && slide.contacts[0].pressure > step.contacts[0].pressure &&
           slide.contacts[0].radius > step.contacts[0].radius, "running slide widens the footprint");
    const auto recovering = sample(18,.13F,Mode::Grounded);
    expect(recovering.count == 2 && recovering.contacts[0].pressure < slide.contacts[0].pressure,
           "pressure releases without moving the footprint");
    (void)sample(34,.13F,Mode::Grounded);
    expect(!sample(40,.13F,Mode::Grounded).count, "stationary grass fully recovered");
    expect(!sample(41,.23F,Mode::Airborne).count && !sample(42,.33F,Mode::Grounded).count,
           "no swept contact across a jump");
    expect(!sample(43,4.F,Mode::Grounded).count && !sample(44,4.1F,Mode::Grounded,1).count,
           "teleport and respawn discard old grass contact");
    grass.begin(.45, {0,1.65F,0}, 0);
    grass.observe(0, {4.2F,0,0}, Mode::Grounded, 1);
    const auto stopped = grass.finish();
    expect(stopped.wind.x == 0 && stopped.wind.y == 0 && !stopped.count, "static comparison");
    // Frozen Playing snapshot at 165 Hz. The lost interval must not connect
    // two identical spawn IDs across a 30 cm correction.
    auto playback = [&](int i, bool connected, float x) {
        grass.begin(i/165., {0,1.65F,0}, 2);
        if (connected) grass.observe(1, {x,0,2}, Mode::Grounded, 5);
        return grass.finish();
    };
    (void)playback(0,true,0.F);
    for (int i=1;i<=215;++i) expect(!playback(i,false,0.F).count, "no contact on frozen playback");
    expect(!playback(216,true,.3F).count && playback(217,true,.33F).count == 1,
           "reconnect seeds without pressure before resuming the observed walk");
}
#endif

novacore::assets::GltfMeshData makeMesh() {
    novacore::assets::GltfPrimitiveData primitive{};
    primitive.positions = {
        {-0.5F, 0.0F, 0.0F},
        {0.5F, 0.0F, 0.0F},
        {0.0F, 1.0F, 0.0F},
    };
    primitive.normals = {
        {0.0F, 1.0F, 0.0F},
        {0.0F, 1.0F, 0.0F},
        {0.0F, 1.0F, 0.0F},
    };
    primitive.texcoords = {
        {0.0F, 0.0F},
        {1.0F, 0.0F},
        {0.5F, 1.0F},
    };
    primitive.indices = {0, 1, 2};

    novacore::assets::GltfMeshData mesh{};
    mesh.primitives.push_back(std::move(primitive));
    return mesh;
}

nemisis::dev::MeshResourceLookup registerSceneMeshes(novacore::render::Renderer& renderer) {
    static constexpr std::array<std::string_view, 39> kSceneMeshes{
        "map_facility_grove_01",
        "map_facility_trim_01",
        "prop_range_foliage_01",
        nemisis::dev::kLocalPlayerBodyResourceId,
        "env_test_arena_kit_01",
        "env_project_skybox1",
        "prop_target_dummy_01",
        "chr_dev_soldier_a",
        "chr_project_male1",
        "chr_proto_humanoid_01",
        "chr_a1_stylized_operator_01",
        "map_floor_tile_01",
        "map_wall_panel_01",
        "map_cover_crate_01",
        "map_ramp_01",
        "map_target_stand_01",
        "wpn_ar_01",
        "wpn_smg_01",
        "wpn_sidearm_01",
        "wpn_proto_smg_01",
        "wpn_a1_compact_rifle_01",
        "wpn_a1_modern_rifle_01",
        "wpn_a1_compact_sidearm_01",
        "chr_dev_arms_a",
        "chr_a1_fp_arms_01",
        "wpn_a2_blackout_carbine_01",
        "wpn_a2_modular_rifle_01",
        "wpn_a2_striker_sidearm_01",
        "chr_a2_pilot_operator_01",
        "map_a2_wallrun_panel_01",
        "map_a2_slide_ramp_01",
        "map_a2_cover_crate_01",
        "prop_a2_range_hero_01",
        "wpn_project_rifle_m4a1",
        "wpn_project_rifle_afr120",
        "wpn_project_rifle_ncar",
        "wpn_project_smg_fr17",
        "wpn_project_sidearm_glock19",
        "wpn_project_sidearm_p320",
    };

    nemisis::dev::MeshResourceLookup lookup;
    const auto mesh = makeMesh();
    for (const auto assetId : kSceneMeshes) {
        lookup.emplace(std::string(assetId), renderer.registerMeshResource(std::string(assetId), mesh));
    }
    return lookup;
}

novacore::render::MeshCatalog makeSocketCatalogForFirstPersonWeapon(
    bool rotatedGrips = false,
    bool invalidGrips = false) {
    novacore::assets::AssetRecord record{};
    record.id = "wpn_project_rifle_m4a1";
    record.kind = novacore::assets::AssetKind::Mesh;
    record.cookedPath = "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb";

    novacore::assets::GltfAssetMetadata metadata{};
    metadata.id = record.id;
    metadata.exportPath = record.cookedPath;
    metadata.scaleMeters = true;
    metadata.runtimeUpAxis = "Y";
    metadata.gameplayForwardAxis = "+Z";
    metadata.sockets = {"socket_muzzle", "socket_grip_r", "socket_grip_l", "socket_eject"};
    metadata.license = "original_project_asset";

    auto meshData = makeMesh();
    meshData.nodeMarkers = {
        novacore::assets::GltfNodeMarker{"socket_muzzle", {0.0F, 0.15F, 0.44F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}, -1},
        novacore::assets::GltfNodeMarker{"socket_grip_r", {0.03F, 0.08F, -0.09F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}, -1},
        novacore::assets::GltfNodeMarker{"socket_grip_l", {-0.02F, 0.10F, 0.16F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}, -1},
        novacore::assets::GltfNodeMarker{"socket_eject", {0.04F, 0.14F, 0.08F}, {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, -1},
     };
    if (rotatedGrips) {
        meshData.nodeMarkers[1].worldForward = {1.0F, 0.0F, 0.0F};
        meshData.nodeMarkers[2].worldForward = {0.0F, 1.0F, 0.0F};
        meshData.nodeMarkers[2].worldUp = {0.0F, 0.0F, -1.0F};
    }
    if (invalidGrips) {
        meshData.nodeMarkers[1].worldForward = {};
        meshData.nodeMarkers[2].worldForward = meshData.nodeMarkers[2].worldUp;
    }

    novacore::render::MeshCatalog catalog;
    (void)catalog.registerImportedGltfAsset(record, metadata, std::move(meshData));

    novacore::assets::AssetRecord armsRecord{};
    armsRecord.id = "chr_a1_fp_arms_01";
    armsRecord.kind = novacore::assets::AssetKind::Mesh;
    armsRecord.cookedPath = "assets/export/gltf/characters/chr_a1_fp_arms_01.glb";

    novacore::assets::GltfAssetMetadata armsMetadata{};
    armsMetadata.id = armsRecord.id;
    armsMetadata.exportPath = armsRecord.cookedPath;
    armsMetadata.scaleMeters = true;
    armsMetadata.runtimeUpAxis = "Y";
    armsMetadata.gameplayForwardAxis = "+Z";
    armsMetadata.sockets = {"socket_camera", "socket_weapon_root", "socket_hand_r", "socket_hand_l"};
    armsMetadata.license = "original_project_asset";

    auto armsMeshData = makeMesh();
    armsMeshData.nodeMarkers = {
        novacore::assets::GltfNodeMarker{"socket_camera", {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}, -1},
        novacore::assets::GltfNodeMarker{"socket_weapon_root", {0.0F, -0.39F, -0.645F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}, -1},
        novacore::assets::GltfNodeMarker{"socket_hand_r", {0.122F, -0.42F, -0.81F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}, -1},
        novacore::assets::GltfNodeMarker{"socket_hand_l", {-0.122F, -0.424F, -0.69F}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}, -1},
    };
    (void)catalog.registerImportedGltfAsset(armsRecord, armsMetadata, std::move(armsMeshData));
    return catalog;
}

std::optional<novacore::render::RenderMesh3D> findMesh(
    const novacore::render::RenderFrameInfo& frame,
    std::string_view assetId) {
    for (const auto& mesh : frame.worldMeshes) {
        if (mesh.assetId == assetId) {
            return mesh;
        }
    }
    return std::nullopt;
}

std::optional<novacore::render::RenderMesh3D> findLastMesh(
    const novacore::render::RenderFrameInfo& frame,
    std::string_view assetId) {
    for (auto it = frame.worldMeshes.rbegin(); it != frame.worldMeshes.rend(); ++it) {
        if (it->assetId == assetId) {
            return *it;
        }
    }
    return std::nullopt;
}

void useFirstPersonCamera(nemisis::dev::DevRangePlayerRenderState& player) {
    player.hasCameraRig = true;
    player.cameraPosition = player.position + novacore::math::Vec3{0.0F, 1.65F, 0.0F};
    player.cameraView = player.view;
}

novacore::animation::Mat4 renderedMeshMatrix(const novacore::render::RenderMesh3D& mesh) {
    // Independent oracle for the renderer's published T * Ry * Rx * Rz * S
    // convention. Do not use the presentation conversion under test here.
    constexpr float halfRadians = 3.14159265358979323846F / 360.0F;
    const float yaw = mesh.yawDegrees * halfRadians;
    const float pitch = mesh.pitchDegrees * halfRadians;
    const float roll = mesh.rollDegrees * halfRadians;
    const auto rotation = novacore::animation::multiply(
        novacore::math::Quat{0.0F, std::sin(yaw), 0.0F, std::cos(yaw)},
        novacore::animation::multiply(
            novacore::math::Quat{std::sin(pitch), 0.0F, 0.0F, std::cos(pitch)},
            novacore::math::Quat{0.0F, 0.0F, std::sin(roll), std::cos(roll)}));
    return novacore::animation::matrixFromTransform({mesh.position, rotation, mesh.scale});
}

bool matricesNear(const novacore::animation::Mat4& lhs, const novacore::animation::Mat4& rhs) {
    for (std::size_t index = 0; index < lhs.values.size(); ++index) {
        if (!std::isfinite(lhs.values[index]) || !std::isfinite(rhs.values[index]) ||
            std::abs(lhs.values[index] - rhs.values[index]) > 0.000003F) {
            return false;
        }
    }
    return true;
}

void expectMarkerFrame(
    const novacore::animation::Mat4& markerWorld,
    const novacore::animation::Mat4& renderedWorld,
    const novacore::assets::GltfNodeMarker& marker) {
    const auto near = [](novacore::math::Vec3 lhs, novacore::math::Vec3 rhs) {
        return (lhs - rhs).lengthSquared() < 0.000000001F;
    };
    const auto normalized = [](novacore::math::Vec3 vector) {
        return vector * (1.0F / std::sqrt(vector.lengthSquared()));
    };
    expect(near(novacore::animation::matrixTranslation(markerWorld),
                novacore::animation::transformPoint(renderedWorld, marker.worldPosition)),
        "shared socket position comes from the exact submitted weapon transform");
    expect(near(normalized(novacore::animation::transformDirection(markerWorld, {0.0F, 0.0F, 1.0F})),
                normalized(novacore::animation::transformDirection(renderedWorld, marker.worldForward))),
        "shared socket forward retains the authored marker orientation");
    expect(near(normalized(novacore::animation::transformDirection(markerWorld, {0.0F, 1.0F, 0.0F})),
                normalized(novacore::animation::transformDirection(renderedWorld, marker.worldUp))),
        "shared socket up retains the authored marker orientation");
}

void testDevRangeRenderSceneBuildsExpectedSubmissions() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = {1.0F, 0.0F, 2.0F};
    player.view.yawDegrees = 32.0F;
    player.view.pitchDegrees = -7.0F;
    player.cameraRollDegrees = 12.0F;
    player.hasMovementState = true;
    useFirstPersonCamera(player);
    nemisis::dev::GreyboxCollisionResult collision{};
    collision.grounded = true;
    collision.groundPrimitiveId = "floor_main";
    collision.groundNormal = {0.0F, 1.0F, 0.0F};
    collision.contacts.push_back(nemisis::dev::GreyboxContact{
        "floor_main",
        nemisis::dev::GreyboxPrimitiveKind::Floor,
        nemisis::dev::GreyboxContactRole::Ground,
        {1.0F, 0.0F, 2.0F},
        {0.0F, 1.0F, 0.0F},
        0.0F,
        1.0F,
        0.0F,
        false,
        true,
    });

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{
            &world,
            &targetRange,
            &collision,
            &lookup,
            player,
        });

    expect(frame.camera3D.enabled, "dev range render scene enables 3D camera");
    expect(frame.camera3D.position.x == 1.0F, "dev range render scene copies player x");
    expect(frame.camera3D.position.y > 1.6F && frame.camera3D.position.y < 1.7F, "dev range camera uses eye height");
    expect(frame.camera3D.position.z == 2.0F, "dev range render scene copies player z");
    expect(frame.camera3D.yawDegrees == 32.0F, "dev range render scene copies yaw");
    expect(frame.camera3D.pitchDegrees == -7.0F, "dev range render scene copies pitch");
    expect(frame.camera3D.rollDegrees == player.cameraRollDegrees,
           "world and sky receive the same presented camera roll");
    expect(frame.camera3D.verticalFovDegrees == 74.0F, "dev range render scene uses default FOV");
    expect(frame.lighting.ambientIntensity > 0.33F && frame.lighting.ambientIntensity < 0.35F, "dev range render scene applies lighting profile");
    expect(frame.lighting.sunDirection.y > 0.30F && frame.lighting.sunDirection.y < 0.40F,
           "Dev Range uses a visible low-elevation sun above the horizon");
    expect(frame.lighting.fillIntensity > 0.20F, "dev range lighting applies fill light for imported meshes");
    expect(frame.lighting.rimIntensity > 0.20F, "dev range lighting applies rim light for mesh readability");
    expect(frame.sky.enabled, "dev range render scene enables renderer sky pass");
    expect(stats.skyPassEnabled, "dev range render scene reports active sky pass");

    expect(!world.primitives.empty(), "greybox world fixture has primitives");
    expect(stats.worldBoxCount == (world.primitives.size() - 1U) + targetRange.lanes.size() + 12U, "dev range render scene emits world, lane, asset stage, and pickup pads without duplicate arm proxies");
    expect(frame.worldBoxes.size() == stats.worldBoxCount, "world box count matches frame");
    expect(stats.meshInstanceCount == 35, "first-person scene emits world, target, showcase, weapon, and arms meshes without a duplicate local world model");
    expect(frame.worldMeshes.size() == 35, "frame receives all world and exclusive viewmodel mesh instances");
    expect(stats.skyFallbackMeshCount == 0, "dev range render scene skips legacy skybox mesh while sky pass is active");
    expect(stats.skippedMeshInstanceCount == 0, "dev range render scene skips no mesh when lookup is complete");
    expect(stats.materialFallbackProfileCount == stats.meshInstanceCount, "dev range render scene assigns material fallback profiles to submitted GLB meshes");
    expect(stats.contactShadowCount >= targetRange.lanes.size(), "dev range render scene emits soft shadows for grounded actors and props");
    expect(frame.contactShadows.size() == stats.contactShadowCount, "contact shadow submissions match scene statistics");
    expect(stats.firstPersonMeshCount == 2, "dev range render scene emits weapon and one arms viewmodel mesh for first-person");
    expect(stats.firstPersonBodyPrimitiveCount == 0, "real arms are not overdrawn by hand and forearm proxies");
    expect(stats.firstPersonSocketCount == nemisis::player::kFirstPersonRigSocketCount, "first-person rig exposes all camera, hand, weapon, muzzle, and ejection sockets");
    expect(stats.targetMeshCount == targetRange.lanes.size(), "dev range render scene emits one actor mesh per target lane");
    expect(stats.worldLineCount == 3, "dev range render scene emits aim, ground-normal, and contact lines");
    expect(frame.worldLines.size() == 3, "frame receives world debug lines");

    expect(findMesh(frame, "env_test_arena_kit_01").has_value(), "dev range render scene still submits the arena kit");

    const auto firstPersonRifle = findLastMesh(frame, "wpn_project_rifle_m4a1");
    expect(firstPersonRifle.has_value(), "first-person Project rifle mesh is submitted");
    if (firstPersonRifle.has_value()) {
        expect(firstPersonRifle->position.z > player.position.z + 0.45F, "first-person rifle sits in front of the camera");
        expect(firstPersonRifle->yawDegrees > 31.0F && firstPersonRifle->yawDegrees < 33.0F, "first-person rifle uses normalized Project asset forward axis");
        expect(std::abs(firstPersonRifle->rollDegrees + player.cameraRollDegrees) < 5.0F,
               "rifle stays upright relative to the rolled camera without legacy import correction");
        expect(firstPersonRifle->scale.x > 0.9F && firstPersonRifle->scale.x < 1.1F, "first-person rifle uses normalized Project asset scale");
        expect(firstPersonRifle->material.specularScale > 1.30F, "first-person rifle uses a weapon material fallback profile");
        expect(firstPersonRifle->layer == novacore::render::RenderMeshLayer::ViewModel, "first-person rifle uses isolated viewmodel depth");
    }
    const auto firstPersonArms = findLastMesh(frame, "chr_a1_fp_arms_01");
    expect(firstPersonArms.has_value(), "first-person arms mesh is submitted");
    if (firstPersonArms.has_value()) {
        expect(firstPersonArms->layer == novacore::render::RenderMeshLayer::ViewModel, "first-person arms use isolated viewmodel depth");
    }
}

void testDevRangeRenderSceneMovesWeaponTowardSightlineInAds() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState hipPlayer{};
    hipPlayer.position = world.playerSpawn;
    hipPlayer.view.yawDegrees = 0.0F;
    hipPlayer.view.pitchDegrees = 0.0F;
    hipPlayer.hasMovementState = true;
    hipPlayer.activeWeaponId = "ar_01";
    hipPlayer.activeWeaponClass = nemisis::weapons::WeaponClass::AssaultRifle;
    useFirstPersonCamera(hipPlayer);

    auto adsPlayer = hipPlayer;
    adsPlayer.adsAlpha = 1.0F;

    novacore::render::RenderFrameInfo hipFrame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        hipFrame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, hipPlayer});

    novacore::render::RenderFrameInfo adsFrame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        adsFrame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, adsPlayer});

    const auto hipRifle = findLastMesh(hipFrame, "wpn_project_rifle_m4a1");
    const auto adsRifle = findLastMesh(adsFrame, "wpn_project_rifle_m4a1");
    expect(hipRifle.has_value() && adsRifle.has_value(), "hip and ADS frames submit first-person rifle");
    if (hipRifle.has_value() && adsRifle.has_value()) {
        expect(std::abs(adsRifle->position.x) < std::abs(hipRifle->position.x), "ADS pulls rifle closer to camera centerline");
        expect(adsRifle->position.z < hipRifle->position.z, "ADS pulls rifle slightly closer to the player");
        expect(adsRifle->position.y > hipRifle->position.y, "ADS raises rifle toward eye line");
    }
}

void testDevRangeRenderSceneViewmodelFollowsCameraAngles() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.view.yawDegrees = 47.0F;
    player.view.pitchDegrees = 28.0F;
    player.cameraRollDegrees = 13.0F;
    player.hasMovementState = true;
    player.activeWeaponId = "ar_01";
    useFirstPersonCamera(player);

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, player});

    const auto weapon = findLastMesh(frame, "wpn_project_rifle_m4a1");
    const auto arms = findLastMesh(frame, "chr_a1_fp_arms_01");
    expect(stats.firstPersonViewmodelActive, "camera angles test uses the viewmodel path");
    expect(weapon.has_value() && arms.has_value(), "camera angles test submits weapon and arms meshes");
    if (weapon.has_value() && arms.has_value()) {
        expect(std::abs(weapon->yawDegrees - 47.0F) < 0.01F, "weapon mesh follows camera yaw");
        expect(std::abs(weapon->pitchDegrees + 28.0F) < 0.01F, "weapon mesh converts camera pitch to renderer pitch");
        expect(std::abs(weapon->rollDegrees + 13.0F) < 0.01F, "proper mesh roll uses the opposite sign to camera roll");
        expect(std::abs(arms->yawDegrees - 47.0F) < 0.01F, "arms mesh follows camera yaw");
        expect(std::abs(arms->pitchDegrees + 28.0F) < 0.01F, "arms mesh converts camera pitch to renderer pitch");
        expect(std::abs(arms->rollDegrees + 13.0F) < 0.01F, "proper arms mesh roll uses the opposite sign to camera roll");
    }
}

void testDevRangeRenderSceneAlignsWeaponMeshToCookedMuzzleSocket() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    auto socketCatalog = makeSocketCatalogForFirstPersonWeapon();
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.view.yawDegrees = 0.0F;
    player.view.pitchDegrees = 0.0F;
    player.hasMovementState = true;
    player.activeWeaponId = "ar_01";
    player.activeWeaponClass = nemisis::weapons::WeaponClass::AssaultRifle;
    useFirstPersonCamera(player);

    novacore::render::RenderFrameInfo fallbackFrame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        fallbackFrame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, player});

    novacore::render::RenderFrameInfo socketFrame{};
    nemisis::dev::DevRangeRenderSceneDesc desc{&world, &targetRange, nullptr, &lookup, player};
    desc.meshCatalog = &socketCatalog;
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(socketFrame, desc);

    const auto fallbackRifle = findLastMesh(fallbackFrame, "wpn_project_rifle_m4a1");
    const auto socketRifle = findLastMesh(socketFrame, "wpn_project_rifle_m4a1");
    expect(fallbackRifle.has_value() && socketRifle.has_value(), "socket alignment test submits first-person rifle in both paths");
    expect(stats.firstPersonCookedSocketCount >= 4U, "first-person scene consumes cooked weapon socket nodes");
    expect(stats.firstPersonSocketAlignedMeshCount == 1U, "first-person weapon mesh aligns to cooked muzzle socket");
    expect(stats.firstPersonGripSocketBoundCount == 2U, "first-person hand rig binds to cooked right and left weapon grips");
    expect(stats.firstPersonArmsSocketBoundCount >= 2U, "first-person arms mesh binds to cooked hand sockets instead of floating from a static mount");
    if (fallbackRifle.has_value() && socketRifle.has_value()) {
        expect(socketRifle->position.z > fallbackRifle->position.z + 0.25F, "positive runtime muzzle socket keeps the weapon root behind the barrel and in front of the camera");
        expect(std::abs(socketRifle->yawDegrees - fallbackRifle->yawDegrees) < 0.01F, "socket alignment keeps normalized asset yaw stable");
        expect(std::abs(socketRifle->rollDegrees - fallbackRifle->rollDegrees) < 0.01F, "socket alignment keeps normalized asset roll stable");
    }
}

// Independent quaternion oracle for renderer T * Ry * Rx * Rz * S.
novacore::math::Vec3 worldPoint(const novacore::render::RenderMesh3D& mesh, novacore::math::Vec3 point) {
    constexpr float halfRadians = 3.14159265358979323846F / 360.0F;
    const float y = mesh.yawDegrees * halfRadians;
    const float x = mesh.pitchDegrees * halfRadians;
    const float z = mesh.rollDegrees * halfRadians;
    const auto rotation = novacore::animation::multiply(
        novacore::math::Quat{0.0F, std::sin(y), 0.0F, std::cos(y)},
        novacore::animation::multiply(novacore::math::Quat{std::sin(x), 0.0F, 0.0F, std::cos(x)},
            novacore::math::Quat{0.0F, 0.0F, std::sin(z), std::cos(z)}));
    return novacore::animation::transformPoint(
        novacore::animation::matrixFromTransform({mesh.position, rotation, mesh.scale}), point);
}

void testCookedMuzzleAndGripsFollowRenderedWeaponTransform() {
    novacore::render::Renderer renderer;
    const auto lookup = registerSceneMeshes(renderer);
    const auto catalog = makeSocketCatalogForFirstPersonWeapon();
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targets = nemisis::dev::makeDefaultDevTargetRange();
    const auto* source = catalog.findByAssetId("wpn_project_rifle_m4a1");
    expect(source != nullptr && source->meshData.has_value(), "socket fixture has imported markers");
    if (source == nullptr || !source->meshData.has_value()) {
        return;
    }
    const auto near = [](novacore::math::Vec3 a, novacore::math::Vec3 b) {
        return (a - b).lengthSquared() < 0.0000001F;
    };
    for (const float ads : {0.0F, 1.0F}) {
        nemisis::dev::DevRangePlayerRenderState player{};
        player.position = {3.0F, 2.0F, -5.0F};
        player.view.yawDegrees = 37.0F;
        player.view.pitchDegrees = 19.0F;
        player.cameraRollDegrees = -13.0F;
        player.adsAlpha = ads;
        player.weapon.adsAlpha = ads;
        player.weapon.recoilPitchOffsetDegrees = 3.0F;
        player.weapon.recoilYawOffsetDegrees = 2.0F;
        player.hasAnimationFrame = true;
        useFirstPersonCamera(player);
        novacore::render::RenderFrameInfo fallbackFrame{};
        nemisis::dev::DevRangeRenderSceneDesc desc{&world, &targets, nullptr, &lookup, player};
        // The proxy boxes visualize the mathematical grip targets; they do not
        // prove that the separate skinned hands currently meet those targets.
        desc.showFirstPersonRigDiagnostics = true;
        (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(fallbackFrame, desc);
        desc.meshCatalog = &catalog;
        novacore::render::RenderFrameInfo cookedFrame{};
        (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(cookedFrame, desc);
        const auto fallback = findLastMesh(fallbackFrame, "wpn_project_rifle_m4a1");
        const auto cooked = findLastMesh(cookedFrame, "wpn_project_rifle_m4a1");
        expect(fallback.has_value() && cooked.has_value(), "hip and ADS submit the representative viewmodel");
        if (!fallback.has_value() || !cooked.has_value()) {
            continue;
        }
        const auto muzzle = std::ranges::find_if(source->meshData->nodeMarkers, [](const auto& marker) { return marker.name == "socket_muzzle"; });
        expect(muzzle != source->meshData->nodeMarkers.end(), "cooked fixture contains muzzle");
        if (muzzle != source->meshData->nodeMarkers.end()) {
            expect(near(worldPoint(*cooked, muzzle->worldPosition),
                        worldPoint(*fallback, nemisis::player::FirstPersonRigSocketLayout{}.muzzle)),
                "cooked muzzle reaches the procedural target under yaw, pitch, roll, recoil and ADS scale");
        }
        for (const auto name : {"socket_grip_r", "socket_grip_l"}) {
            const auto grip = std::ranges::find_if(source->meshData->nodeMarkers, [name](const auto& marker) { return marker.name == name; });
            expect(grip != source->meshData->nodeMarkers.end(), "cooked fixture contains required grip");
            if (grip != source->meshData->nodeMarkers.end()) {
                const auto expected = worldPoint(*cooked, grip->worldPosition);
                expect(std::ranges::any_of(cookedFrame.worldBoxes, [&](const auto& box) { return near(box.center, expected); }),
                    "presented hand primitive coincides with the transformed cooked grip without fixing stage counts");
            }
        }
    }
}

void testSharedPresentationUsesActualCookedM4AndOneSnapshot() {
    novacore::render::MeshCatalog catalog;
    for (const auto& [id, relativePath] : std::array{
             std::pair{"wpn_project_rifle_m4a1", "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb"},
             std::pair{"chr_a1_fp_arms_01", "assets/export/gltf/characters/chr_a1_fp_arms_01.glb"}}) {
        novacore::assets::GltfMeshData imported;
        const auto load = novacore::assets::loadGltfMeshData(
            std::filesystem::path(NEMISIS_SOURCE_ROOT) / relativePath, imported);
        expect(load.ok(), "shared presentation imports its actual cooked weapon and arms assets");
        if (!load.ok()) {
            return;
        }
        novacore::assets::AssetRecord record;
        record.id = id;
        record.kind = novacore::assets::AssetKind::Mesh;
        record.cookedPath = relativePath;
        novacore::assets::GltfAssetMetadata metadata;
        metadata.id = id;
        metadata.exportPath = relativePath;
        metadata.scaleMeters = true;
        metadata.runtimeUpAxis = "Y";
        metadata.gameplayForwardAxis = "+Z";
        metadata.license = "original_project_asset";
        expect(catalog.registerImportedGltfAsset(record, metadata, std::move(imported)).isValid(),
            "actual cooked asset registers for shared presentation");
    }
    const auto* weaponSource = catalog.findByAssetId("wpn_project_rifle_m4a1");
    expect(weaponSource != nullptr && weaponSource->meshData.has_value(), "actual M4 has imported marker data");
    if (weaponSource == nullptr || !weaponSource->meshData.has_value()) {
        return;
    }

    novacore::render::Renderer renderer;
    const auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    const auto targets = nemisis::dev::makeDefaultDevTargetRange();
    const nemisis::dev::DevRangeRenderSceneBuilder builder;
    for (int poseIndex = 0; poseIndex < 3; ++poseIndex) {
        nemisis::dev::DevRangePlayerRenderState player;
        player.position = {3.0F, 2.0F, -5.0F};
        player.adsAlpha = poseIndex == 0 ? 0.0F : poseIndex == 1 ? 1.0F : 0.65F;
        player.weapon.adsAlpha = player.adsAlpha;
        player.hasAnimationFrame = true;
        if (poseIndex == 2) {
            player.view.yawDegrees = 37.0F;
            player.view.pitchDegrees = 19.0F;
            player.cameraRollDegrees = -13.0F;
            player.weapon.recoilPitchOffsetDegrees = 3.0F;
            player.weapon.recoilYawOffsetDegrees = -2.0F;
            player.weapon.reloading = true;
            player.weapon.reloadProgress = 0.4F;
            player.weaponSwayOffset = {0.03F, -0.015F, -0.02F};
            player.animation.reloadAlpha = 0.8F;
            player.animation.firstPersonWeaponOffset = {0.01F, -0.02F, 0.025F};
            player.animation.firstPersonWeaponYawAddDegrees = 1.5F;
            player.animation.firstPersonWeaponPitchAddDegrees = -2.0F;
            player.animation.firstPersonWeaponRollAddDegrees = 3.0F;
        }
        useFirstPersonCamera(player);
        nemisis::dev::DevRangeRenderSceneDesc desc{&world, &targets, nullptr, &lookup, player};
        desc.meshCatalog = &catalog;
        const auto presentation = nemisis::dev::evaluateFirstPersonPresentation(desc);
        expect(presentation.weaponAssetId == "wpn_project_rifle_m4a1", "actual M4 owns the evaluated snapshot");
        expect(presentation.muzzleWorld.has_value() && presentation.rightGripWorld.has_value() &&
                presentation.leftGripWorld.has_value(),
            "actual M4 exposes complete muzzle and both grip targets");

        novacore::render::RenderFrameInfo immediate;
        const auto immediateStats = builder.append(immediate, desc);
        desc.firstPersonPresentation = &presentation;
        novacore::render::RenderFrameInfo cached;
        const auto cachedStats = builder.append(cached, desc);
        const auto weapon = findLastMesh(cached, "wpn_project_rifle_m4a1");
        const auto arms = findLastMesh(cached, "chr_a1_fp_arms_01");
        const auto immediateWeapon = findLastMesh(immediate, "wpn_project_rifle_m4a1");
        const auto immediateArms = findLastMesh(immediate, "chr_a1_fp_arms_01");
        expect(weapon.has_value() && arms.has_value() && immediateWeapon.has_value() && immediateArms.has_value(),
            "cached and immediate presentation submit weapon and arms");
        if (!weapon || !arms || !immediateWeapon || !immediateArms) {
            continue;
        }
        const auto renderedWorld = renderedMeshMatrix(*weapon);
        expect(matricesNear(presentation.weaponWorld, renderedWorld),
            "renderer uses the exact final weapon matrix offered to hand IK");
        expect(matricesNear(nemisis::player::firstPersonAttachmentMatrix(presentation.rig.weapon), renderedWorld),
            "attachment conversion matches the renderer model convention");
        expect(matricesNear(renderedMeshMatrix(*immediateWeapon), renderedWorld) &&
                matricesNear(renderedMeshMatrix(*immediateArms), renderedMeshMatrix(*arms)),
            "extracting a cached presentation preserves legacy weapon and arms transforms");
        expect(immediateStats.firstPersonCookedSocketCount == cachedStats.firstPersonCookedSocketCount &&
                immediateStats.firstPersonArmsSocketBoundCount == cachedStats.firstPersonArmsSocketBoundCount &&
                cachedStats.firstPersonSocketAlignedMeshCount == 1U && cachedStats.firstPersonGripSocketBoundCount == 2U,
            "cached presentation preserves socket diagnostics and applies muzzle alignment once");

        for (const auto& marker : weaponSource->meshData->nodeMarkers) {
            const std::optional<novacore::animation::Mat4>* target = nullptr;
            if (marker.name == "socket_muzzle") {
                target = &presentation.muzzleWorld;
            } else if (marker.name == "socket_grip_r") {
                target = &presentation.rightGripWorld;
            } else if (marker.name == "socket_grip_l") {
                target = &presentation.leftGripWorld;
            }
            if (target != nullptr && target->has_value()) {
                expectMarkerFrame(**target, renderedWorld, marker);
            }
        }
        // A frame may select a loadout after the most recent fixed update.
        // Its existing snapshot must stay paired with the already skinned hands.
        desc.player.activeWeaponId = "sidearm_01";
        desc.player.activeWeaponClass = nemisis::weapons::WeaponClass::Sidearm;
        desc.player.weapon.recoilPitchOffsetDegrees = 25.0F;
        desc.player.adsAlpha = 1.0F - player.adsAlpha;
        desc.player.weapon.adsAlpha = desc.player.adsAlpha;
        novacore::render::RenderFrameInfo changedState;
        (void)builder.append(changedState, desc);
        const auto retainedWeapon = findLastMesh(changedState, "wpn_project_rifle_m4a1");
        const auto retainedArms = findLastMesh(changedState, "chr_a1_fp_arms_01");
        expect(retainedWeapon && retainedWeapon->layer == novacore::render::RenderMeshLayer::ViewModel &&
                matricesNear(renderedMeshMatrix(*retainedWeapon), renderedWorld),
            "a cached tick retains its selected M4 and exact pose despite subsequent loadout state changes");
        expect(retainedArms && matricesNear(renderedMeshMatrix(*retainedArms), renderedMeshMatrix(*arms)),
            "cached arms and weapon retain the same presentation snapshot");
        expect(std::ranges::count_if(changedState.worldMeshes, [](const auto& mesh) {
                   return mesh.assetId == "chr_a1_fp_arms_01" && mesh.layer == novacore::render::RenderMeshLayer::ViewModel;
               }) == 1,
            "consuming a shared snapshot emits exactly one arms submission");
    }
}

void testSharedPresentationPreservesAuthoredGripOrientations() {
    const auto catalog = makeSocketCatalogForFirstPersonWeapon(true);
    novacore::render::Renderer renderer;
    const auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    nemisis::dev::DevRangePlayerRenderState player;
    player.view = {28.0F, -17.0F};
    player.cameraRollDegrees = 9.0F;
    player.adsAlpha = 0.7F;
    player.weapon.adsAlpha = player.adsAlpha;
    useFirstPersonCamera(player);
    nemisis::dev::DevRangeRenderSceneDesc desc{&world, nullptr, nullptr, &lookup, player};
    desc.meshCatalog = &catalog;
    const auto presentation = nemisis::dev::evaluateFirstPersonPresentation(desc);
    desc.firstPersonPresentation = &presentation;
    novacore::render::RenderFrameInfo frame;
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, desc);
    const auto weapon = findLastMesh(frame, "wpn_project_rifle_m4a1");
    const auto* source = catalog.findByAssetId("wpn_project_rifle_m4a1");
    expect(weapon && source && source->meshData, "rotated-grip fixture renders its weapon");
    if (!weapon || !source || !source->meshData) {
        return;
    }
    expect(presentation.rightGripWorld.has_value() && presentation.leftGripWorld.has_value(),
        "authored non-canonical grip rotations yield complete transforms");
    for (const auto& marker : source->meshData->nodeMarkers) {
        if (marker.name == "socket_grip_r" && presentation.rightGripWorld) {
            expectMarkerFrame(*presentation.rightGripWorld, renderedMeshMatrix(*weapon), marker);
        } else if (marker.name == "socket_grip_l" && presentation.leftGripWorld) {
            expectMarkerFrame(*presentation.leftGripWorld, renderedMeshMatrix(*weapon), marker);
        }
    }
    const auto invalidCatalog = makeSocketCatalogForFirstPersonWeapon(false, true);
    desc.meshCatalog = &invalidCatalog;
    desc.firstPersonPresentation = nullptr;
    const auto invalidPresentation = nemisis::dev::evaluateFirstPersonPresentation(desc);
    expect(!invalidPresentation.rightGripWorld && !invalidPresentation.leftGripWorld,
        "zero and collinear authored grip bases are rejected as IK targets");
    expect(matricesNear(invalidPresentation.weaponWorld, invalidPresentation.weaponWorld),
        "invalid grip orientation does not contaminate the final weapon matrix with non-finite values");
}

void testDevRangeRenderSceneKeepsCookedWeaponAxes() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState smgPlayer{};
    smgPlayer.position = world.playerSpawn;
    smgPlayer.view.yawDegrees = 0.0F;
    smgPlayer.view.pitchDegrees = 0.0F;
    smgPlayer.activeWeaponId = "smg_01";
    smgPlayer.activeWeaponClass = nemisis::weapons::WeaponClass::Smg;
    useFirstPersonCamera(smgPlayer);

    novacore::render::RenderFrameInfo smgFrame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        smgFrame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, smgPlayer});

    const auto smgMesh = findLastMesh(smgFrame, "wpn_project_smg_fr17");
    expect(smgMesh.has_value(), "SMG first-person Project mesh is submitted");
    if (smgMesh.has_value()) {
        expect(std::abs(smgMesh->yawDegrees) < 1.0F, "SMG uses normalized forward axis without legacy yaw correction");
        expect(std::abs(smgMesh->rollDegrees) < 5.0F, "SMG uses upright normalized roll");
        expect(std::abs(smgMesh->scale.x - 1.15F) < 0.01F, "SMG keeps its asset-specific viewmodel scale");
    }

    auto sidearmPlayer = smgPlayer;
    sidearmPlayer.activeWeaponId = "sidearm_01";
    sidearmPlayer.activeWeaponClass = nemisis::weapons::WeaponClass::Sidearm;

    novacore::render::RenderFrameInfo sidearmFrame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        sidearmFrame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, sidearmPlayer});

    const auto sidearmMesh = findLastMesh(sidearmFrame, "wpn_project_sidearm_glock19");
    expect(sidearmMesh.has_value(), "sidearm first-person Project mesh is submitted");
    if (sidearmMesh.has_value()) {
        expect(std::abs(sidearmMesh->yawDegrees) < 1.0F, "sidearm uses normalized forward axis without legacy yaw correction");
        expect(std::abs(sidearmMesh->rollDegrees) < 5.0F, "sidearm uses upright normalized roll");
        expect(std::abs(sidearmMesh->scale.x - 1.35F) < 0.01F, "sidearm keeps its asset-specific viewmodel scale");
    }
}

void testDevRangeRenderScenePlacesShowcaseAssetsInSpawnView() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.view.yawDegrees = 0.0F;
    player.view.pitchDegrees = 0.0F;
    useFirstPersonCamera(player);

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{
            &world,
            &targetRange,
            nullptr,
            &lookup,
            player,
        });

    expect(stats.meshInstanceCount == 35, "spawn view scene emits expected meshes without the old first-person fullbody T-pose mesh");
    expect(stats.skippedMeshInstanceCount == 0, "spawn view scene has no skipped A2 meshes");
    const auto* backboard = nemisis::dev::findPrimitive(world, "asset_stage_backboard_collision");
    expect(backboard != nullptr, "showcase backboard has a world collider");
    if (backboard) {
        const auto boards = std::ranges::count_if(frame.worldBoxes, [&](const auto& box) {
            return box.center.x == backboard->center.x && box.center.z == backboard->center.z &&
                box.halfExtents.x == backboard->halfExtents.x;
        });
        expect(boards == 1 && backboard->center.y + backboard->halfExtents.y < 1.0F,
               "a single low backboard leaves the standing firing line visible");
    }
    expect(stats.skyPassEnabled, "spawn view uses renderer sky pass");
    expect(frame.sky.enabled, "spawn view frame carries sky pass data");
    expect(stats.firstPersonBodyPrimitiveCount == 0, "spawn view keeps the actual arms without duplicate proxy geometry");
    expect(stats.materialFallbackProfileCount == stats.meshInstanceCount, "spawn view assigns fallback material response to imported meshes");

    const auto operatorMesh = findMesh(frame, "chr_a2_pilot_operator_01");
    const auto carbineMesh = findMesh(frame, "wpn_a2_blackout_carbine_01");
    const auto rifleMesh = findMesh(frame, "wpn_a2_modular_rifle_01");
    const auto sidearmMesh = findMesh(frame, "wpn_a2_striker_sidearm_01");
    const auto heroMesh = findMesh(frame, "prop_a2_range_hero_01");
    const auto projectCharacterMesh = findMesh(frame, "chr_project_male1");
    const auto projectRifleMesh = findMesh(frame, "wpn_project_rifle_m4a1");
    const auto projectSmgMesh = findMesh(frame, "wpn_project_smg_fr17");
    const auto projectSidearmMesh = findMesh(frame, "wpn_project_sidearm_glock19");

    expect(operatorMesh.has_value(), "A2 operator mesh is submitted");
    expect(carbineMesh.has_value(), "A2 carbine mesh is submitted");
    expect(rifleMesh.has_value(), "A2 rifle mesh is submitted");
    expect(sidearmMesh.has_value(), "A2 sidearm mesh is submitted");
    expect(heroMesh.has_value(), "A2 hero prop mesh is submitted");
    expect(projectCharacterMesh.has_value(), "Project character mesh is submitted");
    expect(!findMesh(frame, "env_project_skybox1").has_value(), "Project skybox GLB mesh is replaced by renderer sky pass");
    expect(projectRifleMesh.has_value(), "Project rifle mesh is submitted");
    expect(projectSmgMesh.has_value(), "Project SMG mesh is submitted");
    expect(projectSidearmMesh.has_value(), "Project sidearm mesh is submitted");

    if (operatorMesh.has_value()) {
        expect(operatorMesh->position.z > world.playerSpawn.z + 5.0F && operatorMesh->position.z < world.playerSpawn.z + 8.5F, "A2 operator starts in front of spawn");
        expect(operatorMesh->position.x > -4.0F && operatorMesh->position.x < -1.0F, "A2 operator is inside initial horizontal view");
        expect(operatorMesh->scale.y > 1.0F, "A2 operator is scaled for visible review");
    }
    if (carbineMesh.has_value() && rifleMesh.has_value() && sidearmMesh.has_value()) {
        expect(carbineMesh->position.y > 1.0F, "A2 carbine is raised on the review rack");
        expect(rifleMesh->position.y > 1.0F, "A2 rifle is raised on the review rack");
        expect(sidearmMesh->position.y > 1.0F, "A2 sidearm is raised on the review rack");
        expect(carbineMesh->position.z > world.playerSpawn.z + 4.5F && sidearmMesh->position.z > world.playerSpawn.z + 4.5F, "A2 weapons start in front of spawn");
    }
    if (heroMesh.has_value()) {
        expect(heroMesh->position.z > world.playerSpawn.z + 7.5F, "A2 hero prop anchors the visible asset stage");
    }
    if (projectCharacterMesh.has_value() && projectRifleMesh.has_value() && projectSmgMesh.has_value() && projectSidearmMesh.has_value()) {
        expect(projectCharacterMesh->material.saturationScale < 0.90F, "Project character uses a desaturated fabric/body fallback material profile");
        expect(projectRifleMesh->material.specularScale > 1.30F, "Project rifle uses a boosted weapon fallback material profile");
        expect(
            std::any_of(
                frame.worldMeshes.begin(),
                frame.worldMeshes.end(),
                [&world](const novacore::render::RenderMesh3D& mesh) {
                    return mesh.assetId == "chr_project_male1" &&
                        mesh.position.z > world.playerSpawn.z + 5.0F &&
                        mesh.position.x < -6.5F;
                }),
            "Project character starts in the visible asset stage");
        expect(projectRifleMesh->position.y > 0.9F, "Project rifle is raised on the review rack");
        expect(projectSmgMesh->position.y > 0.9F, "Project SMG is raised on the review rack");
        expect(projectSidearmMesh->position.y > 0.8F, "Project sidearm is raised on the review rack");
    }
}

void testDevRangeRenderSceneHidesLocalWorldBodyWhenCameraRigIsActive() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState worldBodyPlayer{};
    worldBodyPlayer.position = world.playerSpawn;
    worldBodyPlayer.view.yawDegrees = 12.0F;
    worldBodyPlayer.hasMovementState = true;

    auto cameraRigPlayer = worldBodyPlayer;
    cameraRigPlayer.hasCameraRig = true;
    cameraRigPlayer.cameraPosition = world.playerSpawn + novacore::math::Vec3{0.0F, 1.68F, 0.0F};
    cameraRigPlayer.cameraView.yawDegrees = 12.0F;
    cameraRigPlayer.cameraView.pitchDegrees = -2.0F;

    novacore::render::RenderFrameInfo worldBodyFrame{};
    const auto worldBodyStats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        worldBodyFrame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, worldBodyPlayer});

    novacore::render::RenderFrameInfo cameraRigFrame{};
    const auto cameraRigStats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        cameraRigFrame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, cameraRigPlayer});

    expect(worldBodyStats.localWorldModelActive, "world presentation enables the local third-person model");
    const auto localBody = findLastMesh(worldBodyFrame, nemisis::dev::kLocalPlayerBodyAssetId);
    expect(localBody.has_value(), "external view uses the explicitly selected Project character");
    if (localBody.has_value()) {
        expect(localBody->mesh.index == lookup.at(std::string(nemisis::dev::kLocalPlayerBodyResourceId)).index,
            "player body uses its own animated resource handle");
        expect(localBody->mesh.index != lookup.at(std::string(nemisis::dev::kLocalPlayerBodyAssetId)).index,
            "static showcase and targets cannot share the local animated handle");
        expect(localBody->scale.y == 1.0F && localBody->position.y == worldBodyPlayer.position.y,
            "selected metre-scale character keeps its grounded feet pivot");
    }
    expect(!worldBodyStats.firstPersonViewmodelActive, "world presentation does not submit a first-person viewmodel");
    expect(worldBodyStats.firstPersonMeshCount == 0U, "world presentation has no first-person weapon or arms meshes");
    expect(worldBodyStats.firstPersonBodyPrimitiveCount == 0U, "world presentation has no camera-linked arm primitives");
    expect(cameraRigStats.firstPersonViewmodelActive, "camera rig enables the first-person viewmodel");
    expect(!cameraRigStats.localWorldModelActive, "camera rig suppresses the duplicate local world model");
    expect(cameraRigStats.firstPersonMeshCount == 2U, "camera rig submits one weapon and one arms viewmodel mesh");
    expect(cameraRigStats.meshInstanceCount == worldBodyStats.meshInstanceCount + 1U, "exclusive first-person weapon and arms replace the single local world body");
    expect(cameraRigFrame.camera3D.position.y > world.playerSpawn.y + 1.60F, "camera rig still drives the render camera eye height");
}

void testDevRangeRenderSceneRigsFirstPersonBodyForLookDown() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.hasMovementState = true;
    player.hasCameraRig = true;
    player.cameraPosition = world.playerSpawn + novacore::math::Vec3{0.0F, 1.66F, 0.0F};
    player.cameraView.yawDegrees = 0.0F;
    player.cameraView.pitchDegrees = -55.0F;
    player.activeWeaponId = "ar_01";
    player.activeWeaponClass = nemisis::weapons::WeaponClass::AssaultRifle;
    player.adsAlpha = 0.0F;
    player.animation.firstPersonBodyOffset = {0.0F, -0.04F, 0.02F};
    player.animation.firstPersonBodyPitchDegrees = -2.0F;
    player.hasAnimationFrame = true;

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, player});

    const auto firstPersonArms = findLastMesh(frame, "chr_a1_fp_arms_01");
    const auto firstPersonWeapon = findLastMesh(frame, "wpn_project_rifle_m4a1");
    expect(stats.firstPersonMeshCount == 2, "look-down first-person rig keeps arms and weapon mesh submissions");
    expect(stats.firstPersonBodyPrimitiveCount == 0, "look-down does not place diagnostic torso and arm boxes in front of the actual viewmodel");
    expect(stats.firstPersonSocketCount == nemisis::player::kFirstPersonRigSocketCount, "look-down first-person rig keeps socket map live for camera-linked viewmodel placement");
    expect(firstPersonArms.has_value(), "look-down first-person arms mesh is submitted");
    expect(firstPersonWeapon.has_value(), "look-down first-person weapon mesh is submitted");
    expect(
        std::none_of(
            frame.worldMeshes.begin(),
            frame.worldMeshes.end(),
            [&frame](const novacore::render::RenderMesh3D& mesh) {
                const float dx = mesh.position.x - frame.camera3D.position.x;
                const float dz = mesh.position.z - frame.camera3D.position.z;
                return mesh.assetId == "chr_project_male1" &&
                    ((dx * dx) + (dz * dz)) < 0.75F &&
                    mesh.position.y < frame.camera3D.position.y - 1.0F &&
                    mesh.position.y > frame.camera3D.position.y - 3.0F;
            }),
        "look-down first-person rig no longer submits the full T-pose character mesh under the camera");
    if (firstPersonArms.has_value() && firstPersonWeapon.has_value()) {
        expect(firstPersonArms->position.y < frame.camera3D.position.y, "first-person arms stay below the camera while looking down");
        expect(firstPersonWeapon->position.y < frame.camera3D.position.y, "first-person weapon stays below the camera while looking down");
        expect(firstPersonArms->position.z > firstPersonWeapon->position.z - 1.2F, "first-person arms are socket-bound near the held weapon instead of left at the old static mount");
    }
}

void testFirstPersonArmsHaveOnePresentationOwner() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targets = nemisis::dev::makeDefaultDevTargetRange();
    nemisis::dev::DevRangePlayerRenderState player;
    player.position = world.playerSpawn;
    useFirstPersonCamera(player);
    player.movementTech.gravityInvertersActive = true;
    player.movementTech.wallRunArmTriggerPressed = true;
    nemisis::movement::triggerDoubleJumpPlatform(player.movementTech, {10,0,4});
    player.movementTech.energyPlatformPreviousCenter = {10,.3F,4};
    player.movementTech.mantleReachTriggered = true;
    player.movementTech.mantleClimbTriggered = true;
    player.movementTech.mantleTargetPosition = {8,1,2};
    nemisis::dev::DevRangeRenderSceneDesc desc{&world, &targets, nullptr, &lookup, player};
    desc.showWorldDebugLines = true;
    const auto countArms = [](const auto& frame) {
        return std::ranges::count_if(frame.worldMeshes, [](const auto& mesh) {
            return mesh.assetId == "chr_a1_fp_arms_01" && mesh.layer == novacore::render::RenderMeshLayer::ViewModel;
        });
    };
    novacore::render::RenderFrameInfo frame;
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, desc);
    expect(countArms(frame) == 1, "wallrun, throw and mantle effects cannot add copies of the entire arms mesh");
    expect(stats.firstPersonBodyPrimitiveCount == 0U, "visible arms have no duplicate body/hand proxy geometry by default");
    expect(std::ranges::any_of(frame.lightImpulses, [&](const auto& light) {
        return (light.center - player.movementTech.energyPlatformCenter).lengthSquared() < .000001F;
    }), "the emitter remains visible independently of the arms");
    expect(std::ranges::any_of(frame.worldBoxes, [](const auto& box) {
        return (box.center - novacore::math::Vec3{8,1.08F,2}).lengthSquared() < .000001F;
    }), "mantle target visual effect remains");
    desc.showFirstPersonRigDiagnostics = true;
    novacore::render::RenderFrameInfo diagnostic;
    const auto diagnosticStats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(diagnostic, desc);
    expect(countArms(diagnostic) == 1 && diagnosticStats.firstPersonBodyPrimitiveCount == 4U,
        "explicit rig diagnostics visualize targets without another arm mesh");
    desc.showFirstPersonRigDiagnostics = false;
    lookup.erase("chr_a1_fp_arms_01");
    novacore::render::RenderFrameInfo fallback;
    const auto fallbackStats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(fallback, desc);
    expect(countArms(fallback) == 0 && fallbackStats.firstPersonBodyPrimitiveCount == 4U,
        "missing arms retain the existing safe procedural fallback");
}

void testHoloStepRendersWithoutDiagnostics() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    const nemisis::dev::MeshResourceLookup meshes{};
    nemisis::dev::DevRangeRenderSceneDesc desc{};
    desc.greyboxWorld = &world;
    desc.meshResources = &meshes;
    desc.showWorldDebugLines = false;
    auto& step = desc.player.movementTech;
    step.energyPlatformSeconds = nemisis::movement::kEnergyPlatformCueSeconds - 1.F / 60.F;
    step.energyPlatformPreviousCenter = {6.0F, 2.0F, 3.0F};
    step.energyPlatformCenter = {6.1F, 1.6F, 3.0F};
    step.energyPlatformInFlight = true;
    nemisis::dev::DevRangeRenderSceneBuilder builder;
    novacore::render::RenderFrameInfo flight;
    (void)builder.append(flight, desc);
    expect(std::ranges::any_of(flight.lightImpulses, [&](const auto& light) {
        return (light.center - step.energyPlatformCenter).lengthSquared() < .000001F;
    }), "normal play draws the flying emitter at its simulated position");
    expect(std::ranges::any_of(flight.worldLines, [&](const auto& line) {
        return (line.start - step.energyPlatformPreviousCenter).lengthSquared() < .000001F &&
            (line.end - step.energyPlatformCenter).lengthSquared() < .000001F;
    }), "flight trail joins consecutive fixed-tick positions");
    desc.atmosphereSeconds = 4.5F / 60.F;
    novacore::render::RenderFrameInfo halfway;
    (void)builder.append(halfway, desc);
    expect(std::ranges::any_of(halfway.lightImpulses, [&](const auto& light) {
        const auto middle = (step.energyPlatformCenter + step.energyPlatformPreviousCenter) * .5F;
        return (light.center - middle).lengthSquared() < .000001F;
    }), "flight follows the fractional fixed step without moving the meshes");
    step.energyPlatformInFlight = false;
    step.energyPlatformSeconds = .23F;
    step.energyPlatformCenter = {6.2F, 1.1F, 3.0F};
    novacore::render::RenderFrameInfo contact;
    (void)builder.append(contact, desc);
    expect(std::ranges::any_of(contact.lightImpulses, [&](const auto& light) {
        return (light.center - step.energyPlatformCenter).lengthSquared() < .000001F;
    }) && contact.worldLines.size() > flight.worldLines.size(), "a deployed rim surrounds the boot contact");
    step.energyPlatformSeconds = 0;
    novacore::render::RenderFrameInfo expired;
    (void)builder.append(expired, desc);
    expect(expired.lightImpulses.size() < contact.lightImpulses.size() &&
        expired.worldBoxes.size() == contact.worldBoxes.size(), "the expired step leaves no platform");
}

void testDevRangeRenderSceneDrawsSocketDrivenShotFeedback() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.hasMovementState = true;
    player.hasCameraRig = true;
    player.cameraPosition = world.playerSpawn + novacore::math::Vec3{0.0F, 1.66F, 0.0F};
    player.cameraView.yawDegrees = 0.0F;
    player.cameraView.pitchDegrees = -4.0F;
    player.activeWeaponId = "ar_01";
    player.activeWeaponClass = nemisis::weapons::WeaponClass::AssaultRifle;
    player.weapon.weaponId = "ar_01";
    player.weapon.shotIndex = 2;
    player.animation.fireAlpha = 1.0F;
    player.hasAnimationFrame = true;
    const auto impact = targetRange.lanes[1].target.position;
    player.shotFeedback = nemisis::dev::FirstPersonShotFeedback{"ar_01", 2U, impact, true, false};

    nemisis::dev::DevRangeRenderSceneDesc desc{&world, &targetRange, nullptr, &lookup, player};
    desc.showWorldDebugLines = false;
    float priorEnergy = 1.0F;
    float priorWidth = 1.0F;
    for (const float age : {0.0F, 2.0F / 60.0F}) {
        desc.player.weapon.timeSinceLastShotSeconds = age;
        novacore::render::RenderFrameInfo frame{};
        const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, desc);

        expect(stats.firstPersonFeedbackPrimitiveCount == 3U && frame.lightImpulses.size() == 3U,
               "a shot submits two muzzle impulses and one ejection impulse");
        if (frame.lightImpulses.size() == 3U) {
            const auto& flash = frame.lightImpulses.front();
            const auto& ejection = frame.lightImpulses.back();
            expect(flash.halfExtents.x <= 0.018F && flash.halfExtents.x < priorWidth &&
                   flash.emission[3] > 0.0F && flash.emission[3] < priorEnergy &&
                   ejection.halfExtents.x <= 0.009F && ejection.emission[3] < flash.emission[3],
                   "the muzzle contracts and fades and the ejection impulse is smaller and dimmer");
            priorEnergy = flash.emission[3];
            priorWidth = flash.halfExtents.x;
        }
        expect(stats.hitFeedbackLineCount == 1U, "a frame after multiple ticks still shows the shot trace");
        expect(std::ranges::any_of(frame.worldLines, [impact](const auto& line) {
            return (line.end - impact).lengthSquared() < 1e-9F;
        }), "the retained trace still ends at the simulation hit");
    }

    const auto sparksAtImpact = [&](float age, bool eliminated, bool hit) {
        desc.player.weapon.timeSinceLastShotSeconds = age;
        desc.player.shotFeedback->eliminated = eliminated;
        desc.player.shotFeedback->hit = hit;
        novacore::render::RenderFrameInfo frame{};
        (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, desc);
        return std::ranges::count_if(frame.worldLines, [impact](const auto& line) {
            return (line.start - impact).lengthSquared() < 0.25F && (line.end - impact).lengthSquared() < 0.25F;
        });
    };
    desc.player.weapon.timeSinceLastShotSeconds = 0.055F;
    novacore::render::RenderFrameInfo traceOnlyFrame{};
    const auto traceOnly = nemisis::dev::DevRangeRenderSceneBuilder{}.append(traceOnlyFrame, desc);
    expect(traceOnly.firstPersonFeedbackPrimitiveCount == 0U && traceOnlyFrame.lightImpulses.empty() &&
           traceOnly.hitFeedbackLineCount == 1U, "the flash expires at 50 ms while the trace stays valid");
    expect(sparksAtImpact(0.08F, false, true) == 4 && sparksAtImpact(0.08F, true, true) == 6,
        "normal and finishing impacts have distinct bounded bursts after the muzzle flash");
    expect(sparksAtImpact(0.14F, true, true) == 0 && sparksAtImpact(0.02F, false, false) == 0,
        "expired impacts and missed shots emit no sparks");
    desc.player.shotFeedback->hit = true;
    desc.player.weapon.timeSinceLastShotSeconds = 0.075F;
    novacore::render::RenderFrameInfo expiredFrame{};
    const auto expired = nemisis::dev::DevRangeRenderSceneBuilder{}.append(expiredFrame, desc);
    expect(expired.firstPersonFeedbackPrimitiveCount == 0U && expired.hitFeedbackLineCount == 0U,
           "expired feedback never follows the longer animation kick");

    desc.player.weapon.weaponId = "sidearm_01";
    desc.player.weapon.timeSinceLastShotSeconds = 0.0F;
    desc.player.weapon.shotIndex = 0U;
    novacore::render::RenderFrameInfo switchedFrame{};
    const auto switched = nemisis::dev::DevRangeRenderSceneBuilder{}.append(switchedFrame, desc);
    expect(switched.firstPersonFeedbackPrimitiveCount == 0U && switchedFrame.lightImpulses.empty() &&
           switched.hitFeedbackLineCount == 0U,
           "a fresh weapon does not inherit the previous muzzle flash, tracer or hit");

    desc.player.weapon.shotIndex = 2U;
    novacore::render::RenderFrameInfo holsteredFrame{};
    const auto holstered = nemisis::dev::DevRangeRenderSceneBuilder{}.append(holsteredFrame, desc);
    expect(holstered.firstPersonFeedbackPrimitiveCount == 0U && holstered.hitFeedbackLineCount == 0U,
           "a saved shot index on another weapon cannot create muzzle or impact feedback");

    desc.player.shotFeedback = nemisis::dev::FirstPersonShotFeedback{"sidearm_01", 2U, impact, false, false};
    novacore::render::RenderFrameInfo newShotFrame{};
    const auto newShot = nemisis::dev::DevRangeRenderSceneBuilder{}.append(newShotFrame, desc);
    expect(newShot.firstPersonFeedbackPrimitiveCount > 0U && newShot.hitFeedbackLineCount == 1U,
           "a real sidearm shot with the same index creates a flash and its own miss trace");

    desc.player.shotFeedback.reset();
    desc.player.predictedShot = std::pair{std::string("sidearm_01"), 2U};
    desc.player.activeWeaponId = "sidearm_01";
    novacore::render::RenderFrameInfo noTraceFrame{};
    const auto predicted = nemisis::dev::DevRangeRenderSceneBuilder{}.append(noTraceFrame, desc);
    expect(predicted.firstPersonFeedbackPrimitiveCount > 0U && predicted.hitFeedbackLineCount == 0U,
           "a predicted shot shows muzzle feedback without inventing a trace");
}

void testDevRangeRenderSceneDrawsLanePressure() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();
    targetRange.lanes[1].pressure01 = 0.82F;
    targetRange.lanes[1].threatSeconds = 1.4F;
    targetRange.lanes[1].pressureActive = true;

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.view.yawDegrees = 0.0F;
    player.view.pitchDegrees = 0.0F;
    useFirstPersonCamera(player);

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, player});

    expect(stats.activeLanePressurePrimitiveCount == 3U, "lane pressure emits ring, beam, and threat line");
    expect(stats.worldBoxCount == (world.primitives.size() - 1U) + targetRange.lanes.size() + 14U, "lane pressure adds two world-box primitives");
    expect(stats.worldLineCount == 2U, "lane pressure adds one threat line plus aim line");
}

void testDevRangeRenderSceneAcceptsSpeedClearTargetLayout() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDevTargetRangeForDrillVariant(nemisis::dev::DevRangeDrillVariant::SpeedClear);

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.view.yawDegrees = 0.0F;
    player.view.pitchDegrees = 0.0F;
    useFirstPersonCamera(player);

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{&world, &targetRange, nullptr, &lookup, player});

    expect(targetRange.lanes.size() == 5U, "speed-clear drill configures five target lanes");
    expect(stats.targetMeshCount == targetRange.lanes.size(), "render scene emits one actor mesh per speed-clear target lane");
    expect(stats.worldBoxCount >= targetRange.lanes.size(), "render scene emits lane target boxes for speed-clear layout");
    expect(nemisis::dev::activeTargetLane(targetRange) != nullptr, "speed-clear target layout exposes an active lane");
}

void testReusingAuthoredSceneDraws() {
    using namespace nemisis::dev;
    using novacore::render::RenderFrameInfo;
    using novacore::render::RenderMesh3D;
    using novacore::world::WorldMeshInstance;
    constexpr auto id = "env_aur_arcade_repeated_long_name";
    const auto key = nemisis::world::authoredMeshResourceId(id);
    GreyboxWorld world{};
    world.authored = true;
    world.id = "aurelia-study";
    auto& objects = world.authoredMeshes.instances;
    objects = {
        {"one", "One", {-4, 0, 0}, WorldMeshInstance{id}},
        {"two", "Two", {6, 0, 0}, WorldMeshInstance{id}},
        {"aur-erba-01", "Grass", {0, 0.022F, 2}, WorldMeshInstance{"env_aur_erba_2m"}},
    };
    MeshResourceLookup lookup;
    lookup[key] = {2, 1};
    lookup[nemisis::world::authoredMeshResourceId("env_aur_erba_2m")] = {3, 1};
    std::vector<RenderMesh3D> scratch;
    scratch.reserve(32);
    scratch.resize(5);
    scratch[0].surfaceRippleSeconds = 4;
    scratch[1].castsShadow = false;
    scratch[1].materialBinding.textureBound = true;
    const auto* storage = scratch.data();
    DevRangeRenderSceneDesc desc{};
    desc.greyboxWorld = &world;
    desc.meshResources = &lookup;
    desc.authoredDrawScratch = &scratch;
    const DevRangeRenderSceneBuilder builder;
    RenderFrameInfo first{};
    (void)builder.append(first, desc);
    const auto& draws = first.worldMeshes;
    expect(draws.size() == 3 && draws.data() == storage && draws[0].assetId == id &&
           draws[0].surfaceRippleSeconds == -1 && draws[1].position.x == 6 &&
           draws[1].castsShadow && !draws[1].materialBinding.textureBound && draws[2].mesh.index == 3,
           "authored placements reuse contiguous storage but discard the old tail and stale flags");

    scratch.swap(first.worldMeshes);
    lookup.erase(key);
    RenderFrameInfo missing{};
    (void)builder.append(missing, desc);
    expect(missing.worldMeshes.size() == 1 && missing.worldMeshes[0].mesh.index == 3,
           "lost resource removes both adjacent placements without hiding the next resource");

    scratch.swap(missing.worldMeshes);
    lookup[key] = {2, 8};
    objects[1].position.x = 11;
    std::get<WorldMeshInstance>(objects[0].data).rotationDegrees.y = 95;
    objects[2].position.z = 500;
    RenderFrameInfo restored{};
    (void)builder.append(restored, desc);
    expect(restored.worldMeshes.size() == 2 && restored.worldMeshes[0].mesh.generation == 8 &&
           restored.worldMeshes[0].yawDegrees == 95 && restored.worldMeshes[1].position.x == 11,
           "fresh transform, resource generation and grass distance win over a previous frame");

    scratch.swap(restored.worldMeshes);
    objects.clear();
    RenderFrameInfo prefixed{};
    prefixed.worldMeshes.emplace_back().assetId = "external-draw";
    (void)builder.append(prefixed, desc);
    expect(prefixed.worldMeshes.size() == 1 && prefixed.worldMeshes[0].assetId == "external-draw" &&
           scratch.size() == 2, "an existing draw prefix is never replaced by scratch storage");
    RenderFrameInfo empty{};
    (void)builder.append(empty, desc);
    expect(empty.worldMeshes.empty(), "empty map after hot reload cannot replay a previous scene");
}

void testPrototypeSelectsPropLodPerInstance() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto& map = nemisis::dev::kPrototypeMaps.front();
    for (const auto id : {map.core, map.detail, map.propNear, map.propFar, map.sky, map.nightSky, map.nightFixtures})
        lookup[std::string(id)] = lookup.at("map_facility_trim_01");
    nemisis::dev::GreyboxWorld world{};
    world.prototype = &map;
    world.propPositions = {{0,0,2}, {0,0,24}};
    const auto vaultId = nemisis::dev::kNysaSampleVaultAsset;
    lookup[std::string(vaultId)] = lookup.at("map_facility_trim_01");
    world.models.push_back({vaultId, vaultId, {2,0,9}, 2.5F, 180.0F});
    nemisis::dev::DevRangeRenderSceneDesc desc{};
    desc.greyboxWorld = &world;
    desc.meshResources = &lookup;
    novacore::render::RenderFrameInfo frame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, desc);
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
    const auto vault = std::ranges::find(frame.worldMeshes, vaultId, &novacore::render::RenderMesh3D::assetId);
    expect(vault != frame.worldMeshes.end() && vault->geometryLodHeightMeters == 2.5F && vault->yawDegrees == 180.0F,
           "the vault forwards its placed orientation and authored height for native index LOD selection");
#endif
    const auto sky = std::ranges::find(frame.worldMeshes, map.sky, &novacore::render::RenderMesh3D::assetId);
    expect(sky != frame.worldMeshes.end() && !sky->castsShadow && !sky->receivesShadow &&
        sky->scale.x > 220.F && (sky->position - frame.camera3D.position).lengthSquared() < 0.0001F,
        "camera-centred sky is behind the map and excluded from shadow rendering");
    expect(std::ranges::count_if(frame.worldMeshes, [&](const auto& item) {
        return item.assetId == map.propNear && item.position.z == 2;
    }) == 1, "near prop gets the high-detail geometry at its authored base");
    expect(std::ranges::count_if(frame.worldMeshes, [&](const auto& item) {
        return item.assetId == map.propFar && item.position.z == 24;
    }) == 1, "far prop keeps its silhouette using the low-detail resource");
    world.night = true;
    world.lights = {{{2,3,4}, 6, {1,.5F,.25F}, 32}};
    novacore::render::RenderFrameInfo nightFrame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(nightFrame, desc);
    expect(std::ranges::any_of(nightFrame.worldMeshes, [&](const auto& item) { return item.assetId == map.nightSky; })
        && std::ranges::any_of(nightFrame.worldMeshes, [&](const auto& item) { return item.assetId == map.nightFixtures; })
        && nightFrame.lighting.ambientIntensity < frame.lighting.ambientIntensity,
        "night switches the backdrop, practical fixtures and environmental illumination together");
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    expect(nightFrame.lighting.pointLightCount == 1 && nightFrame.lighting.pointLights[0].intensity == 32.F &&
        nightFrame.lighting.keyRadiance.z > nightFrame.lighting.keyRadiance.x,
        "moonlight and physically positioned warm emitters reach the material frame");
#endif
}

void testOuterFacilitySubmitsBoundedPresentation() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createOuterFacilityWorld();
    const auto targets = nemisis::dev::makeOuterFacilityTargets();
    nemisis::dev::DevRangeRenderSceneDesc desc{};
    desc.greyboxWorld = &world;
    desc.targetRange = &targets;
    desc.meshResources = &lookup;
    desc.player.position = world.playerSpawn;
    novacore::render::RenderFrameInfo frame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, desc);
    expect(std::ranges::count_if(frame.worldMeshes, [](const auto& mesh) {
        return mesh.assetId == "prop_range_foliage_01" && !mesh.castsShadow;
    }) == 4, "facility uses four shadow-free foliage clusters");
    expect(std::ranges::count_if(frame.worldMeshes, [](const auto& mesh) {
        return mesh.assetId == "map_facility_grove_01" && !mesh.castsShadow;
    }) == 4, "facility uses four batched six-tree groves");
    expect(std::ranges::count_if(frame.worldMeshes, [](const auto& mesh) {
        return mesh.assetId == "map_facility_trim_01" && !mesh.castsShadow && mesh.receivesShadow;
    }) == 1, "facility submits the batched yard once and allows roof shadows on its cladding");
    expect(std::ranges::none_of(frame.worldMeshes, [](const auto& mesh) {
        return mesh.assetId == "env_test_arena_kit_01";
    }), "facility excludes the Dev Range showcase arena");
    expect(frame.worldBoxes.size() <= 48, "facility box budget remains bounded");
    lookup.erase("map_facility_grove_01");
    novacore::render::RenderFrameInfo groveFallback{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(groveFallback, desc);
    expect(groveFallback.worldBoxes.size() == frame.worldBoxes.size() + 24,
           "missing grove resource renders its collision trunks as fallback");
    lookup.erase("prop_range_foliage_01");
    novacore::render::RenderFrameInfo fallback{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(fallback, desc);
    expect(std::ranges::count_if(fallback.worldBoxes, [](const auto& box) {
        return !box.castsShadow && !box.receivesShadow && box.center.y == 0.34F;
    }) == 4, "facility foliage has four bounded visual fallbacks");
}

void testFoliagePlacementAndFallback() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    nemisis::dev::DevRangeRenderSceneDesc desc{};
    desc.greyboxWorld = &world;
    desc.meshResources = &lookup;
    novacore::render::RenderFrameInfo frame{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, desc);
    const auto foliage = std::ranges::find_if(frame.worldMeshes, [](const auto& mesh) {
        return mesh.assetId == "prop_range_foliage_01";
    });
    expect(foliage != frame.worldMeshes.end(), "foliage cluster is submitted");
    if (foliage != frame.worldMeshes.end()) {
        expect(foliage->position.x == 12.0F && foliage->position.z == -9.0F &&
            !foliage->castsShadow && !foliage->receivesShadow, "cluster stays on the side without shadow cost");
    }
    lookup.erase("prop_range_foliage_01");
    novacore::render::RenderFrameInfo fallback{};
    (void)nemisis::dev::DevRangeRenderSceneBuilder{}.append(fallback, desc);
    const auto fallbackBox = std::ranges::find_if(fallback.worldBoxes, [](const auto& box) {
        return box.center.x == 12.0F && box.center.z == -9.0F && !box.castsShadow && !box.receivesShadow;
    });
    expect(fallbackBox != fallback.worldBoxes.end(), "missing foliage handle retains a bounded visible landmark");
}

void testDevRangeRenderSceneCountsMissingMeshHandles() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    lookup.erase("wpn_project_rifle_m4a1");
    lookup.erase("wpn_a2_modular_rifle_01");
    lookup.erase("chr_a1_fp_arms_01");
    lookup.erase("chr_dev_arms_a");

    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();
    targetRange.lanes[1].target.eliminated = true;

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.view.yawDegrees = 180.0F;
    useFirstPersonCamera(player);

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{
            &world,
            &targetRange,
            nullptr,
            &lookup,
            player,
        });

    expect(stats.meshInstanceCount == 31, "dev range render scene still emits available static, A2, Project, and target lane meshes");
    expect(frame.worldMeshes.size() == 31, "frame mesh count drops missing weapon, arms, and first-person T-pose body handles");
    expect(stats.skippedMeshInstanceCount == 6, "dev range render scene counts missing showcase, primary, fallback, and first-person arm handles");
    expect(stats.materialFallbackProfileCount == stats.meshInstanceCount, "missing handles do not count material fallback profiles for skipped meshes");
    expect(stats.firstPersonMeshCount == 0, "first-person mesh stats reports no valid arms or weapon when those handles are missing");
    expect(stats.firstPersonBodyPrimitiveCount == 4, "first-person rig primitives still render hands and forearms when mesh handles are missing");
    expect(stats.worldLineCount == 1, "dev range render scene still emits aim line without collision sample");
}

void testDevRangeRenderSceneKeepsSkyboxMeshFallbackWhenSkyPassDisabled() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();

    nemisis::dev::DevRangePlayerRenderState player{};
    player.position = world.playerSpawn;
    player.view.yawDegrees = 90.0F;

    nemisis::dev::DevRangeRenderSceneDesc desc{
        &world,
        &targetRange,
        nullptr,
        &lookup,
        player,
    };
    desc.sky.enabled = false;

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, desc);

    expect(!frame.sky.enabled, "disabled sky pass propagates to the render frame");
    expect(!stats.skyPassEnabled, "disabled sky pass is reported in scene stats");
    expect(stats.skyFallbackMeshCount == 1, "legacy skybox mesh is used as a controlled fallback");
    expect(findMesh(frame, "env_project_skybox1").has_value(), "legacy Project skybox mesh is submitted only as fallback");
    expect(stats.materialFallbackProfileCount == stats.meshInstanceCount, "fallback sky mesh still receives material fallback profile data");
}

void testDevRangeRenderSceneHandlesMissingInputs() {
    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(frame, {});

    expect(!frame.camera3D.enabled, "dev range render scene leaves camera disabled without world/input");
    expect(frame.worldBoxes.empty(), "dev range render scene emits no boxes without world/input");
    expect(frame.worldMeshes.empty(), "dev range render scene emits no meshes without world/input");
    expect(stats.worldBoxCount == 0, "dev range render scene reports zero boxes without world/input");
    expect(stats.meshInstanceCount == 0, "dev range render scene reports zero meshes without world/input");
}

void testDevRangeRenderSceneCanDisableDebugLines() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();
    nemisis::dev::GreyboxCollisionResult collision{};
    collision.grounded = true;
    collision.groundNormal = {0.0F, 1.0F, 0.0F};

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{
            &world,
            &targetRange,
            &collision,
            &lookup,
            {},
            {},
            {},
            false,
        });

    expect(stats.worldLineCount == 0, "dev range render scene can disable world debug lines");
    expect(frame.worldLines.empty(), "frame receives no world lines when disabled");
}

void testDevRangeRenderSceneDrawsMantleCandidateDebugLines() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();
    nemisis::dev::GreyboxCollisionResult collision{};
    collision.mantleCandidate = true;
    collision.mantleObstaclePoint = {3.8F, 1.3F, -7.5F};
    collision.mantleTargetPosition = {3.8F, 1.3F, -6.95F};
    collision.mantlePrimitiveId = "ledge_training_mid";

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{
            &world,
            &targetRange,
            &collision,
            &lookup,
            {},
        });

    expect(stats.worldLineCount == 3, "dev range render scene emits aim and mantle candidate lines");
    expect(frame.worldLines.size() == 3, "frame receives mantle candidate world lines");
}

void testDevRangeRenderSceneDrawsSweepDebugLines() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();
    nemisis::dev::GreyboxCollisionResult collision{};
    collision.swept = true;
    collision.sweepHit = true;
    collision.sweepStartPosition = {3.8F, 0.0F, -10.0F};
    collision.requestedDisplacement = {0.0F, 0.0F, 7.0F};
    collision.appliedDisplacement = {0.0F, 0.0F, 2.05F};
    collision.sweepNormal = {0.0F, 0.0F, -1.0F};
    collision.sweepPrimitiveId = "ledge_training_mid";
    collision.contacts.push_back(nemisis::dev::GreyboxContact{
        "ledge_training_mid",
        nemisis::dev::GreyboxPrimitiveKind::Ledge,
        nemisis::dev::GreyboxContactRole::Sweep,
        {3.8F, 0.16F, -7.95F},
        {0.0F, 0.0F, -1.0F},
        0.0F,
        0.42F,
        0.0F,
        true,
        false,
    });

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{
            &world,
            &targetRange,
            &collision,
            &lookup,
            {},
        });

    expect(stats.worldLineCount == 5, "dev range render scene emits aim, sweep, and contact debug lines");
    expect(frame.worldLines.size() == 5, "frame receives sweep debug world lines");
}

void testDevRangeRenderSceneDrawsContactDebugLines() {
    novacore::render::Renderer renderer;
    auto lookup = registerSceneMeshes(renderer);
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto targetRange = nemisis::dev::makeDefaultDevTargetRange();
    nemisis::dev::GreyboxCollisionResult collision{};
    collision.contacts.push_back(nemisis::dev::GreyboxContact{
        "step_training_low",
        nemisis::dev::GreyboxPrimitiveKind::Cover,
        nemisis::dev::GreyboxContactRole::Step,
        {-3.5F, 0.36F, -7.0F},
        {0.0F, 1.0F, 0.0F},
        0.0F,
        1.0F,
        0.0F,
        false,
        true,
    });
    collision.contacts.push_back(nemisis::dev::GreyboxContact{
        "wallrun_left_panel_a",
        nemisis::dev::GreyboxPrimitiveKind::WallRunPanel,
        nemisis::dev::GreyboxContactRole::Wall,
        {-18.0F, 1.0F, -5.5F},
        {1.0F, 0.0F, 0.0F},
        0.0F,
        1.0F,
        0.0F,
        true,
        false,
    });

    novacore::render::RenderFrameInfo frame{};
    const auto stats = nemisis::dev::DevRangeRenderSceneBuilder{}.append(
        frame,
        nemisis::dev::DevRangeRenderSceneDesc{
            &world,
            &targetRange,
            &collision,
            &lookup,
            {},
        });

    expect(stats.worldLineCount == 3, "dev range render scene emits aim plus two contact lines");
    expect(frame.worldLines.size() == 3, "frame receives contact debug world lines");
}

#if defined(NEMISIS_PROJECT_FPS_CANDIDATE_ROOT)
void testActualProjectFPSPreviewSubmitsAnimatedSubsets() {
    namespace dev = nemisis::dev;
    namespace player = nemisis::player;
    using namespace novacore;
    render::Renderer renderer;
    auto resources = registerSceneMeshes(renderer); // Includes A1 to detect accidental fallback.
    assets::GltfMeshData body, arms;
    const std::filesystem::path root{NEMISIS_PROJECT_FPS_CANDIDATE_ROOT};
    const bool loaded = assets::loadGltfMeshData(root / "body_runtime.glb", body).ok() &&
        assets::loadGltfMeshData(root / "arms_runtime.glb", arms).ok();
    expect(loaded && body.vertexCount() == 40532U && arms.vertexCount() == 9536U,
           "preview imports actual Project candidate geometry");
    if (!loaded) { return; }
    player::PlayerSkeletalAnimator bodyAnimator, armsAnimator, commonAnimator;
    if (!bodyAnimator.initialize(body) || !armsAnimator.initialize(arms) || !commonAnimator.initialize(arms, &body)) {
        expect(false, "both actual Project preview subsets initialize authored animation"); return;
    }
    for (const auto name : {"arms", "body"}) {
        assets::GltfMeshData baseline;
        player::PlayerSkeletalAnimator reference;
        if (!assets::loadGltfMeshData(root / (std::string(name) + ".glb"), baseline).ok() || !reference.initialize(baseline)) {
            expect(false, "original subset initializes for independent canonical-frame parity"); return;
        }
        const auto* corrected = std::string_view(name) == "arms" ? armsAnimator.skinnedMesh() : bodyAnimator.skinnedMesh();
        for (std::size_t p = 0; p < corrected->primitives.size(); ++p) {
            const auto& before = reference.skinnedMesh()->primitives[p];
            const auto& after = corrected->primitives[p];
            expect(before.indices == after.indices && before.weights == after.weights && before.joints == after.joints,
                   "canonical frame preserves original topology, fingers and weights");
            for (std::size_t v = 0; v < before.positions.size(); ++v) {
                const auto q = before.positions[v];
                const math::Vec3 expected{0.10315F-q.x, q.y, 0.10893F-q.z};
                if ((expected-after.positions[v]).lengthSquared() > 0.000000001F) {
                    expect(false, "actual skinned vertices receive the canonical scene transform exactly once"); break;
                }
            }
        }
    }
    resources[std::string(dev::kProjectFPSBodyResourceId)] = renderer.registerMeshResource(
        std::string(dev::kProjectFPSBodyResourceId), *bodyAnimator.skinnedMesh(), render::MeshResourceUsage::DynamicVertices);
    resources[std::string(dev::kProjectFPSArmsResourceId)] = renderer.registerMeshResource(
        std::string(dev::kProjectFPSArmsResourceId), *armsAnimator.skinnedMesh(), render::MeshResourceUsage::DynamicVertices);
    const auto world = dev::createDevRangeGreyboxWorld();
    dev::DevRangeRenderSceneDesc desc;
    desc.greyboxWorld = &world;
    desc.meshResources = &resources;
    desc.projectFPSPreview = true;
    desc.player.hasMovementState = true;
    desc.player.hasCameraRig = true;
    desc.player.hasAnimationFrame = true;
    desc.player.position = {3, 0, -5};
    animation::Mat4 eye;
    expect(bodyAnimator.socketTransform("socket_fps_eye", eye), "actual Project body exposes an animated anatomical eye reference");
    desc.player.cameraPosition = desc.player.position + animation::matrixTranslation(eye);
    desc.showWorldDebugLines = true;
    dev::DevRangeRenderSceneBuilder builder;
    const auto initialArmVertex = armsAnimator.skinnedMesh()->primitives[0].positions[0];
    // CPU frustum sanity check for the two required screenshot cases. This is
    // not a pixel/occlusion oracle and does not replace actual Vulkan images.
    const auto hip = dev::evaluateFirstPersonPresentation(desc);
    const auto armsMatrix = player::firstPersonAttachmentMatrix(hip.rig.arms);
    std::size_t hipVertices = 0, lookDownVertices = 0;
    for (const auto& primitive : armsAnimator.skinnedMesh()->primitives) {
        for (const auto p : primitive.positions) {
            const auto v = animation::transformPoint(armsMatrix, p) - desc.player.cameraPosition;
            if (v.z > 0.004F && std::abs(v.y) < v.z * 0.6745F && std::abs(v.x) < v.z * 1.199F) { ++hipVertices; }
        }
    }
    for (const auto& primitive : bodyAnimator.skinnedMesh()->primitives) {
        for (const auto p : primitive.positions) {
            const auto v = p + desc.player.position - desc.player.cameraPosition;
            const float depth = -0.939693F * v.y + 0.342020F * v.z;
            const float screenY = 0.342020F * v.y + 0.939693F * v.z;
            if (depth > 0.03F && std::abs(screenY) < depth * 0.7536F && std::abs(v.x) < depth * 1.3397F) { ++lookDownVertices; }
        }
    }
    expect(lookDownVertices > 100U, "actual player-root body intersects the anatomical eye look-down frustum");
    std::cout << "Project preview CPU frustum: hip_arm_vertices=" << hipVertices << " look_down_body_vertices=" << lookDownVertices << '\n';
    for (const auto clip : {player::CharacterAnimationClip::Idle, player::CharacterAnimationClip::Walk,
                            player::CharacterAnimationClip::Sprint}) {
        desc.player.animation.locomotionClip = clip;
        desc.player.animation.stride01 = 0.65F;
        for (int tick = 0; tick < 12; ++tick) {
            expect(bodyAnimator.update(desc.player.animation, 1.0F / 60.0F) &&
                   armsAnimator.update(desc.player.animation, 1.0F / 60.0F), "authored Project locomotion samples and skins");
            expect(commonAnimator.update(desc.player.animation, 1.0F / 60.0F), "one common Project pose advances once");
            expect(renderer.updateMeshResourceVertices(resources.at(std::string(dev::kProjectFPSBodyResourceId)), *bodyAnimator.skinnedMesh()) &&
                   renderer.updateMeshResourceVertices(resources.at(std::string(dev::kProjectFPSArmsResourceId)), *armsAnimator.skinnedMesh()),
                   "both real Project dynamic resources accept the new pose");
        }
        for (const auto pair : {std::pair{armsAnimator.skinnedMesh(), commonAnimator.skinnedMesh()},
                                std::pair{bodyAnimator.skinnedMesh(), commonAnimator.skinnedCompanion()}}) {
            bool same = pair.first && pair.second && pair.first->primitives.size() == pair.second->primitives.size();
            if (same) {
                for (std::size_t p = 0; p < pair.first->primitives.size(); ++p) {
                    const auto& a = pair.first->primitives[p];
                    const auto& b = pair.second->primitives[p];
                    same &= a.positions.size() == b.positions.size() && a.joints == b.joints && a.weights == b.weights;
                    for (std::size_t v = 0; same && v < a.positions.size(); ++v) {
                        same &= (a.positions[v]-b.positions[v]).lengthSquared() < 1e-10F;
                    }
                }
            }
            expect(same, "merged source channels/common time preserve each original palette's actual skinned geometry");
        }
        for (const auto view : {player::PlayerViewComponent{0, 0}, player::PlayerViewComponent{38, -70},
                               player::PlayerViewComponent{-46, 65}}) {
            desc.player.view = view;
            desc.player.cameraView = view;
            desc.player.animation.thirdPersonBodyOffset = {0, -0.07F, 0.02F};
            auto presentation = dev::evaluateFirstPersonPresentation(desc);
            desc.firstPersonPresentation = &presentation;
            render::RenderFrameInfo frame;
            const auto stats = builder.append(frame, desc);
            expect(stats.projectFPSBodyActive && stats.projectFPSArmsActive && !stats.localWorldModelActive,
                   "FPS preview submits head-excluded body and matching arms, never full local world body");
            expect(presentation.armsAssetId == dev::kProjectFPSArmsAssetId && presentation.armsBoundCount == 0,
                   "Project preview owns its selected arms without A1 averaging");
            std::size_t bodyCount = 0, armsCount = 0;
            for (const auto& mesh : frame.worldMeshes) {
                expect(mesh.assetId != "chr_a1_fp_arms_01", "Project preview submits no A1 mesh, including diagnostics");
                if (mesh.assetId == dev::kProjectFPSBodyAssetId) {
                    ++bodyCount;
                    expect(mesh.mesh == resources.at(std::string(dev::kProjectFPSBodyResourceId)) &&
                           mesh.layer == render::RenderMeshLayer::World && mesh.yawDegrees == view.yawDegrees &&
                           (mesh.position - desc.player.position - desc.player.animation.thirdPersonBodyOffset).lengthSquared() < 0.000001F &&
                           mesh.scale.x == 1 && mesh.scale.y == 1 && mesh.scale.z == 1,
                           "Project body uses dedicated dynamic resource at the real player root and metre scale");
                } else if (mesh.assetId == dev::kProjectFPSArmsAssetId) {
                    ++armsCount;
                    expect(mesh.mesh == resources.at(std::string(dev::kProjectFPSArmsResourceId)) &&
                           mesh.layer == render::RenderMeshLayer::World &&
                           (mesh.position - desc.player.position - desc.player.animation.thirdPersonBodyOffset).lengthSquared() < 0.000001F &&
                           mesh.yawDegrees == view.yawDegrees && mesh.pitchDegrees == desc.player.animation.thirdPersonBodyPitchDegrees,
                           "actual Project arms share the body's player root, projection and depth");
                }
            }
            expect(bodyCount == 1 && armsCount == 1 && stats.firstPersonBodyPrimitiveCount == 0,
                   "exactly one submission of each Project subset and no procedural body/arm proxies");
            const auto samples = armsAnimator.stats().sampledFrameCount;
            render::RenderFrameInfo repeat;
            (void)builder.append(repeat, desc);
            expect(armsAnimator.stats().sampledFrameCount == samples, "extra render frame does not sample or skin again");
            desc.firstPersonPresentation = nullptr;
        }
    }
    expect(bodyAnimator.stats().sampledFrameCount == 36U && armsAnimator.stats().sampledFrameCount == 36U &&
           bodyAnimator.stats().skinnedFrameCount == 36U && armsAnimator.stats().skinnedFrameCount == 36U,
           "one authored sample/skin per requested tick, same clocks for Project subsets");
    expect((initialArmVertex - armsAnimator.skinnedMesh()->primitives[0].positions[0]).lengthSquared() > 0.000001F,
           "authored locomotion deforms actual Project sleeve vertices");
    // Exercise interrupted locomotion fades and complete looping clips; short
    // startup-only sampling cannot expose failures during real movement.
    for (int tick = 0; tick < 360; ++tick) {
        const auto phase = (tick / 7) % 3;
        desc.player.animation.locomotionClip = phase == 0 ? player::CharacterAnimationClip::Idle :
            phase == 1 ? player::CharacterAnimationClip::Walk : player::CharacterAnimationClip::Sprint;
        const bool bodyReady = bodyAnimator.update(desc.player.animation, 1.0F / 60.0F);
        const bool armsReady = armsAnimator.update(desc.player.animation, 1.0F / 60.0F);
        if (!bodyReady || !armsReady) {
            for (const auto& error : bodyAnimator.errors()) { std::cerr << "Project body: " << error << '\n'; }
            for (const auto& error : armsAnimator.errors()) { std::cerr << "Project arms: " << error << '\n'; }
            expect(false, "Project subsets survive repeated interrupted locomotion fades");
            break;
        }
    }
    desc.player.animation.locomotionClip = player::CharacterAnimationClip::Idle;
    for (int tick = 0; tick < 40; ++tick) {
        expect(bodyAnimator.update(desc.player.animation, 1.0F / 60.0F) &&
               armsAnimator.update(desc.player.animation, 1.0F / 60.0F), "latest locomotion request settles after an active fade");
    }
    expect(bodyAnimator.stats().currentClip.find("stand") != std::string::npos &&
           bodyAnimator.stats().currentClip == armsAnimator.stats().currentClip &&
           bodyAnimator.stats().failedFrameCount == 0 && armsAnimator.stats().failedFrameCount == 0,
           "both Project subsets settle to authored idle without a rejected overlapping fade");
    resources.erase(std::string(dev::kProjectFPSArmsResourceId));
    render::RenderFrameInfo missing;
    expect(!builder.append(missing, desc).projectFPSArmsActive, "missing Project resource is reported, not replaced with A1");
    expect(std::ranges::none_of(missing.worldMeshes, [](const auto& mesh) { return mesh.assetId == "chr_a1_fp_arms_01"; }),
           "missing Project resource never silently falls back");
    desc.player.hasCameraRig = false;
    render::RenderFrameInfo external;
    const auto externalStats = builder.append(external, desc);
    expect(externalStats.localWorldModelActive && !externalStats.projectFPSBodyActive && !externalStats.projectFPSArmsActive,
           "external scene retains separate complete Project world representation");
}
#endif

#if defined(NEMISIS_PROJECT_FPS_CANDIDATE_ROOT) && defined(NEMISIS_ENABLE_HAND_IK)
// A small independent CPU depth raster guards the failure the old >10-vertex
// frustum test missed: a near-eye receiver could hide the real firing hand.
// It measures geometry/readability only, not Vulkan lighting/material quality.
void testArmedIdleReadability(const novacore::assets::GltfMeshData& arms,
                             const novacore::assets::GltfMeshData& skin,
                             const novacore::assets::GltfMeshData& body,
                             const novacore::assets::GltfMeshData& weapon,
                             const std::vector<std::array<bool, 2>>& ownership,
                             const novacore::animation::Mat4& model,
                             const novacore::animation::Mat4& weaponWorld,
                             novacore::math::Vec3 eye, novacore::math::Vec3 firingGrip) {
    using namespace novacore;
    constexpr int width = 160, height = 90;
    constexpr float tangent = .753554F; // tan(74 degrees / 2), unchanged camera
    struct Pixel { float inverseDepth = 0; int kind = 0; };
    struct Screen { float x, y, inverseDepth; };
    std::array<Pixel, width * height> full{}, hands{}, weaponOnly{};
    std::array<float, 4> receiverBounds{1000, 1000, -1000, -1000};
    const auto screen = [&](math::Vec3 p) {
        p = p - eye;
        return Screen{width * .5F - height * .5F * p.x / (p.z * tangent),
                      height * .5F - height * .5F * p.y / (p.z * tangent), 1.F / p.z};
    };
    const auto edge = [](Screen a, Screen b, float x, float y) {
        return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
    };
    const auto base = std::ranges::find(weapon.nodeMarkers, std::string_view("Base"), &assets::GltfNodeMarker::name);
    expect(base != weapon.nodeMarkers.end(), "actual M4 Base receiver mesh is independently identified");
    const auto draw = [&](const assets::GltfMeshData& mesh, const animation::Mat4& matrix, int type) {
        for (std::size_t part = 0; part < mesh.primitives.size(); ++part) {
            const auto& primitive = mesh.primitives[part];
            std::vector<int> kinds(primitive.positions.size(), type);
            std::vector<math::Vec3> positions;
            for (std::size_t i = 0; i < primitive.positions.size(); ++i) {
                const auto world = animation::transformPoint(matrix, primitive.positions[i]);
                positions.push_back(world);
                if (type == 4) {
                    for (std::size_t side = 0; side < 2; ++side) {
                        float weight = 0;
                        for (std::size_t slot = 0; slot < 4; ++slot) {
                            if (ownership[arms.primitives[part].joints[i][slot]][side]) {
                                weight += arms.primitives[part].weights[i][slot];
                            }
                        }
                        if (weight > .75F) { kinds[i] = static_cast<int>(side) + 1; }
                    }
                }
                if (type == 3 && base != weapon.nodeMarkers.end() &&
                    primitive.meshIndex == static_cast<std::size_t>(base->meshIndex) && world.z - eye.z > .03F) {
                    const auto p = screen(world);
                    receiverBounds = {std::min(receiverBounds[0], p.x), std::min(receiverBounds[1], p.y),
                                      std::max(receiverBounds[2], p.x), std::max(receiverBounds[3], p.y)};
                }
            }
            for (std::size_t i = 0; i + 2 < primitive.indices.size(); i += 3) {
                const std::array ids{primitive.indices[i], primitive.indices[i + 1], primitive.indices[i + 2]};
                if (std::ranges::any_of(ids, [&](auto v) { return positions[v].z - eye.z <= .03F; })) { continue; }
                const std::array p{screen(positions[ids[0]]), screen(positions[ids[1]]), screen(positions[ids[2]])};
                const float area = edge(p[0], p[1], p[2].x, p[2].y);
                if (std::abs(area) < 1e-8F) { continue; }
                const int kind = kinds[ids[0]] == kinds[ids[1]] && kinds[ids[1]] == kinds[ids[2]] ? kinds[ids[0]] : type;
                const int minX = std::max(0, static_cast<int>(std::floor(std::min({p[0].x, p[1].x, p[2].x}))));
                const int minY = std::max(0, static_cast<int>(std::floor(std::min({p[0].y, p[1].y, p[2].y}))));
                const int maxX = std::min(width - 1, static_cast<int>(std::ceil(std::max({p[0].x, p[1].x, p[2].x}))));
                const int maxY = std::min(height - 1, static_cast<int>(std::ceil(std::max({p[0].y, p[1].y, p[2].y}))));
                for (int y = minY; y <= maxY; ++y) for (int x = minX; x <= maxX; ++x) {
                    const float a = edge(p[1], p[2], x + .5F, y + .5F) / area;
                    const float b = edge(p[2], p[0], x + .5F, y + .5F) / area;
                    const float c = 1 - a - b;
                    if (a < 0 || b < 0 || c < 0) { continue; }
                    const float inverseDepth = a * p[0].inverseDepth + b * p[1].inverseDepth + c * p[2].inverseDepth;
                    const auto write = [&](auto& buffer) {
                        auto& pixel = buffer[static_cast<std::size_t>(y * width + x)];
                        if (inverseDepth > pixel.inverseDepth) { pixel = {inverseDepth, kind}; }
                    };
                    write(full);
                    if (type == 4) { write(hands); }
                    if (type == 3) { write(weaponOnly); }
                }
            }
        }
    };
    draw(skin, model, 4);
    draw(body, model, 5);
    draw(weapon, weaponWorld, 3);
    std::size_t primary = 0, primaryWithoutWeapon = 0, weaponPixels = 0, centralWeaponPixels = 0, gripHand = 0;
    const auto grip = screen(firingGrip);
    int gripMinX = width, gripMinY = height, gripMaxX = -1, gripMaxY = -1;
    std::size_t possibleGripPixels = 0;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const auto index = static_cast<std::size_t>(y * width + x);
        primary += full[index].kind == 1;
        primaryWithoutWeapon += hands[index].kind == 1;
        weaponPixels += weaponOnly[index].kind == 3;
        centralWeaponPixels += weaponOnly[index].kind == 3 && x >= 64 && x < 96 && y >= 27 && y < 54;
        if (std::abs(x + .5F - grip.x) < 10 && std::abs(y + .5F - grip.y) < 12) {
            possibleGripPixels += hands[index].kind == 1;
            if (full[index].kind == 1) {
                ++gripHand;
                gripMinX = std::min(gripMinX, x);
                gripMaxX = std::max(gripMaxX, x);
                gripMinY = std::min(gripMinY, y);
                gripMaxY = std::max(gripMaxY, y);
            }
        }
    }
    const float receiverWidth = (receiverBounds[2] - receiverBounds[0]) / width;
    const float receiverHeight = (receiverBounds[3] - receiverBounds[1]) / height;
    const int gripWidth = gripMaxX - gripMinX + 1;
    const int gripHeight = gripMaxY - gripMinY + 1;
    std::cout << "Armed Idle CPU readability base_width_height=" << receiverWidth << ',' << receiverHeight
              << " receiver_top=" << receiverBounds[1] / height
              << " weapon_viewport_fraction=" << static_cast<float>(weaponPixels) / (width * height)
              << " firing_hand_pixels=" << primary << '/' << primaryWithoutWeapon
              << " grip_region_hand_pixels=" << gripHand << '/' << possibleGripPixels
              << " grip_patch_extent=" << gripWidth << ',' << gripHeight
              << " central_weapon_pixels=" << centralWeaponPixels << '\n';
    expect(receiverWidth < .5F && receiverHeight < .85F && receiverBounds[1] > height * .45F,
           "actual receiver dimensions remain below centre and cannot fill the view at the anatomical 74-degree eye");
    expect(weaponPixels < width * height / 4 && centralWeaponPixels < 32,
           "actual projected weapon preserves the central aiming region");
    // At 160x90 the accepted lower carry exposes 67–75 firing-hand pixels,
    // 39–48 around the grip in a patch 10–11 wide by 5–6 high. Measure the
    // occluded fraction in that same grip region: the receiver covers the
    // back of the hand by design while the fingers at the grip stay visible.
    expect(primary >= 60 && gripHand >= 32 && gripWidth >= 8 && gripHeight >= 4 &&
               gripHand > .45F * possibleGripPixels,
           "actual source-weighted firing hand remains readable around its physical pistol grip after weapon occlusion");
}

void checkProjectWeaponMovementContacts(nemisis::player::PlayerSkeletalAnimator& animator,
    nemisis::dev::DevRangeRenderSceneDesc scene, nemisis::player::PlayerGripPose grip,
    unsigned warmupTicks = 0) {
    using namespace novacore;
    namespace dev = nemisis::dev;
    namespace player = nemisis::player;
    using nemisis::movement::MovementMode;
    struct Phase { std::string_view name; unsigned frames; };
    constexpr std::array phases{
        Phase{"equip", 24}, Phase{"hip", 30}, Phase{"ADS", 45}, Phase{"fire", 16},
        Phase{"reload", 100}, Phase{"walk", 36}, Phase{"sprint", 56}, Phase{"slide", 48}};
    constexpr std::array movementSwitch{
        Phase{"equip", 24}, Phase{"walk", 36}, Phase{"sprint", 44},
        Phase{"slide", 40}, Phase{"recover", 32}, Phase{"idle", 24}, Phase{"sprint_start", 20}};
    constexpr float dt = 1.0F / 60.0F;
    player::CharacterAnimationState state{};
    state.previousWeaponId = scene.projectRifleReady ? "sidearm_01" : "ar_01";
    auto& display = scene.player;
    auto& weapon = display.weapon;
    math::Vec3 feet{-9.0F, 1.25F, -24.0F};
    // Mirror a switch while moving by first sampling the preceding weapon's
    // clip, including the finite window where the previous fade is active.
    if (warmupTicks > 0) {
        player::CharacterAnimationInput prior{};
        prior.weapon.weaponId = "ar_01";
        prior.speed01 = warmupTicks % 2 == 0 ? .50F : .90F;
        prior.velocity.z = 9.6F * prior.speed01;
        prior.sprintHeld = prior.speed01 > .68F;
        for (unsigned i = 0; i < warmupTicks; ++i) {
            const auto frame = player::updateCharacterAnimation(state, prior);
            if (!animator.update(frame, dt)) {
                expect(false, "weapon switch samples its preceding held clip");
                return;
            }
        }
    }
    const std::span<const Phase> timeline = warmupTicks != 0 ? std::span<const Phase>(movementSwitch)
                                                            : std::span<const Phase>(phases);
    std::size_t sample = 0;
    float sprintStartSpeed01 = 0.0F;
    for (const auto& phase : timeline) {
        unsigned unreachable = 0;
        unsigned outsideView = 0;
        std::array<float, 2> worst{};
        for (unsigned tick = 0; tick < phase.frames; ++tick) {
            const bool slide = phase.name == "slide";
            const bool sprint = phase.name == "sprint";
            const float t = static_cast<float>(tick) / phase.frames;
            const bool movingEquip = warmupTicks > 0 && phase.name == "equip";
            const bool recovering = phase.name == "recover";
            const bool startingSprint = phase.name == "sprint_start";
            // The live limit trace recorded camera speed .063328 and .178527
            // on the second and fourth tick of the 46 m/s² tactical start.
            const float speed = startingSprint ? std::min(8.6F, 46.0F * dt * (tick + 1))
                : slide ? std::lerp(11.2F, 7.6F, t)
                : sprint ? 8.6F : recovering ? (std::max(0.0F, 1.0F - t * 1.2F) * 7.6F)
                : movingEquip ? (warmupTicks % 2 == 0 ? 4.8F : 8.6F) : phase.name == "walk" ? 4.8F : 0.0F;
            const bool ads = phase.name == "ADS" || phase.name == "fire";
            weapon.adsAlpha = std::clamp(weapon.adsAlpha + (ads ? .12F : -.12F), 0.0F, 1.0F);
            display.adsAlpha = weapon.adsAlpha;
            weapon.reloading = phase.name == "reload";
            if (weapon.reloading) weapon.reloadProgress = static_cast<float>(tick) / phase.frames;
            else if (phase.name == "walk") weapon.reloadProgress = 1.0F;
            const bool fired = phase.name == "fire" && tick % 6 == 0;
            if (fired) ++weapon.shotIndex;
            weapon.timeSinceLastShotSeconds = fired ? 0.0F : weapon.timeSinceLastShotSeconds + dt;
            display.view.yawDegrees = startingSprint ? 0.0F : 11.F + static_cast<float>(sample) * .1F;
            display.cameraView = display.view;
            display.cameraView.pitchDegrees = startingSprint ? 3.04F :
                std::sin(static_cast<float>(sample + warmupTicks) * .037F) * 12.F;
            display.cameraRollDegrees = startingSprint ? 0.0F : std::sin(static_cast<float>(sample) * .061F) * 5.0F;

            const auto facing = player::viewVectors(display.view);
            player::CharacterAnimationInput input{};
            input.facingForward = facing.horizontalForward;
            input.facingRight = facing.horizontalRight;
            input.velocity = facing.forward * speed;
            input.speed01 = std::clamp(speed / 9.6F, 0.0F, 1.0F);
            if (startingSprint) {
                sprintStartSpeed01 = std::lerp(sprintStartSpeed01, speed / 8.6F, 1.0F - std::exp(-18.0F * dt));
                input.speed01 = sprintStartSpeed01;
            }
            input.fixedDeltaSeconds = dt;
            input.weapon = weapon;
            input.movementMode = slide ? MovementMode::Sliding : MovementMode::Grounded;
            input.sprintHeld = sprint || (movingEquip && warmupTicks % 2 != 0);
            input.tacticalSprintHeld = startingSprint;
            input.crouchHeld = slide;
            input.adsHeld = ads;
            input.weaponFired = fired;
            input.cameraRollDegrees = display.cameraRollDegrees;
            feet = feet + input.velocity * dt;
            display.position = feet;
            display.movementMode = input.movementMode;
            display.speed01 = input.speed01;
            display.animation = player::updateCharacterAnimation(state, input);
            display.animation.upperBodyAlpha = 0.0F;
            const float pitch = display.cameraView.pitchDegrees;
            const auto weight = player::projectWeaponChestFollowWeight(
                display.animation, display.adsAlpha, pitch, !scene.projectRifleReady);
            if (!animator.samplePose(display.animation, dt,
                    {weight, pitch + display.animation.thirdPersonBodyPitchDegrees, 0.0F}, grip)) {
                expect(false, "actual gameplay action sequence can sample the shared character");
                return;
            }
            animation::Mat4 eye;
            if (!animator.socketTransform("socket_fps_eye", eye)) {
                expect(false, "travelling character retains its anatomical eye");
                return;
            }
            display.projectStanceOffsetY = 0;
            auto model = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(display));
            display.cameraPosition = animation::transformPoint(model, animation::matrixTranslation(eye));
            if (slide) {
                display.projectStanceOffsetY = std::min(0.0F, feet.y + 1.12F - display.cameraPosition.y);
                display.cameraPosition.y += display.projectStanceOffsetY;
                model = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(display));
            }
            if (scene.projectRifleReady) {
                animation::Mat4 mount;
                if (!animator.socketTransform("socket_rifle_ready", mount)) {
                    expect(false, "travelling rifle retains its chest mount");
                    return;
                }
                display.rifleReadyMount = mount;
                display.rifleIdleCarryWeight = animator.rifleIdleCarryWeight();
            }
            const auto pose = dev::evaluateFirstPersonPresentation(scene);
            if (!pose.rightGripWorld || !pose.leftGripWorld || !pose.muzzleWorld) {
                expect(false, "real movement pose keeps both weapon contacts and its muzzle");
                return;
            }
            const player::PlayerHandTargets targets{model, *pose.rightGripWorld, *pose.leftGripWorld, {},
                pose.weaponAssetId == dev::kProjectReadyWeaponAssetId, pose.projectSupportRelease};
            if (!animator.skinPose(&targets)) {
                expect(false, "real movement pose keeps both skinned arms and weapon contacts");
                return;
            }
            const auto& contact = animator.stats().handConstraints;
            unreachable += contact.status != player::HandConstraintStatus::Applied;
            if (warmupTicks > 0 && contact.status != player::HandConstraintStatus::Applied) {
                std::cerr << "NCAR contact transition from sample " << warmupTicks << ' ' << phase.name << " frame "
                          << tick << " speed=" << speed << " residuals="
                          << contact.residualMeters[0] << ',' << contact.residualMeters[1] << '\n';
            }
            for (std::size_t side = 0; side < worst.size(); ++side) {
                worst[side] = std::max(worst[side], contact.residualMeters[side]);
            }
            if (speed > 0.0F) {
                const auto camera = player::firstPersonAttachmentMatrix({
                    .yawDegrees = display.cameraView.yawDegrees, .pitchDegrees = -pitch,
                    .rollDegrees = -display.cameraRollDegrees});
                const auto forward = animation::transformDirection(camera, {0, 0, 1});
                const auto up = animation::transformDirection(camera, {0, 1, 0});
                const auto right = animation::transformDirection(camera, {-1, 0, 0});
                const auto dot = [](math::Vec3 a, math::Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
                const auto visible = [&](math::Vec3 point) {
                    const auto p = point - display.cameraPosition;
                    const auto depth = dot(p, forward);
                    return depth > .03F && std::abs(dot(p, right)) < depth * 1.3397F &&
                        std::abs(dot(p, up)) < depth * .7536F;
                };
                const auto& primitives = animator.skinnedMesh()->primitives;
                const bool armsVisible = std::ranges::any_of(primitives, [&](const auto& primitive) {
                    return std::ranges::any_of(primitive.positions, [&](math::Vec3 p) {
                        return visible(animation::transformPoint(model, p));
                    });
                });
                outsideView += !visible(animation::matrixTranslation(*pose.muzzleWorld)) || !armsVisible;
            }
            ++sample;
        }
        std::cout << "Project movement IK " << display.activeWeaponId << ' ' << phase.name
                  << " warmup=" << warmupTicks << " frames=" << phase.frames << " unreachable=" << unreachable
                  << " max_residual_m=" << worst[0] << ',' << worst[1] << " outside_view=" << outsideView << '\n';
        expect(unreachable == 0 && worst[0] < .001F && worst[1] < .001F,
               "both real palms remain within 1 mm of their intended goals in each weapon action");
        expect(outsideView == 0, "the travelling rig keeps actual arms and muzzle inside the camera frustum");
    }
    expect(sample == (warmupTicks > 0 ? 220 : 355), "full weapon input timeline is sampled at 60 Hz");
}

void checkM4SupportFingers(const novacore::assets::GltfMeshData& arms,
    const novacore::assets::GltfMeshData& body, const novacore::assets::GltfMeshData& weapon,
    nemisis::dev::DevRangeRenderSceneDesc scene) {
    using namespace novacore;
    namespace dev = nemisis::dev;
    namespace player = nemisis::player;
    player::PlayerSkeletalAnimator standard, held;
    if (!standard.initialize(arms, &body) || !held.initialize(arms, &body)) {
        expect(false, "walking M4 grip comparison uses both real Project subsets");
        return;
    }
    auto& state = scene.player;
    state.animation.locomotionClip = player::CharacterAnimationClip::Walk;
    state.animation.stride01 = 0.50F;
    state.animation.fireAlpha = 1.0F;
    state.adsAlpha = state.weapon.adsAlpha = 1.0F;
    constexpr float dt = 1.0F / 60.0F;
    for (unsigned i = 0; i < 28; ++i) {
        if (!standard.update(state.animation, dt) || !held.update(state.animation, dt)) {
            expect(false, "both M4 rig profiles reach their walking clip");
            return;
        }
    }
    const auto& palette = arms.animationData->skins.front().joints;
    for (const bool reloading : {false, true}) {
        state.animation.reloadAlpha = reloading ? 1.0F : 0.0F;
        state.weapon.reloading = reloading;
        state.weapon.reloadProgress = reloading ? 0.5F : 0.0F;
        const bool sampled = standard.samplePose(state.animation, dt, {1, 0, 0}) &&
            held.samplePose(state.animation, dt, {1, 0, 0}, player::PlayerGripPose::RifleSupport);
        animation::Mat4 eye, mount;
        if (!sampled || !held.socketTransform("socket_fps_eye", eye) || !held.socketTransform("socket_rifle_ready", mount)) {
            expect(false, "walking M4 resolves real eye and weapon sockets for both profiles");
            return;
        }
        const auto model = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(state));
        state.cameraPosition = animation::transformPoint(model, animation::matrixTranslation(eye));
        state.rifleReadyMount = mount;
        state.rifleIdleCarryWeight = held.rifleIdleCarryWeight();
        const auto aim = dev::evaluateFirstPersonPresentation(scene);
        if (!aim.rightGripWorld || !aim.leftGripWorld) {
            expect(false, "walking M4 resolves cooked palm contacts");
            return;
        }
        const player::PlayerHandTargets targets{model, *aim.rightGripWorld, *aim.leftGripWorld, {},
            aim.weaponAssetId == dev::kProjectReadyWeaponAssetId, aim.projectSupportRelease};
        if (!standard.skinPose(&targets) || !held.skinPose(&targets)) {
            expect(false, "both walking M4 poses skin at identical contacts");
            return;
        }
        const auto weaponX = animation::transformDirection(aim.weaponWorld, {1, 0, 0});
        const auto base = animation::matrixTranslation(aim.weaponWorld);
        const auto lateral = [&](math::Vec3 vertex) {
            const auto p = animation::transformPoint(model, vertex) - base;
            return p.x * weaponX.x + p.y * weaponX.y + p.z * weaponX.z;
        };
        std::vector<math::Vec3> foreEnd;
        if (!reloading) {
            // Proximity to a real mesh vertex bounds distance to its surface
            // from above, independently of the cooked palm target.
            const auto palm = animation::matrixTranslation(*aim.leftGripWorld);
            for (const auto& part : weapon.primitives) {
                for (auto vertex : part.positions) {
                    const auto world = animation::transformPoint(aim.weaponWorld, vertex);
                    if ((world - palm).lengthSquared() < .12F * .12F) foreEnd.push_back(world);
                }
            }
        }
        float before = 0.0F, after = 0.0F;
        float closestSquared = 1.0F;
        std::size_t nearSurface = 0;
        std::size_t selected = 0;
        for (std::size_t p = 0; p < arms.primitives.size(); ++p) {
            const auto& source = arms.primitives[p];
            const auto& old = standard.skinnedMesh()->primitives[p].positions;
            const auto& adjusted = held.skinnedMesh()->primitives[p].positions;
            for (std::size_t i = 0; i < source.joints.size(); ++i) {
                float weight = 0.0F;
                for (std::size_t j = 0; j < 4; ++j) {
                    if (palette[source.joints[i][j]].name == "DEF-f_middle.03.L") weight += source.weights[i][j];
                }
                if (weight <= 0.60F) continue;
                ++selected;
                before = std::min(before, lateral(old[i]));
                after = std::min(after, lateral(adjusted[i]));
                if (!reloading) {
                    const auto fingertip = animation::transformPoint(model, adjusted[i]);
                    float nearestSquared = 1.0F;
                    for (const auto& vertex : foreEnd) {
                        nearestSquared = std::min(nearestSquared, (vertex - fingertip).lengthSquared());
                    }
                    closestSquared = std::min(closestSquared, nearestSquared);
                    nearSurface += nearestSquared < .005F * .005F;
                }
            }
        }
        if (reloading) {
            expect(selected > 100 && std::abs(after - before) < 1e-5F,
                   "M4 support overlay leaves the released reload pose intact");
        } else {
            expect(held.stats().handConstraints.status == player::HandConstraintStatus::Applied,
                   "the corrected M4 support hand still reaches its cooked palm target");
            std::cout << "Walking M4 left middle distal lateral m: old=" << before << " held=" << after
                      << " source-weighted vertices=" << selected << " nearest_m=" << std::sqrt(closestSquared)
                      << " near_surface=" << nearSurface << '\n';
            expect(selected > 100 && after - before > .03F &&
                       closestSquared < .0015F * .0015F && nearSurface * 4 >= selected,
                   "M4 source-weighted left middle finger closes toward the weapon during a moving ADS shot");
        }
    }
}

void testProjectReadyUsesOneConstrainedPose(bool productionComposition = false, bool aimSequence = false,
                                              const char* model = "iris_ready.glb") {
    using namespace novacore;
    namespace dev = nemisis::dev;
    namespace player = nemisis::player;
    const std::filesystem::path root{NEMISIS_PROJECT_FPS_CANDIDATE_ROOT};
    assets::GltfMeshData arms, body, weapon;
    bool imported = true;
    for (auto [name, mesh] : {std::pair{"arms_ready.glb", &arms}, std::pair{"body_ready.glb", &body},
                             std::pair{model, &weapon}}) {
        const auto load = assets::loadGltfMeshData(root / name, *mesh);
        for (const auto& error : load.errors) { std::cerr << name << ": " << error << '\n'; }
        imported &= load.ok();
    }
    if (!imported) {
        expect(false, "actual Ready variants import");
        return;
    }
    if (!productionComposition && !aimSequence) {
        // Exercise all four playable IDs through the runtime socket resolver.
        player::PlayerSkeletalAnimator compactAnimator;
        const bool ready = compactAnimator.initialize(arms, &body);
        assets::GltfMeshData observerMesh;
        player::PlayerSkeletalAnimator observer;
        const bool observerReady = assets::loadGltfMeshData(root / "observer_ready.glb", observerMesh).ok() &&
            observer.initialize(observerMesh);
        expect(observerReady, "full observer mesh uses the canonical character, rig and held clips");
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
        std::array<std::size_t, 3> observerIndices{};
        for (const auto& primitive : observerMesh.primitives) {
            observerIndices[0] += primitive.indices.size();
            expect(primitive.indexLods && !(*primitive.indexLods)[0].empty() && !(*primitive.indexLods)[1].empty(),
                   "each real observer material keeps a drawable mesh at both LODs");
            if (primitive.indexLods) {
                for (std::size_t level = 0; level < primitive.indexLods->size(); ++level) {
                    observerIndices[level + 1] += (*primitive.indexLods)[level].size();
                }
            }
        }
        expect(observerIndices[0] == 325746 && observerIndices[1] * 100 < observerIndices[0] * 40 &&
               observerIndices[2] * 100 < observerIndices[0] * 16,
               "the close rig retains full geometry and distant operators substantially reduce triangle submission");
#endif
        expect(ready, "all weapons use the same anatomical arms and body");
        if (ready) {
            render::MeshCatalog compactCatalog;
            for (const auto& [id, weaponId, weaponClass] : std::array{
                     std::tuple{"wpn_project_smg_fr17", "smg_01", nemisis::weapons::WeaponClass::Smg},
                     std::tuple{"wpn_project_sidearm_glock19", "sidearm_01", nemisis::weapons::WeaponClass::Sidearm},
                     std::tuple{"wpn_project_rifle_ncar", "shotgun_01", nemisis::weapons::WeaponClass::Shotgun},
                     std::tuple{dev::kProjectReadyWeaponAssetId.data(), "ar_01", nemisis::weapons::WeaponClass::AssaultRifle}}) {
                const bool rifle = weaponClass == nemisis::weapons::WeaponClass::AssaultRifle;
                const auto grip = weaponClass == nemisis::weapons::WeaponClass::Sidearm
                    ? player::PlayerGripPose::Sidearm :
                    rifle ? player::PlayerGripPose::RifleSupport : player::PlayerGripPose::Standard;
                assets::GltfMeshData mesh;
                const auto path = rifle ? root / model : std::filesystem::path(NEMISIS_SOURCE_ROOT) /
                    "assets/processed/normalized/project_assets" / (std::string(id) + ".glb");
                expect(assets::loadGltfMeshData(path, mesh).ok(), "real compact weapon imports");
                assets::AssetRecord record;
                record.id = id;
                record.kind = assets::AssetKind::Mesh;
                record.cookedPath = path;
                assets::GltfAssetMetadata metadata;
                metadata.id = id;
                metadata.exportPath = path;
                metadata.scaleMeters = true;
                metadata.runtimeUpAxis = "Y";
                metadata.gameplayForwardAxis = "+Z";
                metadata.license = "original_project_asset";
                expect(compactCatalog.registerImportedGltfAsset(record, metadata, std::move(mesh)).isValid(),
                       "real compact weapon mount markers are registered");
                dev::DevRangeRenderSceneDesc compact;
                compact.meshCatalog = &compactCatalog;
                compact.projectFPSPreview = true;
                compact.projectRifleReady = rifle;
                compact.useHandConstraints = true;
                compact.player.hasMovementState = true;
                compact.player.hasCameraRig = true;
                compact.player.hasAnimationFrame = true;
                compact.player.activeWeaponId = weaponId;
                compact.player.activeWeaponClass = weaponClass;
                compact.player.weapon.weaponId = weaponId;
                player::PlayerSkeletalAnimator movementAnimator;
                if (!movementAnimator.initialize(arms, &body)) {
                    expect(false, "the gameplay action sequence initializes the real hips, torso and hands");
                    return;
                }
                checkProjectWeaponMovementContacts(movementAnimator, compact, grip);
                if (rifle) checkM4SupportFingers(arms, body, weapon, compact);
                if (weaponClass == nemisis::weapons::WeaponClass::Shotgun) {
                    for (const unsigned warmup : {4U, 9U, 18U, 29U, 46U, 71U}) {
                        if (!movementAnimator.initialize(arms, &body)) {
                            expect(false, "NCAR transition test resets to the real anatomical model");
                            return;
                        }
                        checkProjectWeaponMovementContacts(movementAnimator, compact, grip, warmup);
                    }
                }
                for (const float pitch : {0.0F, -15.0F, 15.0F}) {
                    for (const float ads : {0.0F, 1.0F}) {
                        compact.player.cameraView.pitchDegrees = pitch;
                        compact.player.adsAlpha = ads;
                        expect(compactAnimator.samplePose(compact.player.animation, 1.F / 60.F, {ads, pitch, 0.F}, grip),
                               "compact weapon pose is sampled before contacting the grips");
                        animation::Mat4 eye;
                        expect(compactAnimator.socketTransform("socket_fps_eye", eye),
                               "weapon uses the anatomical eye");
                        if (rifle) {
                            animation::Mat4 chest;
                            expect(compactAnimator.socketTransform("socket_rifle_ready", chest),
                                   "rifle uses the common chest mount");
                            compact.player.rifleReadyMount = chest;
                            compact.player.rifleIdleCarryWeight = compactAnimator.rifleIdleCarryWeight();
                        }
                        const auto root = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(compact.player));
                        compact.player.cameraPosition = animation::transformPoint(root, animation::matrixTranslation(eye));
                        const auto active = dev::evaluateFirstPersonPresentation(compact);
                        expect(active.armsAssetId == dev::kProjectFPSArmsAssetId && active.weaponAssetId == id &&
                                   active.rightGripWorld && active.leftGripWorld && active.muzzleWorld,
                               "compact weapon, Project arms, two palm targets and muzzle share the active pose");
                        if (ads == 1.0F) {
                            const auto& markers = compactCatalog.findByAssetId(id)->meshData->nodeMarkers;
                            const auto sight = std::ranges::find(markers, std::string_view("socket_ads_sight"),
                                &assets::GltfNodeMarker::name);
                            expect(sight != markers.end(), "actual asset has an authored ADS axis");
                            if (sight != markers.end()) {
                                const auto forward = player::viewVectors(compact.player.cameraView).forward;
                                const auto point = animation::transformPoint(active.weaponWorld, sight->worldPosition);
                                const auto ray = point - compact.player.cameraPosition;
                                const float depth = ray.x * forward.x + ray.y * forward.y + ray.z * forward.z;
                                const auto axis = animation::transformDirection(active.weaponWorld, sight->worldForward);
                                expect(depth > 0.10F && (ray - forward * depth).lengthSquared() < 1e-10F &&
                                    (axis - forward).lengthSquared() < 1e-10F,
                                    "actual physical sight origin and axis meet the center camera ray in full ADS");
                            }
                        }
                        if (!active.rightGripWorld || !active.leftGripWorld) { return; }
                        const player::PlayerHandTargets targets{root, *active.rightGripWorld, *active.leftGripWorld, {},
                            active.weaponAssetId == dev::kProjectReadyWeaponAssetId, active.projectSupportRelease};
                        expect(compactAnimator.skinPose(&targets), "compact weapon skins both Project subsets");
                        const auto& contacts = compactAnimator.stats().handConstraints;
                        if (contacts.status != player::HandConstraintStatus::Applied) {
                            std::cerr << id << " ads=" << ads << " pitch=" << pitch << " residuals="
                                      << contacts.residualMeters[0] << ',' << contacts.residualMeters[1] << '\n';
                        }
                        expect(contacts.status == player::HandConstraintStatus::Applied,
                               "anatomical hands reach separate weapon grip targets at hip and ADS");

                        if (grip == player::PlayerGripPose::Sidearm && pitch == 0.0F && ads == 1.0F) {
                            player::PlayerSkeletalAnimator standard;
                            const bool sampled = standard.initialize(arms, &body) &&
                                standard.samplePose(compact.player.animation, 1.F / 60.F, {ads, pitch, 0.F}) &&
                                standard.skinPose(&targets);
                            expect(sampled, "standard grip comparison can use the exact same palm goals");
                            if (sampled && compactAnimator.skinnedMesh()) {
                                std::size_t movedSupportVertices = 0;
                                const auto& palette = arms.animationData->skins.front().joints;
                                for (std::size_t p = 0; p < arms.primitives.size(); ++p) {
                                    const auto& source = arms.primitives[p];
                                    const auto& before = standard.skinnedMesh()->primitives[p].positions;
                                    const auto& after = compactAnimator.skinnedMesh()->primitives[p].positions;
                                    for (std::size_t i = 0; i < source.joints.size(); ++i) {
                                        float supportWeight = 0.0F;
                                        for (std::size_t j = 0; j < 4; ++j) {
                                            const auto& name = palette[source.joints[i][j]].name;
                                            if (name.ends_with(".L") &&
                                                (name.starts_with("DEF-f_") || name.starts_with("DEF-thumb"))) {
                                                supportWeight += source.weights[i][j];
                                            }
                                        }
                                        movedSupportVertices += supportWeight > .5F &&
                                            (before[i] - after[i]).lengthSquared() > 0.005F * 0.005F;
                                    }
                                }
                                expect(movedSupportVertices > 20, "Glock clip deforms actual weighted support-finger skin");
                                std::cout << "Glock support finger vertices moved at least 5 mm: " << movedSupportVertices << '\n';
                            }
                        }

                        if (!observerReady) continue;
                        expect(observer.samplePose(compact.player.animation, 1.F / 60.F, {ads, pitch, 0.F}, grip),
                               "full character samples the same held animation as the FPS subsets");
                        auto viewed = compact;
                        viewed.player.position = {8.0F, 0.2F, -4.0F};
                        viewed.player.view.yawDegrees = 63.0F;
                        viewed.player.cameraView.yawDegrees = 63.0F;
                        expect(observer.socketTransform("socket_fps_eye", eye), "observer anatomical eye resolves");
                        if (rifle) {
                            animation::Mat4 chest;
                            expect(observer.socketTransform("socket_rifle_ready", chest), "observer chest mount resolves");
                            viewed.player.rifleReadyMount = chest;
                            viewed.player.rifleIdleCarryWeight = observer.rifleIdleCarryWeight();
                        }
                        const auto observedRoot = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(viewed.player));
                        viewed.player.cameraPosition = animation::transformPoint(observedRoot, animation::matrixTranslation(eye));
                        const auto observed = dev::evaluateFirstPersonPresentation(viewed);
                        if (!observed.rightGripWorld || !observed.leftGripWorld || !observed.muzzleWorld ||
                            !active.muzzleWorld) {
                            expect(false, "both views resolve physical hands and muzzle from the held weapon");
                            continue;
                        }
                        const player::PlayerHandTargets observedTargets{
                            observedRoot, *observed.rightGripWorld, *observed.leftGripWorld};
                        expect(observer.skinPose(&observedTargets) &&
                                   observer.stats().handConstraints.status == player::HandConstraintStatus::Applied,
                               "full body deforms both hands to the same weapon contacts");
                        for (const char* name : {"socket_palm_r", "socket_palm_l"}) {
                            animation::Mat4 a, b;
                            expect(compactAnimator.socketTransform(name, a) && observer.socketTransform(name, b) &&
                                       (animation::matrixTranslation(a) - animation::matrixTranslation(b)).lengthSquared() < 1e-6F,
                                   "observer and first-person palm centers agree in canonical player space");
                        }
                        const auto muzzle = animation::transformPoint(observedRoot, animation::matrixTranslation(*active.muzzleWorld));
                        expect((muzzle - animation::matrixTranslation(*observed.muzzleWorld)).lengthSquared() < 1e-6F,
                               "observer and first-person muzzle agree after applying one world root");
                    }
                }
            }
        }
    }
    const auto sight = std::ranges::find(weapon.nodeMarkers, std::string_view("socket_ads_sight"),
                                         &assets::GltfNodeMarker::name);
    if (sight == weapon.nodeMarkers.end()) {
        expect(false, "actual M4 sight frame survives the cook and engine import");
        return;
    }
    player::PlayerSkeletalAnimator animator;
    if (!animator.initialize(arms, &body)) {
        for (const auto& error : animator.errors()) {
            std::cerr << error << '\n';
        }
        expect(false, "one animator accepts real Project subsets");
        return;
    }
    expect(animator.stats().currentClip == "Project M4 Armed Idle", "actual authored M4 Armed Idle clip is selected");
    expect(animator.skinnedMesh() && animator.skinnedCompanion(),
           "both original palettes are skinned from the common pose");
    expect(arms.animationData->skins[0].joints.size() == 81 && body.animationData->skins[0].joints.size() == 57,
           "optimized input palettes remain independent and unchanged");
    // Project palms blend several hand/finger bones: no vertex has >.75 weight
    // on DEF-hand alone (actual maximum is .572). Select the real anatomical
    // hand subtree by source hierarchy, retaining the .75 total-weight threshold.
    const auto& handPalette = arms.animationData->skins[0].joints;
    std::vector<std::array<bool, 2>> handOwnership(handPalette.size());
    for (std::size_t slot = 0; slot < handPalette.size(); ++slot) {
        for (std::size_t side = 0; side < 2; ++side) {
            int cursor = static_cast<int>(slot);
            for (std::size_t depth = 0; cursor >= 0 && depth < handPalette.size(); ++depth) {
                const auto& joint = handPalette[static_cast<std::size_t>(cursor)];
                if (joint.name == (side == 0 ? "DEF-hand.R" : "DEF-hand.L")) {
                    handOwnership[slot][side] = true;
                    break;
                }
                cursor = joint.parentJointIndex;
            }
        }
    }
    render::MeshCatalog catalog;
    render::Renderer renderer;
    auto resources = registerSceneMeshes(renderer);
    for (auto entry :
         {std::pair{dev::kProjectFPSArmsAssetId, &arms}, std::pair{dev::kProjectReadyWeaponAssetId, &weapon}}) {
        assets::AssetRecord record;
        record.id = entry.first;
        record.kind = assets::AssetKind::Mesh;
        record.cookedPath = entry.second->path;
        assets::GltfAssetMetadata metadata;
        metadata.id = entry.first;
        metadata.exportPath = record.cookedPath;
        metadata.scaleMeters = true;
        metadata.runtimeUpAxis = "Y";
        metadata.gameplayForwardAxis = "+Z";
        metadata.license = "original_project_asset";
        expect(catalog.registerImportedGltfAsset(record, metadata, *entry.second).isValid(),
               "Ready marker asset registers");
    }
    resources[std::string(dev::kProjectFPSArmsResourceId)] =
        renderer.registerMeshResource(std::string(dev::kProjectFPSArmsResourceId), *animator.skinnedMesh(),
                                      render::MeshResourceUsage::DynamicVertices);
    resources[std::string(dev::kProjectFPSBodyResourceId)] =
        renderer.registerMeshResource(std::string(dev::kProjectFPSBodyResourceId), *animator.skinnedCompanion(),
                                      render::MeshResourceUsage::DynamicVertices);
    const auto geometry = dev::splitEquipmentAttachment(weapon, "Magazine");
    expect(geometry && geometry->attachment.primitiveCount() == 1 &&
           geometry->receiver.primitiveCount() + geometry->attachment.primitiveCount() == weapon.primitiveCount() &&
           geometry->receiver.vertexCount() + geometry->attachment.vertexCount() == weapon.vertexCount() &&
           geometry->receiver.indexCount() + geometry->attachment.indexCount() == weapon.indexCount(),
           "the actual cooked rifle splits without duplicated or missing geometry");
    if (!geometry) { return; }
    resources[std::string(dev::kProjectReadyWeaponAssetId)] =
        renderer.registerMeshResource(std::string(dev::kProjectReadyWeaponAssetId), geometry->receiver);
    const auto magazineHandle = renderer.registerMeshResource(
        std::string(dev::kProjectReadyMagazineResourceId), geometry->attachment);
    resources[std::string(dev::kProjectReadyMagazineResourceId)] = magazineHandle;
    const auto world = dev::createDevRangeGreyboxWorld();
    dev::DevRangeRenderSceneDesc desc;
    desc.greyboxWorld = &world;
    desc.meshCatalog = &catalog;
    desc.meshResources = &resources;
    desc.projectFPSPreview = true;
    desc.projectRifleReady = true;
    desc.useHandConstraints = true;
    desc.player.hasCameraRig = true;
    desc.player.hasAnimationFrame = true;
    desc.player.hasMovementState = true;
    desc.player.activeWeaponId = "ar_01";
    desc.player.weapon.weaponId = "ar_01";
    if (productionComposition && aimSequence) {
        assets::GltfMeshData remote;
        if (!assets::loadGltfMeshData(root / "observer_ready.glb", remote).ok()) {
            expect(false, "load cover observer");
            return;
        }
        for (const bool local : {true, false}) {
            player::PlayerSkeletalAnimator actor;
            if (!actor.initialize(local ? arms : remote, local ? &body : nullptr)) {
                expect(false, "bind the Project operator at cover");
                return;
            }
            const float yaw = local ? 0.F : 39.F;
            const auto placement = player::firstPersonAttachmentMatrix({
                .position = local ? math::Vec3{} : math::Vec3{12,0,-15}, .yawDegrees = yaw});
            physics::PhysicsWorld room;
            const auto add = [&](physics::SurfaceKind kind, math::Vec3 center, math::Vec3 half) {
                physics::StaticCollider shape{"test", kind, animation::transformPoint(placement, center), half};
                shape.yawDegrees = yaw;
                room.addStaticCollider(shape);
            };
            add(physics::SurfaceKind::Trigger, {0,1,.6F}, {1,1,.1F});
            add(physics::SurfaceKind::Cover, {0,1,3}, {1,1,.1F});
            add(physics::SurfaceKind::Cover, {0,2.25F,.55F}, {1,.09F,.1F});
            // Exercise the post-IK finger and shoulder response on both cooked rigs.
            std::array<math::Vec3, 3> pad{};
            std::array<math::Vec3, 3> shoulder{};
            for (int i = 0; i < 3; ++i) {
                auto sample = desc;
                auto& state = sample.player;
                state.adsAlpha = state.weapon.adsAlpha = state.animation.adsAlpha = 1.F;
                if (i == 1) state.animation.rifleShot = {.trigger=1.F, .squeeze=.8F, .shoulder=1.F};
                animation::Mat4 eye, mount;
                if (!actor.samplePose(state.animation, 1.F/60, {1,0,0}, player::PlayerGripPose::RifleSupport) ||
                    !actor.socketTransform("socket_fps_eye", eye) || !actor.socketTransform("socket_rifle_ready", mount)) {
                    expect(false, "sample firing pose");
                    return;
                }
                const auto rig = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(state));
                state.rifleReadyMount = mount;
                state.rifleIdleCarryWeight = actor.rifleIdleCarryWeight();
                state.cameraPosition = animation::transformPoint(rig, animation::matrixTranslation(eye));
                const auto held = dev::evaluateFirstPersonPresentation(sample);
                if (!held.rightGripWorld || !held.leftGripWorld) {
                    expect(false, "firing grip pair");
                    return;
                }
                expect(held.rig.trigger.has_value() == (i == 1), "only an active trigger leaves the receiver mount");
                if (held.rig.trigger) {
                    const auto part = player::firstPersonAttachmentMatrix(*held.rig.trigger);
                    const auto delta = [&](math::Vec3 point) {
                        return (animation::transformPoint(part, point) -
                                animation::transformPoint(held.weaponWorld, point)).lengthSquared();
                    };
                    expect(delta({0,.041F,.054F}) < 1.e-9F && delta({0,.01F,.054F}) > 4.e-5F,
                           "the bottom of the trigger turns around the receiver pin");
                }
                actor.fitRifleShoulders(held.rifleClearance);
                player::PlayerHandTargets targets{rig, *held.rightGripWorld, *held.leftGripWorld, {}, true};
                if (local) actor.fitElbowPolesToHands(targets);
                if (!actor.skinPose(&targets, player::SkinningOutput::JointPalettes)) {
                    expect(false, "skin firing pose");
                    return;
                }
                animation::Mat4 after;
                expect(actor.socketTransform("socket_fps_eye", after) && after.values == eye.values &&
                       actor.socketTransform("socket_rifle_ready", after) && after.values == mount.values,
                       "the shoulder cannot move the eye or rifle socket");
                const auto joint = [&](std::string_view name) {
                    return animation::matrixTranslation(
                        actor.globalPose()->joints[animation::findJoint(actor.skeleton(), name).value()]);
                };
                const auto wrist = animation::findJoint(actor.skeleton(), "DEF-hand.R").value();
                const auto& hand = actor.globalPose()->joints[wrist];
                pad[i] = player::pose_detail::InverseBasis::from(hand).value()(
                    joint("DEF-f_index.03.R") - animation::matrixTranslation(hand));
                shoulder[i] = joint("DEF-upper_arm.R");
                expect(actor.stats().handConstraints.reached[0] && actor.stats().handConstraints.reached[1],
                       "both palms stay on the firing rig");
            }
            expect((pad[0] - pad[1]).lengthSquared() > .000036F &&
                   (pad[0] - pad[2]).lengthSquared() < 1.e-9F,
                   "the index finger moves relative to its palm and returns");
            expect((shoulder[0]-shoulder[1]).lengthSquared() > .000025F &&
                   (shoulder[0]-shoulder[2]).lengthSquared() < 1.e-9F,
                   "the trigger shoulder absorbs the impulse and recovers");
            for (float reload : {0.F, .55F}) {
                auto sample = desc;
                auto& state = sample.player;
                state.adsAlpha = state.weapon.adsAlpha = reload == 0.F ? 1.F : 0.F;
                state.weapon.reloading = reload > 0.F;
                state.weapon.reloadProgress = reload;
                state.animation.reloadAlpha = reload > 0.F ? 1.F : 0.F;
                animation::Mat4 eye, mount;
                if (!actor.samplePose(state.animation, 1.F / 60, {state.adsAlpha,0,0},
                                      player::PlayerGripPose::RifleSupport) ||
                    !actor.socketTransform("socket_fps_eye", eye) || !actor.socketTransform("socket_rifle_ready", mount)) {
                    expect(false, "sample rifle at cover");
                    return;
                }
                const auto rig = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(state));
                state.rifleReadyMount = mount;
                state.rifleIdleCarryWeight = actor.rifleIdleCarryWeight();
                state.cameraPosition = animation::transformPoint(rig, animation::matrixTranslation(eye));
                const auto free = dev::evaluateFirstPersonPresentation(sample);
                if (reload == 0.F) {
                    sample.rifleObstacles = {&room, placement};
                    const auto doorway = dev::evaluateFirstPersonPresentation(sample);
                    expect(doorway.rifleClearance == 0.F && doorway.weaponWorld.values == free.weaponWorld.values,
                           "a trigger or lintel outside the hold cannot disturb ADS");
                    add(physics::SurfaceKind::Cover, {0,1.25F,.522F}, {2,1.25F,.1F});
                }
                sample.rifleObstacles = {&room, placement};
                const auto wall = dev::evaluateFirstPersonPresentation(sample);
                const auto front = [](const auto& mesh, const auto& transform) {
                    float z = -100.F;
                    for (const auto& primitive : mesh.primitives)
                        for (const auto& point : primitive.positions)
                            z = std::max(z, animation::transformPoint(transform, point).z);
                    return z;
                };
                const auto part = wall.rig.magazine ? player::firstPersonAttachmentMatrix(*wall.rig.magazine)
                                                    : wall.weaponWorld;
                expect(wall.rifleClearance > .5F && front(geometry->receiver, free.weaponWorld) > .422F &&
                       front(geometry->receiver, wall.weaponWorld) < .422F && front(geometry->attachment, part) < .422F,
                       "real barrel and detached magazine withdraw from cover in the rendered root");
                expect((reload > 0.F) == wall.rig.magazine.has_value(), "a single magazine follows reload state");
                if (!wall.rightGripWorld || !wall.leftGripWorld) {
                    expect(false, "both grip targets at cover");
                    return;
                }
                actor.fitRifleShoulders(wall.rifleClearance);
                player::PlayerHandTargets targets{rig, *wall.rightGripWorld, *wall.leftGripWorld, {},
                                                  true, wall.projectSupportRelease};
                if (local) actor.fitElbowPolesToHands(targets);
                expect(actor.skinPose(&targets, player::SkinningOutput::JointPalettes), "skin both arms at cover");
                for (std::size_t side = 0; side < 2; ++side) {
                    animation::Mat4 palm;
                    const auto goal = animation::matrixTranslation(side ? targets.leftGripWorld : targets.rightGripWorld);
                    expect(actor.socketTransform(side ? "socket_palm_l" : "socket_palm_r", palm) &&
                        (animation::transformPoint(rig, animation::matrixTranslation(palm)) - goal).lengthSquared() < 1.e-6F,
                        "final palm follows the moved rifle or the magazine");
                }
            }
        }
    }
    float largestResidual = 0;
    float smallestForwardDot = 1;
    float smallestRightMargin = 1000;
    float maximumSightError = 0;
    std::size_t sightSamples = 0;
    std::size_t ticks = 0;
    std::array<std::size_t, 2> visibleHandVertices{};
    player::CharacterAnimationState animationState;
    // Retain the original 288-tick gate, then change requests during the
    // existing fades and settle back into Idle. No extra animation clock.
    using Clip = player::CharacterAnimationClip;
    std::vector requests{std::pair{Clip::Idle, 72}, std::pair{Clip::Walk, 72},
        std::pair{Clip::Sprint, 72}, std::pair{Clip::Idle, 72}, std::pair{Clip::Walk, 2},
        std::pair{Clip::Sprint, 2}, std::pair{Clip::Walk, 2}, std::pair{Clip::Idle, 2},
        std::pair{Clip::Sprint, 2}, std::pair{Clip::Idle, 24}, std::pair{Clip::Walk, 2},
        std::pair{Clip::Sprint, 2}, std::pair{Clip::Idle, 24}};
    if (productionComposition && !aimSequence) {
        requests.emplace_back(Clip::Slide, 36);
    }
    const std::array<std::size_t, 4> shotTicks{16, 79, 84, 144};
    const std::array<std::size_t, 3> reloadStartTicks{36, 106, 207};
    const math::Vec3 shotEnd{8, 1, 24};
    const auto dot = [](math::Vec3 a, math::Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
    math::Vec3 feet{3, 1.5F, -21};
    std::size_t sprintVisualSamples = 0, slideVisualSamples = 0;
    for (auto [clip, frames] : requests) {
        desc.player.animation.locomotionClip = clip;
        desc.player.animation.stride01 = .65F;
        for (int phase = 0; phase < frames; ++phase) {
            auto& weaponState = desc.player.weapon;
            weaponState.timeSinceLastShotSeconds += 1.F / 60;
            const bool fired = std::ranges::find(shotTicks, ticks) != shotTicks.end() ||
                (aimSequence && (ticks == 258 || ticks == 298));
            if (fired) {
                ++weaponState.shotIndex;
                weaponState.timeSinceLastShotSeconds = 0;
                desc.player.shotFeedback = dev::FirstPersonShotFeedback{"ar_01", weaponState.shotIndex, shotEnd, true, false};
            }
            const auto reloadStart = std::ranges::find_if(reloadStartTicks, [ticks](const std::size_t start) {
                return ticks >= start && ticks - start < 24;
            });
            weaponState.reloading = reloadStart != reloadStartTicks.end();
            weaponState.reloadProgress = weaponState.reloading
                ? static_cast<float>(ticks - *reloadStart) / 24.F : 1.F;
            const bool aimHeld = aimSequence && ticks > 0 &&
                (ticks < 116 || (ticks >= 129 && ticks < 197) || ticks >= 216);
            const float aimTarget = aimHeld && !weaponState.reloading ? 1.F : 0.F;
            desc.player.adsAlpha += std::clamp(aimTarget - desc.player.adsAlpha, -1.F / 9, 1.F / 9);
            weaponState.adsAlpha = desc.player.adsAlpha;

            desc.player.cameraRollDegrees = std::sin(static_cast<float>(ticks) * .13F) * 12.F;
            desc.player.animation.thirdPersonBodyPitchDegrees = clip == player::CharacterAnimationClip::Sprint ? 8 : 0;
            desc.player.animation.thirdPersonBodyRollDegrees = std::sin(static_cast<float>(ticks) * .1F) * 2;
            desc.player.position = {3, 0, -5};
            desc.player.view.yawDegrees = static_cast<float>(ticks) * 2;
            desc.player.cameraView = desc.player.view;
            if (aimSequence) {
                desc.player.cameraView.yawDegrees += std::sin(static_cast<float>(ticks) * .103F) * 10.F;
                desc.player.cameraView.pitchDegrees = std::sin(static_cast<float>(ticks) * .079F) *
                    (ticks < 240 ? 32.F : 87.F);
            }
            if (productionComposition) {
                player::CharacterAnimationInput input;
                const auto facing = player::viewVectors(desc.player.view);
                input.facingForward = facing.horizontalForward;
                input.facingRight = facing.horizontalRight;
                input.speed01 = clip == Clip::Idle ? 0 : clip == Clip::Sprint || clip == Clip::Slide ? .9F : .5F;
                const float speed = input.speed01 * 8.F;
                input.velocity = {std::sin(static_cast<float>(ticks) * .07F) * speed, 0,
                                  std::cos(static_cast<float>(ticks) * .07F) * speed};
                input.cameraRollDegrees = desc.player.cameraRollDegrees;
                input.sprintHeld = clip == Clip::Sprint;
                if (clip == Clip::Slide) input.movementMode = nemisis::movement::MovementMode::Sliding;
                if (!aimSequence && (clip == Clip::Sprint || clip == Clip::Slide)) {
                    desc.player.cameraView.pitchDegrees = std::sin(static_cast<float>(ticks) * .079F) * 18.F;
                }
                feet = feet + input.velocity * input.fixedDeltaSeconds;
                desc.player.position = feet;
                desc.player.movementMode = input.movementMode;
                input.adsHeld = aimHeld;
                input.weapon = weaponState;
                input.weaponFired = fired;
                desc.player.animation = player::updateCharacterAnimation(animationState, input);
                expect(desc.player.animation.locomotionClip == clip,
                       "actual gameplay animation composition follows Idle/Walk/Sprint requests with view-relative facing");
            }
            const player::ProjectRifleAim aim{
                productionComposition ? player::projectWeaponChestFollowWeight(
                    desc.player.animation, desc.player.adsAlpha, desc.player.cameraView.pitchDegrees) : desc.player.adsAlpha,
                desc.player.cameraView.pitchDegrees + desc.player.animation.thirdPersonBodyPitchDegrees,
                desc.player.cameraView.yawDegrees - desc.player.view.yawDegrees,
            };
            expect(animator.samplePose(desc.player.animation, 1.F / 60, aim), "one fixed-tick sample");
            expect(!animator.samplePose(desc.player.animation, 1.F / 60), "an unconsumed sample cannot advance twice");
            expect(!animator.skinnedMesh() && !animator.skinnedCompanion(),
                   "sample never exposes stale mesh as the new skin");
            animation::Mat4 eye;
            expect(animator.socketTransform("socket_fps_eye", eye), "eye is available before hand constraints");
            animation::Mat4 chestMount;
            expect(animator.socketTransform("socket_rifle_ready", chestMount),
                   "weapon mount follows the sampled chest ancestor");
            desc.player.rifleReadyMount = chestMount;
            desc.player.rifleIdleCarryWeight = animator.rifleIdleCarryWeight();
            desc.player.projectStanceOffsetY = 0.0F;
            auto model = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(desc.player));
            desc.player.cameraPosition = animation::transformPoint(model, animation::matrixTranslation(eye));
            if (clip == Clip::Slide) {
                const float eyeCeiling = feet.y + 1.12F;
                desc.player.projectStanceOffsetY = std::min(0.0F, eyeCeiling - desc.player.cameraPosition.y);
                desc.player.cameraPosition.y += desc.player.projectStanceOffsetY;
                model = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(desc.player));
                expect(desc.player.cameraPosition.y <= eyeCeiling + 1e-5F &&
                       (animation::transformPoint(model, animation::matrixTranslation(eye)) -
                        desc.player.cameraPosition).lengthSquared() < 1e-9F,
                       "slide keeps the real eye and skin root together at collision height");
            }
            auto presentation = dev::evaluateFirstPersonPresentation(desc);
            if (!presentation.muzzleWorld || !presentation.rightGripWorld || !presentation.leftGripWorld) {
                expect(false, "real M4 contact goals");
                return;
            }
            if (desc.player.adsAlpha >= .999F && !weaponState.reloading &&
                weaponState.timeSinceLastShotSeconds >= .115F) {
                const auto cameraForward = player::viewVectors(desc.player.cameraView).forward;
                const auto sightForward = animation::transformDirection(presentation.weaponWorld, sight->worldForward);
                const auto rear = animation::transformPoint(presentation.weaponWorld, sight->worldPosition);
                const auto eyeToRear = rear - desc.player.cameraPosition;
                const float depth = dot(eyeToRear, cameraForward);
                const float error = std::sqrt((eyeToRear - cameraForward * depth).lengthSquared());
                maximumSightError = std::max(maximumSightError, error);
                ++sightSamples;
                expect(depth > .10F && error < .0001F && dot(sightForward, cameraForward) > .999995F,
                       "settled M4 aperture and front sight are centered along the displayed camera ray");
                if (ticks == 14) {
                    auto hip = desc;
                    hip.player.adsAlpha = 0;
                    const auto hipRear = animation::transformPoint(
                        dev::evaluateFirstPersonPresentation(hip).weaponWorld, sight->worldPosition);
                    expect((hipRear - rear).lengthSquared() > .06F * .06F,
                           "ADS physically raises and centers the real sight from the hip pose");
                }
            }
            if (fired || ticks == 23 || (weaponState.reloading && (ticks - *reloadStart) % 12 == 0) || ticks == 60) {
                auto neutral = desc;
                neutral.player.weapon = {};
                const auto base = dev::evaluateFirstPersonPresentation(neutral);
                const auto displacement = animation::matrixTranslation(presentation.weaponWorld) -
                                          animation::matrixTranslation(base.weaponWorld);
                const auto baseUp = animation::transformDirection(base.weaponWorld, {0, 1, 0});
                if (fired) {
                    const auto baseForward = animation::transformDirection(base.weaponWorld, {0, 0, 1});
                    const auto shotForward = animation::transformDirection(presentation.weaponWorld, {0, 0, 1});
                    const float kickScale = 1.F - .30F * weaponState.adsAlpha;
                    expect(dot(displacement, baseForward) < -.023F * kickScale &&
                               dot(shotForward, baseUp) > .05F * kickScale,
                           "M4 backs into the shoulder and pitches up immediately on a shot");
                } else if (weaponState.reloading && weaponState.reloadProgress == .5F) {
                    // At the sprint stop the unarmed timer leaves a second
                    // downward load on the neutral carry. Reload owns that
                    // channel. Isolate its stroke on the same sampled chest,
                    // then check the composed motion on the braking frame too.
                    auto unloaded = neutral;
                    unloaded.player.animation.step.braking = 0.F;
                    unloaded.player.animation.step.plant = 0.F;
                    const auto reference = dev::evaluateFirstPersonPresentation(unloaded);
                    unloaded.player.weapon = weaponState;
                    const auto action = dev::evaluateFirstPersonPresentation(unloaded);
                    const auto stroke = animation::matrixTranslation(action.weaponWorld) -
                                        animation::matrixTranslation(reference.weaponWorld);
                    expect(dot(stroke, animation::transformDirection(reference.weaponWorld, {0,1,0})) < -.039F &&
                           dot(displacement, baseUp) < -.020F, "the reload timer dips the rifle through a sprint stop");
                } else {
                    expect(displacement.lengthSquared() < 1e-12F && presentation.weaponWorld.values == base.weaponWorld.values,
                           "kick recovery, reload start and reload completion meet the idle mount");
                }
            }
            const player::PlayerHandTargets targets{model, *presentation.rightGripWorld, *presentation.leftGripWorld, {},
                presentation.weaponAssetId == dev::kProjectReadyWeaponAssetId, presentation.projectSupportRelease};
            const auto physicalFiring = std::ranges::find(weapon.nodeMarkers, std::string_view("socket_grip_r"),
                                                          &assets::GltfNodeMarker::name);
            const auto physicalSupport = std::ranges::find(weapon.nodeMarkers, std::string_view("socket_field_support_surface"),
                                                           &assets::GltfNodeMarker::name);
            expect(physicalFiring != weapon.nodeMarkers.end() && physicalSupport != weapon.nodeMarkers.end(),
                   "actual M4 positional pistol/handguard anchors remain available alongside palm frames");
            if (physicalFiring != weapon.nodeMarkers.end() && physicalSupport != weapon.nodeMarkers.end()) {
                const auto actualFiring = animation::transformPoint(presentation.weaponWorld, physicalFiring->worldPosition);
                const auto actualSupport = animation::transformPoint(presentation.weaponWorld, physicalSupport->worldPosition);
                const auto supportDistance = (animation::matrixTranslation(targets.leftGripWorld) - actualSupport).lengthSquared();
                expect((animation::matrixTranslation(targets.rightGripWorld) - actualFiring).lengthSquared() < .02F * .02F,
                       "real DEF-hand.R target stays on the pistol grip across the entire reload");
                if (weaponState.reloading && weaponState.reloadProgress > .42F && weaponState.reloadProgress < .65F) {
                    expect(supportDistance > .06F * .06F,
                           "the real support hand leaves the fore-end during the middle of the reload");
                } else if (!weaponState.reloading || weaponState.reloadProgress == 0.0F ||
                           weaponState.reloadProgress > .94F) {
                    expect(supportDistance < .01F * .01F,
                           "real DEF-hand.L is back at its physical fore-end contact at rest and after reload");
                }
            }
            // Semantic right-hand contract: camera-relative side, real firing
            // grip and original .R/.L anatomy. No fixed screenshot pixel oracle.
            const float yaw = desc.player.cameraView.yawDegrees * (3.14159265358979323846F / 180.F);
            const float pitch = desc.player.cameraView.pitchDegrees * (3.14159265358979323846F / 180.F);
            const float roll = desc.player.cameraRollDegrees * (3.14159265358979323846F / 180.F);
            const math::Vec3 horizontalRight{-std::cos(yaw), 0, std::sin(yaw)};
            const math::Vec3 unrolledUp{-std::sin(yaw) * std::sin(pitch), std::cos(pitch),
                                        -std::cos(yaw) * std::sin(pitch)};
            // Physical view-right includes camera roll, not only world-up strafe.
            // Derive it independently from the public camera angles.
            const auto cameraRight = horizontalRight * std::cos(roll) + unrolledUp * std::sin(roll);
            const auto firingOffset = animation::matrixTranslation(targets.rightGripWorld) - desc.player.cameraPosition;
            const float rightMargin = dot(firingOffset, cameraRight);
            if (desc.player.adsAlpha == 0) {
                smallestRightMargin = std::min(smallestRightMargin, rightMargin);
            }
            if (desc.player.adsAlpha == 0 && rightMargin <= 0) {
                const auto authoredWorld = animation::multiply(model, chestMount);
                const auto authoredX = animation::transformDirection(authoredWorld, {1, 0, 0});
                const auto eyeLocal = animation::matrixTranslation(eye);
                const auto mountLocal = animation::matrixTranslation(chestMount);
                std::cerr << "Ready hip side tick=" << ticks << " locomotion=" << static_cast<int>(clip)
                          << " camera_right_margin_m=" << rightMargin
                          << " authored_x_derivative=" << dot(authoredX, cameraRight)
                          << " eye_model=" << eyeLocal.x << ',' << eyeLocal.y << ',' << eyeLocal.z
                          << " mount_model=" << mountLocal.x << ',' << mountLocal.y << ',' << mountLocal.z << '\n';
            }
            expect(desc.player.adsAlpha > 0 || rightMargin > 0,
                   "hip firing grip stays right of anatomical camera across movement and yaw");
            const auto weaponForward = animation::transformPoint(presentation.weaponWorld, {0, 0, 1}) -
                                       animation::matrixTranslation(presentation.weaponWorld);
            const float forwardDot = dot(weaponForward, {std::sin(yaw), 0, std::cos(yaw)});
            smallestForwardDot = std::min(smallestForwardDot, forwardDot);
            expect(forwardDot > 0,
                   "right-handed weapon points ahead rather than toward the player");
            expect(presentation.rig.weapon.scale.x > 0 && presentation.rig.weapon.scale.y > 0 &&
                       presentation.rig.weapon.scale.z > 0,
                   "right-handed pose never uses negative mesh scale");
            expect(animator.skinPose(&targets), "common constrained pose skins both original meshes");
            if (productionComposition && !aimSequence && (clip == Clip::Sprint || clip == Clip::Slide)) {
                const auto camera = player::firstPersonAttachmentMatrix({
                    .yawDegrees = desc.player.cameraView.yawDegrees,
                    .pitchDegrees = -desc.player.cameraView.pitchDegrees,
                    .rollDegrees = -desc.player.cameraRollDegrees});
                const auto forward = animation::transformDirection(camera, {0, 0, 1});
                const auto up = animation::transformDirection(camera, {0, 1, 0});
                const auto right = animation::transformDirection(camera, {-1, 0, 0});
                const auto visible = [&](math::Vec3 point) {
                    const auto p = point - desc.player.cameraPosition;
                    const float z = dot(p, forward);
                    return z > .03F && std::abs(dot(p, right)) < z * 1.3397F &&
                        std::abs(dot(p, up)) < z * .7536F;
                };
                std::size_t weaponVertices = 0;
                std::size_t armsVertices = 0;
                for (const auto& primitive : weapon.primitives) {
                    weaponVertices += std::ranges::count_if(primitive.positions, [&](math::Vec3 pos) {
                        return visible(animation::transformPoint(presentation.weaponWorld, pos));
                    });
                }
                for (const auto& primitive : animator.skinnedMesh()->primitives) {
                    armsVertices += std::ranges::count_if(primitive.positions, [&](math::Vec3 pos) {
                        return visible(animation::transformPoint(model, pos));
                    });
                }
                const auto muzzle = animation::matrixTranslation(*presentation.muzzleWorld);
                expect(weaponVertices > 800 && armsVertices > 200 && visible(muzzle),
                       "real rifle muzzle, receiver and arms remain visible while travelling in a sprint or slide");
                (clip == Clip::Slide ? slideVisualSamples : sprintVisualSamples)++;
            }
            const auto& result = animator.stats().handConstraints;
            if (result.status != player::HandConstraintStatus::Applied) {
                std::cerr << "Ready tick=" << ticks << " ADS=" << desc.player.adsAlpha
                          << " pitch=" << desc.player.cameraView.pitchDegrees << " residual=" << result.residualMeters[0] << ','
                          << result.residualMeters[1] << '\n';
            }
            expect(result.status == player::HandConstraintStatus::Applied,
                   "both actual authored M4 surface targets are reachable");
            for (std::size_t side = 0; side < 2; ++side) {
                animation::Mat4 palm;
                expect(animator.socketTransform(side == 0 ? "socket_palm_r" : "socket_palm_l", palm),
                       "physical palm socket follows final skeleton");
                const auto goal =
                    animation::matrixTranslation(side == 0 ? targets.rightGripWorld : targets.leftGripWorld);
                const auto actual = animation::transformPoint(model, animation::matrixTranslation(palm));
                const float residual = std::sqrt((goal - actual).lengthSquared());
                largestResidual = std::max(largestResidual, residual);
                expect(residual <= .001F && result.orientationResidualDegrees[side] <= .5F,
                       "actual final palm/M4 contact is within 1 mm and 0.5 degrees");
                math::Vec3 skinCenter{};
                std::size_t handVertices = 0;
                for (std::size_t p = 0; p < arms.primitives.size(); ++p) {
                    const auto& source = arms.primitives[p];
                    if (source.skinIndex < 0) { continue; }
                    for (std::size_t v = 0; v < source.positions.size(); ++v) {
                        float handWeight = 0;
                        for (std::size_t slot = 0; slot < 4; ++slot) {
                            if (handOwnership[source.joints[v][slot]][side]) { handWeight += source.weights[v][slot]; }
                        }
                        if (handWeight > .75F) {
                            skinCenter = skinCenter + animator.skinnedMesh()->primitives[p].positions[v]; ++handVertices;
                        }
                    }
                }
                expect(handVertices > 0, "actual visible Project hand skin is weighted to its independently selected source bone");
                if (handVertices) {
                    skinCenter = animation::transformPoint(model, skinCenter * (1.F / static_cast<float>(handVertices)));
                    const auto other = animation::matrixTranslation(side == 0 ? targets.leftGripWorld : targets.rightGripWorld);
                    expect((skinCenter - goal).lengthSquared() < .10F * .10F &&
                               (skinCenter - goal).lengthSquared() < (skinCenter - other).lengthSquared(),
                           "visible real Project hand geometry follows firing/support ownership, not only named socket markers");
                }
            }
            animation::Mat4 afterEye;
            expect(animator.socketTransform("socket_fps_eye", afterEye) && eye.values == afterEye.values,
                   "hand IK never feeds back into the anatomical camera eye");
            animation::Mat4 afterMount;
            expect(animator.socketTransform("socket_rifle_ready", afterMount) && chestMount.values == afterMount.values,
                   "hand IK never feeds back into the sampled chest weapon mount");
            if (ticks == 0) {
                testArmedIdleReadability(arms, *animator.skinnedMesh(), *animator.skinnedCompanion(), weapon,
                                        handOwnership, model, presentation.weaponWorld, desc.player.cameraPosition,
                                        animation::matrixTranslation(targets.rightGripWorld));
                auto slide = desc;
                slide.player.animation.slideAlpha = 1.0F;
                const auto slideHip = dev::evaluateFirstPersonPresentation(slide);
                const auto slideOffset = slideHip.rig.weapon.position - presentation.rig.weapon.position;
                expect(dot(slideOffset, animation::transformDirection(presentation.weaponWorld, {0, 1, 0})) < -.02F,
                       "a slide lowers the M4 separately from the grounded armed pose");
                expect(std::abs(slideHip.rig.weapon.rollDegrees - presentation.rig.weapon.rollDegrees) > 4.0F,
                       "sliding tilts the rifle into a distinct pose");
                slide.player.adsAlpha = 1.0F;
                auto aimed = desc;
                aimed.player.adsAlpha = 1.0F;
                expect(dev::evaluateFirstPersonPresentation(slide).weaponWorld.values ==
                       dev::evaluateFirstPersonPresentation(aimed).weaponWorld.values,
                       "settled ADS still uses the same sight position and facing during slide");
                std::array<std::size_t, 2> handDepth{}, handHorizontal{}, handVertical{};
                std::array<math::Vec3, 2> handMin{{{1000, 1000, 1000}, {1000, 1000, 1000}}};
                std::array<math::Vec3, 2> handMax{{{-1000, -1000, -1000}, {-1000, -1000, -1000}}};
                for (const auto& primitive : animator.skinnedMesh()->primitives) {
                    for (std::size_t v = 0; v < primitive.positions.size(); ++v) {
                        const auto p = primitive.positions[v] - animation::matrixTranslation(eye);
                        for (std::size_t slot = 0; slot < 4; ++slot) {
                            const auto& name = arms.animationData->skins[0].joints[primitive.joints[v][slot]].name;
                            if (primitive.weights[v][slot] > .25F &&
                                (name.starts_with("DEF-hand.") || name.starts_with("DEF-f_") ||
                                 name.starts_with("DEF-thumb."))) {
                                const auto side = name.ends_with(".R") ? 0U : 1U;
                                handMin[side] = {std::min(handMin[side].x, p.x), std::min(handMin[side].y, p.y),
                                                 std::min(handMin[side].z, p.z)};
                                handMax[side] = {std::max(handMax[side].x, p.x), std::max(handMax[side].y, p.y),
                                                 std::max(handMax[side].z, p.z)};
                                if (p.z > .03F) {
                                    ++handDepth[side];
                                    handHorizontal[side] += std::abs(p.x) < p.z * 1.3397F;
                                    handVertical[side] += std::abs(p.y) < p.z * .7536F;
                                    if (std::abs(p.y) < p.z * .7536F && std::abs(p.x) < p.z * 1.3397F) {
                                        ++visibleHandVertices[side];
                                    }
                                }
                                break;
                            }
                        }
                    }
                }
                for (std::size_t side = 0; side < 2; ++side) {
                    const auto a = handMin[side], b = handMax[side];
                    std::cout << "Ready hip hand=" << side << " eye_relative_bounds=" << a.x << ',' << a.y << ','
                              << a.z << ':' << b.x << ',' << b.y << ',' << b.z
                              << " depth_horizontal_vertical=" << handDepth[side] << ',' << handHorizontal[side]
                              << ',' << handVertical[side] << '\n';
                }
            }
            expect(renderer.updateMeshResourceVertices(resources.at(std::string(dev::kProjectFPSArmsResourceId)),
                                                       *animator.skinnedMesh()) &&
                       renderer.updateMeshResourceVertices(resources.at(std::string(dev::kProjectFPSBodyResourceId)),
                                                           *animator.skinnedCompanion()),
                   "both visible meshes accept exactly this common pose");
            desc.firstPersonPresentation = &presentation;
            for (int renderOnly = 0; renderOnly < 2; ++renderOnly) {
                render::RenderFrameInfo frame;
                const auto stats = dev::DevRangeRenderSceneBuilder{}.append(frame, desc);
                for (const auto asset : {dev::kProjectFPSBodyAssetId, dev::kProjectFPSArmsAssetId}) {
                    const auto subset = std::ranges::find(frame.worldMeshes, asset, &render::RenderMesh3D::assetId);
                    expect(subset != frame.worldMeshes.end(), "both actual Project subsets are submitted");
                    if (subset != frame.worldMeshes.end()) {
                        const auto matrix = player::firstPersonAttachmentMatrix({subset->position, subset->scale,
                            subset->yawDegrees, subset->pitchDegrees, subset->rollDegrees});
                        bool coherent = true;
                        for (std::size_t row=0; row<4; ++row) for (std::size_t column=0; column<4; ++column) {
                            coherent &= std::abs(matrix.at(row,column) - model.at(row,column)) < 1e-6F;
                        }
                        expect(coherent, "real body/arms/eye/IK share the same root matrix through both camera-roll signs");
                    }
                }
                expect(stats.projectFPSBodyActive && stats.projectFPSArmsActive, "both actual subsets submitted");
                const bool recent = weaponState.shotIndex > 0 && weaponState.timeSinceLastShotSeconds < .075F;
                expect(stats.hitFeedbackLineCount == static_cast<std::size_t>(recent),
                       "the recent real-M4 shot owns exactly one trace");
                if (recent) {
                    const auto muzzle = animation::matrixTranslation(*presentation.muzzleWorld);
                    const bool flashActive = weaponState.timeSinceLastShotSeconds < 0.05F;
                    expect(frame.lightImpulses.empty() != flashActive,
                           "the real rifle flash has a shorter lifetime than the trace");
                    if (!frame.lightImpulses.empty()) {
                        const auto& flash = frame.lightImpulses.front();
                        const auto axis = animation::transformDirection(*presentation.muzzleWorld, {0, 0, 1});
                        const auto expected = muzzle + axis * (0.015F / math::length(axis));
                        expect(flash.layer == render::RenderMeshLayer::World &&
                               (flash.center - expected).lengthSquared() < 1e-8F,
                               "the flash lies in front of the cooked muzzle and uses the real rifle depth");
                        if (desc.player.adsAlpha >= 0.999F) {
                            expect(flash.halfExtents.x <= 0.0123F, "ADS limits the flash around the aperture");
                        }
                    }
                    expect(std::ranges::any_of(frame.worldLines, [muzzle, shotEnd](const auto& line) {
                        return (line.start - muzzle).lengthSquared() < 1e-10F &&
                               (line.end - shotEnd).lengthSquared() < 1e-10F;
                    }), "cooked muzzle starts the retained trace, and the simulation owns the endpoint");
                }
                const auto rifle = std::ranges::find(frame.worldMeshes, dev::kProjectReadyWeaponAssetId,
                                                     &render::RenderMesh3D::assetId);
                expect(rifle != frame.worldMeshes.end() && rifle->layer == render::RenderMeshLayer::World,
                       "rifle shares the actual body/arms projection");
                if (rifle != frame.worldMeshes.end()) {
                    expect((rifle->position - animation::matrixTranslation(presentation.weaponWorld)).lengthSquared() <
                               1e-10F,
                           "rendered rifle uses the same final pose as both contact targets");
                    const auto magazine = std::ranges::find(frame.worldMeshes, magazineHandle, &render::RenderMesh3D::mesh);
                    for (const auto name : {"socket_muzzle", "socket_palm_contact_r", "socket_palm_contact_l"}) {
                        const auto marker = std::ranges::find(weapon.nodeMarkers, std::string_view(name),
                                                              &assets::GltfNodeMarker::name);
                        const auto& target = std::string_view(name) == "socket_muzzle" ? presentation.muzzleWorld
                                             : std::string_view(name) == "socket_palm_contact_r"
                                                 ? presentation.rightGripWorld
                                                 : presentation.leftGripWorld;
                        const auto motion = player::evaluateProjectWeaponMotion(desc.player.animation, weaponState,
                            nemisis::weapons::WeaponClass::AssaultRifle, desc.player.adsAlpha, 0.0F);
                        if (marker == weapon.nodeMarkers.end() || !target) {
                            expect(false, "all presented muzzle and palm markers exist");
                            continue;
                        }
                        auto expected = worldPoint(*rifle, marker->worldPosition);
                        if (std::string_view(name) == "socket_palm_contact_l" && motion.supportReloadAlpha > 0) {
                            const auto socket = std::ranges::find(weapon.nodeMarkers, "socket_reload_l",
                                &assets::GltfNodeMarker::name);
                            if (socket != weapon.nodeMarkers.end() && magazine != frame.worldMeshes.end()) {
                                expected = expected + (worldPoint(*magazine, socket->worldPosition) - expected) * motion.supportReloadAlpha;
                            } else {
                                // Legacy fixtures without a separate reload marker use the authored free-hand path.
                                expected = worldPoint(*rifle, marker->worldPosition + motion.supportTravel);
                            }
                        }
                        expect((expected - animation::matrixTranslation(*target)).lengthSquared() < 1e-9F,
                               "rendered receiver and moving magazine reconstruct the muzzle and palm contacts");
                    }
                    expect(magazine != frame.worldMeshes.end(), "the real magazine has its own draw transform");
                    if (magazine != frame.worldMeshes.end()) {
                        const auto displacement = magazine->position - rifle->position;
                        expect((displacement - presentation.magazineWorldOffset).lengthSquared() < 1e-10F,
                               "displayed magazine uses the same cached offset as the sampled rifle");
                        if (weaponState.reloading && weaponState.reloadProgress == .5F) {
                            const auto up = animation::transformDirection(presentation.weaponWorld, {0, 1, 0});
                            expect(dot(displacement, up) < -.07F && displacement.lengthSquared() < .083F * .083F,
                                   "the real magazine visibly extracts downward during the reload");
                        } else if (!weaponState.reloading || weaponState.reloadProgress == 0) {
                            expect(displacement.lengthSquared() < 1e-10F, "the magazine is fully seated outside extraction");
                        }
                    }
                }
                expect(std::ranges::none_of(frame.worldMeshes,
                                            [](const auto& mesh) { return mesh.assetId == "chr_a1_fp_arms_01"; }),
                       "armed Project preview has no A1 fallback");
            }
            ++ticks;
            expect(animator.stats().sampledFrameCount == ticks && animator.stats().skinnedFrameCount == ticks,
                   "render-only frames never advance/sample/skin the logical pose");
            expect(!animator.skinPose(&targets), "a sampled pose is consumed only once");
        }
        if (clip == Clip::Idle && frames >= 24) {
            expect(animator.stats().currentClip == "Project M4 Armed Idle" && animator.stats().upperBodyClip.empty(),
                   "settled Idle returns to its authored clip without a stale Developer mask after interrupted requests");
        }
    }
    std::cout << "Project Ready " << (aimSequence ? "ADS" : productionComposition ? "production-input" : "direct-frame-stress")
              << " common-pose ticks=" << ticks << " max_world_contact_m=" << largestResidual
              << " min_weapon_camera_forward_dot=" << smallestForwardDot
              << " min_firing_camera_right_m=" << smallestRightMargin
              << " hip_hand_frustum_vertices=" << visibleHandVertices[0] << ',' << visibleHandVertices[1]
              << " centered_sight_samples=" << sightSamples << " max_sight_error_m=" << maximumSightError << '\n';
    if (aimSequence) {
        expect(sightSamples > 80U, "held ADS endpoint is exercised throughout the action sequence");
    }
    if (productionComposition && !aimSequence) {
        expect(sprintVisualSamples >= 72U && slideVisualSamples == 36U,
               "visibility covers full moving sprint and slide samples outside the world origin");
        std::cout << "Project camera motion visibility sprint=" << sprintVisualSamples
                  << " slide=" << slideVisualSamples << '\n';
    }
    expect(visibleHandVertices[0] > 10 && visibleHandVertices[1] > 10,
           "both actual weighted hands intersect the anatomical hip camera frustum (not an occlusion/pixel oracle)");
    auto mismatch = body;
    auto changed = std::make_shared<assets::GltfAnimationData>(*body.animationData);
    changed->nodes[0].name += "_different_source";
    mismatch.animationData = changed;
    player::PlayerSkeletalAnimator rejected;
    expect(!rejected.initialize(arms, &mismatch), "unrelated companion hierarchy fails closed");
}
#endif

void testLocalShadowPolicyPreservesSharedWorldResources() {
    using namespace nemisis;
    using namespace novacore;
    render::Renderer renderer;
    const auto resources = registerSceneMeshes(renderer);
    const auto world = dev::createDevRangeGreyboxWorld();
    dev::DevRangeRenderSceneDesc desc;
    desc.greyboxWorld = &world;
    desc.meshResources = &resources;
    desc.sky.enabled = false;
    desc.player.hasMovementState = true;
    desc.player.hasCameraRig = true;
    desc.player.activeWeaponId = "ar_01";
    desc.player.weapon.weaponId = "ar_01";
    desc.player.weapon.shotIndex = 1U;
    desc.player.shotFeedback = dev::FirstPersonShotFeedback{"ar_01", 1U, {}, false, false};
    desc.showFirstPersonRigDiagnostics = true;
    render::RenderFrameInfo frame;
    const auto stats = dev::DevRangeRenderSceneBuilder{}.append(frame, desc);
    std::size_t worldWeapons = 0, localMeshes = 0;
    for (const auto& mesh : frame.worldMeshes) {
        if (mesh.layer == render::RenderMeshLayer::ViewModel) {
            ++localMeshes;
            expect(!mesh.castsShadow && !mesh.receivesShadow, "legacy local viewmodels exclude shadows");
        } else if (mesh.assetId == "wpn_project_rifle_m4a1") {
            ++worldWeapons;
            expect(mesh.castsShadow && mesh.receivesShadow,
                "shared M4 resource still casts/receives in world showcase instances");
        } else if (mesh.assetId == "env_project_skybox1") {
            expect(!mesh.castsShadow && !mesh.receivesShadow, "sky shell never occludes the sun");
        }
    }
    expect(worldWeapons > 0 && localMeshes > 0, "same scene includes world weapons and local viewmodels");
    const auto localBoxes = std::ranges::count_if(frame.worldBoxes, [](const auto& box) {
        return !box.castsShadow && !box.receivesShadow;
    });
    expect(static_cast<std::size_t>(localBoxes) == stats.firstPersonBodyPrimitiveCount,
        "local diagnostic arms exclude shadows and shot feedback adds no solid boxes");
}

void testFrameInterpolatesAnatomicalCameraAndCachedWeaponTogether() {
    using namespace nemisis;
    using namespace novacore;
    render::Renderer renderer;
    auto resources = registerSceneMeshes(renderer);
    for (const auto id : {dev::kProjectFPSBodyResourceId, dev::kProjectFPSArmsResourceId}) {
        resources[std::string(id)] = renderer.registerMeshResource(std::string(id), makeMesh());
    }
    const auto world = dev::createDevRangeGreyboxWorld();
    dev::DevRangeRenderSceneDesc desc;
    desc.greyboxWorld = &world;
    desc.meshResources = &resources;
    desc.projectFPSPreview = true;
    desc.showWorldDebugLines = false;
    desc.player.hasMovementState = desc.player.hasCameraRig = true;
    desc.player.position = {3, 0, -5};
    desc.player.cameraPosition = {3, 1.65F, -5};
    desc.player.hasAnimationFrame = true;
    desc.player.weapon.weaponId = "ar_01";
    desc.player.weapon.shotIndex = 1;
    const math::Vec3 traceEnd{3, 1.65F, 20};
    desc.player.shotFeedback = dev::FirstPersonShotFeedback{"ar_01", 1, traceEnd, true, false};
    const auto pose = dev::evaluateFirstPersonPresentation(desc);
    desc.firstPersonPresentation = &pose;

    const dev::DevRangeRenderSceneBuilder builder;
    render::RenderFrameInfo base, intermediate;
    const auto baseStats = builder.append(base, desc);
    desc.cameraTravelOffset = {-0.08F, 0.0F, 0.03F};
    const auto newStats = builder.append(intermediate, desc);
    const auto same = [](math::Vec3 a, math::Vec3 b) { return (a-b).lengthSquared() < 1e-9F; };
    expect(same(intermediate.camera3D.position - base.camera3D.position, desc.cameraTravelOffset),
           "scene submits the fractional-tick translation to the actual render camera");
    expect(baseStats.projectFPSBodyActive && newStats.projectFPSArmsActive &&
           base.worldMeshes.size() == intermediate.worldMeshes.size(), "cached Project rig keeps its three draw submissions");
    std::size_t moved = 0;
    for (std::size_t i = 0; i < std::min(base.worldMeshes.size(), intermediate.worldMeshes.size()); ++i) {
        const auto& a = base.worldMeshes[i];
        const auto& b = intermediate.worldMeshes[i];
        const bool local = a.assetId == dev::kProjectFPSBodyAssetId || a.assetId == dev::kProjectFPSArmsAssetId ||
            a.layer == render::RenderMeshLayer::ViewModel;
        moved += local ? 1 : 0;
        expect(a.mesh == b.mesh && same(b.position-a.position, local ? desc.cameraTravelOffset : math::Vec3{}),
               "only local arms, body and weapon translate with the camera and keep the same pose");
    }
    expect(moved == 3, "test exercises all three local mesh submissions");
    expect(!base.lightImpulses.empty() && base.lightImpulses.size() == intermediate.lightImpulses.size(),
           "the cached pose supplies the same light impulses before and after interpolation");
    for (std::size_t i = 0; i < std::min(base.lightImpulses.size(), intermediate.lightImpulses.size()); ++i) {
        expect(same(intermediate.lightImpulses[i].center - base.lightImpulses[i].center, desc.cameraTravelOffset),
               "the local feedback stays aligned to the weapon during camera interpolation");
    }
    expect(baseStats.hitFeedbackLineCount == 1 && newStats.hitFeedbackLineCount == 1 &&
           !base.worldLines.empty() && !intermediate.worldLines.empty() &&
           same(intermediate.worldLines.back().start - base.worldLines.back().start, desc.cameraTravelOffset) &&
           same(intermediate.worldLines.back().end, traceEnd),
           "tracer starts at interpolated muzzle and terminates at the fixed-tick hit point");

    ++desc.player.animation.poseGeneration;
    render::RenderFrameInfo cut, repeat, external;
    (void)builder.append(cut, desc);
    (void)builder.append(repeat, desc);
    external.resetTemporalHistory = true;
    (void)builder.append(external, desc);
    expect(!base.resetTemporalHistory && !intermediate.resetTemporalHistory && cut.resetTemporalHistory &&
           !repeat.resetTemporalHistory && external.resetTemporalHistory,
           "same-camera respawn rejects history on one draw and preserves other reset requests");
}

void testAnimatedOperatorGrip() {
    using namespace novacore::animation;
    using namespace nemisis;
    GripProfile profile;
    profile.weaponAsset = "wpn_project_rifle_m4a1";
    profile.weaponSocket = "socket_grip_r";
    profile.translation = {.05F,-.03F,.11F};
    profile.rotationDegrees = {13,24,-19};
    const auto catalog = makeSocketCatalogForFirstPersonWeapon(true);
    const auto marker = dev::operatorWeaponMarker(catalog,profile);
    expect(marker.has_value(),"Operator resolves the selected rotated weapon marker");
    if (!marker) return;
    for (const float yaw : {0.F,77.F}) {
        const auto hand = player::firstPersonAttachmentMatrix({.position={.2F,1.3F,-.4F},.yawDegrees=yaw});
        const auto held = dev::mountedOperatorWeapon(hand,{},*marker,profile);
        expect(held.has_value(),"Valid operator grip produces a draw");
        if (!held) return;
        const auto contact = multiply(player::firstPersonAttachmentMatrix(*held),*marker);
        const auto expected = multiply(hand,gripCorrection(profile));
        for (std::size_t i=0;i<16;++i)
            expect(std::abs(contact.values[i]-expected.values[i])<.0001F,
                   "Rendered grip follows the sampled operator hand and its full saved correction");
    }
    Mat4 broken{};
    broken.values.fill(0);
    expect(!dev::mountedOperatorWeapon(broken,{},*marker,profile),"Degenerate operator hand skips the attachment");
    profile.weaponSocket = "absent";
    expect(!dev::operatorWeaponMarker(catalog,profile),"Missing operator weapon marker is diagnosed");
}

} // namespace

int main(int argc, char** argv) {
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
    testGrassContacts();
#endif
    if (argc==3 && std::string_view(argv[1])=="--vesper-cell") {
        novacore::assets::GltfMeshData field;
        expect(novacore::assets::loadGltfMeshData(argv[2],field).ok(),"Engine imports the field GLB");
        if (failures) return EXIT_FAILURE;
        using namespace nemisis::player;
        using namespace novacore::animation;
        auto sample=[&](float t,float weight) {return sampleVesperCellPose(field,t,weight);};
        const auto seat=sample(0,1),out=sample(.60F,1),end=sample(1,1),cancel=sample(.60F,0);
        expect(seat && out && end && cancel,"Cooked field action resolves all states");
        if (failures) return EXIT_FAILURE;
        expect(seat->values==Mat4{}.values && end->values==seat->values && cancel->values==seat->values,
               "Start, completion and complete interruption mount the same cell in its socket");
        expect(matrixTranslation(*out).lengthSquared()>.008F,"A loaded cell visibly clears its slot");
        expect(vesperCellContactWeight(.16F,1)>0 && vesperCellContactWeight(.16F,1)<1 &&
               vesperCellContactWeight(.57F,1)==1 && vesperCellContactWeight(.95F,1)<1 &&
               vesperCellContactWeight(1,1)==0,"Logical support ownership follows the cell exchange");
        auto previous=*seat;
        for (int tick=1;tick<=100;++tick) {
            const auto next=sample(tick*.01F,1);
            expect(next && (matrixTranslation(*next)-matrixTranslation(previous)).lengthSquared()<.001F,
                   "Adjacent physical cell poses remain continuous");
            previous=*next;
        }
        return failures?EXIT_FAILURE:EXIT_SUCCESS;
    }
#if defined(NEMISIS_PROJECT_FPS_CANDIDATE_ROOT) && defined(NEMISIS_ENABLE_HAND_IK)
    if (argc == 2 && std::string_view(argv[1]) == "--ready-only") {
        testProjectReadyUsesOneConstrainedPose(true, true, "rifle_ready.glb");
        testProjectReadyUsesOneConstrainedPose();
        testProjectReadyUsesOneConstrainedPose(true);
        testProjectReadyUsesOneConstrainedPose(true, true);
        return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--ads-only") {
        testProjectReadyUsesOneConstrainedPose(true, true);
        return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }
#else
    (void)argc;
    (void)argv;
#endif
#if defined(NEMISIS_PROJECT_FPS_CANDIDATE_ROOT)
    testActualProjectFPSPreviewSubmitsAnimatedSubsets();
#endif
    testDevRangeRenderSceneBuildsExpectedSubmissions();
    testLocalShadowPolicyPreservesSharedWorldResources();
    testFrameInterpolatesAnatomicalCameraAndCachedWeaponTogether();
    testDevRangeRenderSceneMovesWeaponTowardSightlineInAds();
    testDevRangeRenderSceneViewmodelFollowsCameraAngles();
    testDevRangeRenderSceneAlignsWeaponMeshToCookedMuzzleSocket();
    testCookedMuzzleAndGripsFollowRenderedWeaponTransform();
    testSharedPresentationUsesActualCookedM4AndOneSnapshot();
    testSharedPresentationPreservesAuthoredGripOrientations();
    testDevRangeRenderSceneKeepsCookedWeaponAxes();
    testDevRangeRenderScenePlacesShowcaseAssetsInSpawnView();
    testDevRangeRenderSceneHidesLocalWorldBodyWhenCameraRigIsActive();
    testDevRangeRenderSceneRigsFirstPersonBodyForLookDown();
    testFirstPersonArmsHaveOnePresentationOwner();
    testDevRangeRenderSceneDrawsSocketDrivenShotFeedback();
    testHoloStepRendersWithoutDiagnostics();
    testDevRangeRenderSceneDrawsLanePressure();
    testDevRangeRenderSceneAcceptsSpeedClearTargetLayout();
    testOuterFacilitySubmitsBoundedPresentation();
    testAnimatedOperatorGrip();
    testReusingAuthoredSceneDraws();
    testPrototypeSelectsPropLodPerInstance();
    testFoliagePlacementAndFallback();
    testDevRangeRenderSceneCountsMissingMeshHandles();
    testDevRangeRenderSceneKeepsSkyboxMeshFallbackWhenSkyPassDisabled();
    testDevRangeRenderSceneHandlesMissingInputs();
    testDevRangeRenderSceneCanDisableDebugLines();
    testDevRangeRenderSceneDrawsMantleCandidateDebugLines();
    testDevRangeRenderSceneDrawsSweepDebugLines();
    testDevRangeRenderSceneDrawsContactDebugLines();

    if (failures > 0) {
        std::cerr << failures << " dev range render scene test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Dev range render scene tests passed\n";
    return EXIT_SUCCESS;
}
