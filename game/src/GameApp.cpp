#include "nemisis/GameApp.hpp"
#include "nemisis/dev/OuterFacility.hpp"
#include "nemisis/world/AuthoredWorld.hpp"

#include "nemisis/dev/DebugTarget.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/input/InputBindings.hpp"
#include "nemisis/player/PlayerComponents.hpp"
#include "nemisis/player/PlayerHealth.hpp"
#include "nemisis/player/PlayerSpawn.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/weapons/WeaponSimulation.hpp"
#include "nemisis/weapons/WeaponShot.hpp"

#include "novacore/core/Log.hpp"
#include "novacore/ecs/Components.hpp"
#include "novacore/math/Types.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <iostream>
#include <string>
#include <string_view>
#include <stdexcept>

namespace nemisis::game {

namespace {

constexpr std::string_view kDefaultWeaponId = "ar_01";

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

[[nodiscard]] bool canReceiveGroundCollision(movement::MovementMode mode) {
    return mode == movement::MovementMode::Airborne ||
        mode == movement::MovementMode::Dashing ||
        mode == movement::MovementMode::WallRunning ||
        mode == movement::MovementMode::Mantling;
}

[[nodiscard]] bool shouldDisableGroundSnapForJumpArc(
    const movement::PlayerMovementState& state,
    const player::PlayerInputCommand& command) {
    return state.velocity.y > 0.05F ||
        command.jumpPressed ||
        command.doubleJumpPressed ||
        state.mode == movement::MovementMode::WallRunning;
}

[[nodiscard]] bool acceptsStableGroundContact(
    const movement::PlayerMovementState& state,
    const player::PlayerInputCommand& command,
    const dev::GreyboxCollisionResult& collision) {
    if (!collision.grounded) {
        return false;
    }
    if (state.mode == movement::MovementMode::Mantling) {
        return false;
    }
    if (state.mode == movement::MovementMode::WallRunning) {
        return false;
    }
    if ((command.jumpPressed || command.doubleJumpPressed) && state.velocity.y > -0.25F) {
        return false;
    }
    return state.velocity.y <= 0.08F;
}

[[nodiscard]] ui::MenuPointerState buildMenuPointerState(
    const novacore::platform::Window& window,
    const novacore::platform::InputActionMap& actions) {
    ui::MenuPointerState pointer{};
    const auto& snapshot = window.inputSnapshot();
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
    : options_(options), menu_(!options.fullGame) {}

GameApp::~GameApp() {
    stopAssetImport();
}

void GameApp::stopAssetImport() {
    if (assetImportThread_.joinable()) {
        assetImportThread_.request_stop();
        assetImportThread_.join();
    }
}

void GameApp::onStartup() {
    actions_ = input::createDefaultActionMap();
    attachmentRegistry_.registerPrototypeAttachments();
    activeLoadout_ = weapons::defaultPrototypeLoadout(std::string(kDefaultWeaponId));
    if (!options_.authoredMap.empty()) {
        const auto catalog = assetCatalog_.loadFromJson("configs/assets/nemisis_assets.json");
        if (!catalog.ok()) throw std::runtime_error("Authored map catalog load failed: " + catalog.errors.front());
        assetCatalogInitialized_ = true;
        if (auto error = nemisis::world::loadAuthoredWorld(options_.authoredMap, assetCatalog_, greyboxWorld_))
            throw std::runtime_error("Authored map: " + *error);
        targetRange_ = {};
        menu_.showDevRange();
        novacore::core::logInfo("game", "Authored world loaded: " + greyboxWorld_.id +
            " spawn=" + greyboxWorld_.playerSpawnId + " boxes=" + std::to_string(greyboxWorld_.primitives.size()));
    } else if (options_.runDeploymentSmoke) {
        menu_.showLoadingScreen(ui::GameScreen::DevRange);
    } else if (options_.startInFacility) {
        menu_.showOuterFacility();
        greyboxWorld_ = dev::createOuterFacilityWorld();
        targetRange_ = dev::makeOuterFacilityTargets();
    } else if (options_.autoEnterDevRange) {
        menu_.showDevRange();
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
    loadUserSettings();
    if (options_.projectFPSPreview) {
        if (options_.firstPersonHandIK && !options_.projectRifleReady) {
            throw std::runtime_error("Project hand IK requires authored palm frames and a supported five-segment scale mapping");
        }
        if (!options_.fullGame) { activeLoadout_ = weapons::defaultPrototypeLoadout(std::string(kDefaultWeaponId)); }
    }
    novacore::platform::WindowDesc windowDesc{};
    windowDesc.title = menu_.title();
    windowDesc.width = options_.uiShowcase ? options_.uiPreviewWidth : 1280;
    windowDesc.height = options_.uiShowcase ? options_.uiPreviewHeight : 720;
    windowDesc.preferVulkan = options_.preferVulkanRenderer;

    window_.create(windowDesc);

    novacore::render::RendererCreateInfo rendererInfo{};
    rendererInfo.preferVulkan = options_.preferVulkanRenderer;
    rendererInfo.requireVulkan = options_.requireVulkanRenderer;
    renderer_.create(window_, rendererInfo);
    if (greyboxWorld_.authored && (window_.isHeadless() || renderer_.backendName() != "vulkan-world"))
        throw std::runtime_error("Authored playtest requires actual Vulkan; use --check-map for CPU validation");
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

    cameraEntity_ = world_.createEntity();
    world_.addComponent(cameraEntity_, novacore::ecs::NameComponent{"main_camera"});
    world_.addComponent(cameraEntity_, novacore::ecs::TransformComponent{});
    world_.addComponent(cameraEntity_, novacore::ecs::CameraComponent{});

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
    if (options_.projectFPSLookDown) {
        if (auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_)) { view->pitchDegrees = -70.0F; }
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
            " start_screen=" + std::string(options_.startInFacility ? "outer_facility" : options_.autoEnterDevRange ? "dev_range" : "menu") +
            " lock_dev_range=" + std::string(options_.lockDevRange ? "true" : "false"));

    if (window_.isHeadless()) {
        novacore::core::logInfo("game", "Running in HEADLESS mode (no SDL3/Vulkan). Press Ctrl+C in your terminal/console to exit.");
    }
}

void GameApp::onShutdown() {
    stopAssetImport();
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
    if (uiShowcase_) novacore::core::logInfo("ui", "Native UI Vulkan draws: " +
        std::to_string(renderer_.backendFrameStats().lastUiGeometryDrawCount));
    uiShowcase_.reset();
#endif
    if (options_.directionalShadows || renderTuning_.directionalShadows.enabled) {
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
    releaseRemoteOperators();
    releaseDevMeshResources();
    renderer_.shutdown();
    window_.shutdown();
    if (options_.authoredVulkanSmoke && !authoredVulkanSmokePassed_)
        throw std::runtime_error("Authored Vulkan smoke ended without actual world frame submission");
    if (options_.runPrivateMatchSmoke && privateSmokeStage_ != 3)
        throw std::runtime_error("Private match smoke ended before returning to the menu");
}

void GameApp::onFixedTick(const novacore::core::FrameContext& context) {
    if (matchRequested() && menu_.gameplayActive()) {
        ensureLocalPlayer();
        auto command = player::PlayerInputCommand{};
        command.tick = context.tickIndex;
        if (!uiConfirmReleasePending_ && !devConsole_.isOpen()) {
            command = gameplayInputBuffer_.consumeTick(actions_, context.tickIndex);
        } else {
            gameplayInputBuffer_.clear();
        }
        try {
            tickFacilityMatch(command);
        } catch (const std::runtime_error& error) {
            if (options_.runPrivateMatchSmoke) throw;
            novacore::core::logWarning("match", error.what());
            leaveFacilityMatch();
            menu_.showMainMenu();
        }
        return;
    }
    if (!menu_.gameplayActive() || uiConfirmReleasePending_) {
        return;
    }

    ensureLocalPlayer();

    syncRuntimeLoadout();

    auto command = player::PlayerInputCommand{};
    command.tick = context.tickIndex;
    if (!devConsole_.isOpen()) {
        command = gameplayInputBuffer_.consumeTick(actions_, context.tickIndex);
    } else {
        gameplayInputBuffer_.clear();
    }
    if (options_.profileRange && options_.startInFacility) {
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

    auto movementCommand = command;
    auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_);
    if (view != nullptr) {
        player::applyLook(*view, command.look);
        movementCommand = player::commandRelativeToView(command, *view);
    }

    auto* movementState = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
    dev::GreyboxCollisionResult collisionSample{};
    if (movementState != nullptr) {
        const auto previousMovementPosition = movementState->position;
        const auto viewForward = view != nullptr
            ? player::viewVectors(*view).forward
            : novacore::math::Vec3{0.0F, 0.0F, 1.0F};
        *movementState = movement_.simulate(*movementState, movementCommand,
            static_cast<float>(context.fixedDeltaSeconds), viewForward, !greyboxWorld_.authored);
        dev::GreyboxCollisionQuery collisionQuery{};
        collisionQuery.position = movementState->position;
        collisionQuery.previousPosition = previousMovementPosition;
        collisionQuery.radius = 0.42F;
        collisionQuery.height = 1.80F;
        collisionQuery.mantleForward = viewForward;
        collisionQuery.mantleMaxDistance = movement_.tuning().mantleMaxRange;
        collisionQuery.mantleMinHeight = collisionQuery.maxStepHeight + 0.02F;
        collisionQuery.mantleMaxHeight = movement_.tuning().mantleMaxHeight;
        collisionQuery.wallProbeDistance = movement_.tuning().wallRunProbeDistance;
        collisionQuery.useSweep = movementState->mode != movement::MovementMode::Mantling;
        collisionQuery.maxSweepIterations = 4;
        collisionQuery.enableGroundSnap =
            movementState->mode != movement::MovementMode::Mantling &&
            !shouldDisableGroundSnapForJumpArc(*movementState, movementCommand);
        collisionQuery.enableStepUp =
            movementState->mode == movement::MovementMode::Grounded ||
            movementState->mode == movement::MovementMode::Sliding ||
            movementState->mode == movement::MovementMode::Dashing;
        const auto& collisionWorld = physicsProps_ ? physicsProps_->collisionWorld() : staticCollision_;
        collisionSample = dev::resolveGreyboxPlayerCollision(greyboxWorld_, collisionWorld, collisionQuery);
        const bool mantleActivationWindow =
            movementState->mode == movement::MovementMode::Airborne &&
            movementState->velocity.y <= movement_.tuning().jumpVelocity * 0.50F;
        if ((movementCommand.mantlePressed ||
                movementCommand.mantleHeld ||
                movementCommand.jumpPressed ||
                movementCommand.jumpHeld) &&
            !collisionSample.ceilingHit && collisionSample.mantleCandidate &&
            mantleActivationWindow) {
            *movementState = movement_.applyMantleCandidate(
                *movementState,
                movementCommand,
                movement::MantleCandidate{
                    true,
                    collisionSample.mantleTargetPosition,
                    collisionSample.mantleNormal,
                },
                static_cast<float>(context.fixedDeltaSeconds));
            collisionQuery.position = movementState->position;
            collisionQuery.previousPosition = movementState->position;
            collisionQuery.useSweep = false;
            collisionQuery.enableGroundSnap = false;
            collisionQuery.enableStepUp = false;
            collisionSample = dev::resolveGreyboxPlayerCollision(greyboxWorld_, collisionWorld, collisionQuery);
            collisionSample.position = movementState->position;
        }
        const bool activeMantleInterpolation =
            movementState->mode == movement::MovementMode::Mantling &&
            movementState->mantleTimeRemaining > 0.0F;
        const bool stableGroundContact = acceptsStableGroundContact(*movementState, movementCommand, collisionSample);
        if (!activeMantleInterpolation) {
            movementState->position = collisionSample.position;
            *movementState = movement_.applyWallRunContact(
                *movementState, movementCommand,
                {collisionSample.nearWallRunSurface && !stableGroundContact,
                    collisionSample.wallNormal, collisionSample.wallTangent},
                static_cast<float>(context.fixedDeltaSeconds));
        } else {
            collisionSample.position = movementState->position;
        }
        const bool wallRunning = movementState->mode == movement::MovementMode::WallRunning;
        if (!activeMantleInterpolation) {
            movementState->velocity = dev::clipGreyboxVelocity(movementState->velocity, collisionSample, wallRunning);
        }
        if (stableGroundContact && movementState->velocity.y < 0.0F && !activeMantleInterpolation) {
            movementState->velocity.y = 0.0F;
        }
        if (stableGroundContact && !wallRunning && !activeMantleInterpolation) {
            movementState->groundJumpAvailable = true;
            movementState->hasDoubleJump = true;
            movementState->coyoteTimeRemaining = movement_.tuning().coyoteTimeSeconds;
            movementState->airborneTimeSeconds = 0.0F;
            if (canReceiveGroundCollision(movementState->mode) &&
                (movementState->mode != movement::MovementMode::Mantling ||
                    movementState->mantleTimeRemaining <= 0.0F)) {
                movementState->mode = movement::MovementMode::Grounded;
                movementState->wallRunTimeRemaining = 0.0F;
                movementState->hasWallRunContact = false;
            }
        } else if (!wallRunning &&
            (movementState->mode == movement::MovementMode::Grounded ||
                movementState->mode == movement::MovementMode::Sliding ||
                movementState->mode == movement::MovementMode::Dashing)) {
            movementState->mode = movement::MovementMode::Airborne;
            movementState->groundedTimeSeconds = 0.0F;
        }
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
                shotRequest.origin = player::gameplayEyePosition(movementState->position, movementState->mode, command.crouchHeld);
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
        const auto cameraFrame = player::updateCameraRig(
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
                command.crouchHeld,
                static_cast<float>(context.fixedDeltaSeconds),
            });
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
        latestCharacterAnimationFrame_ = player::updateCharacterAnimation(
            characterAnimation_,
            player::CharacterAnimationInput{
                movementState->velocity,
                movementState->mode,
                movementState->tech,
                weaponSample,
                speed01,
                cameraRig_.initialized ? cameraRig_.rollDegrees : 0.0F,
                mantleProgress01,
                static_cast<float>(context.fixedDeltaSeconds),
                movementState->hasWallRunContact,
                command.adsHeld,
                command.sprintHeld,
                command.tacticalSprintHeld,
                command.crouchHeld,
                animationView.horizontalForward,
                animationView.horizontalRight,
            });
        hasCharacterAnimationFrame_ = true;

        pendingAnimationSeconds_ += static_cast<float>(context.fixedDeltaSeconds);
    }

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

bool GameApp::usesProjectRig() const {
    const auto& weaponId = facilityMatch_ ? facilityMatch_->predicted().weapon.weaponId : activeLoadout_.weaponId;
    return options_.projectFPSPreview && (!options_.fullGame || weaponId == kDefaultWeaponId);
}

bool GameApp::usesFirstPersonHandConstraints() const {
    const auto& weaponId = facilityMatch_ ? facilityMatch_->predicted().weapon.weaponId : activeLoadout_.weaponId;
    return options_.firstPersonHandIK && (!options_.fullGame || usesProjectRig() ||
        (weaponId == "smg_01" && devMeshResources_.contains("wpn_project_smg_fr17")));
}

void GameApp::updateVisiblePlayerPose(float animationDelta) {
    const bool projectRig = usesProjectRig();
    auto& animator = options_.projectFPSPreview && !projectRig ? alternateArmsAnimator_ : skeletalArmsAnimator_;
    auto armsAnimationFrame = latestCharacterAnimationFrame_;
    if (projectRig) {
        armsAnimationFrame.upperBodyAlpha = 0.0F;
        const auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_);
        const player::ProjectRifleAim aim{
            options_.projectRifleReady ? cameraRig_.adsAlpha : 0.0F,
            cameraRig_.view.pitchDegrees + armsAnimationFrame.thirdPersonBodyPitchDegrees,
            view != nullptr ? cameraRig_.view.yawDegrees - view->yawDegrees : 0.0F,
        };
        if (!skeletalArmsAnimator_.samplePose(armsAnimationFrame, animationDelta, aim)) {
            const auto& errors = skeletalArmsAnimator_.errors();
            throw std::runtime_error("Project FPS body pose failed: " +
                (errors.empty() ? std::string("no animator diagnostic") : errors.back()));
        }
    }

    // Resolve sockets from the new pose before the hand solve and vertex upload.
    dev::DevRangeRenderSceneDesc presentationDesc{};
    presentationDesc.player = currentPlayerRenderState();
    presentationDesc.meshResources = &devMeshResources_;
    presentationDesc.meshCatalog = &devAssetBindings_.meshCatalog();
    presentationDesc.useHandConstraints = usesFirstPersonHandConstraints();
    presentationDesc.projectFPSPreview = projectRig;
    presentationDesc.projectRifleReady = options_.projectRifleReady && projectRig;
    firstPersonPresentation_ = dev::evaluateFirstPersonPresentation(presentationDesc);

    const auto bodyMesh = devMeshResources_.find(std::string(dev::kLocalPlayerBodyResourceId));
    // Until an authored FPS body mask exists, this full body is visible only
    // outside the camera rig. Avoid skinning/uploading 78k hidden vertices.
    if (!cameraRig_.initialized && bodyMesh != devMeshResources_.end() &&
        skeletalBodyAnimator_.update(latestCharacterAnimationFrame_, animationDelta)) {
        if (const auto* skinnedMesh = skeletalBodyAnimator_.skinnedMesh(); skinnedMesh != nullptr) {
            if (renderer_.updateMeshResourceVertices(bodyMesh->second, *skinnedMesh)) { ++worldBodyVertexUpdateCount_; }
        }
    }

    if (!projectRig) {
        armsAnimationFrame.locomotionClip = armsAnimationFrame.upperBodyClip == player::CharacterAnimationClip::Idle
            ? player::CharacterAnimationClip::Idle : player::CharacterAnimationClip::Ads;
    }
    std::optional<player::PlayerHandTargets> handTargets;
    if (presentationDesc.useHandConstraints && firstPersonPresentation_->rightGripWorld &&
        firstPersonPresentation_->leftGripWorld) {
        handTargets = player::PlayerHandTargets{
            player::firstPersonAttachmentMatrix(firstPersonPresentation_->rig.arms),
            *firstPersonPresentation_->rightGripWorld, *firstPersonPresentation_->leftGripWorld};
    }
    const auto armsMesh = devMeshResources_.find(std::string(projectRig
        ? dev::kProjectFPSArmsResourceId : "chr_a1_fp_arms_01"));
    if (armsMesh != devMeshResources_.end() &&
        (projectRig
            ? skeletalArmsAnimator_.skinPose(handTargets ? &*handTargets : nullptr)
            : animator.update(armsAnimationFrame, animationDelta, handTargets ? &*handTargets : nullptr))) {
        if (const auto* skinnedMesh = animator.skinnedMesh(); skinnedMesh != nullptr) {
            if (renderer_.updateMeshResourceVertices(armsMesh->second, *skinnedMesh)) {
                if (!options_.projectFPSPreview || projectRig) { ++armVertexUpdateCount_; }
            } else if (projectRig) {
                throw std::runtime_error("Project FPS arms vertex update failed");
            }
        }
    } else if (projectRig) {
        throw std::runtime_error("Project FPS arms pose/resource is unavailable");
    }
    if (projectRig) {
        const auto fpsBody = devMeshResources_.find(std::string(dev::kProjectFPSBodyResourceId));
        const auto* mesh = skeletalArmsAnimator_.skinnedCompanion();
        if (fpsBody == devMeshResources_.end() || !mesh ||
            !renderer_.updateMeshResourceVertices(fpsBody->second, *mesh)) {
            throw std::runtime_error("Project FPS body dynamic GPU vertex update failed");
        }
        ++fpsBodyVertexUpdateCount_;
    }
}

void GameApp::onFrame(const novacore::core::FrameContext& context) {
    using Clock = std::chrono::steady_clock;
    const auto frameStart = options_.profileRange ? Clock::now() : Clock::time_point{};
    const auto previousScreen = menu_.screen();
    window_.pollEvents(input_);
    actions_.update(window_.inputSnapshot());
    auto menuPointer = buildMenuPointerState(window_, actions_);
    if (options_.runPrivateMatchSmoke) drivePrivateMatchSmoke(menuPointer, context.frameIndex);
    const bool consoleInput = devConsole_.update(actions_,menuPointer,previousScreen == ui::GameScreen::MainMenu);
    if (consoleInput && !devConsole_.isOpen()) uiConfirmReleasePending_ = true;
    if (uiConfirmReleasePending_ && !actions_.stateOrDefault(input::actions::MenuConfirm).down &&
        !actions_.stateOrDefault(input::actions::Fire).down) uiConfirmReleasePending_ = false;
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
        if (greyboxWorld_.authored) {
            if (actionPressed(actions_, input::actions::MenuBack)) uiQuitRequested_ = true;
        } else menu_.update(actions_, settings_, activeLoadout_, attachmentRegistry_, menuPointer);
    }
    if (menu_.consumePrivateMatchRequest()) privateMatchRequested_ = true;
    bool playableResourcesReady = true;
    if (options_.fullGame && !options_.runMenuFlowSmoke) {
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
        uiConfirmReleasePending_ = actions_.stateOrDefault(input::actions::MenuConfirm).down ||
            actions_.stateOrDefault(input::actions::Fire).down;
    }
    if (!consoleInput && !devConsole_.isOpen() && menu_.gameplayActive() && !uiConfirmReleasePending_) {
        gameplayInputBuffer_.captureFrame(actions_, settings_);
    } else {
        gameplayInputBuffer_.clear();
    }
    if (matchRequested() && menu_.screen() == ui::GameScreen::MainMenu) {
        leaveFacilityMatch();
    }
    if (!matchRequested()) {
        syncRuntimeLoadout();
        persistUserSettingsIfChanged();
    }
    if (!consoleInput && !matchRequested() && menu_.gameplayActive() && actionPressed(actions_, input::actions::ResetRange)) {
        resetDevRangeState();
    }
    if (!greyboxWorld_.authored && !consoleInput && menu_.screen() == ui::GameScreen::DevRange && actionPressed(actions_, input::actions::CycleDrillVariant)) {
        dev::cycleDevRangeDrillVariant(devRangeSession_, devRangeTuning_);
        dev::configureDevTargetRangeForDrillVariant(targetRange_, devRangeSession_.drill.variant);
    }
    syncRelativeMouseMode();
#if NEMISIS_HAS_RMLUI
    window_.setTitle(greyboxWorld_.authored ? "NEMISIS | " + greyboxWorld_.id : (uiShowcase_ ? "NEMISIS | UI Showcase" : menu_.title()));
#else
    window_.setTitle(greyboxWorld_.authored ? "NEMISIS | " + greyboxWorld_.id : menu_.title());
#endif

    for (const auto& event : configRegistry_.pollReloads()) {
        if (event.loaded) {
            applyConfig(event.name);
            novacore::core::logInfo("game", "Reloaded config: " + event.name);
        } else {
            novacore::core::logWarning("game", "Config reload failed: " + event.name);
        }
    }

    if (menu_.gameplayActive()) {
        devSandbox_.onFrame(context.deltaSeconds);
    }

    // Catch-up ticks can advance gameplay several times before the next present.
    // Deform and upload only the pose that can reach the display.
    if (pendingAnimationSeconds_ > 0.0F && menu_.gameplayActive()) {
        updateVisiblePlayerPose(pendingAnimationSeconds_);
    }
    pendingAnimationSeconds_ = 0.0F;

    const auto meshStats = renderer_.meshResourceStats();
    novacore::render::RenderFrameInfo frameInfo{};
    frameInfo.clearColor = menu_.gameplayActive() ? devSandbox_.clearColor() : menu_.clearColor();
    if (menu_.gameplayActive()) {
        frameInfo.directionalShadows = renderTuning_.directionalShadows;
        frameInfo.directionalShadows.enabled |= options_.directionalShadows;
        frameInfo.materialTexturesEnabled = options_.materialTextures || renderTuning_.materialTexturesEnabled;
        latestDevRangeRenderStats_ = devRangeRenderer_.append(
            frameInfo,
            dev::DevRangeRenderSceneDesc{
                &greyboxWorld_,
                matchRequested() || greyboxWorld_.authored ? nullptr : &targetRange_,
                &devSandbox_.latestSample().collision,
                &devMeshResources_,
                currentPlayerRenderState(),
                renderTuning_.sky,
                renderTuning_.lighting,
                !greyboxWorld_.authored && renderTuning_.showWorldDebugLines && settings_.video.showDebugWorldLines,
                renderTuning_.verticalFovDegrees,
                renderTuning_.nearPlane,
                renderTuning_.farPlane,
                &devAssetBindings_.meshCatalog(),
                false,
                firstPersonPresentation_ ? &*firstPersonPresentation_ : nullptr,
                usesFirstPersonHandConstraints(),
                usesProjectRig(),
                options_.projectRifleReady && usesProjectRig(),
            });
        projectFPSBodySubmitted_ |= latestDevRangeRenderStats_.projectFPSBodyActive;
        projectFPSArmsSubmitted_ |= latestDevRangeRenderStats_.projectFPSArmsActive;
        if (options_.projectFPSPreview) { ++projectFPSRenderFrames_; }
        if (physicsProps_ && !matchRequested()) {
            physicsProps_->append(frameInfo, !options_.fullGame || menu_.debugOverlayEnabled());
        }
    } else {
        latestDevRangeRenderStats_ = {};
    }
#if NEMISIS_HAS_RMLUI
    if (!uiShowcase_)
#endif
    if (facilityMatch_ && menu_.gameplayActive()) {
        const auto localSlot = facilityMatch_->slot();
        const auto slots = 2 * facilityMatch_->authoritative().rules.teamSize;
        for (unsigned i = 0; i < slots; ++i) {
            if (i != localSlot && (facilityMatch_->isPrivateMatch() || i == 1 - localSlot % 2))
                updateRemoteMatchPose(i, static_cast<float>(context.deltaSeconds));
        }
        const auto firstRect = frameInfo.debugRects.size();
        const auto firstLine = frameInfo.debugLines.size();
        const auto firstText = frameInfo.debugTexts.size();
        drawFacilityMatch(frameInfo);
        ui::fitInterfaceCanvas(frameInfo, renderer_.backendFrameStats(), firstRect, firstLine, firstText,
                               settings_.video.hudScale);
    } else if (greyboxWorld_.authored) {
        const auto w = static_cast<float>(std::max(1, window_.width()));
        const auto h = static_cast<float>(std::max(1, window_.height()));
        frameInfo.debugRects.push_back({w*0.5F-4,h*0.5F,9,1,{1,1,1,1}});
        frameInfo.debugRects.push_back({w*0.5F,h*0.5F-4,1,9,{1,1,1,1}});
        frameInfo.debugTexts.push_back({12,12,2,{1,1,1,1},"AUTHORED MAP | P RESET | ESC EXIT"});
    } else menu_.appendRenderCommands(
        frameInfo,
        devSandbox_.latestSample(),
        greyboxWorld_,
        renderer_.backendName(),
        renderer_.vulkanSummary(),
        assetStreamer_.pendingCount(),
        devAssetSummary_,
        meshStats,
        renderer_.backendFrameStats(),
        latestDevRangeRenderStats_,
        settings_,
        activeLoadout_,
        attachmentRegistry_,
        activeAttachmentBuild_,
        accountStats_,
        usesProjectRig() && options_.projectRifleReady ? player::projectRifleAimWeight(cameraRig_.adsAlpha) : 0.0F);
#if NEMISIS_HAS_RMLUI
    if (uiShowcase_) {
        uiShowcase_->render(frameInfo.ui);
    }
#endif
    const auto* localMatch = facilityMatch_ && facilityMatch_->isPrivateMatch() ? &facilityMatch_->authoritative() : nullptr;
    const bool practice = menu_.gameplayActive() && !matchRequested() && !greyboxWorld_.authored;
    const auto beforeZones = frameInfo.worldLines.size();
    devConsole_.apply(frameInfo,practice ? &targetRange_ : nullptr,localMatch,localMatch ? facilityMatch_->slot() : 0);
    if (options_.runPrivateMatchSmoke && localMatch && consoleSmokeStep_ == 6) {
        unsigned alive = 0;
        for (unsigned i=1; i<localMatch->rules.teamSize*2; ++i) alive += !localMatch->players[i].health.eliminated;
        if (!devConsole_.isOpen() || frameInfo.materialTexturesEnabled || frameInfo.directionalShadows.enabled ||
            frameInfo.lighting.contactShadowsEnabled || frameInfo.worldLines.size()-beforeZones != alive*48)
            throw std::runtime_error("Console settings did not reach the private match frame");
    }
    devConsole_.draw(frameInfo,renderer_.backendFrameStats(),menu_.screen()==ui::GameScreen::MainMenu,practice || localMatch);
    if (greyboxWorld_.authored && !greyboxWorld_.authoredMeshes.instances.empty())
        frameInfo.materialTexturesEnabled=true;
    const auto submitStart = options_.profileRange ? Clock::now() : Clock::time_point{};
    renderer_.beginFrame(frameInfo);
    renderer_.endFrame();
    if (greyboxWorld_.authored&&!greyboxWorld_.authoredMeshes.instances.empty()&&renderer_.meshResourceStats().failedResources)
        throw std::runtime_error("Authored map mesh GPU upload failed; inspect renderer diagnostics");
    if (options_.authoredVulkanSmoke && !authoredVulkanSmokePassed_) {
        const auto stats=renderer_.backendFrameStats();
        if (stats.submittedFrames>=3 && stats.swapchainReady &&
            (greyboxWorld_.authoredMeshes.instances.empty()||renderer_.meshResourceStats().pendingUploadResources==0)) {
            if (renderer_.backendName()!="vulkan-world" || stats.pipelineCreateFailureCount ||
                stats.lastWorldBoxCount!=frameInfo.worldBoxes.size() || stats.lastWorldBoxCount<greyboxWorld_.primitives.size())
                throw std::runtime_error("Authored Vulkan smoke: actual world draw submission failed");
            for (const auto& box:greyboxWorld_.primitives) {
                const auto visible=std::ranges::any_of(frameInfo.worldBoxes,[&](const auto& draw) {
                    return (draw.center-box.center).lengthSquared()<0.000001F &&
                           (draw.halfExtents-box.halfExtents).lengthSquared()<0.000001F;
                });
                const auto* collider=staticCollision_.findStaticCollider(box.id);
                if (!visible || (collider!=nullptr)!=box.blocksMovement ||
                    (collider && ((collider->center-box.center).lengthSquared()>0.000001F ||
                                   (collider->halfExtents-box.halfExtents).lengthSquared()>0.000001F)))
                    throw std::runtime_error("Authored Vulkan smoke: render/collider parity failed for "+box.id);
            }
            for (const auto& object:greyboxWorld_.authoredMeshes.instances) {
                const auto& mesh=std::get<novacore::world::WorldMeshInstance>(object.data);
                const auto found=devMeshResources_.find(nemisis::world::authoredMeshResourceId(mesh.assetId));
                if (found==devMeshResources_.end()||!found->second.isValid()||
                    staticCollision_.findStaticCollider(object.id))
                    throw std::runtime_error("Authored static mesh resource/collision contract failed: "+object.id);
                const auto visible=std::ranges::any_of(frameInfo.worldMeshes,[&](const auto& draw) {
                    return draw.mesh==found->second&&draw.assetId==mesh.assetId&&
                        (draw.position-object.position).lengthSquared()<0.000001F&&
                        (draw.scale-mesh.scale).lengthSquared()<0.000001F&&
                        draw.pitchDegrees==mesh.rotationDegrees.x&&draw.yawDegrees==mesh.rotationDegrees.y&&
                        draw.rollDegrees==mesh.rotationDegrees.z;
                });
                if (!visible) throw std::runtime_error("Authored static mesh transform mismatch: "+object.id);
            }
            if (stats.lastWorldMeshCount!=frameInfo.worldMeshes.size())
                throw std::runtime_error("Authored mesh submission count mismatch");
            authoredVulkanSmokePassed_=true;
            novacore::core::logInfo("game","Authored Vulkan smoke passed: world="+greyboxWorld_.id+
                " spawn="+greyboxWorld_.playerSpawnId+" frames="+std::to_string(stats.submittedFrames)+
                " authored_boxes="+std::to_string(greyboxWorld_.primitives.size())+
                " colliders="+std::to_string(staticCollision_.staticColliders().size())+
                " authored_meshes="+std::to_string(greyboxWorld_.authoredMeshes.instances.size())+
                " mesh_assets="+std::to_string(greyboxWorld_.authoredMeshes.assets.size()));
            uiQuitRequested_=true;
        }
    }
    // The negotiated world and its resources have now reached an actual frame.
    if (facilityMatch_ && menu_.gameplayActive() && !window_.isHeadless())
        facilityMatch_->confirmMapReady();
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
            } else if (deploymentSmokeStage_ == 3) {
                menu_.showLoadingScreen(ui::GameScreen::OuterFacility);
                deploymentSmokeStage_ = 4;
            } else if (deploymentSmokeStage_ == 4) {
                novacore::core::logInfo("game", "Deployment smoke complete: loading_frames=" +
                    std::to_string(deploymentLoadingFrames_) + " worker_frames=" +
                    std::to_string(deploymentWorkerFrames_) + " cancelled=1 range_only_deferred=1 switched=1 returned=1 map=" + greyboxWorld_.id);
                uiQuitRequested_ = true;
            }
        }
    }
    if (options_.profileRange) {
        const auto end = Clock::now();
        if (context.frameIndex >= kRangeProfileWarmupFrames) {
            using Milliseconds = std::chrono::duration<double, std::milli>;
            std::cout << "range_frame," << context.frameIndex << ',' << context.tickIndex - lastProfileTick_
                      << ',' << Milliseconds(end - lastProfileFrameEnd_).count()
                      << ',' << Milliseconds(frameStart - lastProfileFrameEnd_).count()
                      << ',' << Milliseconds(submitStart - frameStart).count()
                      << ',' << Milliseconds(end - submitStart).count() << '\n';
        }
        lastProfileFrameEnd_ = end;
        lastProfileTick_ = context.tickIndex;
    }
}

bool GameApp::shouldQuit() const {
    return menu_.quitRequested() || uiQuitRequested_ || window_.shouldClose();
}

bool GameApp::isHeadless() const {
    return window_.isHeadless();
}

bool GameApp::updatePlayableResourceLoading() {
    const bool loading = menu_.loadingPlayableMap();
    const auto target = loading ? menu_.loadingTarget() : ui::GameScreen::MainMenu;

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
        importResult_ = {};
        if (error) {
            if (loading && target == importTarget_) std::rethrow_exception(error);
            try { std::rethrow_exception(error); }
            catch (const std::exception& e) { novacore::core::logWarning("game", std::string("Cancelled asset import: ") + e.what()); }
        }
    }
    if (assetImportThread_.joinable()) {
        if (!loading || target != importTarget_) assetImportThread_.request_stop();
        return false;
    }
    if (!loading) return true;

    const bool facilityOnly = target == ui::GameScreen::OuterFacility;
    const std::span<const std::string_view> requested = facilityOnly ? assets::outerFacilityRenderableAssetIds()
        : std::span<const std::string_view>{assets::requiredDevSandboxRenderableAssetIds()};
    // Keep CPU work from an abandoned map cached, but upload only assets needed
    // by the current destination; unrelated pending meshes stay deferred.
    const auto next = std::ranges::find_if(pendingMeshRegistrations_, [requested](std::string_view id) {
        return std::ranges::find(requested, id) != requested.end();
    });
    if (next != pendingMeshRegistrations_.end()) {
        const auto id = *next;
        registerDevMeshResources(std::span<const std::string_view>{&id, 1}, false);
        if (!devMeshResources_.contains(std::string(id))) {
            throw std::runtime_error("Playable map mesh registration failed: " + std::string(id));
        }
        pendingMeshRegistrations_.erase(next);
        return false;
    }
    if (rangeResourcesLoaded_ || (facilityOnly && playableResourcesLoaded_)) return true;
    std::vector<std::string_view> missing;
    for (const auto id : requested) {
        if (!devAssetBindings_.meshCatalog().findByAssetId(id)) missing.push_back(id);
    }
    if (!assetCatalogInitialized_ || !missing.empty()) {
        importResult_ = {};
        importFinished_.store(false, std::memory_order_relaxed);
        importTarget_ = target;
        const bool needCatalog = !assetCatalogInitialized_;
        assetImportThread_ = std::jthread([this, missing = std::move(missing), needCatalog](std::stop_token stop) {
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
    finishPlayableResources(target);
    novacore::core::logInfo("game", std::string("Map resources ready: ") +
        (facilityOnly ? "outer_facility" : "firing_range") +
        " total_meshes=" + std::to_string(devAssetSummary_.renderableAssetCount));
    return true;
}

void GameApp::loadPlayableResources(ui::GameScreen screen) {
    const bool facilityOnly = options_.fullGame && screen == ui::GameScreen::OuterFacility;
    if (rangeResourcesLoaded_ || (facilityOnly && playableResourcesLoaded_)) { return; }
    const auto start = std::chrono::steady_clock::now();
    if (!assetCatalogInitialized_) { loadAssetCatalog(); assetCatalogInitialized_ = true; }
    const std::span<const std::string_view> requested = facilityOnly ? assets::outerFacilityRenderableAssetIds()
        : std::span<const std::string_view>{assets::requiredDevSandboxRenderableAssetIds()};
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
    if (options_.fullGame && !batch.ready()) {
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
    registerDevMeshResources(missing);
    if (greyboxWorld_.authored) {
        // The CPU adapter imported and validated each distinct mesh once.
        // Register these as static resources, independently of player rigs.
        for (const auto& [id,mesh]:greyboxWorld_.authoredMeshes.assets) {
            const auto key=nemisis::world::authoredMeshResourceId(id);
            if (devMeshResources_.contains(key)) continue;
            const auto handle=renderer_.registerMeshResource(key,*mesh);
            if (!handle.isValid()) throw std::runtime_error("Authored mesh registration failed: "+id);
            devMeshResources_.emplace(key,handle);
        }
    }
    novacore::core::logInfo("game", std::string("Map resources ready: ") + (facilityOnly ? "outer_facility" : "firing_range") +
        " new_meshes=" + std::to_string(batch.renderableAssetCount) + " total_meshes=" + std::to_string(devAssetSummary_.renderableAssetCount) +
        " load_ms=" + std::to_string(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count()));
    finishPlayableResources(screen);
}

void GameApp::finishPlayableResources(ui::GameScreen screen) {
    const bool facilityOnly = options_.fullGame && screen == ui::GameScreen::OuterFacility;
    if (options_.physicsProps && !physicsProps_) {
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

void GameApp::loadAssetCatalog() {
    const auto result = assetCatalog_.loadFromJson("configs/assets/nemisis_assets.json");
    if (!result.ok()) {
        for (const auto& error : result.errors) {
            novacore::core::logWarning("game", "Asset catalog load failed: " + error);
        }
        return;
    }

    if (!options_.fullGame) { assetStreamer_.requestZone(assetCatalog_.devSandboxStreamingZone(), 0); }
    if (options_.projectFPSPreview) {
#if defined(NEMISIS_PROJECT_FPS_PREVIEW)
        const auto manifest = std::filesystem::path("project-fps-candidate") /
            (options_.projectRifleReady ? "ready_assets.json" : "preview_assets.json");
        const auto staged = manifest;
        const auto previewRoot = std::filesystem::exists(staged) ? std::filesystem::path(".") :
            std::filesystem::path(NEMISIS_PROJECT_FPS_BUILD_ROOT);
        const auto mounted = assetCatalog_.mountFromJson(previewRoot / manifest);
        if (!mounted.ok()) { throw std::runtime_error("Project FPS manifest unavailable: " + mounted.errors.front()); }
        const std::array ids{dev::kProjectFPSBodyAssetId, dev::kProjectFPSArmsAssetId};
        const auto bound = devAssetBindings_.bindMissingAssets(assetCatalog_, ids, previewRoot);
        if (!bound.ready()) {
            throw std::runtime_error("Project FPS assets invalid: " + (bound.errors.empty() ? std::string("incomplete binding") : bound.errors.front()));
        }
        if (options_.projectRifleReady) {
            const std::array weaponIds{dev::kProjectReadyWeaponAssetId};
            const auto weapon = devAssetBindings_.bindMissingAssets(assetCatalog_, weaponIds, previewRoot);
            if (!weapon.ready()) { throw std::runtime_error("Project Ready M4 variant failed validation"); }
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
        lastPersistedUserSettings_ = settings::serializeUserSettingsSnapshot(fallback);
        return;
    }

    if (result.loaded) {
        settings_ = result.snapshot.settings;
        activeLoadout_ = result.snapshot.loadout;
        novacore::core::logInfo("game", "User settings loaded: " + userSettingsPath_.string());
    }
    lastPersistedUserSettings_ = settings::serializeUserSettingsSnapshot(settings::UserSettingsSnapshot{settings_, activeLoadout_});
}

void GameApp::persistUserSettingsIfChanged() {
    if (greyboxWorld_.authored) return;
    if (options_.projectFPSPreview && !options_.fullGame) { return; }
    const settings::UserSettingsSnapshot snapshot{settings_, activeLoadout_};
    const auto serialized = settings::serializeUserSettingsSnapshot(snapshot);
    if (serialized == lastPersistedUserSettings_) {
        return;
    }

    const auto result = settings::saveUserSettingsSnapshot(userSettingsPath_, snapshot);
    if (!result.ok()) {
        for (const auto& error : result.errors) {
            novacore::core::logWarning("game", error);
        }
        return;
    }

    lastPersistedUserSettings_ = serialized;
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
}

void GameApp::syncRuntimeLoadout() {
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
    if (effectiveWeapon.id.empty()) {
        return;
    }

    if (weaponState.weaponId != effectiveWeapon.id) {
        weaponState = weapons::WeaponRuntimeState{};
        weaponState.weaponId = effectiveWeapon.id;
        weaponState.ammoInMagazine = effectiveWeapon.magazineSize;
        return;
    }

    weaponState.ammoInMagazine = std::min(weaponState.ammoInMagazine, effectiveWeapon.magazineSize);
    weaponState.reloadTimeRemaining = std::min(weaponState.reloadTimeRemaining, effectiveWeapon.reloadTimeSeconds);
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
    localPlayerEntity_ = player::spawnLocalPlayer(world_, spawnDesc, &activeAttachmentBuild_.effectiveWeapon);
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
    gameplayInputBuffer_.clear();
    novacore::core::logInfo("game", "Local player entity spawned");
}

void GameApp::syncMatchMap(net::MatchMap map) {
    const auto screen = map == net::MatchMap::OuterFacility ? ui::GameScreen::OuterFacility : ui::GameScreen::DevRange;
    if (menu_.screen() == screen) return;
    if (screen == ui::GameScreen::OuterFacility) menu_.showOuterFacility();
    else menu_.showDevRange();
    enterPlayableMap();
}

void GameApp::enterPlayableMap() {
    loadPlayableResources(menu_.screen());
    if (!greyboxWorld_.authored) {
        greyboxWorld_ = menu_.screen() == ui::GameScreen::OuterFacility
            ? dev::createOuterFacilityWorld() : dev::createDevRangeGreyboxWorld();
    }
    if (!physicsProps_) { staticCollision_ = dev::buildGreyboxPhysicsWorld(greyboxWorld_); }
    dev::resetDevRangeSession(devRangeSession_);
    devSandbox_ = {};
    resetDevRangeState();
    novacore::core::logInfo("game", "Entered playable map: " + greyboxWorld_.id);
}

void GameApp::resetDevRangeState() {
    if (physicsProps_) { physicsProps_->reset(greyboxWorld_); }
    ensureLocalPlayer();
    rebuildActiveAttachmentSummary();
    dev::recordRangeReset(devRangeSession_, devRangeTuning_);
    if (greyboxWorld_.authored) {
        targetRange_ = {};
    } else if (menu_.screen() == ui::GameScreen::OuterFacility) {
        targetRange_ = dev::makeOuterFacilityTargets();
    } else {
        dev::configureDevTargetRangeForDrillVariant(targetRange_, devRangeSession_.drill.variant);
    }

    if (auto* movementState = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
        movementState != nullptr) {
        *movementState = {};
        movementState->position = greyboxWorld_.playerSpawn;
    }
    if (auto* transform = world_.getComponent<novacore::ecs::TransformComponent>(localPlayerEntity_);
        transform != nullptr) {
        transform->position = greyboxWorld_.playerSpawn;
    }
    if (auto* cameraTransform = world_.getComponent<novacore::ecs::TransformComponent>(cameraEntity_);
        cameraTransform != nullptr) {
        cameraTransform->position = greyboxWorld_.playerSpawn + novacore::math::Vec3{0.0F, 1.65F, 0.0F};
    }
    if (auto* view = world_.getComponent<player::PlayerViewComponent>(localPlayerEntity_);
        view != nullptr) {
        *view = {};
        if (options_.projectFPSLookDown) { view->pitchDegrees = -70.0F; }
    }
    if (auto* health = world_.getComponent<player::PlayerHealthComponent>(localPlayerEntity_);
        health != nullptr) {
        player::resetHealth(*health);
    }
    if (auto* weapon = world_.getComponent<weapons::WeaponRuntimeState>(localPlayerEntity_);
        weapon != nullptr) {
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
    } else if (frame < 54U) {
        stage = 10;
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
    default:
        break;
    }

    novacore::core::logInfo("game", "Menu flow smoke stage: " + std::string(label));
}

void GameApp::syncRelativeMouseMode() {
    const bool wantsRelativeMouse = menu_.gameplayActive() && !devConsole_.isOpen() && !window_.isHeadless();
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
        const auto* source = devAssetBindings_.meshCatalog().findByAssetId(assetId);
        if (source == nullptr || !source->meshData.has_value()) {
            ++missing;
            novacore::core::logWarning("game", "Dev mesh resource missing CPU mesh data: " + std::string(assetId));
            continue;
        }

        const novacore::assets::GltfMeshData* initialMesh = &*source->meshData;
        auto usage = novacore::render::MeshResourceUsage::Static;
        player::PlayerSkeletalAnimator* animator = nullptr;
        const bool localPlayerBody = assetId == dev::kLocalPlayerBodyAssetId;
        if (localPlayerBody) {
            const auto sharedHandle = renderer_.registerMeshResource(std::string(assetId), *source->meshData);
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
        if (animator != nullptr && animator->initialize(*source->meshData)) {
            if (const auto* skinnedMesh = animator->skinnedMesh(); skinnedMesh != nullptr) {
                initialMesh = skinnedMesh;
                usage = novacore::render::MeshResourceUsage::DynamicVertices;
            }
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
        const auto handle = renderer_.registerMeshResource(std::string(resourceId), *initialMesh, usage);
        if (!handle.isValid()) {
            ++rejected;
            novacore::core::logWarning("game", "Dev mesh resource registration failed: " + std::string(assetId));
            continue;
        }
        devMeshResources_[std::string(resourceId)] = handle;
    }

    if (includePreview && options_.projectFPSPreview && !previewResourcesRegistered_) {
        const auto* arms = devAssetBindings_.meshCatalog().findByAssetId(dev::kProjectFPSArmsAssetId);
        const auto* body = devAssetBindings_.meshCatalog().findByAssetId(dev::kProjectFPSBodyAssetId);
        if (!arms || !body || !arms->meshData || !body->meshData ||
            !skeletalArmsAnimator_.initialize(*arms->meshData, &*body->meshData)) {
            throw std::runtime_error("Project FPS subsets cannot share one logical pose");
        }
        struct Subset { std::string_view resource; const novacore::assets::GltfMeshData* mesh; };
        for (const auto& subset : {Subset{dev::kProjectFPSBodyResourceId, skeletalArmsAnimator_.skinnedCompanion()},
                                   Subset{dev::kProjectFPSArmsResourceId, skeletalArmsAnimator_.skinnedMesh()}}) {
            if (!subset.mesh) { throw std::runtime_error("Project FPS initial common pose unavailable"); }
            const auto handle = renderer_.registerMeshResource(std::string(subset.resource), *subset.mesh,
                novacore::render::MeshResourceUsage::DynamicVertices);
            if (!handle.isValid()) { throw std::runtime_error("Project FPS dynamic resource rejected: " + std::string(subset.resource)); }
            devMeshResources_[std::string(subset.resource)] = handle;
        }
        if (options_.projectRifleReady) {
            const auto* weapon = devAssetBindings_.meshCatalog().findByAssetId(dev::kProjectReadyWeaponAssetId);
            if (!weapon || !weapon->meshData) { throw std::runtime_error("Project Ready weapon missing"); }
            const auto handle = renderer_.registerMeshResource(std::string(dev::kProjectReadyWeaponAssetId), *weapon->meshData);
            if (!handle.isValid()) { throw std::runtime_error("Project Ready weapon resource rejected"); }
            devMeshResources_[std::string(dev::kProjectReadyWeaponAssetId)] = handle;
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
            " missing=" + std::to_string(missing) +
            " rejected=" + std::to_string(rejected));
}

void GameApp::releaseDevMeshResources() {
    for (const auto& [_, handle] : devMeshResources_) {
        renderer_.releaseMeshResource(handle);
    }
    devMeshResources_.clear();
}

dev::DevRangePlayerRenderState GameApp::currentPlayerRenderState() const {
    dev::DevRangePlayerRenderState state{};
    state.position = greyboxWorld_.playerSpawn;
    if (const auto* movementState = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_);
        movementState != nullptr) {
        state.position = movementState->position;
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
        state.activeWeaponId = facilityMatch_->predicted().weapon.weaponId;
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
        } else if (hasCharacterAnimationFrame_) {
            throw std::runtime_error("Project FPS animated eye attachment is unavailable");
        }
        if (options_.projectRifleReady) {
            novacore::animation::Mat4 mount;
            if (!skeletalArmsAnimator_.socketTransform("socket_rifle_ready", mount)) {
                throw std::runtime_error("Sampled Project Rifle Ready chest mount is unavailable");
            }
            state.rifleReadyMount = mount;
        }
    }
    if (const auto* weapon = world_.getComponent<weapons::WeaponRuntimeState>(localPlayerEntity_);
        weapon != nullptr) {
        state.weapon = *weapon;
        if (!state.hasCameraRig) {
            state.adsAlpha = weapon->adsAlpha;
        }
    }

    state.shotFeedback = firstPersonShotFeedback_;

    return state;
}

} // namespace nemisis::game
