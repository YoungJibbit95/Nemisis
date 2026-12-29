#pragma once
#include "nemisis/dev/DevConsole.hpp"
#include "nemisis/net/MatchDeployment.hpp"
#include "nemisis/net/AureliaDuel.hpp"

#include "nemisis/assets/DevAssetBindings.hpp"
#include "nemisis/assets/GameAssetCatalog.hpp"
#include "nemisis/audio/GameAudio.hpp"
#include "nemisis/dev/DevRangeSession.hpp"
#include "nemisis/dev/DevRangeRigidBodies.hpp"
#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/dev/DevSandbox.hpp"
#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
#include "nemisis/dev/RenderWorkCapture.hpp"
#include "nemisis/input/GameplayInputBuffer.hpp"
#include "nemisis/movement/MovementConfig.hpp"
#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/net/LoopbackCommandBridge.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/net/RemotePoseCadence.hpp"
#include "nemisis/net/RemoteMatchPlayback.hpp"
#include "nemisis/net/PredictionHistory.hpp"
#include "nemisis/net/SnapshotInterpolation.hpp"
#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerCommandQueue.hpp"
#include "nemisis/player/PlayerProfile.hpp"
#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "nemisis/render/RenderTuning.hpp"
#include "nemisis/render/GrassMotion.hpp"
#include "nemisis/settings/ConfigHotReload.hpp"
#include "nemisis/settings/GameSettings.hpp"
#include "nemisis/settings/MatchVideo.hpp"
#include "nemisis/settings/UserSettingsPersistence.hpp"
#include "nemisis/ui/GameMenu.hpp"
#include "nemisis/ui/LobbyStage.hpp"
#include "nemisis/ui/MenuInteractionProbe.hpp"
#if NEMISIS_HAS_RMLUI
#include "nemisis/ui/UiShowcase.hpp"
#include "nemisis/ui/InterfaceFont.hpp"
#include "nemisis/ui/MenuArtwork.hpp"
#endif
#include "nemisis/weapons/WeaponAttachments.hpp"
#include "nemisis/weapons/WeaponSystem.hpp"

#include "novacore/core/Application.hpp"
#include "novacore/ecs/World.hpp"
#include "novacore/assets/AssetStreamer.hpp"
#include "novacore/platform/InputAction.hpp"
#include "novacore/platform/Input.hpp"
#include "novacore/platform/Window.hpp"
#include "novacore/render/Renderer.hpp"

#include <array>
#include <atomic>
#include <exception>
#include <thread>
#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace nemisis::world { struct CheckedPlaytest; }
namespace nemisis::game {

inline constexpr std::uint64_t kRangeProfileWarmupFrames = 12;

struct GameAppOptions final {
    std::uint16_t localMatchPort = 0;
    std::uint64_t joinRound = 0;
    std::string matchHost = "127.0.0.1";
    bool fullGame = false;
    bool startInFacility = false;
    const dev::PrototypeMap* prototype = nullptr;
    std::filesystem::path prototypeLayout;
    bool prototypeLayoutSmoke = false;
    bool prototypeNight = false;
    bool prototypeReferenceRun = false;
    bool aureliaRoute = false;
    bool prototypeCameraSurvey = false;
    bool prototypeColonySurvey = false;
    bool profileRange = false;
    bool profileMatch = false;
    std::optional<settings::MatchVideo> matchVideo;
    bool forceCpuSkinning = false;
    bool profileMatchCombat = false;
    bool matchCombatCheck = false;
    bool aureliaDuelCheck = false;
    bool matchRespawnCheck = false;
    bool profileNoFrustum = false;
    bool profileNoRanges = false;
    std::uint32_t facilityProfileTicks = 0;
    std::int32_t profileWidth = 1280;
    std::int32_t profileHeight = 720;
    bool preferVulkanRenderer = true;
    bool requireVulkanRenderer = true;
    bool autoEnterDevRange = false;
    bool lockDevRange = false;
    bool runMenuFlowSmoke = false;
    bool runInteractionProbe = false;
    bool runDeploymentSmoke = false;
    bool runPrivateMatchSmoke = false;
    bool traversalCheck = false;
    bool a1LandingCheck = false;
    bool a1HandlingCheck = false;
    unsigned cellInterruptTick = 0;
    bool a1ShowcaseSurvey = false;
    bool a1MatchPresentation = false;
    [[nodiscard]] bool usesA1FieldKit() const {
        return ((a1HandlingCheck || traversalCheck) && !projectFPSPreview) || a1MatchPresentation;
    }
    [[nodiscard]] bool cameraSurvey() const { return aureliaRoute || prototypeCameraSurvey || a1ShowcaseSurvey; }
    [[nodiscard]] bool a1ArmsCheck() const { return traversalCheck || a1LandingCheck || a1HandlingCheck; }
    [[nodiscard]] bool scriptedReference() const { return aureliaRoute || prototypeReferenceRun || a1ArmsCheck() || a1ShowcaseSurvey; }
    bool uiShowcase = false;
    int uiPreviewWidth = 1280;
    int uiPreviewHeight = 720;
    bool firstPersonHandIK = false;
    bool projectFPSPreview = false;
    bool projectRifleReady = false;
    bool projectFPSLookDown = false;
    bool physicsProps = false;
    bool directionalShadows = false;
    bool materialTextures = false;
    std::filesystem::path authoredMap;
    bool authoredVulkanSmoke = false;
    bool qualityPreview = false;
};

class GameApp final : public novacore::core::IApplicationDelegate {
public:
    explicit GameApp(GameAppOptions options = {});
    void adoptCheckedPlaytest(world::CheckedPlaytest&& prepared);
    ~GameApp() override;

    void onStartup() override;
    void onShutdown() override;
    void onFixedTick(const novacore::core::FrameContext& context) override;
    void onFrame(const novacore::core::FrameContext& context) override;
    [[nodiscard]] bool shouldQuit() const override;
    [[nodiscard]] bool isHeadless() const override;
    [[nodiscard]] bool restartSavedMap() const { return restartSavedMap_; }

private:
    [[nodiscard]] std::string_view presentedWeaponId() const;
    [[nodiscard]] bool usesProjectRig() const;
    [[nodiscard]] bool usesProjectRifleReady() const;
    [[nodiscard]] bool usesFirstPersonHandConstraints() const;
    void enterPlayableMap(const dev::GreyboxWorld* matchWorld = nullptr);
    void loadPlayableResources(ui::GameScreen screen);
    std::vector<std::string_view> playableAssetIds(bool facilityOnly) const;
    [[nodiscard]] bool matchMeshFailed() const;
    [[nodiscard]] bool needsPlayableMesh(std::string_view id) const;
    [[nodiscard]] bool updatePlayableResourceLoading();
    void finishPlayableResources(ui::GameScreen screen);
    void stopAssetImport();
    void updateVisiblePlayerPose(float animationDelta);
    [[nodiscard]] player::SkinningOutput skinningOutput() const;
    [[nodiscard]] bool submitActorMesh(player::PlayerSkeletalAnimator& animator, player::PlayerMeshPart part,
                                       novacore::render::MeshResourceHandle handle, bool local);
    void loadAssetCatalog(bool prepared=false);
    void applyConfig(std::string_view name);
    void applyLoadedConfigs();
    void loadUserSettings();
    void persistUserSettingsIfChanged();
    void rebuildActiveAttachmentSummary();
    void syncRuntimeLoadout();
    void processGameplayWeaponInteractions(const player::PlayerInputCommand& command);
    void ensureActiveWeapon(weapons::WeaponRuntimeState& weaponState, const weapons::WeaponDefinition& effectiveWeapon);
    void ensureLocalPlayer();
    void tickFacilityMatch(player::PlayerInputCommand command);
    void syncMatchMap(net::MatchMap map);
    [[nodiscard]] bool prepareMatchRoster();
    void registerMatchOperator(unsigned slot);
    void updateRemoteMatchPoses(float deltaSeconds, const novacore::render::RenderCamera3D& camera, float aspect);
    void updateRemoteMatchOperator(unsigned slot, const net::Duelist& actor, std::uint32_t tick,
                                   float deltaSeconds, bool nearby);
    void releaseRemoteMatchResources();
    struct MatchCombatFrame { bool remoteBodyWeapon = false; bool remoteFire = false; bool blendedRoot = false; };
    [[nodiscard]] MatchCombatFrame drawFacilityMatch(novacore::render::RenderFrameInfo& frame);
    void recordMatchProfile(const novacore::render::RenderFrameInfo& frame,
        const novacore::render::RenderBackendFrameStats& before, double wallMs,
        std::chrono::steady_clock::time_point renderedAt);
    void writeMatchProfile();
    void leaveFacilityMatch();
    void drivePrivateSmokeInput(ui::MenuPointerState& pointer, std::uint64_t frame);
    [[nodiscard]] bool matchRequested() const { return options_.localMatchPort != 0 || privateMap_.has_value(); }
    void resetDevRangeState();
    void tickRangeSession(float fixedDeltaSeconds);
    void advanceMenuFlowSmoke(const novacore::core::FrameContext& context);
    void syncRelativeMouseMode();
    void registerDevMeshResources(std::span<const std::string_view> assetIds, bool includePreview = true);
    void releaseDevMeshResources();
    [[nodiscard]] dev::DevRangePlayerRenderState currentPlayerRenderState() const;

    GameAppOptions options_;
    std::unique_ptr<net::FacilityMatchClient> facilityMatch_;
    std::optional<net::MatchMap> privateMap_;
    unsigned privateSmokeStage_ = 0;
    std::chrono::steady_clock::time_point privateSmokeStart_{};
    unsigned consoleSmokeStep_ = 0;
    const dev::GreyboxWorld* displayedMatchWorld_ = nullptr;
    struct RemoteMatchVisual final {
        std::unique_ptr<player::PlayerSkeletalAnimator> animator;
        novacore::render::MeshResourceHandle mesh{};
        std::optional<dev::FirstPersonPresentation> presentation;
        std::optional<novacore::animation::Mat4> operatorHand;
        bool clipCorrection = true;
        player::CharacterAnimationState animation{};
        net::RemotePoseCadence cadence;
        float elapsed = 0.0F;
        std::uint32_t spawnTick = 0;
        std::uint32_t shotIndex = 0;
        std::uint32_t fireTick = 0;
        std::uint32_t presentedFireTick = 0;
        bool observed = false;
        bool sidearm = false;
        bool poseReady = false;
        bool immediatePose = true;
        bool firePose = false;
        bool resourcesPrepared = false;
    };
    novacore::animation::GripProfile operatorGrip_, neutralOperatorGrip_;
    std::optional<novacore::animation::Mat4> operatorWeaponMarker_;
    bool customOperatorGrip_ = false;
    std::array<RemoteMatchVisual, net::maxMatchPlayers> remoteMatchVisuals_{};
    net::RemoteMatchPlayback remotePlayback_;
    double remotePoseSeconds_ = 0;
    std::filesystem::path projectAssetRoot_;
    std::uint32_t confirmedHitUntil_ = 0;
    std::uint32_t confirmedEliminationUntil_ = 0;
    struct MatchCombatEvidence {
        std::uint64_t blendedRemoteFrames = 0;
        std::uint64_t fpFlashFrames = 0, fpWeaponFrames = 0, remoteFireFrames = 0, remoteBodyWeaponFrames = 0;
        std::uint64_t submittedFrames = 0, lastPlayingSubmission = 0, inputAck = 0;
        std::uint32_t confirmedHits = 0;
        std::uint32_t lastLifeSampleTick = 0;
        unsigned slot = 0;
        std::string map;
        bool ended = false;
    } matchCombat_;
    net::AureliaDuel aureliaDuel_;
    std::optional<weapons::WeaponLoadout> preDuelLoadout_;
    std::chrono::steady_clock::time_point lastProfileFrameEnd_{};
    std::uint64_t lastProfileTick_ = 0;
    struct FacilityProfileSample final {
        std::uint64_t frame;
        std::uint64_t ticks;
        double frameMs;
        double preFrameMs;
        double sceneMs;
        double rendererWallMs;
    };
    std::vector<FacilityProfileSample> facilityProfileSamples_;
    struct MatchPhaseTimer final {
        using Clock = std::chrono::steady_clock;
        explicit MatchPhaseTimer(double* target) : value(target), start(target ? Clock::now() : Clock::time_point{}) {}
        MatchPhaseTimer(const MatchPhaseTimer&) = delete;
        MatchPhaseTimer& operator=(const MatchPhaseTimer&) = delete;
        ~MatchPhaseTimer() { finish(); }

        void finish() {
            if (!value) return;
            *value += std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            value = nullptr;
        }

        double* value;
        Clock::time_point start;
    };
    [[nodiscard]] MatchPhaseTimer measureMatchPhase(double& value) const {
        return MatchPhaseTimer(options_.profileMatch ? &value : nullptr);
    }
    struct MatchProfileCapture final {
        struct CpuPhases final {
            unsigned fixedTicks = 0;
            double workMs = 0, fixedMs = 0, clientTickMs = 0, tickPresentationMs = 0, frameSetupMs = 0;
            double localPoseMs = 0, localSkinMs = 0, localUploadMs = 0, sceneMs = 0;
            double remoteUpdateMs = 0, remotePoseMs = 0, remoteSkinMs = 0, remoteUploadMs = 0, remoteSceneMs = 0;
            double hudMs = 0, rendererWallMs = 0, visibilityProbeMs = 0;
            std::size_t localVertices = 0, remoteVertices = 0;
            std::array<bool, net::maxMatchPlayers> updatedRemotes{};
            unsigned remotePoseUpdates = 0, localPaletteAccepts = 0, remotePaletteAccepts = 0;
            std::size_t gpuDeformationDispatches = 0, gpuDeformedVertices = 0;
            std::uint64_t worldIndices = 0, worldLodSavedIndices = 0;
            std::uint64_t shadowIndices = 0, shadowLodSavedIndices = 0;
        } cpu;
        struct Sample final {
            std::uint32_t hostTick;
            double wallMs;
            std::uint64_t submitted;
            std::uint32_t width, height;
            bool remoteVisible, remoteMoving, remotePoseUpdated;
            double presentIntervalMs;
            CpuPhases cpu;
            unsigned visibleRemotes, movingRemotes, visibleMovingPoseRemotes;
            movement::MovementMode stance;
            bool sidearm, ads, firing, reloading;
        };
        std::vector<Sample> samples;
        std::unordered_map<std::uint64_t, novacore::render::RenderGpuTimings> gpuTimings;
        std::vector<novacore::render::RenderCpuTimings> backendTimings;
        std::chrono::steady_clock::time_point previousFrame{}, previousPresent{};
        std::uint64_t lastGpu = 0, lastBackendAttempt = 0;
        struct WindowBoundary final {
            std::uint32_t hostTick = 0;
            std::uint64_t submitted = 0;
        } beforeWindow, afterWindow;
        std::uint32_t readyTick = 0;
        std::uint32_t visibilityTick = UINT32_MAX;
        std::array<std::optional<bool>, net::maxMatchPlayers> lineOfSight;
        unsigned slot = 0, teamSize = 0;
        std::string map;
        std::uint64_t ack = 0;
        bool finished = false;
    } matchProfile_;
    dev::RenderWorkCapture renderWorkCapture_;
    std::chrono::steady_clock::time_point facilityProfileWarmupStarted_{};
    std::uint32_t facilityProfileTicks_ = 0;
    std::uint64_t facilityProfilePresents_ = 0;
    bool facilityProfileWarmupComplete_ = false;
    std::string_view facilityProfileFailure_;
    novacore::platform::InputSystem input_;
    novacore::platform::InputActionMap actions_;
    input::GameplayInputBuffer gameplayInputBuffer_;
    settings::ConfigHotReload configRegistry_;
    novacore::platform::Window window_;
    audio::GameAudio audio_;
    novacore::render::Renderer renderer_;
    novacore::ecs::World world_;
    nemisis::assets::GameAssetCatalog assetCatalog_;
    novacore::assets::AssetStreamer assetStreamer_;
    nemisis::assets::DevAssetBindings devAssetBindings_;
    nemisis::assets::DevAssetBindingSummary devAssetSummary_;
    std::unordered_map<std::string, novacore::render::MeshResourceHandle> devMeshResources_;
    novacore::ecs::EntityRef cameraEntity_;
    dev::DevTargetRangeState targetRange_ = dev::makeDefaultDevTargetRange();
    dev::DevRangeSessionState devRangeSession_;
    dev::DevRangeSessionTuning devRangeTuning_;
    dev::DevSandbox devSandbox_;
    dev::GreyboxWorld greyboxWorld_ = dev::createDevRangeGreyboxWorld();
    novacore::physics::PhysicsWorld staticCollision_;
    std::unique_ptr<dev::DevRangeRigidBodies> physicsProps_;
    dev::DevRangeRenderSceneBuilder devRangeRenderer_;
    dev::PreparedWorldDraws preparedWorld_;
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
    render::GrassMotion grassMotion_;
#endif
    std::vector<novacore::render::RenderMesh3D> authoredDrawScratch_;
    bool playableResourcesLoaded_ = false;
    bool rangeResourcesLoaded_ = false;
    dev::DevRangeRenderSceneStats latestDevRangeRenderStats_;
    ui::GameMenu menu_;
    ui::LobbyStage lobbyStage_;
    bool lobbyStageActive_ = false;
    ui::MenuInteractionProbe interactionProbe_;
    bool lobbyMapConfirmed_ = false;
    net::MatchDeployment matchDeployment_;
    dev::DevConsole devConsole_;
#if NEMISIS_HAS_RMLUI
    std::unique_ptr<ui::UiShowcase> uiShowcase_;
    std::unique_ptr<ui::InterfaceFont> interfaceFont_;
    std::unique_ptr<ui::MenuArtwork> menuArtwork_;
#endif
    studio::MapWatch savedMap_;
    bool restartSavedMap_ = false;
    bool uiQuitRequested_ = false;
    bool authoredVulkanSmokePassed_ = false;
    bool uiConfirmReleasePending_ = false;
    settings::GameSettings settings_;
    movement::MovementSystem movement_;
    render::DevRenderTuning renderTuning_;
#if defined(NOVACORE_RENDER_HAS_ADAPTIVE_HDR)
    render::WorldHdr worldHdr_;
#endif
    net::LoopbackCommandBridge loopbackBridge_;
    net::PlayerPredictionHistory predictionHistory_;
    net::PlayerSnapshotInterpolator localSnapshotInterpolator_;
    std::optional<net::PlayerSnapshotState> pendingAuthoritativeSnapshot_;
    player::PlayerCommandQueue localCommandQueue_;
    player::CharacterAnimationState characterAnimation_;
    player::CharacterAnimationFrame latestCharacterAnimationFrame_;
    float pendingAnimationSeconds_ = 0.0F;
    player::PlayerSkeletalAnimator skeletalBodyAnimator_;
    player::PlayerSkeletalAnimator skeletalArmsAnimator_;
    player::PlayerSkeletalAnimator alternateArmsAnimator_;
    std::optional<dev::FirstPersonPresentation> firstPersonPresentation_;
    std::optional<dev::FirstPersonShotFeedback> firstPersonShotFeedback_;
    std::optional<std::pair<std::string, std::uint32_t>> predictedMatchShot_;
    std::uint64_t armVertexUpdateCount_ = 0;
    std::uint64_t fpsBodyVertexUpdateCount_ = 0;
    std::uint64_t worldBodyVertexUpdateCount_ = 0;
    bool projectFPSBodySubmitted_ = false;
    std::uint64_t projectFPSRenderFrames_ = 0;
    bool projectFPSArmsSubmitted_ = false;
    player::CameraRigState cameraRig_;
    player::CameraTravel cameraTravel_{};
    std::optional<player::SupportWall> supportWall_;
    unsigned traversalWitnesses_ = 0;
    player::AccountStats accountStats_ = player::prototypeAccountStats();
    novacore::ecs::EntityRef localPlayerEntity_;
    weapons::WeaponSystem weapons_;
    weapons::AttachmentRegistry attachmentRegistry_;
    weapons::WeaponLoadout activeLoadout_ = weapons::defaultPrototypeLoadout();
    weapons::AttachmentBuildSummary activeAttachmentBuild_;
    std::filesystem::path userSettingsPath_ = settings::defaultUserSettingsPath();
    settings::UserSettingsSnapshot lastPersistedUserSettings_;
    std::size_t menuFlowSmokeStage_ = static_cast<std::size_t>(-1);
    bool relativeMouseDesired_ = false;
    bool hasCharacterAnimationFrame_ = false;

    struct ImportResult final {
        assets::DevAssetBindingSummary summary;
        std::vector<std::string_view> imported;
        std::exception_ptr error;
        bool catalogReady = false;
        std::unique_ptr<dev::GreyboxWorld> aurelia;
    };
    ImportResult importResult_;
    bool importingAurelia_ = false;
    std::unique_ptr<dev::GreyboxWorld> pendingAurelia_;
    void releaseAurelia();
    bool uploadAureliaBatch();
    std::atomic_bool importFinished_{false};
    // The barrier is enabled only by the deterministic deployment smoke.
    std::atomic_bool deploymentSmokeAllowImport_{false};
    std::atomic_bool deploymentRangeOnlyImported_{false};
    std::vector<std::string_view> pendingMeshRegistrations_;
    const dev::PrototypeMap* importPrototype_ = nullptr;
    ui::GameScreen importTarget_ = ui::GameScreen::MainMenu;
    bool assetCatalogInitialized_ = false;
    bool previewResourcesRegistered_ = false;
    std::uint64_t deploymentLoadingFrames_ = 0;
    std::uint64_t deploymentWorkerFrames_ = 0;
    std::uint32_t deploymentPlayableFrames_ = 0;
    std::uint32_t deploymentMenuFrames_ = 0;
    std::uint32_t deploymentSmokeStage_ = 0;
    // Must be destroyed before every member the worker accesses, even if
    // Application::run exits through an exception without onShutdown().
    std::jthread assetImportThread_;
};

} // namespace nemisis::game
