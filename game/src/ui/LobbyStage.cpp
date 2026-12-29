#include "nemisis/ui/LobbyStage.hpp"

#include "nemisis/assets/DevAssetBindings.hpp"
#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "nemisis/render/ShowcaseAtmosphere.hpp"
#include "nemisis/settings/GameSettings.hpp"
#include "nemisis/world/AuthoredMeshes.hpp"
#include "novacore/animation/GripProfile.hpp"
#include "novacore/core/Log.hpp"
#include "novacore/render/WorldMeshDraw.hpp"
#include "novacore/world/WorldJson.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <future>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace nemisis::ui {
namespace {

using novacore::animation::GripProfile;
using novacore::animation::Mat4;
using novacore::math::Vec3;
using novacore::render::MeshResourceHandle;
using novacore::render::RenderFrameInfo;
using novacore::render::Renderer;
using novacore::world::WorldBox;
using novacore::world::WorldObject;
using MeshData = novacore::assets::GltfMeshData;

constexpr std::string_view bridgeId = "aur-giardino-bridge-deck";
constexpr std::array<std::string_view, 29> surroundings{
    bridgeId, "aur-giardino-bridge-rail-east", "aur-giardino-bridge-rail-west", "aur-lago",
    "obj-0028", "obj-0029", "obj-0030", "obj-0006", "obj-0047",
    "aur-giardino-pergola", "aur-giardino-terra-1", "aur-giardino-terra1",
    "aur-arboreto_jacaranda-001", "aur-arboreto_jacaranda-002",
    "aur-arboreto_sughera-002", "aur-orchard-019", "obj-0083",
    "aur-arboreto_azalea-018", "aur-arboreto_azalea-019", "aur-arboreto_azalea-020",
    "aur-arboreto_bosso-009", "aur-arboreto_bosso-010", "log-riva-00", "log-riva-17",
    "log-riva-18", "log-acqua-00", "log-acqua-17", "vic-parco", "rio-sambuco",
};
// Ordered so the two ends of the deck remain clear for the camera.
constexpr std::array<float, 4> twoSeats{-0.48F, 0.48F, 0.0F, 0.0F};
constexpr std::array<float, 4> threeSeats{0.0F, -0.91F, 0.91F, 0.0F};
constexpr std::array<float, 4> fourSeats{-0.46F, 0.46F, -1.37F, 1.37F};
constexpr float deckTop = 0.255F; // Oak plank tops in giardino_shapes.py.
constexpr float maxStageSeconds = 1200.0F;
constexpr float pi = std::numbers::pi_v<float>;
constexpr std::size_t maxWorldBytes = 4U * 1024U * 1024U;
constexpr std::uint64_t stageGeometryVertices = 550'000;
constexpr std::uint64_t stageEstimatedAssetBytes = 96U * 1024U * 1024U;

struct Equipment {
    std::string_view loadout;
    std::string_view asset;
};

constexpr std::array equipment{
    Equipment{"ar_01", "wpn_project_rifle_m4a1"},
    Equipment{"smg_01", "wpn_project_smg_fr17"},
    Equipment{"shotgun_01", "wpn_project_rifle_ncar"},
    Equipment{"sidearm_01", "wpn_project_sidearm_glock19"},
    Equipment{"wpn_a1_vesper_field_01", "wpn_a1_vesper_field_01"},
};

struct EquipmentAsset {
    std::shared_ptr<const MeshData> mesh;
    std::unique_ptr<assets::DevAssetBindings> bindings;
    GripProfile grip;
    std::optional<Mat4> marker;
    MeshResourceHandle handle{};
    bool registrationAttempted = false;
};

struct StageAssets {
    world::AuthoredMeshes scenery;
    std::shared_ptr<const MeshData> body;
    std::unique_ptr<player::PlayerSkeletalAnimator> animator;
    std::array<EquipmentAsset, equipment.size()> carried;
    std::vector<std::pair<std::string, std::shared_ptr<const MeshData>>> uploads;
    std::string bodyId{dev::kLocalPlayerBodyAssetId};
    Vec3 bridge{};
    std::string error;
    bool readyObserver = false;
};

std::size_t equipmentIndex(std::string_view id) {
    if (id.empty()) return 0;
    const auto it = std::ranges::find_if(equipment, [id](const Equipment& row) {
        return row.loadout == id || row.asset == id;
    });
    return static_cast<std::size_t>(it - equipment.begin());
}

Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

std::optional<Mat4> rigidSocket(Vec3 position, Vec3 up, Vec3 forward) {
    const auto right = cross(up, forward);
    const float rightLength = right.lengthSquared();
    const float forwardLength = forward.lengthSquared();
    if (!novacore::animation::isFinite(position) || !std::isfinite(rightLength) ||
        !std::isfinite(forwardLength) || rightLength < 1e-8F || forwardLength < 1e-8F) return {};
    const auto x = right * (1.0F / std::sqrt(rightLength));
    const auto z = forward * (1.0F / std::sqrt(forwardLength));
    const std::array columns{x, cross(z, x), z, position};
    Mat4 result{};
    for (std::size_t j = 0; j < columns.size(); ++j) {
        result.at(0, j) = columns[j].x;
        result.at(1, j) = columns[j].y;
        result.at(2, j) = columns[j].z;
    }
    return result;
}

std::optional<player::FirstPersonRigAttachment> carriedAttachment(const Mat4& hand,
    const player::FirstPersonRigAttachment& body, const Mat4& marker, const GripProfile& grip) {
    using namespace novacore::animation;
    const auto anchor = multiply(player::firstPersonAttachmentMatrix(body), hand);
    const auto placement = gripAttachmentPose(anchor, marker, grip);
    if (!placement) return {};
    const auto frame = rigidSocket(matrixTranslation(*placement), transformDirection(*placement, {0, 1, 0}),
        transformDirection(*placement, {0, 0, 1}));
    if (!frame) return {};
    constexpr float degrees = 180.0F / pi;
    const float forwardY = frame->at(1, 2);
    player::FirstPersonRigAttachment result;
    result.position = matrixTranslation(*frame);
    result.pitchDegrees = std::asin(std::clamp(-forwardY, -1.0F, 1.0F)) * degrees;
    if (std::abs(forwardY) < 0.999999F) {
        result.yawDegrees = std::atan2(frame->at(0, 2), frame->at(2, 2)) * degrees;
        result.rollDegrees = std::atan2(frame->at(1, 0), frame->at(1, 1)) * degrees;
    } else {
        result.yawDegrees = std::atan2(-frame->at(2, 0), frame->at(0, 0)) * degrees;
    }
    return result;
}

std::optional<std::string> loadBridgeDocument(novacore::world::WorldDocument& document) {
    constexpr auto mapPath = net::kAureliaMatchMapPath;
    std::error_code fileError;
    const auto size = std::filesystem::file_size(mapPath, fileError);
    if (fileError || size == 0 || size > maxWorldBytes) return "Aurelia preview map is unavailable";
    std::string bytes(static_cast<std::size_t>(size), '\0');
    std::ifstream input(mapPath, std::ios::binary);
    if (!input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()))) {
        return "Aurelia preview map could not be read";
    }
    return novacore::world::deserializeWorldJson(bytes, document);
}

bool loadScenery(StageAssets& result, const assets::GameAssetCatalog& catalog, std::stop_token stop) {
    novacore::world::WorldDocument document;
    if (auto error = loadBridgeDocument(document)) {
        result.error = std::move(*error);
        return false;
    }
    const auto* bridge = novacore::world::findWorldObject(document, bridgeId);
    if (!bridge || !std::holds_alternative<novacore::world::WorldMeshInstance>(bridge->data)) {
        result.error = "Missing Aurelia bridge deck";
        return false;
    }
    result.bridge = bridge->position;
    std::array<std::string_view, surroundings.size() * 2> accounted{};
    std::size_t accountCount = 0;
    std::uint64_t bytes = 0;
    const auto charge = [&](std::string_view assetId) {
        if (assetId.empty() || std::ranges::contains(std::span(accounted).first(accountCount), assetId)) return true;
        const auto* record = catalog.find(assetId);
        if (!record || record->estimatedBytes > stageEstimatedAssetBytes - bytes) return false;
        bytes += record->estimatedBytes;
        accounted[accountCount++] = assetId;
        return true;
    };
    for (const auto id : surroundings) {
        if (stop.stop_requested()) return false;
        const auto* object = novacore::world::findWorldObject(document, id);
        if (!object) continue;
        const auto* instance = std::get_if<novacore::world::WorldMeshInstance>(&object->data);
        if ((instance && !charge(instance->assetId)) || !charge(object->textureAssetId)) continue;
        auto placed = *object;
        if (id == "obj-0006") {
            // Only keep the meadow under the visible garden and distant façades.
            placed.position = result.bridge + Vec3{0.0F, 0.011F, -23.0F};
            placed.data = WorldBox{{32.0F, 0.01F, 35.0F}, false};
            placed.textureTiling = 22.0F;
        }
        if (auto error = world::addAuthoredMesh(result.scenery, placed, catalog, ".")) {
            if (id != bridgeId) {
                novacore::core::logWarning("lobby", *error);
                continue;
            }
            result.error = std::move(*error);
            return false;
        }
        if (result.scenery.vertices > stageGeometryVertices) {
            result.error = "Aurelia preview exceeds its scenery geometry budget";
            return false;
        }
    }
    if (result.scenery.instances.empty() || result.scenery.instances.front().id != bridgeId) {
        result.error = "Aurelia preview did not import its bridge";
        return false;
    }
    // The full city normally hides the edge of the small menu garden. Frame the shot
    // with an avenue and a second bank of trees, reusing already resident geometry.
    const auto plant = [&](std::string_view id, float x, float z, float size, float yaw) {
        const auto src = std::ranges::find(result.scenery.instances, id, &WorldObject::id);
        if (src == result.scenery.instances.end()) return;
        auto instance = *src;
        instance.id = "lobby-bank-" + std::to_string(result.scenery.instances.size());
        instance.position = result.bridge + Vec3{x, 0.006F, z};
        auto& mesh = std::get<novacore::world::WorldMeshInstance>(instance.data);
        mesh.scale = mesh.scale * size;
        mesh.rotationDegrees.y += yaw;
        result.scenery.instances.push_back(std::move(instance));
    };
    constexpr std::string_view oak = "aur-arboreto_sughera-002";
    constexpr std::string_view lilac = "aur-arboreto_jacaranda-002";
    constexpr std::string_view cypress = "obj-0083";
    constexpr std::string_view bloom = "aur-arboreto_azalea-018";
    for (int i = -4; i <= 4; ++i) {
        const float side = static_cast<float>(i);
        plant("vic-parco", side * 11.6F - 1.0F, -37.5F - 1.5F * std::abs(i % 3), 0.96F + .025F * i, 0);
        plant(i % 2 ? lilac : oak, side * 4.1F - 0.8F, -15.5F + static_cast<float>(i % 3),
            1.1F + 0.09F * (i % 3), static_cast<float>(i * 43));
        if (i % 2 == 0) plant(cypress, side * 3.5F - 3.0F, -18.3F, 1.24F, static_cast<float>(i * 24));
    }
    for (const auto sign : {-1.0F, 1.0F}) {
        plant(cypress, sign * 4.3F, -7.7F, 0.94F, 38.0F);
        plant(oak, sign * 6.1F, -7.3F, 1.1F, sign * 72.0F);
        for (int i = 0; i < 5; ++i) {
            plant(bloom, sign * (2.4F + .79F * i), -6.5F - .25F * (i % 2),
                .79F + .08F * (i % 3), sign * i * 57.0F);
        }
    }
    for (const auto& pair : result.scenery.assets) result.uploads.push_back(pair);
    return true;
}

std::filesystem::path readyCatalogRoot() {
    const auto staged = "project-fps-candidate/ready_assets.json";
    if (std::filesystem::is_regular_file(staged)) return ".";
#if defined(NEMISIS_PROJECT_FPS_PREVIEW)
    const std::filesystem::path buildRoot{NEMISIS_PROJECT_FPS_BUILD_ROOT};
    if (std::filesystem::is_regular_file(buildRoot / staged)) return buildRoot;
#endif
    return {};
}

bool loadOperator(StageAssets& result, assets::GameAssetCatalog& catalog, assets::DevAssetBindings& bindings) {
    const auto readyRoot = readyCatalogRoot();
    if (!readyRoot.empty() && catalog.mountFromJson(readyRoot / "project-fps-candidate/ready_assets.json").ok()) {
        constexpr std::array ids{dev::kProjectObserverAssetId};
        if (bindings.bindMissingAssets(catalog, ids, readyRoot).ready()) {
            result.body = bindings.meshCatalog().sharedMeshData(ids.front());
            result.bodyId = ids.front();
            result.readyObserver = true;
        }
    }
    if (!result.body) {
        constexpr std::array ids{dev::kLocalPlayerBodyAssetId};
        const auto loaded = bindings.bindMissingAssets(catalog, ids, ".");
        if (!loaded.ready()) {
            result.error = loaded.errors.empty() ? "Operator could not be imported" : loaded.errors.front();
            return false;
        }
        result.body = bindings.meshCatalog().sharedMeshData(ids.front());
    }
    result.animator = std::make_unique<player::PlayerSkeletalAnimator>();
    if (result.animator->initializeShared(result.body, player::SkinningOutput::JointPalettes)) return true;
    const auto& errors = result.animator->errors();
    result.error = errors.empty() ? "Operator idle could not be prepared" : errors.front();
    return false;
}

EquipmentAsset loadCarriedAsset(assets::GameAssetCatalog& catalog, std::size_t index, bool readyObserver) {
    EquipmentAsset result;
    result.bindings = std::make_unique<assets::DevAssetBindings>();
    auto id = equipment[index].asset;
    auto root = std::filesystem::path{"."};
    if (readyObserver && index == 0) {
        const auto readyRoot = readyCatalogRoot();
        if (!readyRoot.empty() && (catalog.contains(dev::kProjectReadyWeaponAssetId) ||
            catalog.mountFromJson(readyRoot / "project-fps-candidate/ready_assets.json").ok())) {
            id = dev::kProjectReadyWeaponAssetId;
            root = readyRoot;
        }
    }
    const std::array ids{id};
    const auto bound = result.bindings->bindMissingAssets(catalog, ids, root);
    if (!bound.ready()) {
        if (!bound.errors.empty()) novacore::core::logWarning("lobby", bound.errors.front());
        return result;
    }
    result.mesh = result.bindings->meshCatalog().sharedMeshData(id);
    result.grip = {std::string(dev::kLocalPlayerBodyAssetId), std::string(id), "socket_hand_r", "socket_grip_r", ""};
    if (result.mesh) {
        const auto& markers = result.mesh->nodeMarkers;
        const auto marker = std::ranges::find_if(markers,
            [&result](const auto& value) { return value.name == result.grip.weaponSocket; });
        if (marker != markers.end()) {
            result.marker = rigidSocket(marker->worldPosition, marker->worldUp, marker->worldForward);
        }
    }
    if (!result.marker) novacore::core::logWarning("lobby", "Missing carried asset socket: " + std::string(id));
    return result;
}

StageAssets prepareStage(std::stop_token stop, std::size_t initialWeapon) {
    StageAssets result;
    assets::GameAssetCatalog catalog;
    const auto loaded = catalog.loadFromJson("configs/assets/nemisis_assets.json");
    if (!loaded.ok()) { result.error = loaded.errors.front(); return result; }
    if (!loadScenery(result, catalog, stop) || stop.stop_requested()) return result;
    assets::DevAssetBindings bindings;
    if (!loadOperator(result, catalog, bindings)) return result;
    if (initialWeapon < equipment.size() && !stop.stop_requested())
        result.carried[initialWeapon] = loadCarriedAsset(catalog, initialWeapon, result.readyObserver);
    return result;
}

novacore::render::RenderCamera3D bridgeCamera(Vec3 origin, float seconds, std::size_t partySize, float aspect) {
    const float orbit = std::sin(seconds * 2.0F * pi / 20.0F);
    const Vec3 eye = origin + Vec3{0.26F + 0.36F * orbit, 1.53F, 4.38F - 0.19F * orbit};
    const Vec3 target = origin + Vec3{0.0F, 1.17F, -0.08F};
    const auto view = target - eye;
    constexpr float radToDegrees = 180.0F / pi;
    constexpr std::array horizontalRayScales{0.0F, 0.0F, 0.36F, 0.49F, 0.64F};
    // Fit the widest carry as well as the body at the outer bridge marks.
    // Only the lens widens on narrow windows; the orbit stays between the rails.
    const float partyFov = 2.0F * std::atan(horizontalRayScales[partySize] / std::max(aspect, 0.75F)) * radToDegrees;
    return {true, eye, std::atan2(view.x, view.z) * radToDegrees,
        std::atan2(view.y, std::hypot(view.x, view.z)) * radToDegrees, std::max(34.0F, partyFov), 0.04F, 84.0F};
}

player::ProjectRifleAim lobbyIdleMotion(float seconds) {
    // The cooked carry is a held pose. Rotate only the rig's chest branches
    // around it so breathing and a slow look-around keep the feet on the deck.
    const float breath = std::sin(seconds * 2.0F * pi / 3.9F);
    const float look = std::sin(seconds * 2.0F * pi / 8.6F);
    return {1.0F, 2.1F * breath, 3.7F * look};
}

struct LobbyCarry {
    player::FirstPersonRigAttachment equipment;
    player::PlayerHandTargets hands;
};

std::optional<LobbyCarry> readyCarry(player::PlayerSkeletalAnimator& animator,
    const player::CharacterAnimationFrame& idle, const EquipmentAsset& item, std::size_t index) {
    if (!item.mesh || !item.bindings || index >= 4) return {};
    Mat4 eye;
    if (!animator.socketTransform("socket_fps_eye", eye)) return {};
    dev::DevRangeRenderSceneDesc desc{};
    desc.projectFPSPreview = true;
    desc.projectRifleReady = item.grip.weaponAsset == dev::kProjectReadyWeaponAssetId;
    desc.useHandConstraints = true;
    desc.meshCatalog = &item.bindings->meshCatalog();
    auto& state = desc.player;
    state.animation = idle;
    state.hasAnimationFrame = state.hasCameraRig = state.hasMovementState = true;
    state.activeWeaponId = equipment[index].loadout;
    constexpr std::array classes{weapons::WeaponClass::AssaultRifle, weapons::WeaponClass::Smg,
        weapons::WeaponClass::Shotgun, weapons::WeaponClass::Sidearm};
    state.activeWeaponClass = classes[index];
    if (desc.projectRifleReady) {
        Mat4 mount;
        if (!animator.socketTransform("socket_rifle_ready", mount)) return {};
        state.rifleReadyMount = mount;
        state.rifleIdleCarryWeight = animator.rifleIdleCarryWeight();
    } else if (index == 0) {
        return {};
    }
    state.cameraPosition = novacore::animation::transformPoint(
        player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(state)),
        novacore::animation::matrixTranslation(eye));
    const auto pose = dev::evaluateFirstPersonPresentation(desc);
    if (pose.weaponAssetId != item.grip.weaponAsset || !pose.rightGripWorld || !pose.leftGripWorld) return {};
    LobbyCarry result{pose.rig.weapon, {player::firstPersonAttachmentMatrix(pose.rig.arms),
        *pose.rightGripWorld, *pose.leftGripWorld, {}, desc.projectRifleReady, pose.projectSupportRelease}};
    // Keep both palm targets in the same frame as the relaxed presentation.
    // The full-body solve can lower the forearms without altering the idle feet.
    constexpr float carryDrop = 0.13F;
    result.equipment.position.y -= carryDrop;
    result.hands.rightGripWorld.at(1, 3) -= carryDrop;
    result.hands.leftGripWorld.at(1, 3) -= carryDrop;
    return result;
}

novacore::render::RenderMesh3D actorDraw(MeshResourceHandle mesh, std::string_view id,
    const player::FirstPersonRigAttachment& attachment) {
    novacore::render::RenderMesh3D draw;
    draw.mesh = mesh;
    draw.assetId = id;
    draw.position = attachment.position;
    draw.scale = attachment.scale;
    draw.yawDegrees = attachment.yawDegrees;
    draw.pitchDegrees = attachment.pitchDegrees;
    draw.rollDegrees = attachment.rollDegrees;
    draw.color = {1, 1, 1, 1};
    return draw;
}

} // namespace

struct LobbyStage::State {
    std::jthread worker;
    std::future<StageAssets> pending;
    std::jthread equipmentWorker;
    std::future<EquipmentAsset> pendingEquipment;
    std::size_t equipmentJob = equipment.size();
    std::array<bool, equipment.size()> equipmentAttempted{};
    StageAssets assets;
    std::map<std::string, MeshResourceHandle> stageHandles;
    MeshResourceHandle operatorHandle{};
    float time = 0.0F;
    float inspectionYaw = 0.0F;
    float poseDelta = 0.0F;
    bool discardPending = false;
    bool discardEquipment = false;
    bool unavailable = false;
    bool poseReady = false;
    std::optional<LobbyCarry> fittedCarry;
    std::size_t posedEquipment = equipment.size();
    bool posedLoadedEquipment = false;
    bool visible = false;

    void start(std::size_t initialWeapon) {
        std::promise<StageAssets> promise;
        pending = promise.get_future();
        worker = std::jthread([promise = std::move(promise), initialWeapon](std::stop_token stop) mutable {
            try { promise.set_value(prepareStage(stop, initialWeapon)); }
            catch (...) { promise.set_exception(std::current_exception()); }
        });
    }

    bool prepare(Renderer& renderer, std::string_view selected) {
        if (unavailable) return false;
        if (pending.valid()) {
            if (pending.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
            try {
                auto result = pending.get();
                if (!discardPending) assets = std::move(result);
            } catch (const std::exception& error) {
                if (!discardPending) assets.error = error.what();
            }
            discardPending = false;
        }
        if (!assets.error.empty()) {
            novacore::core::logWarning("lobby", assets.error);
            for (const auto& entry : stageHandles) renderer.releaseMeshResource(entry.second);
            stageHandles.clear();
            assets = {};
            unavailable = true;
            return false;
        }
        if (!assets.animator) { start(equipmentIndex(selected)); return false; }

        // Upload one resource per frame and reveal only after the stage geometry
        // is ready, so model registration does not stall the first menu frame.
        if (!assets.uploads.empty()) {
            const auto& [id, mesh] = assets.uploads.back();
            const auto handle = renderer.registerSharedStaticMesh("lobby:" + id, mesh);
            if (!handle.isValid()) {
                assets.error = "Aurelia preview mesh registration failed: " + id;
                return false;
            }
            stageHandles.emplace(id, handle);
            assets.uploads.pop_back();
            return false;
        }
        if (!operatorHandle.isValid()) {
            operatorHandle = renderer.registerSharedMeshResource("lobby:operator", assets.body,
                novacore::render::MeshResourceUsage::DynamicVertices);
            if (!operatorHandle.isValid()) assets.error = "Aurelia preview operator registration failed";
            return false;
        }
        return true;
    }

    void prepareEquipment(std::span<const LobbyStageMember> members) {
        if (pendingEquipment.valid()) {
            if (pendingEquipment.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
            try {
                auto result = pendingEquipment.get();
                if (!discardEquipment) assets.carried[equipmentJob] = std::move(result);
            } catch (const std::exception& error) {
                if (!discardEquipment) novacore::core::logWarning("lobby", error.what());
            }
            discardEquipment = false;
        }
        for (const auto& member : members) {
            const auto index = equipmentIndex(member.weaponId);
            if (index >= equipment.size() || assets.carried[index].mesh || equipmentAttempted[index]) continue;
            equipmentAttempted[index] = true;
            equipmentJob = index;
            std::promise<EquipmentAsset> promise;
            pendingEquipment = promise.get_future();
            equipmentWorker = std::jthread([promise = std::move(promise), index,
                                           ready = assets.readyObserver](std::stop_token stop) mutable {
                try {
                    assets::GameAssetCatalog catalog;
                    const auto loaded = catalog.loadFromJson("configs/assets/nemisis_assets.json");
                    promise.set_value(loaded.ok() && !stop.stop_requested() ? loadCarriedAsset(catalog, index, ready) :
                        EquipmentAsset{});
                } catch (...) {
                    promise.set_exception(std::current_exception());
                }
            });
            return;
        }
    }

    void advancePose(Renderer& renderer, std::string_view selected, float dt) {
        const auto output = renderer.supportsGpuSkinning() ? player::SkinningOutput::JointPalettes :
            player::SkinningOutput::Vertices;
        const auto step = output == player::SkinningOutput::JointPalettes ? 1.0F / 60.0F : 1.0F / 30.0F;
        const auto index = equipmentIndex(selected);
        const bool loaded = index < equipment.size() && static_cast<bool>(assets.carried[index].mesh);
        const bool sidearm = index == 3;
        poseDelta += dt;
        if (poseReady && posedEquipment == index && posedLoadedEquipment == loaded && poseDelta < step) return;
        player::CharacterAnimationFrame idle;
        idle.idleBreath01 = (std::sin(time * 2.0F * pi / 3.9F) + 1.0F) * 0.5F;
        const auto grip = !assets.readyObserver ? player::PlayerGripPose::Standard :
            (sidearm ? player::PlayerGripPose::Sidearm : player::PlayerGripPose::RifleSupport);
        auto& animator = *assets.animator;
        const auto elapsed = std::exchange(poseDelta, 0.0F);
        if (!animator.samplePose(idle, elapsed, lobbyIdleMotion(time), grip)) return;
        std::optional<LobbyCarry> carry;
        if (assets.readyObserver && loaded) {
            try { carry = readyCarry(animator, idle, assets.carried[index], index); }
            catch (const std::exception&) {
                // Leave the rig usable if the optional cooked palm markers are missing.
            }
        }
        if (!animator.skinPose(carry ? &carry->hands : nullptr, output)) return;
        bool uploaded = output == player::SkinningOutput::JointPalettes &&
            renderer.updateSkinnedMeshResource(operatorHandle, 0, animator.jointPalette(player::PlayerMeshPart::Primary));
        if (!uploaded && animator.ensureCpuVertices()) {
            const auto* vertices = animator.skinnedMesh();
            uploaded = vertices && renderer.updateMeshResourceVertices(operatorHandle, *vertices);
        }
        if (uploaded) {
            poseReady = true;
            posedEquipment = index;
            posedLoadedEquipment = loaded;
            fittedCarry = std::move(carry);
        }
    }

    void drawOperator(RenderFrameInfo& frame, Renderer& renderer, const LobbyStageMember& member,
                      float seat, bool local, bool& uploadedEquipment) {
        if (!local && !member.operatorId.empty() && member.operatorId != "pilot_vanguard" &&
            member.operatorId != assets.bodyId && member.operatorId != dev::kLocalPlayerBodyAssetId) return;
        const auto side = local ? -1.0F : 1.0F;
        player::FirstPersonRigAttachment body;
        body.position = assets.bridge + Vec3{seat, deckTop, -0.13F * std::abs(seat)};
        body.yawDegrees = inspectionYaw + 14.0F + side * 4.0F - seat * 10.0F;
        frame.worldMeshes.push_back(actorDraw(operatorHandle, assets.bodyId, body));

        const auto index = equipmentIndex(member.weaponId);
        if (index >= equipment.size()) return;
        auto& item = assets.carried[index];
        if (!item.mesh || (!item.marker && (!fittedCarry || index != posedEquipment))) return;
        if (!item.registrationAttempted && !uploadedEquipment) {
            item.registrationAttempted = true;
            item.handle = renderer.registerSharedStaticMesh("lobby:" + item.grip.weaponAsset, item.mesh);
            uploadedEquipment = true;
            if (item.handle.isValid()) novacore::core::logInfo("lobby", "Carried asset ready: " + item.grip.weaponAsset);
            else novacore::core::logWarning("lobby", "Carried asset registration failed: " + item.grip.weaponAsset);
        }
        if (!item.handle.isValid()) return;
        if (fittedCarry && index == posedEquipment) {
            auto attachment = fittedCarry->equipment;
            attachment.position = novacore::animation::transformPoint(player::firstPersonAttachmentMatrix(body),
                attachment.position);
            attachment.yawDegrees += body.yawDegrees;
            frame.worldMeshes.push_back(actorDraw(item.handle, item.grip.weaponAsset, attachment));
            return;
        }
        Mat4 hand;
        if (fittedCarry) {
            // Guest equipment reuses the visible right palm of the shared
            // character pose, including when its model differs from the host's.
            hand = fittedCarry->hands.rightGripWorld;
        } else if (!assets.animator->socketTransform(item.grip.handJoint, hand)) {
            return;
        }
        if (const auto attachment = carriedAttachment(hand, body, *item.marker, item.grip)) {
            frame.worldMeshes.push_back(actorDraw(item.handle, item.grip.weaponAsset, *attachment));
        }
    }
};

LobbyStage::LobbyStage() : state_(std::make_unique<State>()) {}
LobbyStage::~LobbyStage() = default;

bool LobbyStage::append(RenderFrameInfo& frame, Renderer& renderer, std::span<const LobbyStageMember> members,
    const settings::VideoSettings& video, float deltaSeconds, bool reducedMotion, float inspectionYaw) {
    auto& stage = *state_;
    constexpr std::array defaults{LobbyStageMember{"pilot_vanguard", "ar_01"}};
    if (members.empty()) members = defaults;
    if (!stage.prepare(renderer, members.front().weaponId)) return false;
    members = members.first(std::min<std::size_t>(members.size(), 4));
    stage.prepareEquipment(members);
    const auto dt = std::isfinite(deltaSeconds) ? std::clamp(deltaSeconds, 0.0F, 0.05F) : 0.0F;
    const float target = members.size() == 1 && std::isfinite(inspectionYaw) ? inspectionYaw : 0.0F;
    stage.inspectionYaw = reducedMotion || members.size() > 1 ? target :
        std::remainder(stage.inspectionYaw + std::remainder(target - stage.inspectionYaw, 360.F) *
            (1.F - std::exp(-14.F * dt)), 360.F);
    if (!reducedMotion) stage.time = std::fmod(stage.time + dt, maxStageSeconds);
    stage.advancePose(renderer, members.front().weaponId, reducedMotion ? 0.0F : dt);
    if (!stage.poseReady) return false;
    if (!stage.visible) {
        novacore::core::logInfo("lobby", "Aurelia bridge ready, instances=" +
            std::to_string(stage.assets.scenery.instances.size()) + ", operator=" + stage.assets.bodyId +
            ", clip=" + stage.assets.animator->stats().currentClip);
        stage.visible = true;
        frame.resetTemporalHistory = true;
    }

    const auto backend = renderer.backendFrameStats();
    const auto aspect = backend.swapchainWidth && backend.swapchainHeight
        ? static_cast<float>(backend.swapchainWidth) / static_cast<float>(backend.swapchainHeight) : 16.0F / 9.0F;
    frame.camera3D = bridgeCamera(stage.assets.bridge, stage.time, members.size(), aspect);
    frame.worldMeshes.reserve(frame.worldMeshes.size() + stage.assets.scenery.instances.size() + 8);
    for (const auto& object : stage.assets.scenery.instances) {
        const auto& mesh = std::get<novacore::world::WorldMeshInstance>(object.data);
        const auto handle = stage.stageHandles.find(mesh.assetId);
        if (handle == stage.stageHandles.end()) continue;
        if (auto draw = novacore::render::worldMeshDraw(object, handle->second)) {
            const auto offset = object.position - stage.assets.bridge;
            if (offset.lengthSquared() > 19.0F * 19.0F || object.id == "obj-0006" || object.id == "aur-lago") {
                draw->castsShadow = false;
            }
            frame.worldMeshes.push_back(std::move(*draw));
        }
    }

    render::applyShowcaseAtmosphere(frame, "aurelia-study", stage.assets.scenery.instances, stage.time,
        video.atmosphericEffectsEnabled && !reducedMotion);
    // Warm front-side light reveals the faces and carries shadows across the oak.
    frame.lighting.sunDirection = {-0.62F, 0.57F, 0.52F};
    frame.lighting.fillDirection = {0.52F, 0.50F, 0.64F};
    frame.lighting.fillIntensity = 0.43F;
    frame.directionalShadows.distance = 20.0F;
    frame.directionalShadows.resolution = 2048;
    frame.gtaoStrength = 0.68F;
    frame.bloomStrength = 0.08F;
    frame.skyEnvironmentReflectionsEnabled = video.skyReflectionsEnabled;
    const auto count = members.size();
    const auto seats = count == 4 ? fourSeats : count == 3 ? threeSeats : count == 2 ? twoSeats : std::array<float, 4>{};
    bool uploadedEquipment = false;
    for (std::size_t i = 0; i < count; ++i) stage.drawOperator(frame, renderer, members[i], seats[i], i == 0, uploadedEquipment);
    return true;
}

void LobbyStage::release(Renderer& renderer) {
    auto& stage = *state_;
    if (stage.pending.valid()) {
        stage.discardPending = true;
        stage.worker.request_stop();
    }
    if (stage.pendingEquipment.valid()) {
        stage.discardEquipment = true;
        stage.equipmentWorker.request_stop();
    }
    for (const auto& entry : stage.stageHandles) renderer.releaseMeshResource(entry.second);
    for (const auto& item : stage.assets.carried) {
        if (item.handle.isValid()) renderer.releaseMeshResource(item.handle);
    }
    if (stage.operatorHandle.isValid()) renderer.releaseMeshResource(stage.operatorHandle);
    stage.stageHandles.clear();
    stage.assets = {};
    stage.operatorHandle = {};
    stage.equipmentAttempted = {};
    stage.inspectionYaw = 0.0F;
    stage.time = 0.0F;
    stage.poseDelta = 0.0F;
    stage.poseReady = false;
    stage.fittedCarry.reset();
    stage.posedEquipment = equipment.size();
    stage.posedLoadedEquipment = false;
    stage.unavailable = false;
    stage.visible = false;
}

} // namespace nemisis::ui
