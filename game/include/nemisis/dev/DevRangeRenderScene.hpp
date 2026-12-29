#pragma once

#include "nemisis/dev/DebugTarget.hpp"
#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerComponents.hpp"
#include "nemisis/player/PlayerFirstPersonRig.hpp"
#include "nemisis/player/RifleClearance.hpp"
#include "nemisis/weapons/WeaponTypes.hpp"

#include "novacore/math/Types.hpp"
#include "novacore/animation/GripProfile.hpp"
#include "novacore/render/Mesh.hpp"
#include "novacore/render/Renderer.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace nemisis::dev {

using MeshResourceLookup = std::unordered_map<std::string, novacore::render::MeshResourceHandle>;
inline constexpr std::string_view kProjectReadyWeaponAssetId = "wpn_project_rifle_m4a1_ready_preview";
inline constexpr std::string_view kProjectReadyMagazineResourceId = "player/local/m4_magazine";
inline constexpr std::string_view kProjectReadyTriggerResourceId = "player/local/m4_trigger";
inline constexpr std::string_view kProjectObserverAssetId = "chr_project_male1_observer";
inline constexpr std::string_view kA1ObserverAssetId = "chr_a1_field_observer_01";
inline constexpr std::string_view kVesperAssetId = "wpn_a1_vesper_field_01";
inline constexpr std::string_view kVesperReceiverResourceId = "player/local/vesper_receiver";
inline constexpr std::string_view kVesperCellResourceId = "player/local/vesper_cell";

inline constexpr std::string_view kLocalPlayerBodyAssetId = "chr_project_male1";
// Local animation must not mutate the shared showcase/target asset resource.
inline constexpr std::string_view kLocalPlayerBodyResourceId = "player/local/body";
inline constexpr std::string_view kProjectFPSBodyAssetId = "chr_project_male1_fp_body_preview";
inline constexpr std::string_view kProjectFPSArmsAssetId = "chr_project_male1_fp_arms_preview";
inline constexpr std::string_view kProjectFPSBodyResourceId = "player/local/fps_body";
inline constexpr std::string_view kProjectFPSArmsResourceId = "player/local/fps_arms";

struct FirstPersonShotFeedback final {
    std::string weaponId;
    std::uint32_t shotIndex = 0;
    novacore::math::Vec3 traceEnd{};
    bool hit = false;
    bool eliminated = false;
};

struct DevRangePlayerRenderState final {
    novacore::math::Vec3 position{};
    player::PlayerViewComponent view{};
    novacore::math::Vec3 cameraPosition{};
    player::PlayerViewComponent cameraView{};
    novacore::math::Vec3 headBobOffset{};
    novacore::math::Vec3 weaponSwayOffset{};
    movement::MovementTechState movementTech{};
    movement::MovementMode movementMode = movement::MovementMode::Grounded;
    float cameraRollDegrees = 0.0F;
    float verticalFovDegrees = 74.0F;
    float speed01 = 0.0F;
    float adsAlpha = 0.0F;
    float mantleProgress01 = 0.0F;
    float wallRunTimeRemaining = 0.0F;
    std::string activeWeaponId = "ar_01";
    weapons::WeaponClass activeWeaponClass = weapons::WeaponClass::AssaultRifle;
    weapons::WeaponRuntimeState weapon{};
    std::uint16_t effectiveMagazineSize = 0;
    player::CharacterAnimationFrame animation{};
    bool hasMovementState = false;
    bool hasCameraRig = false;
    bool hasWallRunContact = false;
    bool hasAnimationFrame = false;
    std::optional<FirstPersonShotFeedback> shotFeedback;
    // Explicit local network prediction; it does not imply an impact or trace.
    std::optional<std::pair<std::string, std::uint32_t>> predictedShot;
    // Sampled anatomical chest mount, read before arm constraints; never a
    // render-time animation evaluation or feedback from the constrained hands.
    std::optional<novacore::animation::Mat4> rifleReadyMount;
    float rifleIdleCarryWeight = 0.0F;
    float projectStanceOffsetY = 0.0F;
};

struct DevRangeRenderSceneStats final {
    bool skyPassEnabled = false;
    bool firstPersonViewmodelActive = false;
    bool localWorldModelActive = false;
    bool projectFPSBodyActive = false;
    bool projectFPSArmsActive = false;
    std::size_t skyFallbackMeshCount = 0;
    std::size_t worldBoxCount = 0;
    std::size_t meshInstanceCount = 0;
    std::size_t worldLineCount = 0;
    std::size_t skippedMeshInstanceCount = 0;
    std::size_t firstPersonMeshCount = 0;
    std::size_t firstPersonBodyPrimitiveCount = 0;
    std::size_t firstPersonSocketCount = 0;
    std::size_t firstPersonCookedSocketCount = 0;
    std::size_t firstPersonSocketAlignedMeshCount = 0;
    std::size_t firstPersonGripSocketBoundCount = 0;
    std::size_t firstPersonArmsSocketBoundCount = 0;
    std::size_t firstPersonFeedbackPrimitiveCount = 0;
    std::size_t hitFeedbackLineCount = 0;
    std::size_t activeLanePressurePrimitiveCount = 0;
    std::size_t targetMeshCount = 0;
    std::size_t materialFallbackProfileCount = 0;
    std::size_t contactShadowCount = 0;
};

// One evaluated fixed-tick snapshot, shared by rendering and hand constraints.
// Marker matrices are asset-scene relative before the single weapon instance.
struct FirstPersonPresentation final {
    player::FirstPersonRigFrame rig{};
    std::string_view weaponAssetId;
    std::string_view armsAssetId;
    std::array<float, 4> weaponColor{};
    std::array<float, 4> armsColor{};
    novacore::animation::Mat4 weaponWorld{};
    std::optional<novacore::animation::Mat4> muzzleWorld;
    std::optional<novacore::animation::Mat4> ejectionWorld;
    std::optional<novacore::animation::Mat4> rightGripWorld;
    std::optional<novacore::animation::Mat4> leftGripWorld;
    std::optional<novacore::animation::Mat4> fieldCellWorld;
    novacore::math::Vec3 magazineWorldOffset{};
    float projectSupportRelease = 0.0F;
    std::size_t cookedSocketCount = 0;
    std::size_t alignedMeshCount = 0;
    std::size_t gripBoundCount = 0;
    std::size_t armsBoundCount = 0;
    std::size_t skippedWeaponMeshCount = 0;
    float rifleClearance = 0.F;
};

struct DetachableEquipmentGeometry final {
    novacore::assets::GltfMeshData receiver;
    novacore::assets::GltfMeshData attachment;
};

[[nodiscard]] std::optional<DetachableEquipmentGeometry> splitEquipmentAttachment(
    const novacore::assets::GltfMeshData& equipment, std::string_view attachmentNode);

// Owned by one immutable, fully registered game world. Studio and mutable
// fixtures use the direct builder, so edits are visible in the same frame.
struct PreparedWorldDraws final {
    std::vector<novacore::render::RenderMesh3D> meshes;
    std::vector<std::uint8_t> flags;
#if defined(NOVACORE_RENDER_HAS_TERRAIN_LAYERS)
    novacore::render::RenderTerrainContacts terrain{};
#endif
    static constexpr std::uint8_t outdoor = 1;
    static constexpr std::uint8_t distanceScaled = 2;
};

struct DevRangeRenderSceneDesc final {
    const GreyboxWorld* greyboxWorld = nullptr;
    const DevTargetRangeState* targetRange = nullptr;
    const GreyboxCollisionResult* collision = nullptr;
    const MeshResourceLookup* meshResources = nullptr;
    DevRangePlayerRenderState player{};
    novacore::render::RenderSky sky{
        true,
        {0.07F, 0.18F, 0.36F, 1.0F},
        {0.45F, 0.61F, 0.76F, 1.0F},
        {0.025F, 0.035F, 0.045F, 1.0F},
        0.46F,
        1.45F,
        1.08F,
        1.55F,
        1.65F,
        0.30F,
        0.22F,
    };
    novacore::render::RenderWorldLighting lighting{
        {0.397131F, 0.342020F, 0.851651F},
        0.34F,
        {-0.52F, 0.36F, -0.68F},
        0.22F,
        0.22F,
        0.16F,
        1.12F,
        1.08F,
        true,
        0.46F,
        0.64F,
    };
    bool showWorldDebugLines = true;
    float verticalFovDegrees = 74.0F;
    float nearPlane = 0.03F;
    float farPlane = 120.0F;
    const novacore::render::MeshCatalog* meshCatalog = nullptr;
    bool showFirstPersonRigDiagnostics = false;
    const FirstPersonPresentation* firstPersonPresentation = nullptr;
    // Temporary visual acceptance switch. Legacy averaging remains default.
    bool useHandConstraints = false;
    bool projectFPSPreview = false;
    bool projectRifleReady = false;
    float atmosphereSeconds = 0;
    // Applies the confirmed render interpolation to the eye and cached anatomical viewmodel together.
    novacore::math::Vec3 cameraTravelOffset{};
    bool a1MatchPrimary = false;
    // Optional previous frame storage. Never a source of placement or resource data.
    std::vector<novacore::render::RenderMesh3D>* authoredDrawScratch = nullptr;
    float rainFilm = 0.F;
    float snowCover = 0.F;
    player::RifleObstacles rifleObstacles{};
    PreparedWorldDraws* preparedWorld = nullptr;
};

[[nodiscard]] FirstPersonPresentation evaluateFirstPersonPresentation(const DevRangeRenderSceneDesc& desc);
[[nodiscard]] std::optional<novacore::animation::Mat4> operatorWeaponMarker(
    const novacore::render::MeshCatalog& catalog, const novacore::animation::GripProfile& profile);
[[nodiscard]] std::optional<player::FirstPersonRigAttachment> mountedOperatorWeapon(const novacore::animation::Mat4& hand,
    const player::FirstPersonRigAttachment& body, const novacore::animation::Mat4& marker,
    const novacore::animation::GripProfile& profile);
[[nodiscard]] FirstPersonPresentation evaluateA1ObserverEquipment(const DevRangeRenderSceneDesc& desc,
    const novacore::animation::Mat4& chestMount, bool sidearm);
[[nodiscard]] player::FirstPersonRigAttachment projectFPSPlayerAttachment(const DevRangePlayerRenderState& state);

class DevRangeRenderSceneBuilder final {
public:
    [[nodiscard]] DevRangeRenderSceneStats append(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc) const;

private:
    // Per local view. A fixed animation frame can be presented more than
    // once, so only the first draw after a cut may reject the previous pose.
    mutable std::optional<std::uint32_t> lastFpsGeneration_;

    [[nodiscard]] novacore::render::MeshResourceHandle findMesh(
        const DevRangeRenderSceneDesc& desc,
        std::string_view assetId) const;

    bool appendMesh(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        std::string_view assetId,
        novacore::math::Vec3 position,
        novacore::math::Vec3 scale,
        float yawDegrees,
        std::array<float, 4> color,
        DevRangeRenderSceneStats& stats,
        float pitchDegrees = 0.0F,
        float rollDegrees = 0.0F,
        novacore::render::RenderMeshLayer layer = novacore::render::RenderMeshLayer::World,
        bool castsContactShadow = true,
        novacore::render::MeshResourceHandle resourceOverride = {}) const;

    void appendWorldGeometry(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        DevRangeRenderSceneStats& stats) const;

    void appendSkyboxMesh(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        DevRangeRenderSceneStats& stats) const;

    void appendStaticShowcaseMeshes(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        DevRangeRenderSceneStats& stats) const;

    void appendTargetLaneMeshes(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        DevRangeRenderSceneStats& stats) const;

    void appendLocalPlayerBodyMesh(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        DevRangeRenderSceneStats& stats) const;

    void appendFirstPersonMeshes(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        DevRangeRenderSceneStats& stats) const;

    void appendMovementTechVisuals(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        DevRangeRenderSceneStats& stats) const;

    void appendWorldDebugLines(
        novacore::render::RenderFrameInfo& frame,
        const DevRangeRenderSceneDesc& desc,
        DevRangeRenderSceneStats& stats) const;
};

} // namespace nemisis::dev
