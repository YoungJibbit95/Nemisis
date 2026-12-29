#include "nemisis/GameApp.hpp"
#include "nemisis/world/CheckedPlaytest.hpp"
#include "nemisis/player/RenderLook.hpp"
#include "nemisis/ui/LobbyParty.hpp"
#include "nemisis/net/LoreProfile.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "net/MatchLobby.hpp"
#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/dev/OuterFacility.hpp"
#include "dev/TraversalCheck.hpp"
#include "nemisis/dev/LoreCameraSurvey.hpp"
#include "nemisis/dev/AureliaRoute.hpp"
#include "nemisis/render/ShowcaseAtmosphere.hpp"
#include "nemisis/world/AuthoredWorld.hpp"

#include "nemisis/dev/DebugTarget.hpp"
#include "nemisis/dev/ErbaDrawDistance.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/input/InputBindings.hpp"
#include "nemisis/player/PlayerComponents.hpp"
#include "nemisis/player/PlayerHealth.hpp"
#include "nemisis/player/PlayerSpawn.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/weapons/WeaponSimulation.hpp"
#include "nemisis/weapons/WeaponMetrics.hpp"
#include "nemisis/weapons/WeaponShot.hpp"
#include "assets/PlayableMeshResidency.hpp"
#include "player/HandPoseTrace.hpp"
#include "player/locomotion/TraversalContacts.hpp"

#include "novacore/core/Log.hpp"
#include "novacore/ecs/Components.hpp"
#include "novacore/math/Types.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <stdexcept>

namespace nemisis::game {

namespace {

constexpr std::string_view kDefaultWeaponId = "ar_01";

[[nodiscard]] bool traceHandLimitsEnabled() {
    static const bool enabled = [] {
#if defined(_MSC_VER)
        char value[2]{};
        std::size_t length = 0;
        return ::getenv_s(&length, value, sizeof(value), "NEMISIS_TRACE_HAND_LIMITS") == 0 &&
            length == sizeof(value) && value[0] == '1';
#else
        const char* value = std::getenv("NEMISIS_TRACE_HAND_LIMITS");
        return value != nullptr && std::string_view(value) == "1";
#endif
    }();
    return enabled;
}

void setInsertionView(player::PlayerViewComponent& view, const dev::GreyboxWorld& world, bool lookDown) {
    if (world.prototype) {
        constexpr float degreesPerRadian = 57.2957795F;
        view.yawDegrees = std::atan2(-world.playerSpawn.x, -world.playerSpawn.z) * degreesPerRadian;
        view.pitchDegrees = 3.0F;
    }
    if (lookDown) view.pitchDegrees = -70.0F;
}

// Deterministic input for the Outer Facility profile. It uses the same command,
// movement, weapon, and collision paths as a player starting at the south gate.
[[nodiscard]] player::PlayerInputCommand facilityProfileCommand(std::uint64_t tick) {
    player::PlayerInputCommand command{};
    command.tick = tick;
    command.move.y = tick < 210 ? 1.0F : 0.0F;
    command.sprintHeld = tick < 90;
    command.slidePressed = tick == 90;
    command.slideHeld = tick >= 90 && tick < 116;
    command.jumpPressed = tick == 116;
    command.adsHeld = tick >= 175;
    command.fireHeld = tick >= 200 && tick % 60 < 19;
    command.reloadPressed = tick == 400;
    return command;
}

struct DevRangeWeaponPickup final {
    std::string_view weaponId;
    std::string_view label;
    novacore::math::Vec3 position;
    float radiusMeters = 1.7F;
};

[[nodiscard]] std::string loadedMapName(bool facility, const ui::GameMenu& menu) {
    if (!facility) return "firing_range";
    if (menu.aureliaSelected()) return "aurelia-study";
    if (const auto* world = menu.prototypePreview()) return std::string(world->prototype->slug);
    return "outer_facility";
}

[[nodiscard]] const std::array<DevRangeWeaponPickup, 4>& devRangeWeaponPickups() {
    static const std::array<DevRangeWeaponPickup, 4> kPickups{
        DevRangeWeaponPickup{"ar_01", "MODULAR RIFLE", {-4.95F, 0.0F, -7.78F}, 2.0F},
        DevRangeWeaponPickup{"shotgun_01", "BREACH RIFLE", {-0.55F, 0.0F, -7.86F}, 2.0F},
        DevRangeWeaponPickup{"smg_01", "FR-17 SMG", {1.45F, 0.0F, -7.82F}, 1.8F},
        DevRangeWeaponPickup{"sidearm_01", "COMPACT SIDEARM", {3.15F, 0.0F, -7.86F}, 1.65F},
    };
    return kPickups;
}

[[nodiscard]] float horizontalDistanceSquared(novacore::math::Vec3 a, novacore::math::Vec3 b) {
    const float dx = a.x - b.x;
    const float dz = a.z - b.z;
    return (dx * dx) + (dz * dz);
}

[[nodiscard]] const DevRangeWeaponPickup* nearestWeaponPickup(novacore::math::Vec3 playerPosition) {
    const DevRangeWeaponPickup* nearest = nullptr;
    float nearestDistanceSquared = std::numeric_limits<float>::max();
    for (const auto& pickup : devRangeWeaponPickups()) {
        const float distanceSquared = horizontalDistanceSquared(playerPosition, pickup.position);
        const float radiusSquared = pickup.radiusMeters * pickup.radiusMeters;
        if (distanceSquared <= radiusSquared && distanceSquared < nearestDistanceSquared) {
            nearest = &pickup;
            nearestDistanceSquared = distanceSquared;
        }
    }
    return nearest;
}

[[nodiscard]] bool actionPressed(
    const novacore::platform::InputActionMap& actions,
    std::string_view action) {
    return actions.stateOrDefault(action).pressed;
}

void appendWorldBadge(novacore::render::RenderFrameInfo& frame, std::string_view worldId, bool nysa, bool night) {
    constexpr std::array<float, 4> lime{.76F, .98F, .12F, 1};
    frame.debugRects.push_back({24, 23, 244, 47, {.038F,.048F,.052F,.83F}});
    frame.debugRects.push_back({24, 23, 3, 47, lime});
    frame.debugTexts.push_back({37, 31, 1.65F, lime, nysa ? (night ? "NYSA-3  /  NIGHT" : "NYSA-3  /  DAY")
        : (worldId == "aurelia-study" ? "AURELIA  /  PARK" : "MAP PREVIEW")});
    frame.debugTexts.push_back({37, 51, 1.12F, {.90F,.92F,.93F,1}, nysa
        ? "T LIGHT    P RESPAWN    ESC PAUSE" : "P RESET    ESC PAUSE    F2 TOOLS"});
    if (!nysa) {
        frame.debugRects.push_back({636,360,9,1,{1,1,1,1}});
        frame.debugRects.push_back({640,356,1,9,{1,1,1,1}});
    }
}

[[nodiscard]] ui::MenuPointerState buildMenuPointerState(
    const novacore::platform::Window& window,
    const novacore::platform::InputActionMap& actions) {
    ui::MenuPointerState pointer{};
    const auto& snapshot = window.inputSnapshot();
    if (!window.relativeMouseMode())
        pointer.wheel = snapshot.axisValue({novacore::platform::InputControlKind::MouseAxis, 2});
    if (!snapshot.hasPointerPosition() || window.relativeMouseMode()) {
        return pointer;
    }

    const auto position = snapshot.pointerPosition();
    const float width = static_cast<float>(std::max<std::int32_t>(1, window.width()));
    const float height = static_cast<float>(std::max<std::int32_t>(1, window.height()));
    const float scale = std::max(0.001F, std::min(width / 1280.0F, height / 720.0F));
    const float originX = (width - (1280.0F * scale)) * 0.5F;
    const float originY = (height - (720.0F * scale)) * 0.5F;
    pointer.x = (position.x - originX) / scale;
    pointer.y = (position.y - originY) / scale;
    pointer.available = true;

    const auto primary = actions.stateOrDefault(input::actions::MenuPointerPrimary);
    if (primary.device == novacore::platform::InputDeviceKind::KeyboardMouse) {
        pointer.primaryDown = primary.down;
        pointer.primaryPressed = primary.pressed;
        pointer.primaryReleased = primary.released;
    }
    return pointer;
}

} // namespace

GameApp::GameApp(GameAppOptions options)
    : options_(options), menu_(!options.fullGame && !options.a1HandlingCheck) {}

GameApp::~GameApp() {
    stopAssetImport();
}

void GameApp::adoptCheckedPlaytest(world::CheckedPlaytest&& prepared) {
    preparedWorld_ = {};
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
    grassMotion_.reset();
#endif
    greyboxWorld_=std::move(prepared.world);
    assetCatalog_=std::move(prepared.catalog);
    devAssetBindings_=std::move(prepared.bindings);
    devAssetSummary_=std::move(prepared.summary);
    loadAssetCatalog(true);
    assetCatalogInitialized_=true;
}

void GameApp::stopAssetImport() {
    if (assetImportThread_.joinable()) {
        assetImportThread_.request_stop();
        assetImportThread_.join();
    }
}

void GameApp::onStartup() {
    if (!options_.authoredMap.empty() || !options_.prototypeLayout.empty())
        savedMap_.start(options_.authoredMap.empty() ? options_.prototypeLayout : options_.authoredMap);
    if (options_.profileMatch) {
        // The captured six-second window fits without growth at 165 presents/s.
        constexpr std::size_t reservedSamples = 2048;
        matchProfile_.samples.reserve(reservedSamples);
        matchProfile_.gpuTimings.reserve(reservedSamples);
        matchProfile_.backendTimings.reserve(reservedSamples);
    }
    actions_ = input::createDefaultActionMap();
    attachmentRegistry_.registerPrototypeAttachments();
    activeLoadout_ = weapons::defaultPrototypeLoadout(std::string(kDefaultWeaponId));
    if (!options_.authoredMap.empty()) {
        targetRange_ = {{}, 0, false};
        menu_.showDevRange();
    } else if (options_.runDeploymentSmoke) {
        menu_.showLoadingScreen(ui::GameScreen::DevRange);
    } else if (options_.startInFacility) {
        if (!options_.prototypeLayout.empty()) {
            auto layout = assetCatalogInitialized_ ? std::move(greyboxWorld_) :
                dev::loadPrototypeWorld(*options_.prototype, options_.prototypeLayout);
            menu_.setMatchWorld(layout);
        } else menu_.selectPrototype(options_.localMatchPort ? nullptr : options_.prototype);
        menu_.showOuterFacility();
        greyboxWorld_ = menu_.prototypePreview() ? *menu_.prototypePreview() : dev::createOuterFacilityWorld();
        greyboxWorld_.night = options_.prototypeNight;
        targetRange_ = greyboxWorld_.prototype ? dev::DevTargetRangeState{{}, 0, false} : dev::makeOuterFacilityTargets();
    } else if (options_.autoEnterDevRange) {
        menu_.showDevRange();
    }

    if (options_.fullGame && menu_.screen() == ui::GameScreen::MainMenu && !options_.runMenuFlowSmoke &&
        !options_.runPrivateMatchSmoke && !options_.localMatchPort) {
        menu_.selectAurelia();
    }

    const auto watchConfig = [this](std::string name, std::string path) {
        const auto event = configRegistry_.watchJson(name, path);
        if (!event.loaded) {
            novacore::core::logWarning("game", "Initial config load failed: " + name);
        }
    };
    watchConfig("input", "configs/input/default_input.json");
    watchConfig("movement", "configs/movement/player_movement.json");
    watchConfig("render", "configs/render/dev_range_render.json");
    watchConfig("weapons", "configs/weapons/core_trio.json");
    watchConfig("modes", "configs/game_modes/tdm_control.json");

    applyLoadedConfigs();
    if (options_.facilityProfileTicks == 0 && !options_.cameraSurvey()) {
        configRegistry_.start();
    }
    if (options_.facilityProfileTicks == 0 && !options_.scriptedReference() && !options_.profileMatch && !options_.matchCombatCheck) { loadUserSettings(); }
    if (options_.projectFPSPreview) {
        if (options_.firstPersonHandIK && !options_.projectRifleReady) {
            throw std::runtime_error("Project hand IK requires authored palm frames and a supported five-segment scale mapping");
        }
        if (!options_.fullGame) { activeLoadout_ = weapons::defaultPrototypeLoadout(std::string(kDefaultWeaponId)); }
    }
    if (options_.matchVideo) options_.matchVideo->apply(settings_.video);
    if (options_.qualityPreview) {
        auto& video = settings_.video;
        settings::applyGraphicsPreset(video, settings::GraphicsPreset::Ultra);
        video.hdrScalePercent = 100;
        video.shadowMethod = settings::ShadowMethod::SunAndContact;
        video.atmosphericEffectsEnabled = video.trainingFogEnabled = true;
        video.localMistEnabled = true;
        novacore::core::logInfo("game", "Quality preview: 1080p, native HDR, temporal AA, local mist, temporary settings");
    }
    novacore::platform::WindowDesc windowDesc{};
    windowDesc.title = menu_.title();
    windowDesc.width = options_.uiShowcase ? options_.uiPreviewWidth : options_.profileWidth;
    windowDesc.height = options_.uiShowcase ? options_.uiPreviewHeight : options_.profileHeight;
    windowDesc.preferVulkan = options_.preferVulkanRenderer;

    window_.create(windowDesc);
    if (!window_.isHeadless()) (void)audio_.open();

    novacore::render::RendererCreateInfo rendererInfo{};
    rendererInfo.preferVulkan = options_.preferVulkanRenderer;
    rendererInfo.requireVulkan = options_.requireVulkanRenderer;
    render::applyVideoStartupSettings(rendererInfo, settings_.video);
    renderer_.create(window_, rendererInfo);
    menu_.setVulkanGraphicsAvailable(renderer_.backendName() == "vulkan-world");
    if (options_.facilityProfileTicks != 0 || options_.profileMatch || options_.matchCombatCheck) {
        if (window_.isHeadless() || renderer_.backendName() != "vulkan-world") {
            throw std::runtime_error("Profiling requires an active Vulkan renderer");
        }
        facilityProfileSamples_.reserve(static_cast<std::size_t>(options_.facilityProfileTicks) * 4);
    }
#if NEMISIS_HAS_RMLUI
    if (renderer_.backendFrameStats().uiGeometryReady) {
        try {
            interfaceFont_ = std::make_unique<ui::InterfaceFont>("assets/ui/fonts/SpaceGrotesk-Bold.otf");
        } catch (const std::exception& ex) {
            novacore::core::logWarning("ui", std::string(ex.what()) + " (using bitmap text)");
        }
    }
#endif
    if (!options_.authoredMap.empty()) {
        if (window_.isHeadless() || renderer_.backendName() != "vulkan-world")
            throw std::runtime_error("Authored playtest requires actual Vulkan; use --check-map for CPU validation");
        // The camera track and Vulkan capture use the first present as frame zero.
        if (!options_.aureliaRoute) {
            novacore::render::RenderFrameInfo loading;
            loading.debugTexts.push_back({24,24,2,{1,1,1,1},"Loading map..."});
            renderer_.beginFrame(loading);
            renderer_.endFrame();
        }
        if (!assetCatalogInitialized_) {
            loadAssetCatalog();
            assetCatalogInitialized_ = true;
            if (auto error = world::loadAuthoredWorld(options_.authoredMap, assetCatalog_, greyboxWorld_))
                throw std::runtime_error("Authored map: " + *error);
        }
        // A renamed study file can also reach this path from a general Studio profile.
        if (greyboxWorld_.id == "aurelia-relief-study" && !options_.authoredVulkanSmoke)
            throw std::runtime_error("Aurelia Relief is a Studio study without terrain collision. "
                                     "Open aurelia-study for a playable map.");
        novacore::core::logInfo("game", "Authored world loaded: " + greyboxWorld_.id +
            " spawn=" + greyboxWorld_.playerSpawnId + " boxes=" + std::to_string(greyboxWorld_.primitives.size()));
    }
    if (options_.aureliaRoute && (!greyboxWorld_.authored || greyboxWorld_.id != "aurelia-study"))
        throw std::runtime_error("Aurelia route requires the Aurelia study or its reference variant");
    if (!options_.fullGame || menu_.gameplayActive()) {
        loadPlayableResources(menu_.screen());
        if (physicsProps_) { physicsProps_->reset(greyboxWorld_); }
        else { staticCollision_ = dev::buildGreyboxPhysicsWorld(greyboxWorld_); }
    }
#if NEMISIS_HAS_RMLUI
    if (options_.uiShowcase) {
        if (window_.isHeadless() || renderer_.backendName() != "vulkan-world" || !renderer_.backendFrameStats().uiGeometryReady)
            throw std::runtime_error("UI showcase requires an active NovaCore Vulkan renderer");
        menu_.showMainMenu();
        uiShowcase_ = std::make_unique<ui::UiShowcase>();
        uiShowcase_->initialize();
    }
#endif

    cameraEntity_ = world_.reference(world_.createWith(
        novacore::ecs::NameComponent{"main_camera"},
        novacore::ecs::TransformComponent{}, novacore::ecs::CameraComponent{}));

    if (weapons_.weaponCount() == 0) {
        weapons_.registerPrototypeLoadout();
    }
    rebuildActiveAttachmentSummary();
    ensureLocalPlayer();
    if (options_.authoredVulkanSmoke) {
        const auto* state=world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
        if (!greyboxWorld_.authored || !state ||
            (state->position-greyboxWorld_.playerSpawn).lengthSquared()>0.000001F ||
            staticCollision_.implicitBoundaryCollision() || !targetRange_.lanes.empty())
            throw std::runtime_error("Authored Vulkan smoke: incorrect spawn, boundaries or target state");
    }
    if (auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_)) {
        setInsertionView(*view, greyboxWorld_, options_.projectFPSLookDown);
    }
    syncRuntimeLoadout();

    novacore::core::logInfo("game", "Nemisis sandbox camera entity created");
    novacore::core::logInfo("game", "Prototype weapon registry initialized");
    novacore::core::logInfo("game", "Default input action map and config registry initialized");
    novacore::core::logInfo(
        "game",
        "Launch profile: renderer=" +
            std::string(options_.preferVulkanRenderer ? "vulkan" : "sdl-debug") +
            " require_vulkan=" + std::string(options_.requireVulkanRenderer ? "true" : "false") +
            " start_screen=" + std::string(greyboxWorld_.prototype ? greyboxWorld_.prototype->slug : options_.startInFacility ? "outer_facility" : options_.autoEnterDevRange ? "dev_range" : "menu") +
            " time=" + std::string(greyboxWorld_.night ? "night" : "day") +
            " lock_dev_range=" + std::string(options_.lockDevRange ? "true" : "false"));

    if (window_.isHeadless()) {
        novacore::core::logInfo("game", "Running in HEADLESS mode (no SDL3/Vulkan). Press Ctrl+C in your terminal/console to exit.");
    }
}

void GameApp::onShutdown() {
    lobbyStage_.release(renderer_);
    configRegistry_.stop();
    stopAssetImport();
    renderWorkCapture_.write(std::cout);
    if (options_.profileMatch) writeMatchProfile();
    if (options_.matchCombatCheck) {
        const bool routeComplete = options_.aureliaDuelCheck
            ? matchCombat_.map == "aurelia" && aureliaDuel_.finished() && matchCombat_.confirmedHits == 1
            : matchCombat_.map == "helion";
        matchCombat_.ended = matchCombat_.ended && routeComplete &&
            matchCombat_.fpFlashFrames && matchCombat_.fpWeaponFrames && matchCombat_.remoteFireFrames &&
            matchCombat_.remoteBodyWeaponFrames && matchCombat_.confirmedHits && matchCombat_.inputAck;
        std::cout << "MATCH_COMBAT_VIEW map=" << matchCombat_.map << " slot=" << matchCombat_.slot
            << " backend=" << renderer_.backendName() << " fp_flash_frames=" << matchCombat_.fpFlashFrames
            << " remote_fire_frames=" << matchCombat_.remoteFireFrames
            << " remote_body_weapon_frames=" << matchCombat_.remoteBodyWeaponFrames
            << " blended_remote_frames=" << matchCombat_.blendedRemoteFrames
            << " confirmed_hits=" << matchCombat_.confirmedHits << " complete=" << matchCombat_.ended
            << " fp_weapon_frames=" << matchCombat_.fpWeaponFrames << " input_ack=" << matchCombat_.inputAck
            << " submitted_frames=" << matchCombat_.submittedFrames
            << " last_playing_submission=" << matchCombat_.lastPlayingSubmission << '\n';
    }
    const bool facilityProfileComplete = facilityProfileFailure_.empty() &&
        facilityProfileTicks_ == options_.facilityProfileTicks && !facilityProfileSamples_.empty();
    if (options_.facilityProfileTicks != 0) {
        const auto stats = renderer_.backendFrameStats();
        const auto position = devSandbox_.latestSample().position;
        for (const auto& sample : facilityProfileSamples_) {
            std::cout << "range_frame," << sample.frame << ',' << sample.ticks << ',' << sample.frameMs
                      << ',' << sample.preFrameMs << ',' << sample.sceneMs << ',' << sample.rendererWallMs << '\n';
        }
        const auto frameCount = facilityProfileSamples_.size();
        std::cout << "facility_profile_summary,{\"route\":\"south_gate_v1\",\"tick_hz\":60"
                  << ",\"requested_ticks\":" << options_.facilityProfileTicks
                  << ",\"simulated_ticks\":" << facilityProfileTicks_
                  << ",\"warmup_frames\":" << facilityProfilePresents_ - frameCount
                  << ",\"measured_frames\":" << frameCount
                  << ",\"submitted_frames\":" << stats.submittedFrames
                  << ",\"skipped_frames\":" << stats.skippedFrames
                  << ",\"requested_width\":" << options_.profileWidth
                  << ",\"requested_height\":" << options_.profileHeight
                  << ",\"swapchain_width\":" << stats.swapchainWidth
                  << ",\"swapchain_height\":" << stats.swapchainHeight
                  << ",\"end_position\":[" << position.x << ',' << position.y << ',' << position.z << ']'
                  << ",\"shots\":" << devRangeSession_.score.shotsFired
                  << ",\"hits\":" << devRangeSession_.score.shotsHit
                  << ",\"resident_material_bytes\":" << stats.residentMaterialImageBytes
                  << ",\"material_budget_rejects\":" << stats.materialImageBudgetRejectCount
                  << ",\"shadows_ready\":" << (stats.directionalShadowsReady ? "true" : "false")
                  << ",\"sky_reflections_requested\":" << (renderTuning_.facilitySkyReflections ? "true" : "false")
                  << ",\"sky_reflections_ready\":" << (stats.skyEnvironmentReflectionsReady ? "true" : "false")
                  << ",\"audio_ready\":" << (audio_.ready() ? "true" : "false")
                  << ",\"complete\":" << (facilityProfileComplete ? "true" : "false") << "}\n";
    }
    if (options_.profileRange && options_.startInFacility) {
        if (const auto* player = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_)) {
            novacore::core::logInfo("game", "Facility profile route: forward_meters=" +
                std::to_string(player->position.z - greyboxWorld_.playerSpawn.z) + " shots=" +
                std::to_string(devRangeSession_.score.shotsFired) + " hits=" + std::to_string(devRangeSession_.score.shotsHit) +
                " weapon=" + activeLoadout_.weaponId);
            const auto& alternate = alternateArmsAnimator_.stats();
            novacore::core::logInfo("game", "Alternate weapon hand IK: applied=" + std::to_string(alternate.constrainedFrameCount) +
                " invalid=" + std::to_string(alternate.invalidHandFrameCount) +
                " unreachable=" + std::to_string(alternate.unreachableHandFrameCount));
        }
    }
    if (options_.projectFPSPreview) {
        const auto& body = skeletalArmsAnimator_.stats();
        const auto& arms = skeletalArmsAnimator_.stats();
        novacore::core::logInfo("game", "Project FPS preview frames: body_samples=" + std::to_string(body.sampledFrameCount) +
            " body_skins=" + std::to_string(body.skinnedFrameCount) + " body_updates=" + std::to_string(fpsBodyVertexUpdateCount_) +
            " arms_samples=" + std::to_string(arms.sampledFrameCount) + " arms_skins=" + std::to_string(arms.skinnedFrameCount) +
            " arms_updates=" + std::to_string(armVertexUpdateCount_) + " world_updates=" + std::to_string(worldBodyVertexUpdateCount_) +
            " submitted_body=" + std::to_string(projectFPSBodySubmitted_) + " submitted_arms=" + std::to_string(projectFPSArmsSubmitted_) +
            " logical_pose_owners=1 rendered_frames=" + std::to_string(projectFPSRenderFrames_));
    }
    if (options_.firstPersonHandIK) {
        const auto& stats = skeletalArmsAnimator_.stats();
        novacore::core::logInfo("game", "Hand IK frames: applied=" + std::to_string(stats.constrainedFrameCount) +
            " samples=" + std::to_string(stats.sampledFrameCount) +
            " skins=" + std::to_string(stats.skinnedFrameCount) +
            " vertex_updates=" + std::to_string(armVertexUpdateCount_) +
            " invalid=" + std::to_string(stats.invalidHandFrameCount) +
            " unreachable=" + std::to_string(stats.unreachableHandFrameCount));
    }
#if NEMISIS_HAS_RMLUI
    if (uiShowcase_) {
        const auto stats = renderer_.backendFrameStats();
        novacore::core::logInfo("ui", "Native UI Vulkan draws: " +
            std::to_string(stats.lastUiGeometryDrawCount) + " at " +
            std::to_string(stats.swapchainWidth) + "x" + std::to_string(stats.swapchainHeight));
    }
    uiShowcase_.reset();
#endif
    if (options_.directionalShadows || renderTuning_.directionalShadows.enabled ||
        (greyboxWorld_.prototype && renderTuning_.facilityDirectionalShadows)) {
        const auto stats = renderer_.backendFrameStats();
        novacore::core::logInfo("game", "Directional shadow preview: ready=" +
            std::to_string(stats.directionalShadowsReady) + " resolution=" +
            std::to_string(stats.directionalShadowResolution) + " caster_draws=" +
            std::to_string(stats.lastDirectionalShadowCasterDrawCount) + " skinned_caster_draws=" +
            std::to_string(stats.lastDirectionalShadowDynamicCasterDrawCount));
    }
    if (physicsProps_) {
        novacore::core::logInfo("game", "Dev Range rigid-body fixture: ticks=" +
            std::to_string(physicsProps_->tickCount()) + " dynamic_props=6");
        physicsProps_.reset();
    }
    if (options_.materialTextures || renderTuning_.materialTexturesEnabled) {
        const auto stats = renderer_.backendFrameStats();
        novacore::core::logInfo("game", "Material texture preview: ready=" +
            std::to_string(stats.materialTexturesReady) + " textured_draws=" +
            std::to_string(stats.lastMaterialTextureDrawCount) + " fallback_draws=" +
            std::to_string(stats.lastMaterialFallbackDrawCount) + " resident_images=" +
            std::to_string(stats.residentMaterialImageCount) + " resident_bytes=" +
            std::to_string(stats.residentMaterialImageBytes) + " budget_bytes=" +
            std::to_string(stats.materialImageBudgetBytes) + " budget_rejects=" +
            std::to_string(stats.materialImageBudgetRejectCount));
    }
    releaseRemoteMatchResources();
    releaseDevMeshResources();
    renderer_.shutdown();
    audio_.close();
    window_.shutdown();
    if ((options_.authoredVulkanSmoke || options_.prototypeLayoutSmoke) && !authoredVulkanSmokePassed_)
        throw std::runtime_error("Authored Vulkan smoke ended without actual world frame submission");
    if (options_.runInteractionProbe && !interactionProbe_.complete)
        throw std::runtime_error("Menu interaction test did not complete");
    if (options_.runPrivateMatchSmoke && privateSmokeStage_ != 4)
        throw std::runtime_error("Private match smoke ended before returning to the menu");
    if (options_.matchCombatCheck && !matchCombat_.ended)
        throw std::runtime_error("Match combat check ended without complete visual and authoritative evidence");
    if (options_.profileMatch && !matchProfile_.finished)
        throw std::runtime_error("Match profile ended before the measurement window completed");
    if (options_.facilityProfileTicks != 0 && !facilityProfileComplete) {
        throw std::runtime_error(facilityProfileFailure_.empty()
            ? "Facility profile ended before all requested simulation ticks were captured"
            : std::string(facilityProfileFailure_));
    }
}

void GameApp::onFixedTick(const novacore::core::FrameContext& frame) {
    auto context = frame;
    cameraTravel_.beginTick();
    supportWall_.reset();
    // The local overlay owns input. A remote match still needs its simulation tick and acknowledgements.
    if (matchRequested() && (menu_.gameplayActive() || menu_.trainingPaused())) {
        auto fixedTimer = measureMatchPhase(matchProfile_.cpu.fixedMs);
        if (options_.profileMatch) ++matchProfile_.cpu.fixedTicks;
        ensureLocalPlayer();
        if (!preDuelLoadout_) preDuelLoadout_ = activeLoadout_;
        player::PlayerInputCommand command;
        if (facilityMatch_ && facilityMatch_->authoritative().phase == net::MatchPhase::Playing &&
            (options_.matchCombatCheck || options_.profileMatch)) {
            const auto& match = facilityMatch_->authoritative();
            const auto slot = facilityMatch_->slot();
            if (options_.aureliaDuelCheck) {
                command = aureliaDuel_.next(match, slot, facilityMatch_->predicted());
            } else if (options_.matchCombatCheck || options_.profileMatchCombat || match.rules.teamSize == 6) {
                const auto target = slot ^ 1U;
                const auto position = remotePlayback_.observedTick() ? remotePlayback_.sample(target).position
                    : match.players[target].movement.position;
                command = net::loreCombatViewInput(match, slot, facilityMatch_->predicted(), position,
                    options_.matchRespawnCheck);
            } else {
                command = net::loreProfileInput(match, slot);
            }
        } else if (!options_.aureliaDuelCheck && !menu_.trainingPaused() && !uiConfirmReleasePending_ && !devConsole_.isOpen()) {
            command = gameplayInputBuffer_.consumeTick(actions_, context.tickIndex);
        }
        try {
            command.tick = context.tickIndex;
            tickFacilityMatch(command);
            if (options_.aureliaDuelCheck && facilityMatch_ && facilityMatch_->negotiatedWorld()) {
                const auto& rules = facilityMatch_->authoritative().rules;
                if (rules.map != net::MatchMap::Aurelia || rules.mode != net::MatchMode::Duel || rules.teamSize != 1)
                    throw std::runtime_error("--aurelia-match-run requires an Aurelia duel");
            }
            // Reject an incompatible profile before the render path can
            // acknowledge the world. The client destructor releases its seat.
            if (options_.profileMatch && facilityMatch_ && facilityMatch_->negotiatedWorld()) {
                const auto& rules = facilityMatch_->authoritative().rules;
                net::requireLoreProfile(rules, options_.profileMatchCombat && rules.teamSize != 6);
            }
        } catch (const std::runtime_error& error) {
            if (options_.profileMatch || options_.matchCombatCheck || options_.runPrivateMatchSmoke) throw;
            novacore::core::logWarning("match", error.what());
            // The socket or initial resource load can fail before the first
            // client tick. Preserve the address and the browser on that path too.
            if (!privateMap_) {
                if (const auto remote = novacore::net::DatagramEndpoint::parse(options_.matchHost, options_.localMatchPort))
                    net::reportMatchJoin(*remote, "setup-error");
                menu_.showServerFailure(options_.matchHost, options_.localMatchPort, "setup-error");
                leaveFacilityMatch();
                return;
            }
            const auto failure = dynamic_cast<const net::InvalidMatchSpawn*>(&error)
                ? ui::MatchError::PrivateSpawn : ui::MatchError::PrivateSession;
            leaveFacilityMatch();
            menu_.showMatchError(failure);
        }
        return;
    }
    if (!menu_.gameplayActive() || uiConfirmReleasePending_) {
        return;
    }
    if (options_.facilityProfileTicks != 0) {
        // Freeze during GPU warm-up and cap catch-up batches at the last route tick.
        if (!facilityProfileWarmupComplete_ || facilityProfileTicks_ >= options_.facilityProfileTicks) {
            return;
        }
        context.tickIndex = facilityProfileTicks_++;
    }

    ensureLocalPlayer();

    syncRuntimeLoadout();

    auto command = devConsole_.isOpen() ? player::PlayerInputCommand{} :
        gameplayInputBuffer_.consumeTick(actions_, context.tickIndex);
    command.tick = context.tickIndex;
    if (options_.traversalCheck) {
        command = dev::traversalCheckInput(context.tickIndex,
            *world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_),
            *world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_), cameraRig_, characterAnimation_);
    } else if (options_.a1HandlingCheck) {
        command = {};
        command.tick = context.tickIndex;
        if (command.tick == 0) {
            if (const auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_)) {
                command.look = {view->yawDegrees, -view->pitchDegrees};
            }
        }
        command.move.y = command.tick >= 12 && command.tick < 66 ? 1.0F : 0.0F;
        command.sprintHeld = command.move.y > 0.0F;
        command.tacticalSprintHeld = command.sprintHeld;
        command.adsHeld = (command.tick >= 66 && command.tick < 98) || command.tick >= 228;
        command.fireHeld = command.tick >= 86 && command.tick < 94;
        command.reloadPressed = command.tick == 102;
        if (options_.cellInterruptTick) {
            command.switchWeaponSidearmPressed = command.tick == options_.cellInterruptTick;
            command.switchWeaponPrimaryPressed = command.tick == options_.cellInterruptTick + 18;
            if (command.tick >= 228) command.adsHeld = false;
        }
    } else if (options_.a1LandingCheck) {
        command = {};
        command.tick = context.tickIndex;
        command.jumpPressed = command.tick == 24 || command.tick == 106;
        // Interrupt the second landing after compression starts; the first runs to completion.
        command.adsHeld = command.tick > 106 && command.tick < 180 &&
            ((latestCharacterAnimationFrame_.locomotionClip == player::CharacterAnimationClip::Land &&
              latestCharacterAnimationFrame_.locomotionNormalizedTime >= 0.34F) || cameraRig_.adsAlpha > 0.001F);
    } else if (options_.profileRange && options_.startInFacility && !options_.cameraSurvey()) {
        command = facilityProfileCommand(context.tickIndex);
    }
    (void)localCommandQueue_.push(command);

    player::PlayerId playerId = 1;
    if (const auto* identity = world_.getComponent<player::PlayerIdentityComponent>(localPlayerEntity_);
        identity != nullptr) {
        playerId = identity->playerId;
    }
    loopbackBridge_.sendPendingCommands(playerId, localCommandQueue_);
    loopbackBridge_.processServer(context.tickIndex);
    const auto acknowledgedCommands = loopbackBridge_.processClientAcks(localCommandQueue_);
    net::PredictionReconciliationResult predictionReconciliation{};

    // This branch only runs outside Facility matches. Keep the shared config pristine.
    const movement::MovementSystem localMotor{devConsole_.localMovement(movement_.tuning())};
    auto movementCommand = command;
    auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_);
    if (view != nullptr) {
        player::applyLook(*view, command.look);
        movementCommand = player::commandRelativeToView(command, *view);
    }

    auto* movementState = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
    dev::GreyboxCollisionResult collisionSample{};
    if (movementState != nullptr) {
        const auto previousFeet = movementState->position;
        const auto& collisionWorld = physicsProps_ ? physicsProps_->collisionWorld() : staticCollision_;
        const auto forward = view ? player::viewVectors(*view).forward : novacore::math::Vec3{0, 0, 1};
        collisionSample = movement::stepFacilityMotor(*movementState, localMotor, greyboxWorld_,
            collisionWorld, movementCommand, forward, static_cast<float>(context.fixedDeltaSeconds));
        if (!cameraRig_.initialized) cameraTravel_ = {};
        cameraTravel_.confirm(collisionSample, previousFeet, *movementState);
        supportWall_ = player::confirmedSupportWall(greyboxWorld_, collisionSample, *movementState);
        if (auto* transform = world_.getComponent<novacore::ecs::TransformComponent>(localPlayerEntity_);
            transform != nullptr) {
            transform->position = movementState->position;
        }
        if (auto* cameraTransform = world_.getComponent<novacore::ecs::TransformComponent>(cameraEntity_);
            cameraTransform != nullptr) {
            cameraTransform->position = movementState->position + novacore::math::Vec3{0.0F, 1.65F, 0.0F};
        }
    }

    if (greyboxWorld_.authored && movementState &&
        (std::abs(movementState->position.x) > greyboxWorld_.boundsHalfExtents.x + 50 ||
         std::abs(movementState->position.z) > greyboxWorld_.boundsHalfExtents.z + 50 ||
         movementState->position.y < -greyboxWorld_.boundsHalfExtents.y - 50)) {
        resetDevRangeState(); return;
    }
    if (physicsProps_ && movementState) { physicsProps_->tick(movementState->position); }
    processGameplayWeaponInteractions(command);

    auto* weaponState = world_.getComponent<weapons::WeaponRuntimeState>(localPlayerEntity_);
    if (weaponState != nullptr) {
        ensureActiveWeapon(*weaponState, activeAttachmentBuild_.effectiveWeapon);
    }

    tickRangeSession(static_cast<float>(context.fixedDeltaSeconds));
    if (movementState && devRangeSession_.drill.variant == dev::DevRangeDrillVariant::MovementLab) {
        const auto previousStage = devRangeSession_.drill.courseStage;
        dev::advanceDevRangeCourse(devRangeSession_.drill, *movementState, movementCommand, collisionSample,
            localMotor.tuning().sprintSpeed, static_cast<float>(context.fixedDeltaSeconds));
        if (previousStage != devRangeSession_.drill.courseStage) {
            std::ostringstream result;
            result << "tick=" << context.tickIndex << " course=" << dev::devRangeCourseInstruction(devRangeSession_.drill.courseStage)
                   << " mode=" << static_cast<int>(movementState->mode) << " z=" << movementState->position.z
                   << " speed=" << movementState->lastHorizontalSpeed << " slide=" << movementCommand.slidePressed
                   << " jump=" << movementCommand.jumpPressed << " support=" << collisionSample.groundPrimitiveId;
            novacore::core::logInfo("movement-lab", result.str());
        }
    }

    weapons::FireResult fireResult{};
    weapons::ShotTraceResult shotTrace{};
    bool hasShotTrace = false;
    const float movementSpeed = movementState != nullptr
        ? std::sqrt((movementState->velocity.x * movementState->velocity.x) +
                    (movementState->velocity.z * movementState->velocity.z))
        : 0.0F;
    const bool airborne = movementState != nullptr && movementState->mode == movement::MovementMode::Airborne;
    const bool sprinting = command.sprintHeld || command.tacticalSprintHeld;
    if (weaponState != nullptr) {
        const auto& weapon = activeAttachmentBuild_.effectiveWeapon;
        if (!weapon.id.empty()) {
            weapons::FireRequest fireRequest{};
            fireRequest.triggerHeld = command.fireHeld;
            fireRequest.reloadPressed = command.reloadPressed || command.reloadHeld;
            fireRequest.adsHeld = command.adsHeld;
            fireRequest.movementSpeed = movementSpeed;
            fireRequest.airborne = airborne;
            fireRequest.sprinting = sprinting;
            fireRequest.fixedDeltaSeconds = static_cast<float>(context.fixedDeltaSeconds);
            fireResult = weapons::simulateWeaponTick(weapon, *weaponState, fireRequest);
            if (fireResult.fired && movementState != nullptr) {
                weapons::ShotTraceRequest shotRequest{};
                shotRequest.origin = player::gameplayEyePosition(movementState->position, movementState->mode, movementState->crouchFraction);
                if (view != nullptr) {
                    shotRequest.forward = player::viewVectors(*view).forward;
                } else {
                    shotRequest.forward = novacore::math::Vec3{0.0F, 0.0F, 1.0F};
                }
                shotRequest.seed = static_cast<std::uint32_t>(command.tick);
                shotRequest.shotIndex = fireResult.shotIndex;
                shotRequest.movementSpeed = movementSpeed;
                shotRequest.adsAlpha = fireResult.adsAlpha;
                shotRequest.recoilPitchDegrees = fireResult.recoilPitchOffsetDegrees;
                shotRequest.recoilYawDegrees = fireResult.recoilYawOffsetDegrees;
                shotRequest.ads = command.adsHeld;
                shotRequest.airborne = airborne;
                shotRequest.sprinting = sprinting;
                shotTrace = weapons::buildShotTrace(weapon, shotRequest);
                hasShotTrace = true;
            }
        }
    }

    dev::DebugTargetHitResult targetHit{};
    dev::DevTargetRangeHitResult targetRangeHit{};
    if (hasShotTrace) {
        if (!greyboxWorld_.authored) dev::ensureDevTargetRange(targetRange_);
        auto contact = dev::traceDevRangeShot(targetRange_, shotTrace, greyboxWorld_.primitives);
        if (physicsProps_) {
            (void)physicsProps_->impact(shotTrace.origin, shotTrace.direction * contact.distanceMeters);
            if (const auto& hit = physicsProps_->lastImpact(); hit) {
                contact.distanceMeters *= hit->fraction;
                contact.targetLane.reset();
            }
        }
        if (contact.targetLane) {
            shotTrace.damage = weapons::damageAtDistance(
                activeAttachmentBuild_.effectiveWeapon, contact.distanceMeters, contact.zone);
        }
        targetRangeHit = dev::applyShotToDevTargetRange(targetRange_, shotTrace, contact);
        shotTrace.rangeMeters = contact.distanceMeters;
        targetHit = targetRangeHit.targetHit;
    }
    dev::DevRangeShotScoreContext shotScoreContext{};
    if (targetRangeHit.hit) {
        shotScoreContext.laneKnown = true;
        shotScoreContext.laneIndex = targetRangeHit.laneIndex;
        shotScoreContext.laneId = targetRangeHit.laneId;
        shotScoreContext.laneName = targetRangeHit.laneName;
        shotScoreContext.distanceMeters = targetHit.distanceMeters;
        if (targetRangeHit.laneIndex < targetRange_.lanes.size()) {
            shotScoreContext.targetMaxHealth = targetRange_.lanes[targetRangeHit.laneIndex].target.maxHealth;
        }
    } else if (const auto* lane = greyboxWorld_.authored ? nullptr : dev::activeTargetLane(targetRange_); lane != nullptr) {
        shotScoreContext.laneKnown = true;
        shotScoreContext.laneIndex = targetRange_.lanes.empty()
            ? 0U
            : std::min(targetRange_.activeLaneIndex, targetRange_.lanes.size() - 1U);
        shotScoreContext.laneId = lane->id;
        shotScoreContext.laneName = lane->displayName;
        shotScoreContext.targetMaxHealth = lane->target.maxHealth;
    }
    dev::recordShotResult(devRangeSession_, fireResult, targetHit, shotScoreContext, devRangeTuning_);
    if (targetRangeHit.hit && !targetRangeHit.laneName.empty() && !devRangeSession_.eventText.empty()) {
        devRangeSession_.eventText += "  " + targetRangeHit.laneName;
    }
    if (targetHit.eliminated && menu_.screen() == ui::GameScreen::DevRange) {
        dev::beginTargetRespawn(devRangeSession_, devRangeTuning_);
        dev::beginTargetLaneRespawn(targetRange_, targetRangeHit.laneIndex, devRangeTuning_.targetRespawnDelaySeconds);
    }

    if (!greyboxWorld_.authored) {
        (void)dev::tickDevTargetRangeRespawns(targetRange_, static_cast<float>(context.fixedDeltaSeconds));
        devRangeSession_.targetRespawnSeconds = dev::nextTargetRespawnSeconds(targetRange_);
        dev::updateDevTargetRangePressure(
            targetRange_,
            movementState != nullptr ? movementState->position : greyboxWorld_.playerSpawn,
            static_cast<float>(context.fixedDeltaSeconds));
    }
    const auto lanePressure = dev::strongestDevTargetRangePressure(targetRange_);

    player::PlayerHealthComponent healthSample{};
    if (auto* health = world_.getComponent<player::PlayerHealthComponent>(localPlayerEntity_);
        health != nullptr) {
        if (lanePressure.active &&
            lanePressure.damagePerSecond > 0.0F &&
            devRangeSession_.playerRespawnSeconds <= 0.0F &&
            player::isAlive(*health)) {
            const auto damage = player::applyDamage(
                *health,
                player::DamageRequest{
                    lanePressure.damagePerSecond * static_cast<float>(context.fixedDeltaSeconds),
                    player::DamageZone::Body,
                    1.0F,
                    0.85F,
                    0,
                    context.tickIndex,
                });
            dev::recordPlayerDamage(devRangeSession_, damage, devRangeTuning_);
            if (damage.eliminated) {
                dev::beginPlayerRespawn(devRangeSession_, *health, devRangeTuning_);
            }
        }
        dev::tickPlayerRegen(devRangeSession_, *health, static_cast<float>(context.fixedDeltaSeconds), devRangeTuning_);
        if (dev::tickPlayerRespawn(devRangeSession_, *health, static_cast<float>(context.fixedDeltaSeconds))) {
            resetDevRangeState();
        }
        healthSample = *health;
    }

    player::PlayerNetworkComponent networkSample{};
    if (auto* network = world_.getComponent<player::PlayerNetworkComponent>(localPlayerEntity_);
        network != nullptr) {
        network->lastProcessedCommandTick = command.tick;
        if (acknowledgedCommands > 0) {
            network->lastServerAcknowledgedTick = loopbackBridge_.stats().lastAcknowledgedTick;
        }
        network->pendingCommandCount = static_cast<std::uint16_t>(
            std::min<std::size_t>(localCommandQueue_.size(), 65535));
        networkSample = *network;
    }

    movement::PlayerMovementState movementSample{};
    if (movementState != nullptr) {
        movementSample = *movementState;
    }

    weapons::WeaponRuntimeState weaponSample{};
    if (weaponState != nullptr) {
        weaponSample = *weaponState;
    }

    if (movementState != nullptr && view != nullptr) {
        const auto cameraFrame = cameraTravel_.updateRig(
            cameraRig_,
            player::CameraRigInput{
                movementState->position,
                movementState->velocity,
                movementState->mode,
                *view,
                weaponSample,
                command.adsHeld,
                command.sprintHeld,
                command.tacticalSprintHeld,
                movementState->crouchFraction,
                static_cast<float>(context.fixedDeltaSeconds),
                settings_.gameplay.screenShakeScale,
                movementState->wallRunNormal,
                movementState->landedThisTick ? movementState->lastLandingSpeed : 0.0F,
            }, settings_.video.reducedMotion);
        if (auto* cameraTransform = world_.getComponent<novacore::ecs::TransformComponent>(cameraEntity_);
            cameraTransform != nullptr) {
            cameraTransform->position = cameraFrame.position;
        }
    }

    if (movementState != nullptr) {
        const float speed01 = cameraRig_.initialized
            ? cameraRig_.speed01
            : std::clamp(movementSpeed / std::max(0.001F, movement_.tuning().tacticalSprintSpeed), 0.0F, 1.0F);
        const float mantleProgress01 =
            movementState->mantleTimeRemaining > 0.0F || movementState->mantleProgressSeconds > 0.0F
                ? std::clamp(
                    movementState->mantleProgressSeconds / std::max(0.001F, movement_.tuning().mantleDurationSeconds),
                    0.0F,
                    1.0F)
                : 0.0F;

        const auto animationView = player::viewVectors(view != nullptr ? *view : player::PlayerViewComponent{});
        const player::CharacterAnimationInput animationInput{
            .velocity = movementState->velocity,
            .movementMode = movementState->mode,
            .movementTech = movementState->tech,
            .weapon = weaponSample,
            .speed01 = speed01,
            .cameraRollDegrees = cameraRig_.initialized ? cameraRig_.rollDegrees : 0.0F,
            .mantleProgress01 = mantleProgress01,
            .fixedDeltaSeconds = static_cast<float>(context.fixedDeltaSeconds),
            .hasWallRunContact = movementState->hasWallRunContact && collisionSample.nearWallRunSurface,
            .adsHeld = command.adsHeld,
            .sprintHeld = command.sprintHeld,
            .tacticalSprintHeld = command.tacticalSprintHeld,
            .crouchHeld = movementState->crouched,
            .facingForward = animationView.horizontalForward,
            .facingRight = animationView.horizontalRight,
            .weaponFired = fireResult.fired,
            .landingSpeed = movementState->landedThisTick ? movementState->lastLandingSpeed : 0.0F,
        };
        latestCharacterAnimationFrame_ = player::updateCharacterAnimation(
            characterAnimation_, animationInput, *movementState, movement_.tuning());
        hasCharacterAnimationFrame_ = true;

        pendingAnimationSeconds_ += static_cast<float>(context.fixedDeltaSeconds);
    }

    const auto audioMarkers = movementState
        ? std::span(latestCharacterAnimationFrame_.events).first(latestCharacterAnimationFrame_.eventCount)
        : std::span<player::CharacterAnimationEventMarker>{};
    audio_.onTick({command.tick, fireResult, activeAttachmentBuild_.effectiveWeapon.weaponClass,
                   command.fireHeld, targetHit.hit, targetHit.eliminated, movementState, audioMarkers});

    net::PredictionSnapshot predictionSnapshot{};
    predictionSnapshot.tick = command.tick;
    predictionSnapshot.command = command;
    predictionSnapshot.movement = movementSample;
    predictionSnapshot.view = view != nullptr ? *view : player::PlayerViewComponent{};
    predictionSnapshot.weapon = weaponSample;
    predictionSnapshot.fire = fireResult;
    predictionSnapshot.shot = shotTrace;
    predictionSnapshot.hasShot = hasShotTrace;
    if (cameraRig_.initialized) {
        predictionSnapshot.camera = cameraRig_;
        predictionSnapshot.hasCamera = true;
    }
    if (hasCharacterAnimationFrame_) {
        predictionSnapshot.animation = latestCharacterAnimationFrame_;
        predictionSnapshot.hasAnimation = true;
    }
    (void)predictionHistory_.record(predictionSnapshot);
    if (pendingAuthoritativeSnapshot_.has_value()) {
        predictionReconciliation = predictionHistory_.reconcile(
            net::authoritativeStateFromSnapshot(*pendingAuthoritativeSnapshot_));
    }

    const auto authoritativeSnapshot = net::makePlayerSnapshotState(
        playerId,
        context.tickIndex,
        command.tick,
        movementState != nullptr ? &movementSample : nullptr,
        view,
        weaponState != nullptr ? &weaponSample : nullptr);
    net::SnapshotPacket authoritativePacket{};
    authoritativePacket.serverTick = context.tickIndex;
    authoritativePacket.players.push_back(authoritativeSnapshot);
    if (const auto decodedPacket = net::deserializeSnapshotPacket(net::serializeSnapshotPacket(authoritativePacket));
        decodedPacket.has_value() && !decodedPacket->players.empty()) {
        pendingAuthoritativeSnapshot_ = decodedPacket->players.front();
        (void)localSnapshotInterpolator_.store(decodedPacket->players.front());
    }
    const auto predictionStats = predictionHistory_.stats();

    if (hasShotTrace) {
        const float traceDistance = targetHit.hit && targetHit.distanceMeters > 0.0F
            ? targetHit.distanceMeters
            : std::min(std::max(0.0F, shotTrace.rangeMeters), 38.0F);
        firstPersonShotFeedback_ = dev::FirstPersonShotFeedback{
            weaponSample.weaponId, shotTrace.shotIndex,
            shotTrace.origin + (shotTrace.direction * traceDistance), targetHit.hit, targetHit.eliminated};
    } else if (fireResult.fired || (firstPersonShotFeedback_ &&
                   (firstPersonShotFeedback_->weaponId != weaponSample.weaponId ||
                    firstPersonShotFeedback_->shotIndex != weaponSample.shotIndex))) {
        firstPersonShotFeedback_.reset();
    }

    devSandbox_.recordTick(dev::DevSandboxSample{
        command.tick,
        command,
        movementSample.position,
        movementSample.velocity,
        movementSample.mode,
        movementState != nullptr ? movementState->tech : movement::MovementTechState{},
        movementState != nullptr ? movementState->coyoteTimeRemaining : 0.0F,
        movementState != nullptr ? movementState->jumpBufferRemaining : 0.0F,
        movementState != nullptr ? movementState->doubleJumpBufferRemaining : 0.0F,
        movementState != nullptr ? movementState->mantleTimeRemaining : 0.0F,
        movementState != nullptr ? movementState->wallRunTimeRemaining : 0.0F,
        weaponSample,
        fireResult,
        shotTrace,
        hasShotTrace,
        healthSample,
        devRangeSession_,
        targetRange_,
        dev::activeTarget(targetRange_) != nullptr ? *dev::activeTarget(targetRange_) : dev::DebugTargetState{},
        targetHit,
        networkSample,
        loopbackBridge_.stats(),
        predictionStats,
        predictionReconciliation.error,
        localSnapshotInterpolator_.stats(),
        view != nullptr ? *view : player::PlayerViewComponent{},
        collisionSample,
    });
}

std::string_view GameApp::presentedWeaponId() const {
    if (facilityMatch_) {
        const auto& id = facilityMatch_->predicted().weapon.weaponId;
        return id.empty() ? kDefaultWeaponId : std::string_view(id);
    }
    return activeLoadout_.weaponId;
}

bool GameApp::usesProjectRig() const {
    const auto weaponId = presentedWeaponId();
    if (options_.usesA1FieldKit() && weaponId == kDefaultWeaponId) return false;
    return options_.projectFPSPreview && (!options_.fullGame || weaponId == kDefaultWeaponId ||
        (options_.projectRifleReady &&
         (weaponId == "smg_01" || weaponId == "sidearm_01" || weaponId == "shotgun_01")));
}

bool GameApp::usesProjectRifleReady() const {
    return usesProjectRig() && options_.projectRifleReady &&
        (!options_.fullGame || presentedWeaponId() == kDefaultWeaponId);
}

bool GameApp::usesFirstPersonHandConstraints() const {
#if defined(NEMISIS_ENABLE_HAND_IK)
    if (options_.usesA1FieldKit() && presentedWeaponId() == kDefaultWeaponId) return true;
    if (!options_.fullGame && !options_.projectFPSPreview && presentedWeaponId() == kDefaultWeaponId &&
        devMeshResources_.contains("wpn_project_rifle_m4a1")) {
        return true;
    }
#endif
    return options_.firstPersonHandIK && (!options_.fullGame || usesProjectRig() ||
        (presentedWeaponId() == "smg_01" && devMeshResources_.contains("wpn_project_smg_fr17")) ||
        (presentedWeaponId() == "sidearm_01" && devMeshResources_.contains("wpn_project_sidearm_glock19")));
}

player::SkinningOutput GameApp::skinningOutput() const {
#if defined(NOVACORE_RENDER_HAS_GPU_SKINNING)
    if (!options_.forceCpuSkinning && renderer_.supportsGpuSkinning()) return player::SkinningOutput::JointPalettes;
#endif
    return player::SkinningOutput::Vertices;
}

bool GameApp::submitActorMesh(player::PlayerSkeletalAnimator& animator, player::PlayerMeshPart part,
                              novacore::render::MeshResourceHandle handle, bool local) {
    bool submitted = false;
#if defined(NOVACORE_RENDER_HAS_GPU_SKINNING)
    const auto palette = animator.jointPalette(part);
    // Project actors are imported from glTF skin 0, including both FPS subsets.
    submitted = !palette.empty() && renderer_.updateSkinnedMeshResource(handle, 0, palette);
    if (submitted && options_.profileMatch) {
        auto& cpu = matchProfile_.cpu;
        ++(local ? cpu.localPaletteAccepts : cpu.remotePaletteAccepts);
    }
#endif
    if (!submitted) {
        if (!animator.ensureCpuVertices()) return false;
        const auto* mesh = part == player::PlayerMeshPart::Companion ? animator.skinnedCompanion() : animator.skinnedMesh();
        submitted = mesh && renderer_.updateMeshResourceVertices(handle, *mesh);
    }
    if (submitted && options_.profileMatch) {
        auto& cpu = matchProfile_.cpu;
        (local ? cpu.localVertices : cpu.remoteVertices) += animator.bindMesh(part).vertexCount();
    }
    return submitted;
}

void GameApp::updateVisiblePlayerPose(float animationDelta) {
    auto poseTimer = measureMatchPhase(matchProfile_.cpu.localPoseMs);
    const auto upload = [this](novacore::render::MeshResourceHandle handle, const novacore::assets::GltfMeshData& mesh) {
        auto timer = measureMatchPhase(matchProfile_.cpu.localUploadMs);
        const bool updated = renderer_.updateMeshResourceVertices(handle, mesh);
        if (options_.profileMatch && updated) matchProfile_.cpu.localVertices += mesh.vertexCount();
        return updated;
    };
    const bool projectRig = usesProjectRig();
    auto& animator = options_.projectFPSPreview && !projectRig ? alternateArmsAnimator_ : skeletalArmsAnimator_;
    const player::PlayerSkeletalAnimator::AbortUnskinnedSample abortOnExit{animator};
    auto armsAnimationFrame = latestCharacterAnimationFrame_;
    if (projectRig) {
        armsAnimationFrame.upperBodyAlpha = 0.0F;
        const auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_);
        const player::ProjectRifleAim aim{
            options_.projectRifleReady
                ? player::projectWeaponChestFollowWeight(armsAnimationFrame, cameraRig_.adsAlpha,
                      cameraRig_.view.pitchDegrees, !usesProjectRifleReady())
                : 0.0F,
            cameraRig_.view.pitchDegrees +
                player::projectRootWeight(armsAnimationFrame) * armsAnimationFrame.thirdPersonBodyPitchDegrees,
            view != nullptr ? cameraRig_.view.yawDegrees - view->yawDegrees : 0.0F,
        };
        const auto grip = presentedWeaponId() == "sidearm_01" ? player::PlayerGripPose::Sidearm :
            usesProjectRifleReady() ? player::PlayerGripPose::RifleSupport : player::PlayerGripPose::Standard;
        if (!skeletalArmsAnimator_.samplePose(armsAnimationFrame, animationDelta, aim, grip)) {
            const auto& errors = skeletalArmsAnimator_.errors();
            throw std::runtime_error("Project FPS body pose failed: " +
                (errors.empty() ? std::string("no animator diagnostic") : errors.back()));
        }
    }

    // Restrict authoring overrides to interactive local M4 play. Do not
    // change simulation, network replicas, smoke tests or deterministic replays.
    if (projectRig && usesProjectRifleReady() && !matchRequested() &&
        !options_.authoredVulkanSmoke && !options_.prototypeLayoutSmoke &&
        !options_.scriptedReference() && !options_.runDeploymentSmoke && !options_.runMenuFlowSmoke &&
        !options_.profileRange && !options_.profileMatch &&
        (!options_.authoredMap.empty() || !options_.prototypeLayout.empty() ||
         (options_.fullGame && greyboxWorld_.authored))) {
        skeletalArmsAnimator_.previewStudioTake(animationDelta);
    }

    bool armsSampled = projectRig;
    if (!projectRig) {
        using player::CharacterAnimationClip;
        if (armsAnimationFrame.upperBodyClip != CharacterAnimationClip::Idle) {
            armsAnimationFrame.locomotionClip = CharacterAnimationClip::Ads;
        } else if (armsAnimationFrame.locomotionClip != CharacterAnimationClip::Land &&
                   armsAnimationFrame.locomotionClip != CharacterAnimationClip::Sprint) {
            armsAnimationFrame.locomotionClip = CharacterAnimationClip::Idle;
        }
        const auto grip = options_.usesA1FieldKit() && presentedWeaponId() == kDefaultWeaponId
            ? player::PlayerGripPose::Vesper : player::PlayerGripPose::Standard;
        armsSampled = animator.samplePose(armsAnimationFrame, animationDelta, {}, grip);
        if (armsSampled && grip==player::PlayerGripPose::Vesper && armsAnimationFrame.reloadAlpha>0.F) {
            const auto* field=devAssetBindings_.meshCatalog().findByAssetId(dev::kVesperAssetId);
            if (field && field->meshData && !animator.applyVesperCup(*field->meshData,
                armsAnimationFrame.reloadActionTime,armsAnimationFrame.reloadAlpha))
                throw std::runtime_error("Vesper cell finger action could not be evaluated");
        }
    }

    // Resolve sockets from the new pose before the hand solve and vertex upload.
    dev::DevRangeRenderSceneDesc presentationDesc{};
    presentationDesc.player = currentPlayerRenderState();
    presentationDesc.meshResources = &devMeshResources_;
    presentationDesc.meshCatalog = &devAssetBindings_.meshCatalog();
    presentationDesc.useHandConstraints = usesFirstPersonHandConstraints();
    presentationDesc.projectFPSPreview = projectRig;
    presentationDesc.projectRifleReady = usesProjectRifleReady();
    if (presentationDesc.projectRifleReady && presentationDesc.player.hasMovementState)
        presentationDesc.rifleObstacles.world = physicsProps_ ? &physicsProps_->collisionWorld() : &staticCollision_;
    presentationDesc.a1MatchPrimary = options_.usesA1FieldKit() &&
        presentedWeaponId() == kDefaultWeaponId;
    const bool a1Rifle = !projectRig && armsSampled && presentationDesc.useHandConstraints &&
        presentedWeaponId() == kDefaultWeaponId && devMeshResources_.contains("wpn_project_rifle_m4a1");
    if (a1Rifle) {
        const auto grip = animator.equippedGripDisplacement();
        // Authored A1 hand motion carries the rifle before both arms solve
        // to its cooked grips. Camera offsets use +X right (opposite mesh X).
        auto& offset = presentationDesc.player.animation.firstPersonWeaponOffset;
        offset = offset + novacore::math::Vec3{-grip.x, grip.y, grip.z};
    }
    firstPersonPresentation_ = dev::evaluateFirstPersonPresentation(presentationDesc);
    if (projectRig && presentationDesc.player.hasMovementState) {
        const auto& playerState = presentationDesc.player;
        animator.fitGroundedFeet(armsAnimationFrame, playerState.movementMode,
            physicsProps_ ? physicsProps_->collisionWorld() : staticCollision_, playerState.position,
            player::firstPersonAttachmentMatrix(firstPersonPresentation_->rig.arms));
        animator.fitRifleShoulders(firstPersonPresentation_->rifleClearance);
    }
    poseTimer.finish();

    const auto bodyMesh = devMeshResources_.find(std::string(dev::kLocalPlayerBodyResourceId));
    // Until an authored FPS body mask exists, this full body is visible only
    // outside the camera rig. Avoid skinning/uploading 78k hidden vertices.
    if (!cameraRig_.initialized && bodyMesh != devMeshResources_.end() &&
        skeletalBodyAnimator_.update(latestCharacterAnimationFrame_, animationDelta)) {
        if (const auto* skinnedMesh = skeletalBodyAnimator_.skinnedMesh(); skinnedMesh != nullptr) {
            if (upload(bodyMesh->second, *skinnedMesh)) { ++worldBodyVertexUpdateCount_; }
        }
    }

    std::optional<player::PlayerHandTargets> handTargets;
    if (presentationDesc.useHandConstraints && firstPersonPresentation_->rightGripWorld &&
        firstPersonPresentation_->leftGripWorld) {
        handTargets = player::PlayerHandTargets{
            player::firstPersonAttachmentMatrix(firstPersonPresentation_->rig.arms),
            *firstPersonPresentation_->rightGripWorld, *firstPersonPresentation_->leftGripWorld};
        handTargets->projectRifleGrip = projectRig && firstPersonPresentation_->weaponAssetId == dev::kProjectReadyWeaponAssetId;
        handTargets->projectSupportRelease = firstPersonPresentation_->projectSupportRelease;
        player::applyTraversalContacts(*handTargets, armsAnimationFrame, presentationDesc.player.weapon, supportWall_);
        if (presentationDesc.a1MatchPrimary || presentationDesc.projectRifleReady) {
            animator.fitElbowPolesToHands(*handTargets);
        } else if (a1Rifle) {
            // The almost straight A1 bind pose supplies a lateral pole that
            // lifts the elbow into the sight picture at close ADS distance.
            handTargets->elbowPolesModel = std::array{
                novacore::math::Vec3{-0.45F, -1.0F, 0}, novacore::math::Vec3{0.45F, -1.0F, 0}};
        }
    }
    const auto armsMesh = devMeshResources_.find(std::string(projectRig
        ? dev::kProjectFPSArmsResourceId : "chr_a1_fp_arms_01"));
    auto skinTimer = measureMatchPhase(matchProfile_.cpu.localSkinMs);
    const bool skinned = armsMesh != devMeshResources_.end() && armsSampled &&
        animator.skinPose(handTargets ? &*handTargets : nullptr,
            projectRig ? skinningOutput() : player::SkinningOutput::Vertices);
    skinTimer.finish();
    if (skinned) {
        if (!projectRig && !presentationDesc.useHandConstraints) {
            // The A1 mount owns the weapon. Keep its two contacts fixed as the
            // authored landing flexes the elbows, including an interrupted fade.
            auto& arms = firstPersonPresentation_->rig.arms;
            arms.position = arms.position - novacore::animation::transformDirection(
                player::firstPersonAttachmentMatrix(arms), animator.equippedGripDisplacement());
        }
        const auto& stats = animator.stats();
        const auto& contact = stats.handConstraints;
        if (contact.status == player::HandConstraintStatus::Unreachable && traceHandLimitsEnabled()) {
            const auto& state = presentationDesc.player;
            std::ostringstream line;
            line << std::fixed << std::setprecision(6)
                 << "limit weapon=" << state.activeWeaponId
                 << " tick=" << (facilityMatch_ ? facilityMatch_->authoritative().tick : devSandbox_.latestSample().tick)
                 << " anim_tick=" << armsAnimationFrame.simulationTick
                 << " mode=" << static_cast<unsigned>(state.movementMode)
                 << " speed01=" << state.speed01
                 << " clip=" << std::quoted(stats.currentClip)
                 << " animation=" << player::characterAnimationClipName(armsAnimationFrame.locomotionClip)
                 << " previous=" << player::characterAnimationClipName(armsAnimationFrame.previousLocomotionClip)
                 << " transition=" << armsAnimationFrame.locomotionTransitionAlpha
                 << " gait=" << armsAnimationFrame.gaitPhase
                 << " equip=" << armsAnimationFrame.equipLowerAlpha
                 << " sprint=" << armsAnimationFrame.sprintCarryAlpha << " slide=" << armsAnimationFrame.slideAlpha
                 << " carry=" << armsAnimationFrame.breachCarryAlpha
                 << " reload=" << state.weapon.reloading << " reload_progress=" << state.weapon.reloadProgress
                 << " fire=" << armsAnimationFrame.fireAlpha << " ads=" << state.adsAlpha
                 << " pitch=" << state.cameraView.pitchDegrees << " roll=" << state.cameraRollDegrees
                 << " yaw_offset=" << state.cameraView.yawDegrees - state.view.yawDegrees
                 << " side=" << (contact.reached[0] ? "" : "R") << (contact.reached[1] ? "" : "L")
                 << " residual_mm=" << contact.residualMeters[0] * 1000.0F << ',' << contact.residualMeters[1] * 1000.0F
                 << " residual_deg=" << contact.orientationResidualDegrees[0] << ',' << contact.orientationResidualDegrees[1]
                 << " iterations=" << contact.iterations[0] << ',' << contact.iterations[1];
            novacore::core::logInfo("hand-ik", line.str());
        }
        auto timer = measureMatchPhase(matchProfile_.cpu.localUploadMs);
        if (submitActorMesh(animator, player::PlayerMeshPart::Primary, armsMesh->second, true)) {
            if (!options_.projectFPSPreview || projectRig) { ++armVertexUpdateCount_; }
        } else if (projectRig) {
            throw std::runtime_error("Project FPS arms deformation update failed");
        }
    } else if (projectRig) {
        throw std::runtime_error("Project FPS arms pose/resource is unavailable");
    }
    if (skinned) {
        player::traceHandGeometry(animator, presentationDesc, *firstPersonPresentation_, facilityMatch_ ? facilityMatch_->slot() : 0U);
    }
    if (projectRig) {
        const auto fpsBody = devMeshResources_.find(std::string(dev::kProjectFPSBodyResourceId));
        auto timer = measureMatchPhase(matchProfile_.cpu.localUploadMs);
        if (fpsBody == devMeshResources_.end() ||
            !submitActorMesh(skeletalArmsAnimator_, player::PlayerMeshPart::Companion, fpsBody->second, true)) {
            throw std::runtime_error("Project FPS body dynamic GPU vertex update failed");
        }
        ++fpsBodyVertexUpdateCount_;
    }
}

void GameApp::onFrame(const novacore::core::FrameContext& context) {
    // Only the standalone --map loop can rebuild the complete scene. Validate
    // first so an unfinished or rejected save never tears down a valid run.
    if ((!options_.authoredMap.empty() || !options_.prototypeLayout.empty()) &&
        !options_.authoredVulkanSmoke && !options_.prototypeLayoutSmoke && !matchRequested() &&
        !shouldQuit() && savedMap_.poll(options_.authoredMap.empty() ? options_.prototypeLayout : options_.authoredMap)) {
        try {
            if (!options_.authoredMap.empty()) {
                auto candidate = std::make_unique<dev::GreyboxWorld>();
                if (auto error = world::loadAuthoredWorld(options_.authoredMap, assetCatalog_, *candidate))
                    throw std::runtime_error(*error);
                if (candidate->id == "aurelia-relief-study") throw std::runtime_error("Study map has no collision");
            } else {
                auto candidate = dev::loadPrototypeWorld(*options_.prototype, options_.prototypeLayout);
                if (auto error = world::loadStudioMeshInstances(candidate.studioObjects, assetCatalog_, candidate.authoredMeshes))
                    throw std::runtime_error(*error);
            }
            novacore::core::logInfo("studio", "Map saved, restarting the local playtest at spawn");
            restartSavedMap_ = uiQuitRequested_ = true;
            return;
        } catch (const std::exception& error) {
            novacore::core::logInfo("studio", std::string("Keeping current map: ") + error.what());
        }
    }
    using Clock = std::chrono::steady_clock;
    const bool fixedFacilityProfile = options_.facilityProfileTicks != 0;
    const auto frameStart = (options_.profileRange || options_.profileMatch) ? Clock::now() : Clock::time_point{};
    const double matchWallMs = options_.profileMatch && matchProfile_.previousFrame != Clock::time_point{}
        ? std::chrono::duration<double, std::milli>(frameStart - matchProfile_.previousFrame).count() : 0.0;
    if (options_.profileMatch) matchProfile_.previousFrame = frameStart;
    auto setupTimer = measureMatchPhase(matchProfile_.cpu.frameSetupMs);
    const auto previousScreen = menu_.screen();
    const bool wasTrainingPaused = menu_.trainingPaused();
    const bool canReturnToLobby = !options_.lockDevRange && options_.authoredMap.empty();
    const bool acceptingGameplayInput = menu_.gameplayActive() && !uiConfirmReleasePending_;
    window_.setTextEntry(menu_.editingServer());
    window_.pollEvents(input_);
    if (menu_.editingServer()) {
        for (const auto& edit : window_.textEdits()) {
            menu_.editServer(edit);
            if (menu_.wantsServerPaste()) menu_.pasteServer(window_.clipboardText(64));
        }
    }
    if (!fixedFacilityProfile && !options_.scriptedReference()) { actions_.update(window_.inputSnapshot()); }
    auto menuPointer = buildMenuPointerState(window_, actions_);
    if (options_.runPrivateMatchSmoke) drivePrivateSmokeInput(menuPointer, context.frameIndex);
    if (options_.runInteractionProbe) {
        interactionProbe_.advance(context.frameIndex, actions_, menuPointer, menu_, devConsole_.isOpen());
        if (context.frameIndex >= 2400) interactionProbe_.inRange(actions_, menuPointer, menu_);
        if (interactionProbe_.complete) uiQuitRequested_ = true;
    }
    const bool interactiveLocal = !matchRequested() && !facilityMatch_ && !window_.isHeadless() &&
        !options_.scriptedReference() && !options_.cameraSurvey() && !options_.prototypeColonySurvey &&
        !options_.prototypeLayoutSmoke && !options_.authoredVulkanSmoke && !options_.profileRange &&
        !options_.profileMatch && !options_.facilityProfileTicks && !options_.runInteractionProbe &&
        !options_.runPrivateMatchSmoke && !options_.runDeploymentSmoke && !options_.runMenuFlowSmoke &&
        !options_.matchCombatCheck && !options_.matchRespawnCheck && !options_.profileMatchCombat &&
        !options_.a1MatchPresentation && !options_.uiShowcase;
    devConsole_.setLocalMovement(interactiveLocal ? &movement_.tuning() : nullptr);
    const bool consoleInput = !menu_.editingServer() && !options_.scriptedReference() &&
        devConsole_.update(actions_, menuPointer, previousScreen == ui::GameScreen::MainMenu);
    if (consoleInput && !devConsole_.isOpen()) uiConfirmReleasePending_ = true;
    const bool activationHeld = actions_.stateOrDefault(input::actions::MenuConfirm).down ||
        actions_.stateOrDefault(input::actions::Fire).down;
    const bool backHeld = actions_.stateOrDefault(input::actions::MenuBack).down;
    if (uiConfirmReleasePending_ && !activationHeld && !backHeld) uiConfirmReleasePending_ = false;
#if NEMISIS_HAS_RMLUI
    if (uiShowcase_) {
        const auto action = uiShowcase_->update(context.deltaSeconds, window_.inputSnapshot(), actions_, window_.width(), window_.height());
        if (action == ui::ShowcaseAction::Quit) uiQuitRequested_ = true;
        if (action == ui::ShowcaseAction::Menu || action == ui::ShowcaseAction::DevRange) {
            uiShowcase_.reset();
            if (action == ui::ShowcaseAction::DevRange) {
                menu_.showDevRange();
                uiConfirmReleasePending_ = true; // A/Enter/click must not leak into the first gameplay command.
            }
            else menu_.showMainMenu();
        }
    } else
#endif
    if (!consoleInput) {
        menu_.refreshLocalServers();
        menu_.update(actions_, settings_, activeLoadout_, attachmentRegistry_, menuPointer, canReturnToLobby);
        if (menu_.wantsServerPaste()) menu_.pasteServer(window_.clipboardText(64));
    }
    if (menu_.consumeLocalDuelRequest()) {
        options_.matchHost = menu_.matchHost();
        options_.localMatchPort = menu_.localServerPort();
        options_.joinRound = menu_.serverRound();
    } else if (menu_.consumePrivateMatchRequest()) {
        privateMap_ = net::parseMatchMap(menu_.prototypePreview()->prototype->slug);
    } else if (matchRequested() && menu_.screen() == ui::GameScreen::MainMenu) {
        leaveFacilityMatch();
    }
    // Keep the park resident across a network join. Local play releases it before map streaming.
    if (lobbyStageActive_ && menu_.screen() != ui::GameScreen::MainMenu &&
        (!options_.localMatchPort || (facilityMatch_ && facilityMatch_->authoritative().phase != net::MatchPhase::Waiting))) {
        lobbyStage_.release(renderer_);
        lobbyStageActive_ = false;
    }
    bool playableResourcesReady = true;
    if (options_.fullGame && !options_.runMenuFlowSmoke) {
        if (greyboxWorld_.authored && !menu_.gameplayActive() && !menu_.trainingPaused()) {
            releaseAurelia();
            greyboxWorld_ = dev::createDevRangeGreyboxWorld();
        }
        playableResourcesReady = updatePlayableResourceLoading();
    } else if (options_.fullGame && previousScreen == ui::GameScreen::Loading && menu_.loadingPlayableMap()) {
        // The fixed-stage diagnostic remains synchronous; ordinary deployments
        // use the worker and never call the renderer from it.
        loadPlayableResources(menu_.loadingTarget());
    }
    menu_.updateFrame(context.deltaSeconds, playableResourcesReady);
    if (options_.lockDevRange && menu_.screen() != ui::GameScreen::DevRange) { menu_.showDevRange(); }
    advanceMenuFlowSmoke(context);
    if (menu_.gameplayActive() && menu_.screen() != previousScreen) {
        enterPlayableMap();
    }
    if (menu_.gameplayActive() && (menu_.screen() != previousScreen || wasTrainingPaused)) {
        uiConfirmReleasePending_ = activationHeld || (wasTrainingPaused && backHeld);
    }
    if (acceptingGameplayInput && menu_.gameplayActive() && !consoleInput && menu_.screen() == previousScreen && !uiConfirmReleasePending_) {
        const auto slots = matchRequested() ? input::WeaponSlots::PrimaryAndSidearm : input::WeaponSlots::All;
        gameplayInputBuffer_.captureFrame(actions_, settings_, slots);
    } else {
        gameplayInputBuffer_.clear();
    }
    if (!matchRequested()) {
        syncRuntimeLoadout();
    }
    if (!fixedFacilityProfile && !options_.scriptedReference() && (!matchRequested() || wasTrainingPaused))
        persistUserSettingsIfChanged();
    if (!wasTrainingPaused && !consoleInput && !matchRequested() && menu_.gameplayActive() && actionPressed(actions_, input::actions::ResetRange)) {
        resetDevRangeState();
    }
    if (!consoleInput && greyboxWorld_.prototype && menu_.gameplayActive() && actionPressed(actions_, input::actions::TogglePrototypeTime)) {
        options_.prototypeNight = !options_.prototypeNight;
        greyboxWorld_.night = options_.prototypeNight;
    }
    if (!wasTrainingPaused && !matchRequested() && !greyboxWorld_.authored && !consoleInput &&
        menu_.gameplayActive() && menu_.screen() == ui::GameScreen::DevRange &&
        actionPressed(actions_, input::actions::CycleDrillVariant)) {
        const bool leavingCourse = devRangeSession_.drill.variant == dev::DevRangeDrillVariant::MovementLab;
        dev::cycleDevRangeDrillVariant(devRangeSession_, devRangeTuning_);
        if (leavingCourse || devRangeSession_.drill.variant == dev::DevRangeDrillVariant::MovementLab) {
            resetDevRangeState();
        } else {
            dev::configureDevTargetRangeForDrillVariant(targetRange_, devRangeSession_.drill.variant);
        }
    }
    syncRelativeMouseMode();
    if (greyboxWorld_.authored) {
        window_.setTitle("NEMISIS | " + greyboxWorld_.id + (menu_.trainingPaused() ? " / Pause" : ""));
#if NEMISIS_HAS_RMLUI
    } else if (uiShowcase_) {
        window_.setTitle("NEMISIS | UI Showcase");
#endif
    } else {
        window_.setTitle(menu_.title());
    }

    if (!fixedFacilityProfile && !options_.cameraSurvey()) {
        for (const auto& event : configRegistry_.takeCompleted()) {
            if (event.loaded) {
                applyConfig(event.name);
                novacore::core::logInfo("game", "Reloaded config: " + event.name);
            } else {
                novacore::core::logWarning("game", "Config reload failed: " + event.name);
            }
        }
        // Finish reading every changed document before handing the registry back.
        configRegistry_.requestIfDue(std::chrono::steady_clock::now());
    }

    if (menu_.gameplayActive()) {
        devSandbox_.onFrame(context.deltaSeconds);
    }
    setupTimer.finish();

    // Catch-up ticks can advance gameplay several times before the next present.
    // Deform and upload only the pose that can reach the display.
    if (pendingAnimationSeconds_ > 0.0F && menu_.gameplayActive() && !options_.cameraSurvey()) {
        updateVisiblePlayerPose(pendingAnimationSeconds_);
    }
    pendingAnimationSeconds_ = 0.0F;

    auto sceneTimer = measureMatchPhase(matchProfile_.cpu.sceneMs);
    const auto meshStats = renderer_.meshResourceStats();
    novacore::render::RenderFrameInfo frameInfo{};
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
    frameInfo.localIrradianceEnabled = settings_.video.localIrradianceEnabled;
#endif
    frameInfo.worldMeshFrustumCulling = !options_.profileNoFrustum;
    frameInfo.worldBoxFrustumCulling = !options_.profileNoFrustum;
    frameInfo.worldMeshRangeCulling = !options_.profileNoRanges;
    const bool captureRoute = options_.aureliaRoute || options_.aureliaDuelCheck;
    frameInfo.gpuTimingEnabled = captureRoute || fixedFacilityProfile || options_.prototypeReferenceRun || options_.profileMatch;
    frameInfo.cpuTimingEnabled = captureRoute || options_.profileMatch;
    frameInfo.waitForSkyEnvironment = options_.cameraSurvey() || options_.a1HandlingCheck ||
        options_.authoredVulkanSmoke || options_.prototypeLayoutSmoke;
    frameInfo.bloomStrength = renderTuning_.bloomStrength;
    frameInfo.bloomThreshold = renderTuning_.bloomThreshold;
    // The map and its initial poses must reach the screen before the waiting room can replace them.
    const bool waitingRoom = lobbyMapConfirmed_ && facilityMatch_ && !facilityMatch_->isPrivateMatch() &&
        facilityMatch_->authoritative().phase == net::MatchPhase::Waiting && !options_.profileMatch &&
        !options_.matchCombatCheck && facilityMatch_->negotiatedWorld();
    bool lobbyVisible = false;
    if ((menu_.screen() == ui::GameScreen::MainMenu || waitingRoom) &&
        !window_.isHeadless() && renderer_.backendName() == "vulkan-world"
#if NEMISIS_HAS_RMLUI
        && !uiShowcase_
#endif
    ) {
        ui::LobbyParty party{activeLoadout_.weaponId};
        if (waitingRoom) party.seatPeers(facilityMatch_->authoritative(), facilityMatch_->slot(), facilityMatch_->lobbyMembers());
        lobbyStageActive_ = true;
        lobbyVisible = lobbyStage_.append(frameInfo, renderer_, party.members(), settings_.video,
            static_cast<float>(context.deltaSeconds), settings_.video.reducedMotion, menu_.operatorPreviewYaw());
    }
    if (options_.runInteractionProbe && lobbyVisible) interactionProbe_.stageReady = true;
    const bool connecting = options_.localMatchPort && !privateMap_ && !displayedMatchWorld_;
    const bool showWorld = !lobbyVisible && !connecting && (menu_.gameplayActive() || menu_.trainingPaused());
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
    novacore::math::Vec3 grassTravel{};
#endif
    // A deliberate local preset can preview effects with training FX off.
    // Keep the persisted settings and the match presentation untouched.
    const bool weatherPreview = showWorld && !matchRequested() &&
        devConsole_.previewEffects() && !settings_.video.atmosphericEffectsEnabled;
    const auto weather = devConsole_.advanceWeather(context.deltaSeconds,
        {renderTuning_.rainFilm, renderTuning_.snowCover},
        dev::surfaceStatus(showWorld, matchRequested(),
                           settings_.video.atmosphericEffectsEnabled || weatherPreview,
                           greyboxWorld_.authoredMeshes.hasOutdoorReceivers));
    const bool nysaWalkthrough = !options_.prototypeLayout.empty() && greyboxWorld_.id == "nysa" &&
        !matchRequested() && !options_.cameraSurvey();
    if (!lobbyVisible) frameInfo.clearColor = showWorld ? devSandbox_.clearColor() : menu_.clearColor();
    if (showWorld) {
        frameInfo.directionalShadows = renderTuning_.directionalShadows;
        frameInfo.directionalShadows.enabled |= options_.directionalShadows;
        frameInfo.materialTexturesEnabled = options_.materialTextures || renderTuning_.materialTexturesEnabled;
        if (menu_.screen() == ui::GameScreen::OuterFacility) {
            frameInfo.directionalShadows.enabled |= renderTuning_.facilityDirectionalShadows;
            frameInfo.skyEnvironmentReflectionsEnabled = frameInfo.materialTexturesEnabled && renderTuning_.facilitySkyReflections;
        }
        auto renderPlayer = currentPlayerRenderState();
        // The socket and the stance ceiling are both final here. Shift the
        // lens and first-person meshes together, leaving the gameplay eye alone.
        const bool playCamera = renderPlayer.hasCameraRig && renderPlayer.hasMovementState &&
            menu_.gameplayActive() && !options_.cameraSurvey();
        const auto cameraTravelOffset = playCamera
            ? cameraTravel_.renderOffset(physicsProps_ ? physicsProps_->collisionWorld() : staticCollision_,
                renderPlayer.position, renderPlayer.cameraPosition, context.alpha)
            : novacore::math::Vec3{};
        // Polling occurs after the fixed steps. Reflect displacement already
        // sampled this frame without changing aim, snapshots, IK or tick rate.
        const auto* renderPose = firstPersonPresentation_ ? &*firstPersonPresentation_ : nullptr;
        std::optional<dev::FirstPersonPresentation> latePose;
        if (window_.relativeMouseMode() && menu_.gameplayActive() && !consoleInput &&
            !fixedFacilityProfile && !options_.scriptedReference() && !options_.cameraSurvey() &&
            !options_.profileMatch && !options_.matchCombatCheck && !options_.runPrivateMatchSmoke) {
            const player::RenderLook look(renderPlayer, gameplayInputBuffer_.state().mouseLookDelta);
            if (look.changed()) {
                look.apply(renderPlayer);
                if (renderPose && renderPlayer.hasCameraRig) {
                    latePose = *renderPose;
                    look.apply(*latePose);
                    renderPose = &*latePose;
                }
            }
        }
        const auto authoredLook = renderPlayer.view;
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
        grassTravel = cameraTravelOffset;
#endif
        if (nysaWalkthrough || (greyboxWorld_.authored && !matchRequested() && render::isLandscapeStudy(greyboxWorld_.id))) {
            // Preserve the actual walk camera without attaching a preview rig to the lens.
            if (renderPlayer.hasCameraRig) {
                renderPlayer.view = renderPlayer.cameraView;
                renderPlayer.position = renderPlayer.cameraPosition - novacore::math::Vec3{0, 1.65F, 0};
            }
            renderPlayer.hasCameraRig = false;
            renderPlayer.hasMovementState = false;
        }
        if (options_.cameraSurvey()) {
            const auto camera = options_.aureliaRoute ? dev::aureliaCamera(context.frameIndex) :
                options_.a1ShowcaseSurvey ? dev::a1ShowcaseCamera(context.tickIndex) : dev::loreSurveyCamera(
                options_.prototype->slug, context.tickIndex, options_.prototypeColonySurvey).value();
            // The source eye feeds map LOD, camera extraction and lighting.
            // A survey has no local character or camera-mounted weapon.
            renderPlayer = {};
            renderPlayer.position = camera.eye - novacore::math::Vec3{0, 1.65F, 0};
            renderPlayer.view.yawDegrees = camera.yawDegrees;
            renderPlayer.view.pitchDegrees = camera.pitchDegrees;
            if (!options_.aureliaRoute) std::cout << "survey_camera," << context.frameIndex << ',' << context.tickIndex << ',' << camera.station
                      << ',' << camera.eye.x << ',' << camera.eye.y << ',' << camera.eye.z << ','
                      << camera.yawDegrees << ',' << camera.pitchDegrees << '\n';
        }
        latestDevRangeRenderStats_ = devRangeRenderer_.append(
            frameInfo,
            dev::DevRangeRenderSceneDesc{
                &greyboxWorld_,
                matchRequested() || (greyboxWorld_.prototype || greyboxWorld_.authored) ? nullptr : &targetRange_,
                &devSandbox_.latestSample().collision,
                &devMeshResources_,
                renderPlayer,
                renderTuning_.sky,
                renderTuning_.lighting,
                !greyboxWorld_.authored && renderTuning_.showWorldDebugLines && settings_.video.showDebugWorldLines,
                renderTuning_.verticalFovDegrees,
                renderTuning_.nearPlane,
                renderTuning_.farPlane,
                &devAssetBindings_.meshCatalog(),
                false,
                renderPose,
                usesFirstPersonHandConstraints(),
                usesProjectRig(),
                usesProjectRifleReady(),
                static_cast<float>((static_cast<double>(context.tickIndex) + context.alpha) * context.fixedDeltaSeconds),
                cameraTravelOffset,
                false,
                &authoredDrawScratch_,
                weather.rainFilm,
                weather.snowCover,
                {},
                &preparedWorld_,
            });
        // Final projection only. Keep the sampled weapon, IK and late look intact.
        if (playCamera) cameraTravel_.applyLens(frameInfo.camera3D, authoredLook, context.alpha);
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
        if (menu_.screen() == ui::GameScreen::OuterFacility && greyboxWorld_.prototype == nullptr) {
            frameInfo.lighting.heightFog = renderTuning_.facilityHeightFog;
        }
#endif
        // Share the Studio daylight and panorama treatment without taking
        // over the play camera, character, HUD or network presentation.
        const bool nysaLocalPlay = options_.fullGame && greyboxWorld_.id == "nysa" &&
            !options_.localMatchPort && !options_.profileRange && !options_.cameraSurvey() && !options_.prototypeReferenceRun;
        if (nysaWalkthrough || nysaLocalPlay) {
            render::applyNysaWalkthrough(frameInfo, greyboxWorld_.studioObjects.objects,
                static_cast<float>((static_cast<double>(context.tickIndex) + context.alpha) * context.fixedDeltaSeconds),
                greyboxWorld_.night, settings_.video.atmosphericEffectsEnabled || weatherPreview);
        } else if (greyboxWorld_.authored && (!matchRequested() || greyboxWorld_.id == "aurelia-study")) {
            // The negotiated Aurelia map uses the same lake, sun and fog inputs as Play Map.
            render::applyShowcaseAtmosphere(frameInfo, greyboxWorld_.id, greyboxWorld_.authoredMeshes.instances,
                options_.aureliaRoute ? static_cast<float>(context.frameIndex) / 60.F : static_cast<float>((static_cast<double>(context.tickIndex) + context.alpha) * context.fixedDeltaSeconds),
                settings_.video.atmosphericEffectsEnabled || weatherPreview);
        }
        devConsole_.applySky(frameInfo);
        if (!matchRequested() && greyboxWorld_.authored) {
            render::applyAureliaTwilight(frameInfo, greyboxWorld_.id,
                greyboxWorld_.authoredMeshes.instances, devConsole_.previewDaylight());
        }
        devConsole_.appendPrecipitation(frameInfo);
        projectFPSBodySubmitted_ |= latestDevRangeRenderStats_.projectFPSBodyActive;
        projectFPSArmsSubmitted_ |= latestDevRangeRenderStats_.projectFPSArmsActive;
        if (options_.projectFPSPreview) { ++projectFPSRenderFrames_; }
        if (physicsProps_ && !matchRequested()) { physicsProps_->append(frameInfo, !options_.fullGame || menu_.debugOverlayEnabled()); }
    } else {
        latestDevRangeRenderStats_ = {};
    }
    sceneTimer.finish();
    const auto backendStats = renderer_.backendFrameStats();
    MatchCombatFrame combatFrame{};
    if (facilityMatch_ && menu_.gameplayActive()) {
        const auto rectStart = frameInfo.debugRects.size();
        const auto lineStart = frameInfo.debugLines.size();
        const auto textStart = frameInfo.debugTexts.size();
        const float aspect = backendStats.swapchainWidth && backendStats.swapchainHeight
            ? static_cast<float>(backendStats.swapchainWidth) / static_cast<float>(backendStats.swapchainHeight)
            : static_cast<float>(std::max(window_.width(), 1)) / static_cast<float>(std::max(window_.height(), 1));
        updateRemoteMatchPoses(static_cast<float>(context.deltaSeconds), frameInfo.camera3D, aspect);
        combatFrame = drawFacilityMatch(frameInfo);
        auto hudTimer = measureMatchPhase(matchProfile_.cpu.hudMs);
        ui::fitInterfaceCanvas(frameInfo, backendStats, rectStart, lineStart, textStart, settings_.video.hudScale);
    }
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
    // Both the walk camera (which hides its rig) and multiplayer use real
    // motor feet. Remote playback has now advanced to the roots just drawn.
    if (showWorld && greyboxWorld_.id == "aurelia-study") {
        const auto seconds = options_.aureliaRoute ? static_cast<double>(context.frameIndex) / 60.0 :
            (static_cast<double>(context.tickIndex) + context.alpha) * context.fixedDeltaSeconds;
        grassMotion_.begin(seconds, frameInfo.camera3D.position, render::grassMotionMode());
        const auto* match = facilityMatch_ ? &facilityMatch_->authoritative() : nullptr;
        if (menu_.gameplayActive() && !options_.cameraSurvey() &&
            // A reconnect freezes the last Playing snapshot. Leave the
            // tracks unseen so finish() drops them before the root snaps.
            (!match || (match->phase == net::MatchPhase::Playing &&
                        (facilityMatch_->isPrivateMatch() || facilityMatch_->connectionStatus() == "playing")))) {
            const auto local = match ? facilityMatch_->slot() : 0U;
            const auto* motor = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
            if (motor && (!match || !match->players[local].health.eliminated))
                grassMotion_.observe(0, motor->position + grassTravel, motor->mode,
                                     match ? match->players[local].spawnTick : 0U);
            if (match && remotePlayback_.observedTick()) {
                for (unsigned i = 0; i < 2 * match->rules.teamSize; ++i) {
                    if (i == local || match->players[i].health.eliminated) continue;
                    const auto shown = remotePlayback_.sample(i);
                    const auto& player = match->players[i];
                    if (!shown.eliminated && shown.spawn == player.spawnTick)
                        grassMotion_.observe(i + 1U, shown.position, player.movement.mode,
                                             shown.spawn, player.movement.position);
                }
            }
        }
        frameInfo.grassMotion = grassMotion_.finish();
    } else {
        grassMotion_.reset();
    }
#endif
    const bool matchHud = facilityMatch_ && menu_.gameplayActive();
    if ((!matchHud || menu_.debugOverlayEnabled())
#if NEMISIS_HAS_RMLUI
        && !uiShowcase_
#endif
    ) {
    if ((nysaWalkthrough || !options_.authoredMap.empty()) && menu_.gameplayActive() &&
        !menu_.debugOverlayEnabled() && !options_.cameraSurvey()) {
        const auto firstRect = frameInfo.debugRects.size(), firstLine = frameInfo.debugLines.size();
        const auto firstText = frameInfo.debugTexts.size();
        appendWorldBadge(frameInfo, greyboxWorld_.id, nysaWalkthrough, greyboxWorld_.night);
        ui::fitInterfaceCanvas(frameInfo, backendStats, firstRect, firstLine, firstText);
    } else if (!options_.cameraSurvey() && !options_.traversalCheck) menu_.appendRenderCommands(
        frameInfo,
        devSandbox_.latestSample(),
        greyboxWorld_,
        renderer_.backendName(),
        renderer_.vulkanSummary(),
        assetStreamer_.pendingCount(),
        devAssetSummary_,
        meshStats,
        backendStats,
        latestDevRangeRenderStats_,
        settings_,
        activeLoadout_,
        attachmentRegistry_,
        activeAttachmentBuild_,
        accountStats_,
        (usesProjectRig() && options_.projectRifleReady)
            ? player::projectRifleAimWeight(cameraRig_.adsAlpha) : 0.0F,
        !devConsole_.isOpen(), matchHud);
    }
    const bool practiceTargets = menu_.gameplayActive() && !matchRequested() && !greyboxWorld_.prototype && !greyboxWorld_.authored;
    const auto* privateFrame = facilityMatch_ && facilityMatch_->isPrivateMatch() ? &facilityMatch_->authoritative() : nullptr;
    const auto originalLineCount = frameInfo.worldLines.size();
    auto frameVideo = settings_.video;
    frameVideo.atmosphericEffectsEnabled |= weatherPreview;
    if (showWorld && !matchRequested() && devConsole_.previewEffects()) frameVideo.trainingFogEnabled = true;
    render::applyVideoSettings(frameInfo, frameVideo, showWorld || lobbyVisible, !matchRequested(),
                               backendStats.linearHdrActive, showWorld && menu_.gameplayActive());
    if (greyboxWorld_.authored && !greyboxWorld_.authoredMeshes.instances.empty())
        frameInfo.materialTexturesEnabled = true;
    if (menu_.debugOverlayEnabled() && menu_.gameplayActive()) {
        frameInfo.gpuTimingEnabled = true;
        frameInfo.cpuTimingEnabled = true;
    }
    devConsole_.apply(frameInfo, practiceTargets ? &targetRange_ : nullptr, privateFrame,
                      privateFrame ? facilityMatch_->slot() : 0);
#if defined(NOVACORE_RENDER_HAS_ADAPTIVE_HDR)
    // The lobby also has a camera. Only meter live gameplay, after all
    // lighting and bloom overrides, before the renderer composites the HUD.
    const auto playableWorld = showWorld && menu_.gameplayActive()
        ? std::string_view(greyboxWorld_.id) : std::string_view{};
    worldHdr_.apply(frameInfo, frameVideo, backendStats.linearHdrActive, playableWorld);
#endif
    if (options_.runPrivateMatchSmoke && privateFrame && consoleSmokeStep_ == 8) {
        const unsigned live = static_cast<unsigned>(std::count_if(privateFrame->players.begin() + 1,
            privateFrame->players.begin() + privateFrame->rules.teamSize*2, [](const auto& p) { return !p.health.eliminated; }));
        if (!devConsole_.isOpen() || frameInfo.worldLines.size()-originalLineCount != live*48 ||
            frameInfo.materialTexturesEnabled || frameInfo.directionalShadows.enabled ||
            frameInfo.lighting.pointLightCount || !frameInfo.gpuTimingEnabled)
            throw std::runtime_error("Private console settings did not reach the rendered frame");
#ifdef NOVACORE_RENDER_HAS_DEBUG_VIEW
        if (frameInfo.debugView != novacore::render::RenderDebugView::WorldNormals)
            throw std::runtime_error("Private console shader selection did not reach the renderer");
#endif
    }
    if (devConsole_.isOpen()) {
        // Flat overlay primitives render before text. Retire the obscured menu as a group
        // so its labels cannot bleed through an opaque console panel.
        frameInfo.debugRects.clear();
        frameInfo.debugLines.clear();
        frameInfo.debugTexts.clear();
        frameInfo.menuBackdropBlur = 0;
    }
    devConsole_.draw(frameInfo,backendStats,menu_.screen() == ui::GameScreen::MainMenu,practiceTargets || privateFrame);
#if NEMISIS_HAS_RMLUI
    auto fontTimer = measureMatchPhase(matchProfile_.cpu.hudMs);
    if (uiShowcase_) {
        uiShowcase_->render(frameInfo.ui);
    } else if (interfaceFont_ && backendStats.uiGeometryReady) {
        const bool frontEnd = menu_.screen() == ui::GameScreen::MainMenu || menu_.screen() == ui::GameScreen::Loading;
        const bool loadingPark = menu_.loadingPlayableMap() &&
            menu_.loadingTarget() == ui::GameScreen::OuterFacility && menu_.aureliaSelected();
        if (!devConsole_.isOpen() && (loadingPark ||
            (menu_.screen() == ui::GameScreen::MainMenu && menu_.tab() == ui::MenuTab::Loadout))) {
            if (!menuArtwork_) menuArtwork_ = std::make_unique<ui::MenuArtwork>("assets/ui");
            menuArtwork_->submit(frameInfo, static_cast<int>(backendStats.swapchainWidth),
                static_cast<int>(backendStats.swapchainHeight), menu_.tab(), activeLoadout_.weaponId, loadingPark);
        }
        interfaceFont_->submit(frameInfo, static_cast<int>(backendStats.swapchainWidth),
            static_cast<int>(backendStats.swapchainHeight), frontEnd || menu_.trainingPaused());
    }
    fontTimer.finish();
#endif
    const auto submitStart = options_.profileRange ? Clock::now() : Clock::time_point{};
    auto renderTimer = measureMatchPhase(matchProfile_.cpu.rendererWallMs);
    renderer_.beginFrame(frameInfo);
    renderer_.endFrame();
    menu_.recordDebugFrame();
    if (facilityMatch_ && facilityMatch_->negotiatedWorld() && displayedMatchWorld_ == facilityMatch_->negotiatedWorld()) {
        // The global count includes caches from previous scenes. Check the
        // actual map and roster, including meshes outside the camera frustum.
        if (renderer_.meshResourceStats().failedResources && matchMeshFailed()) {
            constexpr auto message = "Match geometry upload failed. Check the renderer log.";
            if (options_.profileMatch || options_.runPrivateMatchSmoke || options_.matchCombatCheck)
                throw std::runtime_error(message);
            novacore::core::logWarning("match", message);
            leaveFacilityMatch();
            menu_.showMatchError(ui::MatchError::Geometry);
            return;
        }
    } else if (!facilityMatch_ && menu_.gameplayActive() && greyboxWorld_.authored &&
               !greyboxWorld_.authoredMeshes.instances.empty() && renderer_.meshResourceStats().failedResources) {
        throw std::runtime_error("Authored map mesh GPU upload failed; inspect renderer diagnostics");
    }
    if ((options_.authoredVulkanSmoke || options_.prototypeLayoutSmoke) && !authoredVulkanSmokePassed_) {
        const auto stats=renderer_.backendFrameStats();
        if (stats.submittedFrames>=3 && stats.swapchainReady &&
            ((!options_.prototypeLayoutSmoke && greyboxWorld_.authoredMeshes.instances.empty()) ||
             renderer_.meshResourceStats().pendingUploadResources==0)) {
            if (options_.prototypeLayoutSmoke) {
                const auto draws = [&](std::string_view id) { return std::ranges::any_of(frameInfo.worldMeshes,
                    [&](const auto& mesh) { return mesh.assetId == id; }); };
                if (!greyboxWorld_.prototype || renderer_.meshResourceStats().failedResources ||
                    !stats.worldMeshVisibility.indexedDraws || !stats.worldMeshVisibility.submittedIndices ||
                    !draws(greyboxWorld_.prototype->core) || !draws(greyboxWorld_.prototype->detail) ||
                    !draws(greyboxWorld_.prototype->sky))
                    throw std::runtime_error("Nysa-3 prototype Vulkan smoke: missing full-map draws");
            }
            if (renderer_.backendName()!="vulkan-world" || stats.pipelineCreateFailureCount ||
                stats.lastWorldBoxCount!=frameInfo.worldBoxes.size())
                throw std::runtime_error("Authored Vulkan smoke: actual world draw submission failed");
            for (const auto& box:greyboxWorld_.primitives) {
                if (options_.prototypeLayoutSmoke && !box.studioAddition) continue;
                const auto visible=std::ranges::any_of(frameInfo.worldBoxes,[&](const auto& draw) {
                    return (draw.center-box.center).lengthSquared()<0.000001F &&
                           (draw.halfExtents-box.halfExtents).lengthSquared()<0.000001F;
                });
                const auto* collider=staticCollision_.findStaticCollider(box.id);
                if ((!box.rendersAsMesh && !visible) || (collider!=nullptr)!=box.blocksMovement ||
                    (collider && ((collider->center-box.center).lengthSquared()>0.000001F ||
                                   (collider->halfExtents-box.halfExtents).lengthSquared()>0.000001F)))
                    throw std::runtime_error("Authored Vulkan smoke: render/collider parity failed for "+box.id);
            }
            const dev::ErbaDrawDistance erbaDetail{greyboxWorld_.id, frameInfo.camera3D};
            for (const auto& object:greyboxWorld_.authoredMeshes.instances) {
                const auto& mesh=std::get<novacore::world::WorldMeshInstance>(object.data);
                const auto found=devMeshResources_.find(nemisis::world::authoredMeshResourceId(mesh.assetId));
                const auto* box = dev::findPrimitive(greyboxWorld_, object.id);
                if (found==devMeshResources_.end()||!found->second.isValid()||
                    ((!box || !box->rendersAsMesh) && staticCollision_.findStaticCollider(object.id)))
                    throw std::runtime_error("Authored static mesh resource/collision contract failed: "+object.id);
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
                if (nysaWalkthrough && render::isNysaPanorama(mesh.assetId)) {
                    const auto background = [](const auto& draw) { return render::isNysaPanorama(draw.assetId); };
                    const auto sky = std::ranges::find_if(frameInfo.worldMeshes, background);
                    if (sky == frameInfo.worldMeshes.end() || !sky->skyPanorama ||
                        std::ranges::count_if(frameInfo.worldMeshes, background) != 1)
                        throw std::runtime_error("Nysa preview requires exactly one camera panorama");
                    continue;
                }
#endif
                const auto detail = erbaDetail(object, mesh);
                // A manual placement can share this exact position and mesh.
                // Check the resource above and the transform of every expected draw.
                if (!detail.visible()) continue;
                auto expectedScale = mesh.scale;
                expectedScale.y *= detail.heightScale;
                const auto visible=std::ranges::any_of(frameInfo.worldMeshes,[&](const auto& draw) {
                    return draw.mesh==found->second&&draw.assetId==mesh.assetId&&
                        (draw.position-object.position).lengthSquared()<0.000001F&&
                        (draw.scale-expectedScale).lengthSquared()<0.000001F&&
                        (detail.castsShadow || !draw.castsShadow)&&
                        draw.pitchDegrees==mesh.rotationDegrees.x&&draw.yawDegrees==mesh.rotationDegrees.y&&
                        draw.rollDegrees==mesh.rotationDegrees.z;
                });
                if (!visible) throw std::runtime_error("Authored static mesh transform mismatch: "+object.id);
            }
            if (stats.lastWorldMeshCount!=frameInfo.worldMeshes.size())
                throw std::runtime_error("Authored mesh submission count mismatch");
            novacore::core::logInfo("game", "Authored lighting: shadow_casters=" +
                std::to_string(stats.lastDirectionalShadowCasterDrawCount) +
                " shadow_indices=" + std::to_string(stats.lastDirectionalShadowMeshIndexCount) +
                " environment_draws=" + std::to_string(stats.lastSkyEnvironmentDrawCount));
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
            // World edits may move every emitter outside the frustum.
            novacore::core::logInfo("game", "Atmospheric particles recorded=" +
                std::to_string(stats.lastAtmosphericParticleCount));
#endif
#if defined(NOVACORE_RENDER_HAS_FXAA)
            novacore::core::logInfo("game", "FXAA supported=" + std::to_string(stats.fxaaSupported) +
                " requested=" + std::to_string(stats.fxaaRequested) + " active=" + std::to_string(stats.fxaaActive));
#endif
#if defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
            novacore::core::logInfo("game", "Material anisotropy supported=" +
                std::to_string(stats.materialAnisotropySupported) + " enabled=" +
                std::to_string(stats.materialAnisotropyEnabled) + " draws=" +
                std::to_string(stats.lastMaterialAnisotropicDrawCount));
#endif
            authoredVulkanSmokePassed_=true;
            novacore::core::logInfo("game","Authored Vulkan smoke passed: world="+greyboxWorld_.id+
                " spawn="+greyboxWorld_.playerSpawnId+" frames="+std::to_string(stats.submittedFrames)+
                " authored_boxes="+std::to_string(greyboxWorld_.primitives.size())+
                " colliders="+std::to_string(staticCollision_.staticColliders().size())+
                " authored_meshes="+std::to_string(greyboxWorld_.authoredMeshes.instances.size())+
                " mesh_assets="+std::to_string(greyboxWorld_.authoredMeshes.assets.size())+
                " color_box_draws="+std::to_string(stats.lastWorldBoxDrawCount)+
                " mesh_indices_saved_by_lod="+std::to_string(stats.worldMeshVisibility.lodReducedIndices));
            if (options_.prototypeLayoutSmoke)
                novacore::core::logInfo("game", "Nysa-3 prototype Vulkan smoke passed: core, detail, sky; indexed_draws="
                    + std::to_string(stats.worldMeshVisibility.indexedDraws) + " indices=" + std::to_string(stats.worldMeshVisibility.submittedIndices)
                    + " studio_objects=" + std::to_string(greyboxWorld_.studioObjects.objects.size()));
            uiQuitRequested_=true;
        }
    }
    renderTimer.finish();
    const auto renderedAt = options_.profileMatch ? Clock::now() : Clock::time_point{};
#if defined(NOVACORE_RENDER_HAS_RAY_CONTACTS)
    if (captureRoute) renderWorkCapture_.appendRoute(renderer_.backendFrameStats(), frameInfo.camera3D);
#endif
    if (options_.cameraSurvey() || options_.a1ArmsCheck()) {
        const auto actual = renderer_.backendFrameStats();
        if (actual.submittedFrames != context.frameIndex + 1 || actual.skippedFrames != 0 || actual.swapchainRecreateCount != 0 ||
            actual.swapchainWidth != static_cast<std::uint32_t>(options_.profileWidth) ||
            actual.swapchainHeight != static_cast<std::uint32_t>(options_.profileHeight)) {
            throw std::runtime_error("Reference run lost a present or the requested swapchain extent");
        }
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
        if (options_.prototypeColonySurvey) {
            std::cout << "survey_lod," << context.frameIndex << ',' << frameInfo.camera3D.verticalFovDegrees
                      << ',' << actual.worldMeshVisibility.lodReducedIndices
                      << ',' << actual.lastDirectionalShadowLodReducedIndices << '\n';
        }
#endif
    }
    if (options_.a1ArmsCheck()) {
        const auto& pose = firstPersonPresentation_;
        if (context.frameIndex == 22) {
            const auto& camera = frameInfo.camera3D;
            std::cout << "a1_ready_camera," << camera.position.x << ',' << camera.position.y << ','
                      << camera.position.z << ',' << camera.yawDegrees << ',' << camera.pitchDegrees << ','
                      << camera.rollDegrees << ',' << camera.verticalFovDegrees << '\n';
        }
        novacore::animation::Mat4 right, left;
        const bool m4 = usesProjectRifleReady();
        if (!pose || !pose->rightGripWorld || !pose->leftGripWorld ||
            !skeletalArmsAnimator_.socketTransform(m4 ? "socket_palm_r" : "socket_hand_r", right) ||
            !skeletalArmsAnimator_.socketTransform(m4 ? "socket_palm_l" : "socket_hand_l", left) ||
            pose->armsAssetId != (m4 ? dev::kProjectFPSArmsAssetId : "chr_a1_fp_arms_01") ||
            latestDevRangeRenderStats_.firstPersonMeshCount < 2 || renderer_.backendName() != "vulkan-world") {
            throw std::runtime_error("Arm capture requires both equipped meshes and evaluated attachment frames on Vulkan");
        }
        const auto arms = player::firstPersonAttachmentMatrix(pose->rig.arms);
        const auto gap = [&](const auto& hand, const auto& target) {
            const auto wrist = novacore::animation::transformPoint(arms, novacore::animation::matrixTranslation(hand));
            return std::sqrt((wrist - novacore::animation::matrixTranslation(target)).lengthSquared());
        };
        if (options_.traversalCheck) {
            if (m4 != options_.projectFPSPreview ||
                pose->weaponAssetId != (m4 ? dev::kProjectReadyWeaponAssetId : dev::kVesperAssetId)) {
                throw std::runtime_error("Traversal capture requires the selected rifle and rig");
            }
            dev::traceTraversalCheck(traversalWitnesses_, latestCharacterAnimationFrame_,
                                     skeletalArmsAnimator_.stats().handConstraints, frameInfo.camera3D.rollDegrees,
                                     frameInfo.camera3D.verticalFovDegrees, context.tickIndex, supportWall_,
                                     m4 ? std::optional{gap(right, *pose->rightGripWorld)} : std::nullopt);
        }
        std::cout << "a1_landing," << context.frameIndex << ',' << context.tickIndex << ',' << pose->weaponAssetId
                  << ',' << skeletalArmsAnimator_.stats().currentClip << ',' << frameInfo.camera3D.verticalFovDegrees
                  << ',' << latestCharacterAnimationFrame_.landAlpha << ',' << cameraRig_.adsAlpha
                  << ',' << gap(right, *pose->rightGripWorld) << ',' << gap(left, *pose->leftGripWorld) << '\n';
        if (options_.a1HandlingCheck) {
            const auto& stats = skeletalArmsAnimator_.stats();
            const auto state = currentPlayerRenderState();
            std::cout << "a1_handling," << context.tickIndex << ',' << stats.currentClip << ',' << stats.upperBodyClip
                      << ',' << state.weapon.reloadProgress << ',' << state.weapon.ammoInMagazine << ','
                      << latestCharacterAnimationFrame_.sprintCarryAlpha << ',' << latestCharacterAnimationFrame_.fireAlpha
                      << ',' << cameraRig_.adsAlpha << '\n';
        }
    }
    if (frameInfo.gpuTimingEnabled && !options_.profileMatch) renderWorkCapture_.append(renderer_.backendFrameStats(), frameInfo);
    if (options_.profileMatch) {
        matchProfile_.cpu.workMs = matchProfile_.cpu.fixedMs +
            std::chrono::duration<double, std::milli>(renderedAt - frameStart).count();
        if (facilityMatch_) recordMatchProfile(frameInfo, backendStats, matchWallMs, renderedAt);
        matchProfile_.cpu = {};
    }
    if (options_.matchCombatCheck && facilityMatch_) {
        const auto& match = facilityMatch_->authoritative();
        if (facilityMatch_->negotiatedWorld()) {
            matchCombat_.map = net::matchMapName(match.rules.map);
            matchCombat_.slot = facilityMatch_->slot();
            matchCombat_.inputAck = match.players[matchCombat_.slot].acknowledged;
            matchCombat_.confirmedHits = match.players[matchCombat_.slot].hits;
        }
        if (match.phase == net::MatchPhase::Playing &&
            renderer_.backendFrameStats().submittedFrames > backendStats.submittedFrames) {
            ++matchCombat_.submittedFrames;
            matchCombat_.lastPlayingSubmission = renderer_.backendFrameStats().submittedFrames;
            if (options_.aureliaDuelCheck) {
                const auto& actor = match.players[matchCombat_.slot];
                const auto feet = actor.movement.position;
                renderWorkCapture_.matchTrace() << "AURELIA_VIEW submitted=" << matchCombat_.lastPlayingSubmission
                          << " tick=" << match.tick << " slot=" << matchCombat_.slot
                          << " x=" << feet.x << " y=" << feet.y << " z=" << feet.z
                          << " yaw=" << actor.view.yawDegrees << " pitch=" << actor.view.pitchDegrees
                          << " ads=" << actor.weapon.adsAlpha << " shots=" << actor.weapon.shotIndex
                          << " hits=" << actor.hits << " cue=" << (match.tick < confirmedHitUntil_)
                          << " remote_shots=" << match.players[matchCombat_.slot ^ 1U].weapon.shotIndex << '\n';
            }
            if (options_.matchRespawnCheck && match.tick != matchCombat_.lastLifeSampleTick &&
                match.rules.mode == net::MatchMode::Duel && match.rules.teamSize == 1) {
                matchCombat_.lastLifeSampleTick = match.tick;
                const auto& actor = match.players[1];
                std::cout << "MATCH_LIFE_VIEW actor=1 tick=" << match.tick
                    << " submitted=" << renderer_.backendFrameStats().submittedFrames
                    << " dead=" << actor.health.eliminated << " spawn_tick=" << actor.spawnTick << '\n';
            }
            if (latestDevRangeRenderStats_.firstPersonFeedbackPrimitiveCount > 0) ++matchCombat_.fpFlashFrames;
            if (latestDevRangeRenderStats_.firstPersonViewmodelActive && latestDevRangeRenderStats_.firstPersonMeshCount > 0)
                ++matchCombat_.fpWeaponFrames;
            if (combatFrame.remoteBodyWeapon) ++matchCombat_.remoteBodyWeaponFrames;
            if (combatFrame.blendedRoot) ++matchCombat_.blendedRemoteFrames;
            if (combatFrame.remoteFire) ++matchCombat_.remoteFireFrames;
            const bool fpFlash = latestDevRangeRenderStats_.firstPersonFeedbackPrimitiveCount > 0;
            if (fpFlash || combatFrame.remoteFire) {
                std::cout << "MATCH_COMBAT_FRAME submitted=" << renderer_.backendFrameStats().submittedFrames
                    << " tick=" << match.tick << " fp_flash=" << fpFlash
                    << " remote_fire=" << combatFrame.remoteFire
                    << " remote_body_weapon=" << combatFrame.remoteBodyWeapon << '\n';
            }
        }
        if (match.phase == net::MatchPhase::Finished) {
            if (!matchCombat_.ended) net::printMatchResult(match);
            if (options_.aureliaDuelCheck && !matchCombat_.ended) {
                const auto& actor = match.players[matchCombat_.slot];
                const auto feet = actor.movement.position;
                std::cout << "AURELIA_DUEL slot=" << matchCombat_.slot << " tick=" << match.tick
                          << " layout=" << match.layoutFingerprint << " shots=" << actor.weapon.shotIndex
                          << " hits=" << actor.hits << " health=" << actor.health.health
                          << " x=" << feet.x << " z=" << feet.z << " done=" << aureliaDuel_.finished() << '\n';
            }
            matchCombat_.ended = !match.interrupted;
            uiQuitRequested_ = true;
        }
    }
    // A submitted frame can still be missing most of a large authored map.
    if (facilityMatch_ && facilityMatch_->negotiatedWorld() &&
        menu_.gameplayActive() && !window_.isHeadless() &&
        displayedMatchWorld_ == facilityMatch_->negotiatedWorld() &&
        menu_.screen() == (facilityMatch_->authoritative().rules.map == net::MatchMap::DevRange
            ? ui::GameScreen::DevRange : ui::GameScreen::OuterFacility) &&
        facilityMatch_->authoritative().phase == net::MatchPhase::Waiting) {
        const auto after = renderer_.backendFrameStats();
        if (lobbyMapConfirmed_) {
            // A transport retry can clear ready without changing the map.
            facilityMatch_->confirmMapReady();
        } else if (after.submittedFrames > backendStats.submittedFrames && prepareMatchRoster()) {
            const auto meshes = renderer_.meshResourceStats();
            bool streaming = false;
#if defined(NOVACORE_RENDER_HAS_PIPELINED_MATERIAL_UPLOADS)
            streaming = after.materialStreamDeferralCount != backendStats.materialStreamDeferralCount ||
                after.materialUploads.pending != 0;
#endif
            if (matchDeployment_.submitted(meshes.pendingUploadResources, streaming)) {
                facilityMatch_->confirmMapReady();
                lobbyMapConfirmed_ = true;
                if (options_.profileMatch) matchProfile_.readyTick = facilityMatch_->authoritative().tick;
                novacore::core::logInfo("match", "World ready: " + greyboxWorld_.id +
                    " resident=" + std::to_string(meshes.residentResources) +
                    " pending=" + std::to_string(meshes.pendingUploadResources) +
                    " streaming=" + std::to_string(streaming));
            }
        }
    }
    if (options_.runDeploymentSmoke) {
        if (menu_.loadingPlayableMap()) {
            ++deploymentLoadingFrames_;
            if (assetImportThread_.joinable() && !importFinished_.load(std::memory_order_acquire)) {
                ++deploymentWorkerFrames_;
            }
            if (deploymentSmokeStage_ == 0 && deploymentWorkerFrames_ >= 2) {
                deploymentSmokeAllowImport_.store(true, std::memory_order_release);
                if (deploymentRangeOnlyImported_.load(std::memory_order_acquire)) {
                    menu_.showMainMenu(); // Same transition as cancelling the loading screen.
                    deploymentSmokeStage_ = 1;
                }
            }
        } else if (deploymentSmokeStage_ == 1 && menu_.screen() == ui::GameScreen::MainMenu) {
            if (++deploymentMenuFrames_ >= 2) {
                menu_.showLoadingScreen(ui::GameScreen::OuterFacility);
                deploymentSmokeStage_ = 2;
            }
        } else if (menu_.gameplayActive() && hasCharacterAnimationFrame_ && ++deploymentPlayableFrames_ >= 3U) {
            deploymentPlayableFrames_ = 0;
            if (deploymentSmokeStage_ == 2) {
                const auto facility = assets::outerFacilityRenderableAssetIds();
                for (const auto id : assets::requiredDevSandboxRenderableAssetIds()) {
                    if (std::ranges::find(facility, id) == facility.end() &&
                        devMeshResources_.contains(std::string(id))) {
                        throw std::runtime_error("Cancelled range-only asset registered for Facility: " + std::string(id));
                    }
                }
                menu_.showLoadingScreen(ui::GameScreen::DevRange);
                deploymentSmokeStage_ = 3;
            } else if (deploymentSmokeStage_ == 3 || deploymentSmokeStage_ == 5) {
                for (const auto id : assets::requiredDevSandboxRenderableAssetIds()) {
                    if (!devMeshResources_.contains(std::string(id)))
                        throw std::runtime_error("Missing mesh after entering Range: " + std::string(id));
                }
                menu_.showLoadingScreen(ui::GameScreen::OuterFacility);
                ++deploymentSmokeStage_;
            } else if (deploymentSmokeStage_ == 4 || deploymentSmokeStage_ == 6) {
                const auto facility = assets::outerFacilityRenderableAssetIds();
                for (const auto id : assets::requiredDevSandboxRenderableAssetIds()) {
                    if (devMeshResources_.contains(std::string(id)) !=
                        (std::ranges::find(facility, id) != facility.end())) {
                        throw std::runtime_error("Incorrect mesh after returning to Facility: " + std::string(id));
                    }
                }
                if (deploymentSmokeStage_ == 4) {
                    menu_.showLoadingScreen(ui::GameScreen::DevRange);
                    deploymentSmokeStage_ = 5;
                } else {
                    novacore::core::logInfo("game", "Deployment smoke complete: loading_frames=" +
                        std::to_string(deploymentLoadingFrames_) + " worker_frames=" +
                        std::to_string(deploymentWorkerFrames_) + " cancelled=1 range_only_deferred=1 switched=1 returned=1 map=" +
                        greyboxWorld_.id + " cached_return=1");
                    uiQuitRequested_ = true;
                }
            }
        }
    }
    if (options_.profileRange) {
        const auto end = Clock::now();
        using Milliseconds = std::chrono::duration<double, std::milli>;
        if (fixedFacilityProfile) {
            const auto stats = renderer_.backendFrameStats();
            if (stats.submittedFrames != facilityProfilePresents_ + 1 ||
                stats.skippedFrames != 0 || stats.swapchainRecreateCount != 0 ||
                stats.swapchainWidth != static_cast<std::uint32_t>(options_.profileWidth) ||
                stats.swapchainHeight != static_cast<std::uint32_t>(options_.profileHeight)) {
                facilityProfileFailure_ = "Facility profile lost a Vulkan present or the requested swapchain extent";
            } else {
                ++facilityProfilePresents_;
                const bool reflectionsReady = !frameInfo.skyEnvironmentReflectionsEnabled || stats.skyEnvironmentReflectionsReady;
                if (!facilityProfileWarmupComplete_) {
                    if (facilityProfilePresents_ == 1) { facilityProfileWarmupStarted_ = frameStart; }
                    facilityProfileWarmupComplete_ = facilityProfilePresents_ >= kRangeProfileWarmupFrames && reflectionsReady;
                    if (!reflectionsReady && end - facilityProfileWarmupStarted_ >= std::chrono::seconds(5)) {
                        facilityProfileFailure_ = "Facility profile requested sky reflections but Vulkan recorded no reflection draw within five seconds";
                    }
                } else if (!reflectionsReady) {
                    facilityProfileFailure_ = "Facility profile lost the requested sky reflections during measurement";
                } else {
                    facilityProfileSamples_.push_back({
                        context.frameIndex, facilityProfileTicks_ - lastProfileTick_,
                        Milliseconds(end - lastProfileFrameEnd_).count(),
                        Milliseconds(frameStart - lastProfileFrameEnd_).count(),
                        Milliseconds(submitStart - frameStart).count(),
                        Milliseconds(end - submitStart).count(),
                    });
                }
            }
            uiQuitRequested_ |= !facilityProfileFailure_.empty() || facilityProfileTicks_ == options_.facilityProfileTicks;
            lastProfileTick_ = facilityProfileTicks_;
        } else {
            if (context.frameIndex >= kRangeProfileWarmupFrames) {
                std::cout << "range_frame," << context.frameIndex << ',' << context.tickIndex - lastProfileTick_
                          << ',' << Milliseconds(end - lastProfileFrameEnd_).count()
                          << ',' << Milliseconds(frameStart - lastProfileFrameEnd_).count()
                          << ',' << Milliseconds(submitStart - frameStart).count()
                          << ',' << Milliseconds(end - submitStart).count() << '\n';
            }
            lastProfileTick_ = context.tickIndex;
        }
        lastProfileFrameEnd_ = end;
    }

    // The renderer, smoke checks and profiling have finished reading this frame.
    // Recycle its owned storage only for authored scenes without a prototype.
    if (showWorld && greyboxWorld_.authored && !greyboxWorld_.prototype) {
        authoredDrawScratch_.swap(frameInfo.worldMeshes);
    } else if (authoredDrawScratch_.capacity()) {
        decltype(authoredDrawScratch_){}.swap(authoredDrawScratch_);
    }
}

void GameApp::writeMatchProfile() {
    std::cout << "match_profile_frame,host_tick,wall_ms,gpu_ms,submitted,drawable_width,drawable_height,remote_visible,remote_moving,remote_pose_updated\n";
    std::size_t gpuCount = 0;
    for (const auto& sample : matchProfile_.samples) {
        std::cout << "match_profile_frame," << sample.hostTick << ',' << sample.wallMs << ',';
        const auto gpu = matchProfile_.gpuTimings.find(sample.submitted);
        if (gpu != matchProfile_.gpuTimings.end()) {
            const auto& timing = gpu->second;
            std::cout << timing.skinningMs + timing.shadowMs + timing.worldMs + timing.postMs + timing.uiMs;
            ++gpuCount;
        }
        std::cout << ',' << sample.submitted << ',' << sample.width << ',' << sample.height << ','
            << sample.remoteVisible << ',' << sample.remoteMoving << ',' << sample.remotePoseUpdated << '\n';
    }
    for (const auto& sample : matchProfile_.samples) {
        const auto gpu = matchProfile_.gpuTimings.find(sample.submitted);
        if (gpu == matchProfile_.gpuTimings.end()) continue;
        const auto& timing = gpu->second;
        std::cout << "match_profile_gpu," << sample.submitted << ',' << timing.shadowMs << ','
                  << timing.worldMs << ',' << timing.postMs << ',' << timing.uiMs << ',' << timing.skinningMs << '\n';
    }
    std::cout << "match_profile_cpu,submitted,host_tick,present_interval_ms,work_ms,fixed_ticks,fixed_ms,client_tick_ms,"
                 "tick_presentation_ms,frame_setup_ms,local_pose_ms,local_skin_ms,local_upload_ms,scene_ms,"
                 "remote_update_ms,remote_pose_ms,remote_skin_ms,remote_upload_ms,remote_scene_ms,hud_ms,renderer_wall_ms,"
                 "visibility_probe_ms,local_vertices,remote_vertices,remote_visible,remote_moving,remote_pose_updates,"
                 "remote_visible_moving_pose,stance,sidearm,ads,firing,reloading,local_palette_accepts,remote_palette_accepts,"
                 "gpu_deformation_dispatches,gpu_deformed_vertices,world_indices,world_lod_saved_indices,"
                 "shadow_indices,shadow_lod_saved_indices\n";
    for (const auto& sample : matchProfile_.samples) {
        const auto& cpu = sample.cpu;
        std::cout << "match_profile_cpu," << sample.submitted << ',' << sample.hostTick << ',' << sample.presentIntervalMs
                  << ',' << cpu.workMs << ',' << cpu.fixedTicks << ',' << cpu.fixedMs << ',' << cpu.clientTickMs
                  << ',' << cpu.tickPresentationMs << ',' << cpu.frameSetupMs << ',' << cpu.localPoseMs
                  << ',' << cpu.localSkinMs << ',' << cpu.localUploadMs << ',' << cpu.sceneMs
                  << ',' << cpu.remoteUpdateMs << ',' << cpu.remotePoseMs << ',' << cpu.remoteSkinMs
                  << ',' << cpu.remoteUploadMs << ',' << cpu.remoteSceneMs << ',' << cpu.hudMs << ',' << cpu.rendererWallMs
                  << ',' << cpu.visibilityProbeMs << ',' << cpu.localVertices << ',' << cpu.remoteVertices
                  << ',' << sample.visibleRemotes << ',' << sample.movingRemotes << ',' << cpu.remotePoseUpdates
                  << ',' << sample.visibleMovingPoseRemotes << ',' << static_cast<unsigned>(sample.stance)
                  << ',' << sample.sidearm << ',' << sample.ads << ',' << sample.firing << ',' << sample.reloading
                  << ',' << cpu.localPaletteAccepts << ',' << cpu.remotePaletteAccepts
                  << ',' << cpu.gpuDeformationDispatches << ',' << cpu.gpuDeformedVertices
                  << ',' << cpu.worldIndices << ',' << cpu.worldLodSavedIndices
                  << ',' << cpu.shadowIndices << ',' << cpu.shadowLodSavedIndices << '\n';
    }
    std::cout << "match_profile_backend,submitted,present_accepted,fence_wait_ms,prepare_ms,acquire_ms,record_ms,"
                 "submit_ms,present_ms,swapchain_recreate_ms,backend_ms,attempted,surface_check_ms\n";
    for (const auto& cpu : matchProfile_.backendTimings) {
        std::cout << "match_profile_backend," << cpu.submittedFrame << ',' << cpu.presentAccepted << ',' << cpu.fenceWaitMs
                  << ',' << cpu.prepareMs << ',' << cpu.acquireMs << ',' << cpu.recordMs << ',' << cpu.submitMs << ','
                  << cpu.presentMs << ',' << cpu.swapchainRecreateMs << ',' << cpu.backendMs << ',' << cpu.attemptedFrame
                  << ',' << cpu.surfaceCheckMs << '\n';
    }
    const auto stats = renderer_.backendFrameStats();
    const auto visibleMovingPoses = std::count_if(matchProfile_.samples.begin(), matchProfile_.samples.end(),
        [](const auto& sample) { return sample.remoteVisible && sample.remoteMoving && sample.remotePoseUpdated; });
    matchProfile_.finished = matchProfile_.finished && !matchProfile_.samples.empty() && gpuCount > 0 &&
        visibleMovingPoses > 0 && stats.swapchainWidth == 1920 && stats.swapchainHeight == 1080;
    std::cout << "MATCH_PROFILE map=" << matchProfile_.map << " role=network backend=" << renderer_.backendName()
              << " ready_tick=" << matchProfile_.readyTick << " warmup_ticks=120 sample_first_tick=120 sample_last_tick=479"
              << " before_window_tick=" << matchProfile_.beforeWindow.hostTick
              << " before_window_submission=" << matchProfile_.beforeWindow.submitted
              << " after_window_tick=" << matchProfile_.afterWindow.hostTick
              << " after_window_submission=" << matchProfile_.afterWindow.submitted
              << " slot=" << matchProfile_.slot << " team_size=" << matchProfile_.teamSize << " players=" << 2 * matchProfile_.teamSize
              << " scripted_combat=" << (options_.profileMatchCombat ||
                    (matchProfile_.map == "helion" && matchProfile_.teamSize == 6))
              << " input_ack=" << matchProfile_.ack << " settings=" << (options_.matchVideo ? options_.matchVideo->name : "builtin")
              << " world_width=" << stats.worldRenderWidth << " world_height=" << stats.worldRenderHeight
              << " hdr=" << stats.linearHdrActive << " taa=" << stats.temporalResolveActive
              << " fxaa=" << stats.fxaaActive << " texture_bytes=" << stats.residentMaterialImageBytes
              << " texture_limit=" << stats.materialImageBudgetBytes << " texture_rejections=" << stats.materialImageBudgetRejectCount
              << " frames=" << matchProfile_.samples.size()
              << " gpu_samples=" << gpuCount << " visible_moving_pose_frames=" << visibleMovingPoses << " submitted=" << stats.submittedFrames
              << " skipped=" << stats.skippedFrames << " recreates=" << stats.swapchainRecreateCount
#if defined(NOVACORE_RENDER_HAS_NATIVE_RECONSTRUCTION)
              << " native_history=" << stats.nativeReconstructionActive
#endif
              << " extent_mismatches=" << stats.swapchainExtentMismatchCount << " drawable_width=" << stats.swapchainWidth
              << " drawable_height=" << stats.swapchainHeight << " present_mode_source=renderer_log complete=" << matchProfile_.finished << '\n';
}

void GameApp::recordMatchProfile(const novacore::render::RenderFrameInfo& frame,
    const novacore::render::RenderBackendFrameStats& before, double wallMs,
    std::chrono::steady_clock::time_point renderedAt) {
    const auto stats = renderer_.backendFrameStats();
    const auto& match = facilityMatch_->authoritative();
    const auto& gpu = stats.gpuTimings;
    const auto& backend = stats.cpuTimings;
    if (match.phase != net::MatchPhase::Waiting && match.tick >= 120 &&
        gpu.submittedFrame && gpu.submittedFrame != matchProfile_.lastGpu) {
        matchProfile_.gpuTimings[gpu.submittedFrame] = gpu;
        matchProfile_.lastGpu = gpu.submittedFrame;
    }
    if (facilityMatch_->negotiatedWorld()) {
        matchProfile_.map = net::matchMapName(match.rules.map);
        matchProfile_.slot = facilityMatch_->slot();
        matchProfile_.teamSize = match.rules.teamSize;
        matchProfile_.ack = match.players[facilityMatch_->slot()].acknowledged;
    }
    const bool capturing = match.phase == net::MatchPhase::Playing && match.tick >= 120 && match.tick < 480;
    if (backend.measured && backend.attemptedFrame > matchProfile_.lastBackendAttempt) {
        if (capturing) matchProfile_.backendTimings.push_back(backend);
        matchProfile_.lastBackendAttempt = backend.attemptedFrame;
    }
    const bool submitted = stats.submittedFrames > before.submittedFrames;
    const auto previous = matchProfile_.previousPresent;
    const double presentIntervalMs = previous != std::chrono::steady_clock::time_point{}
        ? std::chrono::duration<double, std::milli>(renderedAt - previous).count() : 0.0;
    if (submitted) {
        matchProfile_.previousPresent = renderedAt;
        if (match.tick < 120) {
            matchProfile_.beforeWindow = {match.tick, stats.submittedFrames};
        } else if (match.tick >= 480 && match.phase != net::MatchPhase::Waiting &&
                   !matchProfile_.afterWindow.submitted) {
            matchProfile_.afterWindow = {match.tick, stats.submittedFrames};
        }
    }
    if (capturing && submitted) {
        static const bool visualCapture = [] {
            const auto* value = std::getenv("NEMISIS_MATCH_VISUAL_CAPTURE");
            return value != nullptr && std::string_view(value) == "1";
        }();
        std::optional<std::array<float, net::maxMatchPlayers>> visualCoverage;
        if (visualCapture) visualCoverage.emplace();
        auto visibilityTimer = measureMatchPhase(matchProfile_.cpu.visibilityProbeMs);
        const auto& camera = frame.camera3D;
        const auto facing = player::viewVectors({camera.yawDegrees, camera.pitchDegrees});
        const float halfV = camera.verticalFovDegrees * 0.00872664626F;
        const float horizontal = std::tan(halfV) * static_cast<float>(stats.swapchainWidth) /
            static_cast<float>(std::max(stats.swapchainHeight, 1U));
        const float vertical = std::sin(halfV) + 0.15F;
        if (matchProfile_.visibilityTick != match.tick) {
            matchProfile_.visibilityTick = match.tick;
            matchProfile_.lineOfSight.fill(std::nullopt);
        }
        unsigned flags = 0, visible = 0, moving = 0, visibleMovingPose = 0;
        for (unsigned slot = 0; slot < 2 * match.rules.teamSize; ++slot) {
            if (slot == facilityMatch_->slot()) continue;
            const auto& remote = match.players[slot];
            const bool isMoving = remote.movement.velocity.lengthSquared() > 0.01F;
            const bool updated = matchProfile_.cpu.updatedRemotes[slot];
            const auto shown = remotePlayback_.sample(slot);
            const auto delta = shown.position + novacore::math::Vec3{0, 0.9F, 0} - camera.position;
            const float distance = std::sqrt(delta.lengthSquared());
            const float forward = delta.x*facing.forward.x + delta.y*facing.forward.y + delta.z*facing.forward.z;
            const float right = delta.x*facing.horizontalRight.x + delta.z*facing.horizontalRight.z;
            const bool inView = camera.enabled && !remote.health.eliminated && remoteMatchVisuals_[slot].poseReady &&
                distance > 0.0F && forward > camera.nearPlane && distance < camera.farPlane &&
                std::abs(right) <= forward * horizontal + 0.5F && std::abs(delta.y / distance - facing.forward.y) <= vertical;
            auto& clearView = matchProfile_.lineOfSight[slot];
            if (inView && !clearView.has_value()) {
                clearView = false;
                for (float targetHeight : {0.9F, 1.6F}) {
                    const auto ray = shown.position + novacore::math::Vec3{0, targetHeight, 0} - camera.position;
                    const float length = std::sqrt(ray.lengthSquared());
                    if (length <= 0.01F) continue;
                    weapons::ShotTraceResult trace{};
                    trace.origin = camera.position;
                    trace.direction = ray * (1.0F / length);
                    trace.rangeMeters = length;
                    const dev::DevTargetRangeState emptyTargets{{}, 0, false};
                    if (dev::traceDevRangeShot(emptyTargets, trace, greyboxWorld_.primitives).distanceMeters >= length - 0.01F) {
                        clearView = true;
                        break;
                    }
                }
            }
            const bool isVisible = inView && clearView.value_or(false);
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
            if (visualCoverage && isVisible) {
                const auto& remoteMesh = remoteMatchVisuals_[slot].mesh;
                const auto mesh = std::ranges::find(frame.worldMeshes, remoteMesh, &novacore::render::RenderMesh3D::mesh);
                if (mesh != frame.worldMeshes.end() && mesh->geometryLodHeightMeters > 0.0F) {
                    const auto center = mesh->position + novacore::math::Vec3{0, mesh->geometryLodHeightMeters * 0.5F, 0};
                    const float depth = novacore::math::length(center - camera.position);
                    if (depth > 0.0F) {
                        (*visualCoverage)[slot] = mesh->geometryLodHeightMeters * static_cast<float>(stats.swapchainHeight) /
                            (2.0F * std::tan(halfV) * depth);
                    }
                }
            }
#endif
            visible += isVisible;
            moving += !remote.health.eliminated && isMoving;
            visibleMovingPose += isVisible && isMoving && updated;
            // These legacy booleans still describe one peer, favoring a fully verified visible pose.
            flags = std::max(flags, (isVisible ? 4U : 0U) | (isMoving ? 2U : 0U) | (updated ? 1U : 0U));
        }
        if (visualCoverage) {
            std::ostringstream line;
            line << "match_visual_frame," << stats.submittedFrames << ',' << match.tick
                 << ',' << stats.lastWorldMeshCount << ',' << stats.worldMeshVisibility.indexedDraws
                 << ',' << stats.lastDirectionalShadowCasterDrawCount << ',' << stats.lastDirectionalShadowDynamicCasterDrawCount
                 << ',' << stats.worldMeshVisibility.submittedIndices << ',' << stats.worldMeshVisibility.lodReducedIndices
                 << ',' << stats.lastDirectionalShadowMeshIndexCount << ',' << stats.lastDirectionalShadowLodReducedIndices;
            for (unsigned slot = 0; slot < visualCoverage->size(); ++slot) {
                if ((*visualCoverage)[slot] > 0.0F) line << ',' << slot << ':' << (*visualCoverage)[slot];
            }
            std::cout << std::move(line).str() << '\n';
        }
        visibilityTimer.finish();
        const auto& predicted = facilityMatch_->predicted();
        matchProfile_.cpu.gpuDeformationDispatches = stats.lastGpuSkinningDispatchCount;
        matchProfile_.cpu.gpuDeformedVertices = stats.lastGpuSkinnedVertexCount;
        matchProfile_.cpu.worldIndices = stats.worldMeshVisibility.submittedIndices;
        matchProfile_.cpu.worldLodSavedIndices = stats.worldMeshVisibility.lodReducedIndices;
        matchProfile_.cpu.shadowIndices = stats.lastDirectionalShadowMeshIndexCount;
        matchProfile_.cpu.shadowLodSavedIndices = stats.lastDirectionalShadowLodReducedIndices;
        matchProfile_.samples.push_back({match.tick, wallMs, stats.submittedFrames, stats.swapchainWidth,
            stats.swapchainHeight, (flags & 4U) != 0, (flags & 2U) != 0, (flags & 1U) != 0,
            presentIntervalMs, matchProfile_.cpu, visible, moving, visibleMovingPose, predicted.movement.mode,
            predicted.weapon.weaponId == "sidearm_01", predicted.weapon.adsAlpha > 0.5F,
            latestCharacterAnimationFrame_.fireAlpha > 0.01F, predicted.weapon.reloading});
    }
    if (match.phase == net::MatchPhase::Finished) {
        if (!matchProfile_.finished && match.rules.teamSize == 6) net::printMatchResult(match);
        matchProfile_.finished = match.tick == 600 && !match.interrupted;
        uiQuitRequested_ = true;
    }
}

bool GameApp::shouldQuit() const {
    return menu_.quitRequested() || uiQuitRequested_ || window_.shouldClose();
}

bool GameApp::isHeadless() const {
    return window_.isHeadless();
}

// Own the authored handles only for this deployment. The renderer defers
// retirement while submitted draws still reference the old world.
void GameApp::releaseAurelia() {
    preparedWorld_ = {};
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
    grassMotion_.reset();
#endif
    pendingAurelia_.reset();
    std::erase_if(devMeshResources_, [this](const auto& entry) {
        if (!entry.first.starts_with(world::kAuthoredMeshPrefix)) return false;
        renderer_.releaseMeshResource(entry.second);
        return true;
    });
    rangeResourcesLoaded_ = playableResourcesLoaded_ = false;
}

bool GameApp::uploadAureliaBatch() {
    // All GLB decoding has completed on the import worker. Submit a bounded
    // batch between loading frames, with the same keys used by --map.
    unsigned remaining = 4;
    for (const auto& [id, mesh] : pendingAurelia_->authoredMeshes.assets) {
        const auto key = world::authoredMeshResourceId(id);
        if (devMeshResources_.contains(key)) continue;
        const auto handle = renderer_.registerSharedStaticMesh(key, mesh);
        if (!handle.isValid()) {
            novacore::core::logWarning("game", "Aurelia mesh registration failed: " + id);
            releaseAurelia();
            menu_.showAureliaLoadError();
            return false;
        }
        devMeshResources_.emplace(key, handle);
        if (--remaining == 0) return false;
    }
    return true;
}

bool GameApp::updatePlayableResourceLoading() {
    const bool loading = menu_.loadingPlayableMap();
    const auto target = loading ? menu_.loadingTarget() : ui::GameScreen::MainMenu;
    const auto* prototype = target == ui::GameScreen::OuterFacility && menu_.prototypePreview()
        ? menu_.prototypePreview()->prototype : nullptr;

    const bool aurelia = target == ui::GameScreen::OuterFacility && menu_.aureliaSelected();
    if (pendingAurelia_ && !aurelia) releaseAurelia();
    const bool sameImport = loading && target == importTarget_ && prototype == importPrototype_ &&
                            aurelia == importingAurelia_;
    if (assetImportThread_.joinable() && importFinished_.load(std::memory_order_acquire)) {
        assetImportThread_.join();
        assetCatalogInitialized_ |= importResult_.catalogReady;
        devAssetSummary_.include(importResult_.summary);
        for (const auto id : importResult_.imported) {
            pendingMeshRegistrations_.push_back(id);
            if (const auto* record = assetCatalog_.find(id)) {
                assetStreamer_.request(record->id, record->priority, 0);
            }
        }
        const auto error = importResult_.error;
        if (sameImport && !error && importResult_.aurelia)
            pendingAurelia_ = std::move(importResult_.aurelia);
        importResult_ = {};
        if (error) {
            if (sameImport && !aurelia) std::rethrow_exception(error);
            if (sameImport) {
                try { std::rethrow_exception(error); }
                catch (const std::exception& e) { novacore::core::logWarning("game", e.what()); }
                releaseAurelia();
                menu_.showAureliaLoadError();
                return false;
            }
            try { std::rethrow_exception(error); }
            catch (const std::exception& e) { novacore::core::logWarning("game", std::string("Cancelled asset import: ") + e.what()); }
        }
    }
    if (assetImportThread_.joinable()) {
        if (!sameImport) assetImportThread_.request_stop();
        return false;
    }
    if (!loading) return true;

    const bool facilityOnly = target == ui::GameScreen::OuterFacility;
    const auto requested = playableAssetIds(facilityOnly);
    // The import worker has joined and this frame only draws the loading UI.
    if (!greyboxWorld_.authored) {
        const bool leavingGallery = rangeResourcesLoaded_ && (prototype || aurelia);
        if (aurelia) physicsProps_.reset();
        const PlayableMeshTransition transition{
            .requested = requested,
            .samePrototype = (aurelia && pendingAurelia_) || (prototype && greyboxWorld_.prototype == prototype),
            .leavingGallery = leavingGallery,
            .refreshPreview = leavingGallery && options_.projectFPSPreview,
        };
        if (const auto retired = transition.retireUnused(devMeshResources_, devAssetBindings_.meshCatalog(), renderer_)) {
            if (transition.refreshPreview) previewResourcesRegistered_ = false;
            rangeResourcesLoaded_ = playableResourcesLoaded_ = false;
            novacore::core::logInfo("game", "Retired map mesh handles: " + std::to_string(retired));
            return false;
        }
    }
    // Keep CPU work from an abandoned map cached, but upload only assets needed
    // by the current destination; unrelated pending meshes stay deferred.
    const auto next = std::ranges::find_if(pendingMeshRegistrations_, [this, &requested](std::string_view id) {
        return needsPlayableMesh(id) && std::ranges::find(requested, id) != requested.end();
    });
    // Returning to a cached scene needs GPU registration, not a second
    // import. Preserve the existing one-registration-per-frame pacing.
    const auto cached = std::ranges::find_if(requested, [this](std::string_view id) {
        return needsPlayableMesh(id) && !devMeshResources_.contains(std::string(id)) &&
               devAssetBindings_.meshCatalog().findByAssetId(id);
    });
    if (next != pendingMeshRegistrations_.end() || cached != requested.end()) {
        const auto id = next != pendingMeshRegistrations_.end() ? *next : *cached;
        registerDevMeshResources(std::span<const std::string_view>{&id, 1}, false);
        if (!devMeshResources_.contains(std::string(id))) {
            throw std::runtime_error("Playable map mesh registration failed: " + std::string(id));
        }
        if (next != pendingMeshRegistrations_.end()) pendingMeshRegistrations_.erase(next);
        return false;
    }
    if (!aurelia && (rangeResourcesLoaded_ || (facilityOnly && playableResourcesLoaded_)) &&
        std::ranges::all_of(requested, [this](auto id) { return devMeshResources_.contains(std::string(id)); })) return true;
    std::vector<std::string_view> missing;
    for (const auto id : requested) {
        if (!devAssetBindings_.meshCatalog().findByAssetId(id)) missing.push_back(id);
    }
    const bool readAurelia = aurelia && !pendingAurelia_;
    if (!assetCatalogInitialized_ || !missing.empty() || readAurelia) {
        importingAurelia_ = aurelia;
        importResult_ = {};
        importFinished_.store(false, std::memory_order_relaxed);
        importTarget_ = target;
        importPrototype_ = prototype;
        const bool needCatalog = !assetCatalogInitialized_;
        assetImportThread_ = std::jthread([this, missing = std::move(missing), needCatalog, readAurelia](std::stop_token stop) {
            ImportResult result;
            try {
                // Only the smoke holds its first worker long enough to prove
                // that loading frames render before CPU work completes.
                while (options_.runDeploymentSmoke &&
                       !deploymentSmokeAllowImport_.load(std::memory_order_acquire) && !stop.stop_requested()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                if (needCatalog && !stop.stop_requested()) {
                    // Full-game catalog and optional Project preview are CPU-only
                    // here; neither the renderer nor the streamer is touched.
                    loadAssetCatalog();
                    result.catalogReady = true;
                }
                if (readAurelia && !stop.stop_requested()) {
                    auto scene = std::make_unique<dev::GreyboxWorld>();
                    if (auto error = world::loadAuthoredWorld(net::kAureliaMatchMapPath, assetCatalog_, *scene))
                        throw std::runtime_error("Aurelia: " + *error);
                    if (scene->id != "aurelia-study" || !scene->authored || scene->authoredMeshes.instances.empty())
                        throw std::runtime_error("Aurelia: invalid playable world");
                    if (!stop.stop_requested()) result.aurelia = std::move(scene);
                }
                for (const auto id : missing) {
                    if (stop.stop_requested()) break;
                    const auto batch = devAssetBindings_.bindAssets(assetCatalog_,
                        std::span<const std::string_view>{&id, 1}, ".", true);
                    if (!batch.ready()) {
                        throw std::runtime_error("Playable map asset import failed: " +
                            (batch.errors.empty() ? std::string(id) : batch.errors.front()));
                    }
                    result.summary.include(batch);
                    result.imported.push_back(id);
                    const auto facility = assets::outerFacilityRenderableAssetIds();
                    if (options_.runDeploymentSmoke && std::ranges::find(facility, id) == facility.end()) {
                        deploymentRangeOnlyImported_.store(true, std::memory_order_release);
                    }
                }
            } catch (...) {
                result.error = std::current_exception();
            }
            importResult_ = std::move(result);
            importFinished_.store(true, std::memory_order_release);
        });
        return false;
    }
    if (!previewResourcesRegistered_) {
        registerDevMeshResources({}, true);
        return false;
    }
    if (aurelia && !uploadAureliaBatch()) return false;
    finishPlayableResources(target);
    novacore::core::logInfo("game", "Map resources ready: " + loadedMapName(facilityOnly, menu_) +
        " total_meshes=" + std::to_string(devAssetSummary_.renderableAssetCount));
    return true;
}

bool GameApp::matchMeshFailed() const {
    const auto failed = [this](std::string_view id) {
        const auto it = devMeshResources_.find(std::string(id));
        return it != devMeshResources_.end() && renderer_.meshUploadFailed(it->second);
    };
    for (const auto& entry : greyboxWorld_.authoredMeshes.assets)
        if (failed(world::authoredMeshResourceId(entry.first))) return true;
    for (const auto id : playableAssetIds(menu_.screen() == ui::GameScreen::OuterFacility))
        if (failed(id == dev::kLocalPlayerBodyAssetId ? dev::kLocalPlayerBodyResourceId : id)) return true;
    if (options_.projectFPSPreview && (failed(dev::kProjectFPSBodyResourceId) || failed(dev::kProjectFPSArmsResourceId) ||
        (options_.projectRifleReady && (failed(dev::kProjectReadyWeaponAssetId) ||
                                       failed(dev::kProjectReadyTriggerResourceId) ||
                                       failed(dev::kProjectReadyMagazineResourceId))))) return true;
    for (unsigned slot = 0; slot < 2 * facilityMatch_->authoritative().rules.teamSize; ++slot)
        if (slot != facilityMatch_->slot() && renderer_.meshUploadFailed(remoteMatchVisuals_[slot].mesh)) return true;
    return false;
}

bool GameApp::needsPlayableMesh(std::string_view id) const {
    // The launcher and the asynchronous menu both import CPU meshes before
    // handshaking. Defer GPU scenery until the server picks a world.
    if (!options_.localMatchPort || facilityMatch_ || privateMap_ || id == dev::kVesperAssetId) return true;
    const auto facility = assets::outerFacilityRenderableAssetIds();
    return net::sharedMatchAsset(id, options_.projectFPSPreview, options_.physicsProps) &&
           std::ranges::find(facility, id) != facility.end();
}

std::vector<std::string_view> GameApp::playableAssetIds(bool facilityOnly) const {
    if (greyboxWorld_.authored || (facilityOnly && menu_.aureliaSelected())) {
        // The document owns its scenery. Keep the selectable first-person
        // loadouts and the player rig, without importing the training range.
        std::vector<std::string_view> result;
        for (const auto id : assets::outerFacilityRenderableAssetIds()) {
            if (net::sharedMatchAsset(id, options_.projectFPSPreview, false)) result.push_back(id);
        }
        if (options_.usesA1FieldKit()) result.push_back(dev::kVesperAssetId);
        return result;
    }
    const std::span<const std::string_view> base = facilityOnly ? assets::outerFacilityRenderableAssetIds()
        : std::span<const std::string_view>{assets::requiredDevSandboxRenderableAssetIds()};
    std::vector<std::string_view> result(base.begin(), base.end());
    if (options_.usesA1FieldKit()) result.push_back(dev::kVesperAssetId);
    if (facilityOnly && menu_.prototypePreview()) {
        const auto& map = *menu_.prototypePreview()->prototype;
        // These maps reuse the active first-person loadout, but contain no
        // training targets, facility scenery or full-body character showcases.
        std::erase_if(result, [this](std::string_view id) {
            if (id == "map_a2_cover_crate_01" || id == "chr_a1_fp_arms_01") return false;
            if (id == dev::kLocalPlayerBodyAssetId) return options_.projectFPSPreview;
            if (id == "wpn_project_rifle_ncar") return activeLoadout_.weaponId != "shotgun_01";
            return !id.starts_with("wpn_");
        });
        if (assetCatalogInitialized_) {
            if (map.slug == "nysa" && assetCatalog_.find(dev::kNysaInterceptorAsset))
                result.push_back(dev::kNysaInterceptorAsset);
            for (const auto id : {map.sky, map.nightSky, map.nightFixtures, map.atmosphere}) {
                if (assetCatalog_.find(id)) result.push_back(id);
            }
        }
        for (const auto& model : menu_.prototypePreview()->models) {
            for (const auto id : {model.nearAsset, model.farAsset}) {
                if (std::ranges::find(result, id) == result.end()) result.push_back(id);
            }
        }
        result.push_back(map.core);
        result.push_back(map.detail);
        if (!menu_.prototypePreview()->propPositions.empty()) {
            result.push_back(map.propNear);
            result.push_back(map.propFar);
        }
    }
    return result;
}

void GameApp::loadPlayableResources(ui::GameScreen screen) {
    const bool facilityOnly = (options_.fullGame || options_.localMatchPort || options_.a1HandlingCheck) &&
        screen == ui::GameScreen::OuterFacility;
    const auto start = std::chrono::steady_clock::now();
    if (!assetCatalogInitialized_) { loadAssetCatalog(); assetCatalogInitialized_ = true; }
    if (!greyboxWorld_.studioObjects.objects.empty() && greyboxWorld_.authoredMeshes.instances.empty()) {
        if (auto error = world::loadStudioMeshInstances(greyboxWorld_.studioObjects, assetCatalog_, greyboxWorld_.authoredMeshes))
            throw std::runtime_error(*error);
    }
    if (!greyboxWorld_.authoredMeshes.assets.empty()) {
        // The CPU adapter imported and validated each distinct mesh once.
        // Register these as static resources, independently of player rigs.
        for (const auto& [id,mesh]:greyboxWorld_.authoredMeshes.assets) {
            const auto key=nemisis::world::authoredMeshResourceId(id);
            if (devMeshResources_.contains(key)) continue;
            const auto handle=renderer_.registerSharedStaticMesh(key,mesh);
            if (!handle.isValid()) throw std::runtime_error("Authored mesh registration failed: "+id);
            devMeshResources_.emplace(key,handle);
        }
    }
    const auto requested = playableAssetIds(facilityOnly);
    if ((rangeResourcesLoaded_ || (facilityOnly && playableResourcesLoaded_)) &&
        std::ranges::all_of(requested, [this](auto id) { return devMeshResources_.contains(std::string(id)); })) return;
    std::vector<std::string_view> missing;
    for (const auto id : requested) {
        if (!devAssetBindings_.meshCatalog().findByAssetId(id)) {
            missing.push_back(id);
            if (options_.fullGame) {
                if (const auto* record = assetCatalog_.find(id)) { assetStreamer_.request(record->id, record->priority, 0); }
            }
        }
    }
    const auto batch = devAssetBindings_.bindAssets(assetCatalog_, missing, ".", true);
    devAssetSummary_.include(batch);
    if ((options_.fullGame || options_.localMatchPort) && !missing.empty() && !batch.ready()) {
        throw std::runtime_error("Playable map asset import failed: " + (batch.errors.empty() ? std::string("incomplete batch") : batch.errors.front()));
    }
    novacore::core::logInfo(
        "game",
        "Dev mesh assets ready: " + std::to_string(devAssetSummary_.renderableAssetCount) + "/" +
            std::to_string(devAssetSummary_.requiredAssetCount) +
            " metadata=" + std::to_string(devAssetSummary_.metadataAssetCount) +
            " imported=" + std::to_string(devAssetSummary_.importedAssetCount) +
            " meshes=" + std::to_string(devAssetSummary_.totalMeshCount) +
            " nodes=" + std::to_string(devAssetSummary_.totalNodeCount) +
            " materials=" + std::to_string(devAssetSummary_.totalMaterialCount) +
            " skinned=" + std::to_string(devAssetSummary_.skinnedAssetCount) +
            " animated=" + std::to_string(devAssetSummary_.animatedAssetCount) +
            " skins=" + std::to_string(devAssetSummary_.totalSkinCount) +
            " clips=" + std::to_string(devAssetSummary_.totalAnimationCount) +
            " primitives=" + std::to_string(devAssetSummary_.totalPrimitiveCount) +
            " vertices=" + std::to_string(devAssetSummary_.totalVertexCount) +
            " indices=" + std::to_string(devAssetSummary_.totalIndexCount));
    for (const auto& error : devAssetSummary_.errors) {
        novacore::core::logWarning("game", "Dev asset binding failed: " + error);
    }
    novacore::core::logInfo("game", "Dev sandbox asset preload requests queued: " + std::to_string(assetStreamer_.pendingCount()));
    // Checked Nysa models already have CPU meshes. Register their GPU
    // resources with this renderer even though they were absent from missing.
    if (matchRequested() || !options_.prototypeLayout.empty()) {
        std::vector<std::string_view> unregistered;
        for (const auto id : requested) {
            if (needsPlayableMesh(id) && !devMeshResources_.contains(std::string(id))) unregistered.push_back(id);
        }
        registerDevMeshResources(unregistered);
        std::erase_if(pendingMeshRegistrations_, [this](std::string_view id) {
            return devMeshResources_.contains(std::string(id));
        });
        for (const auto id : unregistered) {
            if (options_.projectFPSPreview && !options_.fullGame && id == "chr_a1_fp_arms_01") continue;
            if (!devMeshResources_.contains(std::string(id)))
                throw std::runtime_error("Map mesh registration failed: " + std::string(id));
        }
    } else {
        registerDevMeshResources(missing);
    }
    novacore::core::logInfo("game", "Map resources ready: " + (greyboxWorld_.authored?greyboxWorld_.id:loadedMapName(facilityOnly, menu_)) +
        " new_meshes=" + std::to_string(batch.renderableAssetCount) + " total_meshes=" + std::to_string(devAssetSummary_.renderableAssetCount) +
        " load_ms=" + std::to_string(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count()));
    finishPlayableResources(screen);
}

void GameApp::finishPlayableResources(ui::GameScreen screen) {
    const bool facilityOnly = (options_.fullGame || options_.localMatchPort) && screen == ui::GameScreen::OuterFacility;
    if (options_.physicsProps && !physicsProps_ && !(facilityOnly && menu_.aureliaSelected())) {
        physicsProps_ = std::make_unique<dev::DevRangeRigidBodies>();
        const auto* crate = devAssetBindings_.meshCatalog().findByAssetId("map_a2_cover_crate_01");
        const auto handle = devMeshResources_.find("map_a2_cover_crate_01");
        if (!crate || !crate->meshData || handle == devMeshResources_.end()) {
            throw std::runtime_error("Physics fixture requires the registered Dev Range crate asset");
        }
        physicsProps_->setVisual(handle->second, *crate->meshData);
    }
    playableResourcesLoaded_ = true;
    rangeResourcesLoaded_ = !facilityOnly;
}

void GameApp::loadAssetCatalog(bool prepared) {
    const auto result = prepared ? assets::GameAssetCatalogLoadResult{} :
        assetCatalog_.loadFromJson("configs/assets/nemisis_assets.json");
    if (!result.ok()) {
        if (!options_.authoredMap.empty())
            throw std::runtime_error("Authored map catalog load failed: " + result.errors.front());
        for (const auto& error : result.errors) {
            novacore::core::logWarning("game", "Asset catalog load failed: " + error);
        }
        return;
    }

    if (!options_.fullGame && options_.authoredMap.empty()) { assetStreamer_.requestZone(assetCatalog_.devSandboxStreamingZone(), 0); }
    if (options_.projectFPSPreview) {
#if defined(NEMISIS_PROJECT_FPS_PREVIEW)
        const auto manifest = std::filesystem::path("project-fps-candidate") /
            (options_.projectRifleReady ? "ready_assets.json" : "preview_assets.json");
        const auto staged = manifest;
        projectAssetRoot_ = std::filesystem::exists(staged) ? std::filesystem::path(".") :
            std::filesystem::path(NEMISIS_PROJECT_FPS_BUILD_ROOT);
        const auto& previewRoot = projectAssetRoot_;
        const auto mounted = assetCatalog_.mountFromJson(previewRoot / manifest);
        if (!mounted.ok()) { throw std::runtime_error("Project FPS manifest unavailable: " + mounted.errors.front()); }
        const std::array ids{dev::kProjectFPSBodyAssetId, dev::kProjectFPSArmsAssetId};
        const auto bound = devAssetBindings_.bindMissingAssets(assetCatalog_, ids, previewRoot);
        if (!bound.ready()) {
            throw std::runtime_error("Project FPS assets invalid: " + (bound.errors.empty() ? std::string("incomplete binding") : bound.errors.front()));
        }
        if (options_.projectRifleReady) {
            const std::array readyIds{dev::kProjectReadyWeaponAssetId};
            const auto ready = devAssetBindings_.bindMissingAssets(assetCatalog_, readyIds, previewRoot);
            if (!ready.ready()) {
                throw std::runtime_error("Project Ready assets invalid: " +
                    (ready.errors.empty() ? std::string("incomplete binding") : ready.errors.front()));
            }
        }
        const auto* previewBody = devAssetBindings_.meshCatalog().findByAssetId(ids[0]);
        const auto* previewArms = devAssetBindings_.meshCatalog().findByAssetId(ids[1]);
        if (!previewBody || !previewArms || !previewBody->meshData || !previewArms->meshData) {
            throw std::runtime_error("Project FPS preview meshes are incomplete");
        }
        const auto previewVertices = previewBody->meshData->vertexCount() + previewArms->meshData->vertexCount();
        novacore::core::logInfo("game", "Project FPS preview loaded: body=" + std::string(ids[0]) +
            " arms=" + std::string(ids[1]) + " vertices=" + std::to_string(previewVertices) +
            (options_.projectRifleReady ? "; developer Rifle Ready, physical surface frames; visual acceptance pending" :
                "; unarmed locomotion preview; hand constraints disabled"));
#else
        throw std::runtime_error("Project FPS preview capability was not built");
#endif
    }
    novacore::core::logInfo(
        "game",
        "Asset catalog loaded: " + std::to_string(assetCatalog_.assetCount()) + " assets");
}

void GameApp::applyConfig(std::string_view name) {
    if (name == "input") {
        const auto* document = configRegistry_.find("input");
        if (document != nullptr) {
            settings_ = settings::gameSettingsFromConfig(*document, settings_);
        }
        return;
    }

    if (name == "movement") {
        const auto* document = configRegistry_.find("movement");
        if (document != nullptr) {
            movement_.setTuning(movement::movementTuningFromConfig(*document, movement_.tuning()));
        }
        return;
    }

    if (name == "render") {
        const auto* document = configRegistry_.find("render");
        if (document != nullptr) {
            renderTuning_ = render::devRenderTuningFromConfig(*document, renderTuning_);
        }
        return;
    }

    if (name == "weapons") {
        const auto* document = configRegistry_.find("weapons");
        if (document != nullptr && !weapons_.loadFromConfig(*document)) {
            weapons_.registerPrototypeLoadout();
        }
        if (!localPlayerEntity_.isNull() && world_.isAlive(localPlayerEntity_)) {
            auto* weaponState = world_.getComponent<weapons::WeaponRuntimeState>(localPlayerEntity_);
            if (weaponState != nullptr) {
                rebuildActiveAttachmentSummary();
                ensureActiveWeapon(*weaponState, activeAttachmentBuild_.effectiveWeapon);
            }
        }
    }
}

void GameApp::applyLoadedConfigs() {
    applyConfig("input");
    applyConfig("movement");
    applyConfig("render");
    applyConfig("weapons");
}

void GameApp::loadUserSettings() {
    settings::UserSettingsSnapshot fallback{};
    fallback.settings = settings_;
    fallback.loadout = activeLoadout_;

    const auto result = settings::loadUserSettingsSnapshot(userSettingsPath_, fallback, attachmentRegistry_);
    if (!result.ok()) {
        for (const auto& error : result.errors) {
            novacore::core::logWarning("game", error);
        }
        lastPersistedUserSettings_ = std::move(fallback);
        return;
    }

    if (result.loaded) {
        settings_ = result.snapshot.settings;
        activeLoadout_ = result.snapshot.loadout;
        novacore::core::logInfo("game", "User settings loaded: " + userSettingsPath_.string());
    }
    lastPersistedUserSettings_ = {settings_, activeLoadout_};
}

void GameApp::persistUserSettingsIfChanged() {
    // Match and map previews can equip a temporary kit. Never save it over the lobby selection.
    if (options_.runInteractionProbe || options_.qualityPreview || options_.matchVideo ||
        options_.profileMatch || options_.matchCombatCheck) return;
    const bool transientKit = greyboxWorld_.authored || matchRequested() ||
        (options_.projectFPSPreview && !options_.fullGame);
    if (transientKit && !menu_.trainingPaused()) return;
    const auto& savedKit = transientKit ? lastPersistedUserSettings_.loadout : activeLoadout_;
    if (lastPersistedUserSettings_.settings == settings_ && lastPersistedUserSettings_.loadout == savedKit) return;
    settings::UserSettingsSnapshot snapshot{settings_, savedKit};
    const auto result = settings::saveUserSettingsSnapshot(userSettingsPath_, snapshot);
    if (!result.ok()) {
        for (const auto& error : result.errors) {
            novacore::core::logWarning("game", error);
        }
        return;
    }

    lastPersistedUserSettings_ = std::move(snapshot);
    if (result.saved) {
        novacore::core::logInfo("game", "User settings saved: " + userSettingsPath_.string());
    }
}

void GameApp::rebuildActiveAttachmentSummary() {
    if (activeLoadout_.weaponId.empty() || weapons_.findWeapon(activeLoadout_.weaponId) == nullptr) {
        activeLoadout_.weaponId = std::string(kDefaultWeaponId);
    }

    const auto* baseWeapon = weapons_.findWeapon(activeLoadout_.weaponId);
    if (baseWeapon == nullptr) {
        baseWeapon = weapons_.findWeapon(kDefaultWeaponId);
    }
    if (baseWeapon == nullptr) {
        activeAttachmentBuild_ = {};
        return;
    }

    activeLoadout_.weaponId = baseWeapon->id;
    activeAttachmentBuild_ = weapons::buildWeaponWithAttachments(*baseWeapon, activeLoadout_, attachmentRegistry_);
    if (options_.usesA1FieldKit() && baseWeapon->id == kDefaultWeaponId) {
        activeAttachmentBuild_.effectiveWeapon.displayName = "Vesper";
    }
}

void GameApp::syncRuntimeLoadout() {
    if (facilityMatch_) return;
    rebuildActiveAttachmentSummary();

    if (localPlayerEntity_.isNull() || !world_.isAlive(localPlayerEntity_)) {
        return;
    }

    if (auto* loadout = world_.getComponent<player::PlayerLoadoutComponent>(localPlayerEntity_);
        loadout != nullptr) {
        loadout->activeWeaponId = activeLoadout_.weaponId;
    }

    if (auto* weaponState = world_.getComponent<weapons::WeaponRuntimeState>(localPlayerEntity_);
        weaponState != nullptr && !activeAttachmentBuild_.effectiveWeapon.id.empty()) {
        ensureActiveWeapon(*weaponState, activeAttachmentBuild_.effectiveWeapon);
    }
}

void GameApp::processGameplayWeaponInteractions(const player::PlayerInputCommand& command) {
    // This explicit preview focuses on the selected character with the M4.
    if (options_.projectFPSPreview && !options_.fullGame) { return; }
    std::string_view requestedWeaponId;
    std::string_view requestedLabel;

    if (command.switchWeaponPrimaryPressed) {
        requestedWeaponId = "ar_01";
        requestedLabel = "MODULAR RIFLE";
    } else if (command.switchWeaponSmgPressed) {
        requestedWeaponId = "smg_01";
        requestedLabel = "FR-17 SMG";
    } else if (command.switchWeaponSidearmPressed) {
        requestedWeaponId = "sidearm_01";
        requestedLabel = "COMPACT SIDEARM";
    } else if (command.pickupWeaponPressed) {
        if (greyboxWorld_.authored) return;
        novacore::math::Vec3 playerPosition = greyboxWorld_.playerSpawn;
        if (const auto* movementState = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
            movementState != nullptr) {
            playerPosition = movementState->position;
        }

        if (menu_.screen() != ui::GameScreen::DevRange) { return; }
        if (const auto* pickup = nearestWeaponPickup(playerPosition); pickup != nullptr) {
            requestedWeaponId = pickup->weaponId;
            requestedLabel = pickup->label;
        } else {
            devRangeSession_.eventText = "NO WEAPON IN REACH";
            devRangeSession_.eventTextSeconds = devRangeTuning_.eventTextSeconds;
            return;
        }
    }

    if (requestedWeaponId.empty()) {
        return;
    }

    const auto* definition = weapons_.findWeapon(requestedWeaponId);
    if (definition == nullptr) {
        devRangeSession_.eventText = "WEAPON DATA MISSING";
        devRangeSession_.eventTextSeconds = devRangeTuning_.eventTextSeconds;
        return;
    }

    activeLoadout_.weaponId = std::string(requestedWeaponId);
    syncRuntimeLoadout();
    const auto displayName = requestedLabel.empty()
        ? std::string_view(definition->displayName)
        : requestedLabel;
    devRangeSession_.eventText = "EQUIPPED " + std::string(displayName);
    devRangeSession_.eventTextSeconds = devRangeTuning_.eventTextSeconds;
}

void GameApp::ensureActiveWeapon(
    weapons::WeaponRuntimeState& weaponState,
    const weapons::WeaponDefinition& effectiveWeapon) {
    if (auto* loadout = world_.getComponent<player::PlayerLoadoutComponent>(localPlayerEntity_)) {
        weapons::equipWeapon(weaponState, loadout->holsteredWeapons, effectiveWeapon);
    }
}

void GameApp::ensureLocalPlayer() {
    if (!localPlayerEntity_.isNull() && world_.isAlive(localPlayerEntity_)) {
        return;
    }

    player::LocalPlayerSpawnDesc spawnDesc{};
    spawnDesc.activeWeaponId = activeLoadout_.weaponId.empty()
        ? std::string(kDefaultWeaponId)
        : activeLoadout_.weaponId;
    spawnDesc.position = greyboxWorld_.playerSpawn;
    rebuildActiveAttachmentSummary();
    localPlayerEntity_ = world_.reference(
        player::spawnLocalPlayer(world_, spawnDesc, &activeAttachmentBuild_.effectiveWeapon));
    localCommandQueue_.clear();
    predictionHistory_.clear();
    localSnapshotInterpolator_.clear();
    pendingAuthoritativeSnapshot_.reset();
    pendingAnimationSeconds_ = 0.0F;
    player::resetCharacterAnimation(characterAnimation_);
    latestCharacterAnimationFrame_ = {};
    firstPersonPresentation_.reset();
    firstPersonShotFeedback_.reset();
    hasCharacterAnimationFrame_ = false;
    player::resetCameraRig(cameraRig_);
    cameraTravel_ = {};
    gameplayInputBuffer_.clear();
    novacore::core::logInfo("game", "Local player entity spawned");
}

void GameApp::syncMatchMap(net::MatchMap map) {
    const auto* world = facilityMatch_ ? facilityMatch_->negotiatedWorld() : nullptr;
    if (!world) return;
    const auto screen = map == net::MatchMap::DevRange ? ui::GameScreen::DevRange : ui::GameScreen::OuterFacility;
    if (menu_.screen() == screen && displayedMatchWorld_ == world) {
        if (matchDeployment_.selectRoster(facilityMatch_->slot(), 2 * facilityMatch_->authoritative().rules.teamSize))
            lobbyMapConfirmed_ = false;
        return;
    }
    menu_.setMatchWorld(*world);
    if (screen == ui::GameScreen::OuterFacility) menu_.showOuterFacility();
    else menu_.showDevRange();
    enterPlayableMap(world);
    displayedMatchWorld_ = world;
    // Let a local launcher start the second client once this seat is assigned.
    // World and roster readiness are still negotiated by the normal handshake.
    if (map == net::MatchMap::Aurelia && options_.localMatchPort && !options_.profileMatch)
        std::cout << "MATCH_SLOT " << facilityMatch_->slot() << std::endl;
    lobbyMapConfirmed_ = false;
    matchDeployment_ = {};
    (void)matchDeployment_.selectRoster(facilityMatch_->slot(), 2 * facilityMatch_->authoritative().rules.teamSize);
}

void GameApp::enterPlayableMap(const dev::GreyboxWorld* matchWorld) {
    preparedWorld_ = {};
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
    grassMotion_.reset();
#endif
#if defined(NOVACORE_RENDER_HAS_ADAPTIVE_HDR)
    worldHdr_.reset(); // Also cover a direct reload of the same map.
#endif
    if (pendingAurelia_ && !matchWorld && menu_.screen() == ui::GameScreen::OuterFacility && menu_.aureliaSelected()) {
        greyboxWorld_ = std::move(*pendingAurelia_);
        pendingAurelia_.reset();
        novacore::core::logInfo("game", "Aurelia deployment: spawn=" + greyboxWorld_.playerSpawnId +
            " authored_meshes=" + std::to_string(greyboxWorld_.authoredMeshes.instances.size()));
    } else if (matchWorld || !greyboxWorld_.authored) {
        greyboxWorld_ = matchWorld ? *matchWorld : (menu_.screen() == ui::GameScreen::OuterFacility
            ? (menu_.prototypePreview() ? *menu_.prototypePreview() : dev::createOuterFacilityWorld()) : dev::createDevRangeGreyboxWorld());
        greyboxWorld_.night = options_.prototypeNight;
    }
    loadPlayableResources(menu_.screen());
    if (!physicsProps_) { staticCollision_ = dev::buildGreyboxPhysicsWorld(greyboxWorld_); }
    dev::resetDevRangeSession(devRangeSession_);
    devSandbox_ = {};
    resetDevRangeState();
    novacore::core::logInfo("game", "Entered playable map: " + greyboxWorld_.id);
}

void GameApp::resetDevRangeState() {
    audio_.resetEvents();
    if (physicsProps_) { physicsProps_->reset(greyboxWorld_); }
    ensureLocalPlayer();
    rebuildActiveAttachmentSummary();
    dev::recordRangeReset(devRangeSession_, devRangeTuning_);
    if (greyboxWorld_.authored || greyboxWorld_.prototype) {
        targetRange_ = {{}, 0, false};
    } else if (menu_.screen() == ui::GameScreen::OuterFacility) {
        targetRange_ = dev::makeOuterFacilityTargets();
    } else {
        dev::configureDevTargetRangeForDrillVariant(targetRange_, devRangeSession_.drill.variant);
    }

    const auto spawnPosition = devRangeSession_.drill.variant == dev::DevRangeDrillVariant::MovementLab
        ? dev::kDevRangeCourseStart : greyboxWorld_.playerSpawn;
    if (auto* movementState = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
        movementState != nullptr) {
        *movementState = {};
        movementState->position = spawnPosition;
    }
    if (auto* transform = world_.getComponent<novacore::ecs::TransformComponent>(localPlayerEntity_);
        transform != nullptr) {
        transform->position = spawnPosition;
    }
    if (auto* cameraTransform = world_.getComponent<novacore::ecs::TransformComponent>(cameraEntity_);
        cameraTransform != nullptr) {
        cameraTransform->position = spawnPosition + novacore::math::Vec3{0.0F, 1.65F, 0.0F};
    }
    if (auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_);
        view != nullptr) {
        *view = {};
        setInsertionView(*view, greyboxWorld_, options_.projectFPSLookDown);
    }
    if (auto* health = world_.getComponent<player::PlayerHealthComponent>(localPlayerEntity_);
        health != nullptr) {
        player::resetHealth(*health);
    }
    if (auto* weapon = world_.getComponent<weapons::WeaponRuntimeState>(localPlayerEntity_);
        weapon != nullptr) {
        if (auto* loadout = world_.getComponent<player::PlayerLoadoutComponent>(localPlayerEntity_)) {
            loadout->holsteredWeapons.clear();
        }
        *weapon = {};
        ensureActiveWeapon(*weapon, activeAttachmentBuild_.effectiveWeapon);
    }

    localCommandQueue_.clear();
    predictionHistory_.clear();
    localSnapshotInterpolator_.clear();
    pendingAuthoritativeSnapshot_.reset();
    pendingAnimationSeconds_ = 0.0F;
    player::resetCharacterAnimation(characterAnimation_);
    latestCharacterAnimationFrame_ = {};
    firstPersonPresentation_.reset();
    firstPersonShotFeedback_.reset();
    hasCharacterAnimationFrame_ = false;
    player::resetCameraRig(cameraRig_);
    cameraTravel_ = {};
    gameplayInputBuffer_.clear();
}

void GameApp::tickRangeSession(float fixedDeltaSeconds) {
    if (!greyboxWorld_.authored && menu_.screen() == ui::GameScreen::DevRange) {
        dev::tickDevRangeDrill(devRangeSession_, fixedDeltaSeconds, devRangeTuning_);
    }
    dev::tickSessionFeedback(devRangeSession_, fixedDeltaSeconds);
}

void GameApp::advanceMenuFlowSmoke(const novacore::core::FrameContext& context) {
    if (!options_.runMenuFlowSmoke) {
        return;
    }

    const auto frame = context.frameIndex;
    std::size_t stage = 0;
    if (frame < 4U) {
        stage = 0;
    } else if (frame < 8U) {
        stage = 1;
    } else if (frame < 12U) {
        stage = 2;
    } else if (frame < 16U) {
        stage = 3;
    } else if (frame < 20U) {
        stage = 4;
    } else if (frame < 28U) {
        stage = 5;
    } else if (frame < 32U) {
        stage = 6;
    } else if (frame < 36U) {
        stage = 7;
    } else if (frame < 40U) {
        stage = 8;
    } else if (frame < 44U) {
        stage = 9;
    } else if (frame < 49U) {
        stage = 10;
    } else if (frame < 54U) {
        stage = 12;
    } else {
        stage = 11;
    }

    if (stage == menuFlowSmokeStage_) {
        return;
    }
    menuFlowSmokeStage_ = stage;

    std::string_view label = "unknown";
    switch (stage) {
    case 0:
        menu_.showMainMenu(ui::MenuTab::Play);
        label = "main_menu/play";
        break;
    case 1:
        menu_.showMainMenu(ui::MenuTab::Loadout);
        label = "main_menu/loadout";
        break;
    case 2:
        menu_.showMainMenu(ui::MenuTab::Settings);
        label = "main_menu/settings";
        break;
    case 3:
        menu_.showMainMenu(ui::MenuTab::Account);
        label = "main_menu/account";
        break;
    case 4:
        menu_.showLoadingScreen(ui::GameScreen::OuterFacility, 0.58F);
        label = "loading/outer_facility";
        break;
    case 5:
        menu_.showOuterFacility();
        label = "outer_facility";
        break;
    case 6:
        menu_.showLoadingScreen(ui::GameScreen::TeamDeathmatch, 0.64F);
        label = "loading/team_deathmatch";
        break;
    case 7:
        menu_.showTeamDeathmatch();
        label = "team_deathmatch";
        break;
    case 8:
        menu_.showLoadingScreen(ui::GameScreen::Control, 0.70F);
        label = "loading/control";
        break;
    case 9:
        menu_.showControl();
        label = "control";
        break;
    case 10:
        menu_.showDevRange();
        label = "dev_range";
        break;
    case 11:
        menu_.showMainMenu();
        label = "main_menu/return";
        break;
    case 12:
        menu_.showMainMenu(ui::MenuTab::Gamemodes);
        menu_.refreshLocalServers();
        label = "main_menu/local_servers";
        break;
    default:
        break;
    }

    novacore::core::logInfo("game", "Menu flow smoke stage: " + std::string(label));
}

void GameApp::syncRelativeMouseMode() {
    const bool wantsRelativeMouse = menu_.gameplayActive() && !devConsole_.isOpen() &&
        !window_.isHeadless() && options_.facilityProfileTicks == 0;
    if (relativeMouseDesired_ == wantsRelativeMouse) {
        return;
    }

    relativeMouseDesired_ = wantsRelativeMouse;
    if (!window_.setRelativeMouseMode(wantsRelativeMouse) && wantsRelativeMouse) {
        novacore::core::logWarning("game", "Relative mouse mode requested but unavailable on this platform backend");
    }
}

void GameApp::registerDevMeshResources(std::span<const std::string_view> assetIds, bool includePreview) {
    std::size_t missing = 0;
    std::size_t rejected = 0;
    for (const auto assetId : assetIds) {
        if (options_.projectFPSPreview && !options_.fullGame && assetId == "chr_a1_fp_arms_01") { continue; }
        const auto imported = devAssetBindings_.meshCatalog().sharedMeshData(assetId);
        if (!imported) {
            ++missing;
            novacore::core::logWarning("game", "Dev mesh resource missing CPU mesh data: " + std::string(assetId));
            continue;
        }

        const novacore::assets::GltfMeshData* dynamicMesh = nullptr;
        player::PlayerSkeletalAnimator* animator = nullptr;
        const bool localPlayerBody = assetId == dev::kLocalPlayerBodyAssetId;
        if (localPlayerBody) {
            const auto sharedHandle = renderer_.registerSharedStaticMesh(std::string(assetId), imported);
            if (sharedHandle.isValid()) {
                devMeshResources_[std::string(assetId)] = sharedHandle;
            } else {
                ++rejected;
                novacore::core::logWarning("game", "Dev mesh resource registration failed: " + std::string(assetId));
            }
            // The Project camera uses its cooked body subset for every frame.
            // The full character is still drawn as a static range asset.
            if (options_.projectFPSPreview) { continue; }
            animator = &skeletalBodyAnimator_;
        } else if (assetId == "chr_a1_fp_arms_01") {
            animator = options_.projectFPSPreview ? &alternateArmsAnimator_ : &skeletalArmsAnimator_;
        }
        if (animator != nullptr && animator->initialize(*imported)) {
            dynamicMesh = animator->skinnedMesh();
            const auto& animationStats = animator->stats();
            novacore::core::logInfo(
                "game",
                "Skeletal asset ready: id=" + std::string(assetId) +
                    " joints=" +
                    std::to_string(animationStats.jointCount) +
                    " sockets=" + std::to_string(animationStats.socketCount) +
                    " clips=" + std::to_string(animationStats.clipCount) +
                    " vertices=" + std::to_string(animationStats.skinnedVertexCount) +
                    " clip=" + animationStats.currentClip);
        } else if (animator != nullptr) {
            for (const auto& error : animator->errors()) {
                novacore::core::logWarning(
                    "game",
                    "Skeletal asset " + std::string(assetId) + ": " + error);
            }
            if (localPlayerBody) {
                // The chosen character is explicit: don't silently substitute
                // a different player or display an unanimated bind pose.
                continue;
            }
        }

        const auto resourceId = localPlayerBody ? dev::kLocalPlayerBodyResourceId : assetId;
        const auto handle = dynamicMesh
            ? renderer_.registerMeshResource(std::string(resourceId), *dynamicMesh, novacore::render::MeshResourceUsage::DynamicVertices)
            : renderer_.registerSharedStaticMesh(std::string(resourceId), imported);
        if (!handle.isValid()) {
            ++rejected;
            novacore::core::logWarning("game", "Dev mesh resource registration failed: " + std::string(assetId));
            continue;
        }
        devMeshResources_[std::string(resourceId)] = handle;
        if (assetId == dev::kVesperAssetId &&
            std::ranges::find(imported->nodes, "VesperCell", &novacore::assets::GltfNodeData::name) != imported->nodes.end()) {
            auto parts = dev::splitEquipmentAttachment(*imported, "VesperCell");
            if (!parts) { throw std::runtime_error("VesperCell is not a separate baked rigid primitive"); }
            const auto receiver = renderer_.registerSharedStaticMesh(std::string(dev::kVesperReceiverResourceId),
                std::make_shared<const novacore::assets::GltfMeshData>(std::move(parts->receiver)));
            const auto cell = renderer_.registerSharedStaticMesh(std::string(dev::kVesperCellResourceId),
                std::make_shared<const novacore::assets::GltfMeshData>(std::move(parts->attachment)));
            if (!receiver.isValid() || !cell.isValid()) {
                if (receiver.isValid()) { renderer_.releaseMeshResource(receiver); }
                if (cell.isValid()) { renderer_.releaseMeshResource(cell); }
                throw std::runtime_error("Vesper first-person mesh registration failed");
            }
            devMeshResources_[std::string(dev::kVesperReceiverResourceId)] = receiver;
            devMeshResources_[std::string(dev::kVesperCellResourceId)] = cell;
        }
    }

    if (includePreview && options_.projectFPSPreview && !previewResourcesRegistered_) {
        const auto* arms = devAssetBindings_.meshCatalog().findByAssetId(dev::kProjectFPSArmsAssetId);
        const auto* body = devAssetBindings_.meshCatalog().findByAssetId(dev::kProjectFPSBodyAssetId);
        if (!arms || !body || !arms->meshData || !body->meshData ||
            !skeletalArmsAnimator_.initialize(*arms->meshData, &*body->meshData)) {
            throw std::runtime_error("Project FPS subsets cannot share one logical pose");
        }
        struct Subset { std::string_view resource; player::PlayerMeshPart part; };
        for (const auto& subset : {Subset{dev::kProjectFPSBodyResourceId, player::PlayerMeshPart::Companion},
                                   Subset{dev::kProjectFPSArmsResourceId, player::PlayerMeshPart::Primary}}) {
            const auto handle = renderer_.registerMeshResource(std::string(subset.resource), skeletalArmsAnimator_.bindMesh(subset.part),
                novacore::render::MeshResourceUsage::DynamicVertices);
            if (!handle.isValid() || !submitActorMesh(skeletalArmsAnimator_, subset.part, handle, true)) {
                throw std::runtime_error("Project FPS dynamic resource rejected: " + std::string(subset.resource));
            }
            devMeshResources_[std::string(subset.resource)] = handle;
        }
        if (options_.projectRifleReady) {
            const auto weapon = devAssetBindings_.meshCatalog().sharedMeshData(dev::kProjectReadyWeaponAssetId);
            if (!weapon) { throw std::runtime_error("Project Ready weapon missing"); }
            auto geometry = dev::splitEquipmentAttachment(*weapon, "Magazine");
            if (!geometry) { throw std::runtime_error("Project Ready weapon has no independent baked Magazine node"); }
            auto firing = dev::splitEquipmentAttachment(geometry->receiver, "Trigger");
            if (!firing) { throw std::runtime_error("Project Ready weapon has no independent baked Trigger node"); }
            const auto trigger = renderer_.registerSharedStaticMesh(std::string(dev::kProjectReadyTriggerResourceId),
                std::make_shared<const novacore::assets::GltfMeshData>(std::move(firing->attachment)));
            const auto receiver = renderer_.registerSharedStaticMesh(std::string(dev::kProjectReadyWeaponAssetId),
                std::make_shared<const novacore::assets::GltfMeshData>(std::move(firing->receiver)));
            const auto magazine = renderer_.registerSharedStaticMesh(std::string(dev::kProjectReadyMagazineResourceId),
                std::make_shared<const novacore::assets::GltfMeshData>(std::move(geometry->attachment)));
            if (!receiver.isValid() || !magazine.isValid() || !trigger.isValid()) {
                throw std::runtime_error("Project Ready weapon resource rejected");
            }
            devMeshResources_[std::string(dev::kProjectReadyWeaponAssetId)] = receiver;
            devMeshResources_[std::string(dev::kProjectReadyMagazineResourceId)] = magazine;
            devMeshResources_[std::string(dev::kProjectReadyTriggerResourceId)] = trigger;
        }
    }

    if (includePreview) { previewResourcesRegistered_ = true; }
    const auto stats = renderer_.meshResourceStats();
    novacore::core::logInfo(
        "game",
        "Renderer dev mesh resources registered: " + std::to_string(devMeshResources_.size()) +
            " required_assets=" + std::to_string(assets::requiredDevSandboxRenderableAssetIds().size()) +
            " cpu_registered=" + std::to_string(stats.registeredResources) +
            " dynamic=" + std::to_string(stats.dynamicVertexResources) +
            " primitives=" + std::to_string(stats.totalPrimitives) +
            " vertices=" + std::to_string(stats.totalVertices) +
            " indices=" + std::to_string(stats.totalIndices) +
            " shared_cpu_geometry_bytes=" + std::to_string(stats.sharedStaticGeometryBytes) +
            " missing=" + std::to_string(missing) +
            " rejected=" + std::to_string(rejected));
}

void GameApp::releaseDevMeshResources() {
    for (const auto& [_, handle] : devMeshResources_) {
        renderer_.releaseMeshResource(handle);
    }
    preparedWorld_ = {};
#if defined(NOVACORE_RENDER_HAS_GRASS_MOTION)
    grassMotion_.reset();
#endif
    devMeshResources_.clear();
}

dev::DevRangePlayerRenderState GameApp::currentPlayerRenderState() const {
    dev::DevRangePlayerRenderState state{};
    float stanceEyeCeiling = std::numeric_limits<float>::infinity();
    state.position = greyboxWorld_.playerSpawn;
    if (const auto* movementState = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
        movementState != nullptr) {
        state.position = movementState->position;
        // The motor can shrink the capsule on the first slide tick.
        // Follow the animated eye into a slide only where a standing capsule fits.
        const bool enteringSlide = movementState->mode == movement::MovementMode::Sliding &&
            latestCharacterAnimationFrame_.slideAlpha < 1.0F && usesProjectRig();
        if ((movementState->crouched || movementState->mode == movement::MovementMode::Sliding) &&
            !(enteringSlide && dev::canStandFromCrouch(
                physicsProps_ ? physicsProps_->collisionWorld() : staticCollision_,
                state.position, movementState->crouchFraction))) {
            stanceEyeCeiling = player::gameplayEyePosition(
                state.position, movementState->mode, movementState->crouchFraction).y;
        }
        state.movementTech = movementState->tech;
        state.movementMode = movementState->mode;
        if (movementState->mantleTimeRemaining > 0.0F || movementState->mantleProgressSeconds > 0.0F) {
            const float duration = std::max(0.001F, movement_.tuning().mantleDurationSeconds);
            state.mantleProgress01 = std::clamp(movementState->mantleProgressSeconds / duration, 0.0F, 1.0F);
        }
        state.wallRunTimeRemaining = movementState->wallRunTimeRemaining;
        state.hasWallRunContact = movementState->hasWallRunContact;
        state.hasMovementState = true;
    } else if (const auto* transform = world_.getComponent<novacore::ecs::TransformComponent>(localPlayerEntity_);
        transform != nullptr) {
        state.position = transform->position;
    }

    if (const auto* playerView = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_);
        playerView != nullptr) {
        state.view = *playerView;
    }

    if (cameraRig_.initialized) {
        state.cameraPosition = cameraRig_.position;
        state.cameraView = cameraRig_.view;
        state.headBobOffset = cameraRig_.headBobOffset;
        state.weaponSwayOffset = cameraRig_.weaponSwayOffset;
        state.cameraRollDegrees = cameraRig_.rollDegrees;
        state.verticalFovDegrees = cameraRig_.verticalFovDegrees;
        state.speed01 = cameraRig_.speed01;
        state.adsAlpha = cameraRig_.adsAlpha;
        state.hasCameraRig = true;
    }
    if (usesProjectRig() && !state.hasCameraRig) {
        state.hasCameraRig = true;
        state.cameraPosition = state.position + novacore::math::Vec3{0.0F, 1.65F, 0.0F};
        state.cameraView = state.view;
    }

    state.activeWeaponId = activeAttachmentBuild_.effectiveWeapon.id;
    state.activeWeaponClass = activeAttachmentBuild_.effectiveWeapon.weaponClass;
    state.effectiveMagazineSize = activeAttachmentBuild_.effectiveMagazineSize;
    if (facilityMatch_) {
        state.activeWeaponId = presentedWeaponId();
        const bool sidearm = state.activeWeaponId == "sidearm_01";
        state.activeWeaponClass = sidearm ? weapons::WeaponClass::Sidearm : weapons::WeaponClass::AssaultRifle;
        state.effectiveMagazineSize = sidearm ? 15 : 30;
    }
    if (hasCharacterAnimationFrame_) {
        state.animation = latestCharacterAnimationFrame_;
        state.hasAnimationFrame = true;
    }
    if (usesProjectRig()) {
        novacore::animation::Mat4 eye;
        if (skeletalArmsAnimator_.socketTransform("socket_fps_eye", eye)) {
            const auto bodyWorld = player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(state));
            state.cameraPosition = novacore::animation::transformPoint(bodyWorld, novacore::animation::matrixTranslation(eye));
            // Keep the head-excluded body and hands with the eye in low passages.
            state.projectStanceOffsetY = std::min(0.0F, stanceEyeCeiling - state.cameraPosition.y);
            state.cameraPosition.y += state.projectStanceOffsetY;
            // Keep the eye on its animated socket with only the inertial
            // residual. The skeletal gait already supplies the stride.
            state.cameraPosition.y += cameraRig_.airEyeOffset - cameraRig_.landingEyeOffset;
        } else if (hasCharacterAnimationFrame_) {
            throw std::runtime_error("Project FPS animated eye attachment is unavailable");
        }
        if (usesProjectRifleReady()) {
            novacore::animation::Mat4 mount;
            if (!skeletalArmsAnimator_.socketTransform("socket_rifle_ready", mount)) {
                throw std::runtime_error("Sampled Project Rifle Ready chest mount is unavailable");
            }
            state.rifleReadyMount = mount;
            state.rifleIdleCarryWeight = skeletalArmsAnimator_.rifleIdleCarryWeight();
        }
    }
    if (const auto* weapon = world_.getComponent<weapons::WeaponRuntimeState>(localPlayerEntity_);
        weapon != nullptr) {
        state.weapon = *weapon;
        if (!state.hasCameraRig) {
            state.adsAlpha = weapon->adsAlpha;
        }
    }

    // A smoothed view or an authored eye socket must remain inside a low passage.
    state.cameraPosition.y = std::min(state.cameraPosition.y, stanceEyeCeiling);
    if (facilityMatch_) state.predictedShot = predictedMatchShot_;
    else state.shotFeedback = firstPersonShotFeedback_;

    return state;
}

} // namespace nemisis::game
