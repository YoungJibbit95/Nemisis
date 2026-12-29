#include "nemisis/GameApp.hpp"
#include "nemisis/dev/HoloStepPresentation.hpp"
#include "MatchWeaponPresentation.hpp"
#include "../player/locomotion/TraversalContacts.hpp"
#include "../player/locomotion/ObservedLedge.hpp"
#include "nemisis/input/InputBindings.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/player/PlayerSpawn.hpp"
#include "nemisis/ui/UiCanvas.hpp"
#include "nemisis/ui/MatchLoading.hpp"
#include "novacore/ecs/Components.hpp"
#include "novacore/core/Log.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include "novacore/net/LocalDatagram.hpp"

namespace nemisis::game {
namespace {

constexpr std::uint32_t hitCueTicks = 14;
constexpr std::uint32_t eliminationCueTicks = 42;

novacore::render::RenderMesh3D observerMesh(novacore::render::MeshResourceHandle mesh, std::string_view asset,
    const player::FirstPersonRigAttachment& local, const player::FirstPersonRigAttachment& root,
    std::array<float, 4> color) {
    novacore::render::RenderMesh3D model{};
    model.mesh = mesh;
    model.assetId = asset;
    model.position = novacore::animation::transformPoint(player::firstPersonAttachmentMatrix(root), local.position);
    model.scale = local.scale;
    model.yawDegrees = root.yawDegrees + local.yawDegrees;
    model.pitchDegrees = local.pitchDegrees;
    model.rollDegrees = local.rollDegrees;
    model.color = color;
    return model;
}

bool operatorInCameraCone(novacore::math::Vec3 offset, novacore::math::Vec3 forward,
                          float farPlane, float coneCos, float coneSin) {
    // The diagonal cone encloses the whole camera frustum even with roll.
    // Include space for arm/weapon reach and nearby directional shadows.
    constexpr float radius = 2.0F;
    const float distanceSquared = offset.lengthSquared();
    if (distanceSquared <= radius * radius) return true;
    const float depth = offset.x * forward.x + offset.y * forward.y + offset.z * forward.z;
    if (depth < -radius || depth > farPlane + radius) return false;
    const float lateral = std::sqrt(std::max(0.0F, distanceSquared - depth * depth));
    return lateral * coneCos - depth * coneSin <= radius;
}
}

void GameApp::releaseRemoteMatchResources() {
    remotePoseSeconds_ = 0;
    remotePlayback_ = {};
    for (auto& visual : remoteMatchVisuals_) {
        if (visual.mesh.isValid()) renderer_.releaseMeshResource(visual.mesh);
        visual = {};
    }
}

void GameApp::registerMatchOperator(unsigned slot) {
    auto& visual = remoteMatchVisuals_[slot];
    const auto assetId = options_.a1MatchPresentation ? dev::kA1ObserverAssetId :
        (options_.projectRifleReady ? dev::kProjectObserverAssetId : dev::kLocalPlayerBodyAssetId);
    const auto model = devAssetBindings_.meshCatalog().sharedMeshData(assetId);
    visual.animator = std::make_unique<player::PlayerSkeletalAnimator>();
    if (!visual.animator->initializeShared(model, skinningOutput())) {
        throw std::runtime_error("Remote operator rig initialization failed for slot " + std::to_string(slot));
    }
    visual.mesh = renderer_.registerSharedMeshResource("match_remote_operator_" + std::to_string(slot),
        model, novacore::render::MeshResourceUsage::DynamicVertices);
    if (!visual.mesh.isValid()) throw std::runtime_error("Remote operator mesh registration failed");
}

bool GameApp::prepareMatchRoster() {
    // Split residency and initial deformation across lobby frames so network polling continues.
    for (unsigned slot = 0; slot < 2 * facilityMatch_->authoritative().rules.teamSize; ++slot) {
        auto& visual = remoteMatchVisuals_[slot];
        if (slot == facilityMatch_->slot() || visual.resourcesPrepared) continue;
        if (!visual.animator) {
            registerMatchOperator(slot);
            return false;
        }
        auto& animator = *visual.animator;
        if (!submitActorMesh(animator, player::PlayerMeshPart::Primary, visual.mesh, false)) {
            throw std::runtime_error("Remote operator initial pose rejected for slot " + std::to_string(slot));
        }
        visual.resourcesPrepared = true;
        const auto& stats = animator.stats();
        novacore::core::logInfo("match", "Remote skeletal upload: slot=" + std::to_string(slot) +
            " clip=" + stats.currentClip + " joints=" + std::to_string(stats.jointCount) +
            " vertices=" + std::to_string(stats.skinnedVertexCount));
        return false;
    }
    return true;
}

void GameApp::leaveFacilityMatch() {
    cameraTravel_ = {};
    player::resetCameraRig(cameraRig_);
    facilityMatch_.reset();
    privateMap_.reset();
    predictedMatchShot_.reset();
    displayedMatchWorld_ = nullptr;
    lobbyMapConfirmed_ = false;
    matchDeployment_ = {};
    releaseRemoteMatchResources();
    confirmedHitUntil_ = 0;
    confirmedEliminationUntil_ = 0;
    options_.localMatchPort = 0;
    options_.joinRound = 0;
    if (preDuelLoadout_) {
        activeLoadout_ = std::move(*preDuelLoadout_);
        preDuelLoadout_.reset();
        rebuildActiveAttachmentSummary();
    }
    gameplayInputBuffer_.clear();
    audio_.resetEvents();
}

void GameApp::drivePrivateSmokeInput(ui::MenuPointerState& pointer, std::uint64_t frame) {
    const auto now = std::chrono::steady_clock::now();
    if (privateSmokeStart_ == std::chrono::steady_clock::time_point{}) privateSmokeStart_ = now;
    if (now-privateSmokeStart_ > std::chrono::seconds(120))
        throw std::runtime_error("Private match smoke did not finish within two minutes");
    if (privateSmokeStage_ == 1 && facilityMatch_ && facilityMatch_->isPrivateMatch()) {
        // Exercise the normal hotkey, pointer hit tests and gameplay input ownership.
        constexpr std::array<unsigned,10> ticks{540,550,560,570,580,590,600,610,695,720};
        constexpr std::array<int,10> rows{-1,0,1,2,2,3,7,4,8,-1};
        const auto tick = facilityMatch_->authoritative().tick;
        if (consoleSmokeStep_ < ticks.size() && tick >= ticks[consoleSmokeStep_]) {
            const int row = rows[consoleSmokeStep_++];
            if (row < 0) {
                novacore::platform::InputSnapshot key;
                key.setButton({novacore::platform::InputControlKind::KeyboardKey,input::key_codes::F2},true,
                              novacore::platform::InputDeviceKind::KeyboardMouse);
                actions_.update(key);
            } else {
                pointer = {1030.0F,175.0F+44.0F*row,true,true,true,false};
            }
            std::cout << "PRIVATE_CONSOLE stage=" << consoleSmokeStep_ << " tick=" << tick
                      << " submitted=" << renderer_.backendFrameStats().submittedFrames << '\n';
        }
        if (tick >= 960 && (consoleSmokeStep_ != ticks.size() || devConsole_.isOpen()))
            throw std::runtime_error("Private console did not complete the input and restore sequence");
    }
    if (privateSmokeStage_ == 0 && frame >= 4 && menu_.screen() == ui::GameScreen::MainMenu) {
        pointer = {1034, 515, true, true, true, false};
        privateSmokeStage_ = 1;
        std::cout << "PRIVATE_MATCH_MENU submitted=" << renderer_.backendFrameStats().submittedFrames << '\n';
    } else if (privateSmokeStage_ == 1 && facilityMatch_ && facilityMatch_->isPrivateMatch() &&
               facilityMatch_->authoritative().tick >= 960) {
        const auto& state = facilityMatch_->authoritative();
        unsigned hits = 0, prepared = 0;
        for (unsigned i = 1; i < state.rules.teamSize * 2; ++i) {
            hits += state.players[i].hits;
            prepared += remoteMatchVisuals_[i].resourcesPrepared;
        }
        if (!hits || prepared != 3 || !renderer_.backendFrameStats().submittedFrames)
            throw std::runtime_error("Private match smoke missing host hits or presented roster");
        std::cout << "PRIVATE_MATCH_PLAY map=" << net::matchMapName(state.rules.map)
                  << " tick=" << state.tick << " remote=" << prepared << " bot_hits=" << hits << '\n';
        novacore::platform::InputSnapshot escape;
        escape.setButton({novacore::platform::InputControlKind::KeyboardKey, input::key_codes::Escape},
                         true, novacore::platform::InputDeviceKind::KeyboardMouse);
        actions_.update(escape);
        privateSmokeStage_ = 2;
    } else if (privateSmokeStage_ == 2 && menu_.trainingPaused()) {
        if (!facilityMatch_) throw std::runtime_error("Pause closed the private match");
        pointer = {299, 505, true, true, true, false};
        privateSmokeStage_ = 3;
    } else if (privateSmokeStage_ == 3 && menu_.screen() == ui::GameScreen::MainMenu) {
        if (facilityMatch_ || privateMap_ || displayedMatchWorld_ || std::ranges::any_of(remoteMatchVisuals_,
                [](const auto& visual) { return visual.mesh.isValid() || visual.animator || visual.resourcesPrepared; }))
            throw std::runtime_error("Private match retained operator or match state after Escape");
        std::cout << "PRIVATE_MATCH_EXIT menu=1 active_sessions=0 active_remote_meshes=0\n";
        privateSmokeStage_ = 4;
        uiQuitRequested_ = true;
    }
}

void GameApp::tickFacilityMatch(player::PlayerInputCommand command) {
    if (!facilityMatch_) {
        // Only a network join has an unknown destination. Preload before the
        // handshake so disk latency cannot interrupt its heartbeats. Private
        // play has already loaded the selected map and player kit in the menu.
        if (!privateMap_) loadPlayableResources(ui::GameScreen::DevRange);
        if (options_.a1MatchPresentation) {
            const std::array ids{dev::kA1ObserverAssetId, dev::kVesperAssetId};
            const auto binding = devAssetBindings_.bindMissingAssets(assetCatalog_, ids, ".");
            if (!binding.ready()) throw std::runtime_error("Invalid A1 field kit: " +
                (binding.errors.empty() ? std::string("incomplete binding") : binding.errors.front()));
            const std::array weaponIds{dev::kVesperAssetId};
            if (!devMeshResources_.contains(std::string(dev::kVesperAssetId))) registerDevMeshResources(weaponIds, false);
            if (!devMeshResources_.contains(std::string(dev::kVesperAssetId))) throw std::runtime_error("Vesper registration failed");
        } else if (options_.projectRifleReady) {
            const std::array observerIds{dev::kProjectObserverAssetId};
            const auto observer = devAssetBindings_.bindMissingAssets(assetCatalog_, observerIds, projectAssetRoot_);
            if (!observer.ready()) {
                throw std::runtime_error("Project observer asset invalid: " +
                    (observer.errors.empty() ? std::string("incomplete binding") : observer.errors.front()));
            }
        }
        if (!options_.a1MatchPresentation) {
            auto error = novacore::animation::loadGripProfile("configs/characters/operator_m4.grip.json",operatorGrip_);
            if (error || operatorGrip_.characterAsset != dev::kLocalPlayerBodyAssetId || operatorGrip_.weaponAsset != "wpn_project_rifle_m4a1") {
                novacore::core::logWarning("match","Using default operator grip: " + error.value_or("unexpected asset pair"));
                operatorGrip_ = {"chr_project_male1","wpn_project_rifle_m4a1","socket_hand_r","socket_grip_r",""};
            }
            const std::array<std::string_view,1> ids{operatorGrip_.weaponAsset};
            const auto imported = devAssetBindings_.bindMissingAssets(assetCatalog_,ids,".");
            if (imported.ready() && !devMeshResources_.contains(operatorGrip_.weaponAsset)) registerDevMeshResources(ids,false);
            operatorWeaponMarker_ = dev::operatorWeaponMarker(devAssetBindings_.meshCatalog(),operatorGrip_);
            if (!devMeshResources_.contains(operatorGrip_.weaponAsset)) operatorWeaponMarker_.reset();
            if (!operatorWeaponMarker_)
                novacore::core::logWarning("match","Operator M4 or selected grip unavailable: " + operatorGrip_.weaponSocket);
            neutralOperatorGrip_ = operatorGrip_;
            neutralOperatorGrip_.translation = {};
            neutralOperatorGrip_.rotationDegrees = {};
            customOperatorGrip_ = operatorGrip_.handJoint != "socket_hand_r" || operatorGrip_.weaponSocket != "socket_grip_r"
                || operatorGrip_.translation.lengthSquared() != 0 || operatorGrip_.rotationDegrees.lengthSquared() != 0;
        }
        if (privateMap_) {
            facilityMatch_ = std::make_unique<net::FacilityMatchClient>(
                net::MatchRules{*privateMap_, net::MatchMode::TeamDeathmatch, 2, 20, 5 * 60 * 60});
        } else {
            const auto endpoint = novacore::net::DatagramEndpoint::parse(options_.matchHost, options_.localMatchPort);
            if (!endpoint) throw std::runtime_error("Invalid match host");
            facilityMatch_ = std::make_unique<net::FacilityMatchClient>(*endpoint);
            if (!options_.profileMatch && !options_.matchCombatCheck) {
                facilityMatch_->verifyServer(options_.joinRound);
                facilityMatch_->enableRematch();
            }
        }
        audio_.resetEvents();
    }
    const auto oldSlot = facilityMatch_->slot();
    const auto oldState = facilityMatch_->authoritative().players[oldSlot];
    const auto& before = facilityMatch_->authoritative();
    const auto oldTick = before.tick;
    const auto oldPhase = before.phase;
    if (oldPhase == net::MatchPhase::Finished) {
        // A replay and the next fixture are mutually exclusive. Consume
        // the input edge before the next spawn. Escape stays with the menu.
        if (command.jumpPressed && facilityMatch_->rematchAvailable() && facilityMatch_->series())
            facilityMatch_->setNextRoundReady(!facilityMatch_->nextRoundReady());
        else if (command.reloadPressed && facilityMatch_->rematchAvailable())
            facilityMatch_->setRematchReady(!facilityMatch_->rematchReady());
        command = {};
    }
    const auto oldWeapon = facilityMatch_->predicted().weapon;
    auto clientTimer = measureMatchPhase(matchProfile_.cpu.clientTickMs);
    const auto previousFeet = facilityMatch_->predicted().movement.position;
    dev::GreyboxCollisionResult predictedSweep{};
    try {
        facilityMatch_->tick(command, remotePlayback_.observedTick(), &predictedSweep);
    } catch (const std::runtime_error& error) {
        if (privateMap_ || options_.profileMatch || options_.matchCombatCheck || options_.runPrivateMatchSmoke) throw;
        novacore::core::logWarning("match", error.what());
        menu_.showServerFailure(options_.matchHost, options_.localMatchPort, facilityMatch_->connectionStatus());
        leaveFacilityMatch();
        return;
    }
    clientTimer.finish();
    const auto& snapshot = facilityMatch_->authoritative();
    const auto& confirmed = snapshot.players[facilityMatch_->slot()];
    const bool continuingLife = oldPhase == net::MatchPhase::Playing && snapshot.phase == net::MatchPhase::Playing &&
        snapshot.tick >= oldTick && confirmed.spawnTick == oldState.spawnTick && !confirmed.health.eliminated;
    const bool sameLocalLife = continuingLife && oldSlot == facilityMatch_->slot() && !oldState.health.eliminated;
    const bool showConfirmation = sameLocalLife && facilityMatch_->connectionStatus() != "reconnecting";
    if (!showConfirmation) {
        confirmedHitUntil_ = 0;
        confirmedEliminationUntil_ = 0;
    }
    if (facilityMatch_->negotiatedWorld()) syncMatchMap(snapshot.rules.map);
    // The local ECS mirror can outlive a round or retain a frozen dead
    // player's cue. Never edit the acknowledged or predicted movement here.
    const auto clearLocalStep = [&] {
        if (auto* local = world_.getComponent<movement::PlayerMovementState>(localPlayerEntity_))
            movement::clearStepCue(local->tech);
    };
    if (snapshot.phase == net::MatchPhase::Waiting) {
        clearLocalStep();
        cameraTravel_ = {};
        if (oldPhase == net::MatchPhase::Finished) {
            lobbyMapConfirmed_ = false;
            matchDeployment_ = {};
            predictedMatchShot_.reset();
            audio_.resetEvents();
            gameplayInputBuffer_.clear();
        }
        return;
    }
    auto presentationTimer = measureMatchPhase(matchProfile_.cpu.tickPresentationMs);
    const bool roundStarted = oldPhase == net::MatchPhase::Waiting || snapshot.tick < oldTick;
    if (roundStarted) {
        remotePoseSeconds_ = 0;
        remotePlayback_ = {};
        for (auto& visual : remoteMatchVisuals_) {
            visual.observed = false;
            visual.poseReady = false;
            visual.cadence = {};
        }
    }
    const auto& actor = facilityMatch_->predicted();
    const auto& motion = actor.movement;
    if (sameLocalLife) {
        cameraTravel_.confirm(predictedSweep, previousFeet, motion, true);
        supportWall_ = player::confirmedSupportWall(greyboxWorld_, predictedSweep, motion);
    } else {
        cameraTravel_ = {};
    }
    if (!player::mirrorLocalPlayer(world_, localPlayerEntity_, motion, actor.view, actor.weapon, actor.health)) {
        throw std::runtime_error("Local match player no longer has a complete presentation state");
    }
    if (snapshot.phase != net::MatchPhase::Playing || confirmed.health.eliminated || actor.health.eliminated)
        clearLocalStep();
    const bool resetPose = roundStarted || (oldState.health.eliminated && !actor.health.eliminated);
    // Two accepted snapshots can straddle the entire eliminated interval.
    // A new life must not inherit the previous weapon kick or reload blend.
    if (resetPose || oldSlot != facilityMatch_->slot() || oldState.spawnTick != confirmed.spawnTick) {
        player::resetCameraRig(cameraRig_);
        player::resetCharacterAnimation(characterAnimation_);
    }
    const auto camera = cameraTravel_.updateRig(cameraRig_,{motion.position,motion.velocity,motion.mode,
        actor.view,actor.weapon,command.adsHeld,command.sprintHeld,command.tacticalSprintHeld,motion.crouchFraction,
        1.0F/60.0F,settings_.gameplay.screenShakeScale,motion.wallRunNormal,
        predictedSweep.swept && motion.landedThisTick ? motion.lastLandingSpeed : 0.0F}, settings_.video.reducedMotion);
    const auto facing = player::viewVectors(actor.view);
    player::CharacterAnimationInput animation{motion.velocity,motion.mode,motion.tech,actor.weapon,
        camera.speed01,camera.rollDegrees,0.0F,1.0F/60.0F,motion.hasWallRunContact && predictedSweep.nearWallRunSurface,command.adsHeld,
        command.sprintHeld,command.tacticalSprintHeld,motion.crouched,facing.horizontalForward,facing.horizontalRight};
    animation.landingSpeed = predictedSweep.swept && motion.landedThisTick ? motion.lastLandingSpeed : 0.0F;
    animation.aimPitchDegrees = actor.view.pitchDegrees;
    animation.mantleProgress01 = std::clamp(
        motion.mantleProgressSeconds / std::max(.001F, movement_.tuning().mantleDurationSeconds), 0.0F, 1.0F);
    const auto fire = presentMatchWeapon(predictedMatchShot_, oldWeapon, actor.weapon, command, {
        .simulated = predictedSweep.swept,
        .sameLife = sameLocalLife,
        .canShowFlash = snapshot.phase == net::MatchPhase::Playing && !actor.health.eliminated});
    animation.weaponFired = fire.fired;
    latestCharacterAnimationFrame_ = player::updateCharacterAnimation(
        characterAnimation_, animation, motion, movement_.tuning());
    hasCharacterAnimationFrame_ = true;
    pendingAnimationSeconds_ += 1.0F/60.0F;
    const bool newHit = showConfirmation && confirmed.hits > oldState.hits;
    const bool newElimination = showConfirmation && confirmed.score > oldState.score;
    if (newHit) confirmedHitUntil_ = snapshot.tick + hitCueTicks;
    if (newElimination) confirmedEliminationUntil_ = snapshot.tick + eliminationCueTicks;
    const auto weaponClass = actor.weapon.weaponId == "ar_01" ? weapons::WeaponClass::AssaultRifle
                                                             : weapons::WeaponClass::Sidearm;
    audio::TickAudio tickAudio{command.tick, fire, weaponClass, command.fireHeld, newHit, newElimination, &motion,
        std::span(latestCharacterAnimationFrame_.events).first(latestCharacterAnimationFrame_.eventCount)};
    filterMatchMotionAudio(tickAudio, predictedSweep.swept);
    const auto queued = audio_.onTick(tickAudio);
    if (options_.matchCombatCheck && newHit) {
        const auto cue = newElimination ? audio::Cue::Elimination : audio::Cue::Hit;
        auto& trace = options_.aureliaDuelCheck ? renderWorkCapture_.matchTrace() : std::cout;
        trace << "MATCH_FEEDBACK tick=" << snapshot.tick << " hits=" << confirmed.hits
                  << " score=" << confirmed.score << " eliminated_target=" << newElimination
                  << " audio_queued=" << queued.test(static_cast<std::size_t>(cue)) << '\n';
    }
}

static float remoteShotAge(std::uint32_t tick, std::uint32_t fireTick) {
    return fireTick ? static_cast<float>(tick - fireTick) / 60.F : 1.F;
}

void GameApp::updateRemoteMatchPoses(float deltaSeconds, const novacore::render::RenderCamera3D& camera, float aspect) {
    auto timer = measureMatchPhase(matchProfile_.cpu.remoteUpdateMs);
    const auto& snapshot = facilityMatch_->authoritative();
    if (snapshot.phase == net::MatchPhase::Waiting) return;
    const float elapsed = std::isfinite(deltaSeconds) ? std::clamp(deltaSeconds, 0.0F, 0.1F) : 0.0F;
    remotePoseSeconds_ += elapsed;
    remotePlayback_.advance(snapshot, elapsed);
    const auto forward = player::viewVectors({camera.yawDegrees, camera.pitchDegrees}).forward;
    const float slope = std::tan(camera.verticalFovDegrees * 0.00872664626F) * std::hypot(aspect, 1.0F);
    const float coneCos = 1.0F / std::hypot(1.0F, slope);
    const float coneSin = slope * coneCos;
    for (unsigned slot = 0; slot < 2 * snapshot.rules.teamSize; ++slot) {
        auto& visual = remoteMatchVisuals_[slot];
        if (slot == facilityMatch_->slot()) {
            visual.observed = false;
            continue;
        }
        const auto& other = snapshot.players[slot];
        if (other.health.eliminated) {
            visual.observed = false;
            continue;
        }
        const bool sidearm = other.weapon.weaponId == "sidearm_01";
        if (!visual.observed || visual.spawnTick != other.spawnTick) {
            player::resetCharacterAnimation(visual.animation);
            visual.fireTick = visual.presentedFireTick = 0;
            visual.immediatePose = true;
            visual.poseReady = false;
            visual.elapsed = 0.0F;
        } else if (visual.sidearm != sidearm) {
            // A partly used weapon can become active without firing a shot.
            visual.fireTick = visual.presentedFireTick = 0;
            visual.animation.shotStart = {};
            visual.immediatePose = true;
        } else if (other.weapon.shotIndex > visual.shotIndex) {
            // Consume each new rifle marker before camera and cadence culling.
            if (!sidearm) player::recordObservedRifleShot(
                visual.animation, remoteShotAge(snapshot.tick, visual.fireTick));
            visual.fireTick = snapshot.tick;
            visual.immediatePose = true;
        }
        visual.observed = true;
        visual.sidearm = sidearm;
        visual.spawnTick = other.spawnTick;
        visual.shotIndex = other.weapon.shotIndex;

        const auto root = remotePlayback_.sample(slot);
        const auto offset = root.position + novacore::math::Vec3{0, 0.9F, 0} - camera.position;
        if (!camera.enabled || !operatorInCameraCone(offset, forward, camera.farPlane, coneCos, coneSin)) {
            visual.immediatePose = true;
            continue;
        }
        const bool nearby = offset.lengthSquared() <= 30 * 30;
        updateRemoteMatchOperator(slot, other, snapshot.tick, elapsed, nearby);
    }
}

void GameApp::updateRemoteMatchOperator(unsigned slot, const net::Duelist& other, std::uint32_t tick,
                                       float deltaSeconds, bool nearby) {
    auto& visual = remoteMatchVisuals_[slot];
    visual.elapsed += deltaSeconds;
    if (!visual.cadence.takeSample(remotePoseSeconds_, slot, nearby, visual.immediatePose)) return;
    const float elapsed = std::min(visual.elapsed, 0.1F);
    visual.elapsed = 0.0F;
    auto poseTimer = measureMatchPhase(matchProfile_.cpu.remotePoseMs);
    if (!visual.animator) registerMatchOperator(slot);
    auto& animator = *visual.animator;
    const auto& motion = other.movement;
    const auto forward = player::viewVectors(other.view);
    player::CharacterAnimationInput input{};
    input.velocity = motion.velocity;
    input.movementMode = motion.mode;
    input.movementTech = motion.tech;
    input.weapon = other.weapon;
    input.useObservedShotAge = true;
    input.weapon.timeSinceLastShotSeconds = remoteShotAge(tick, visual.fireTick);
    input.speed01 = std::clamp(player::cameraRigHorizontalSpeed(motion.velocity) /
        movement_.tuning().tacticalSprintSpeed, 0.0F, 1.0F);
    input.fixedDeltaSeconds = elapsed;
    input.hasWallRunContact = motion.hasWallRunContact;
    input.adsHeld = other.weapon.adsAlpha > 0.5F;
    if (options_.projectRifleReady && !options_.a1MatchPresentation && !visual.sidearm)
        player::prepareObservedRifleAds(visual.animation, input);
    input.sprintHeld = input.speed01 > 0.7F;
    input.crouchHeld = motion.crouched;
    input.facingForward = forward.horizontalForward;
    input.facingRight = forward.horizontalRight;
    input.aimPitchDegrees = other.view.pitchDegrees;
    input.weaponFired = visual.fireTick > visual.presentedFireTick && tick - visual.fireTick <= 6;
    visual.presentedFireTick = visual.fireTick;
    const auto pose = player::updateObservedCharacterAnimation(
        visual.animation, input, motion, movement_.tuning(),
        physicsProps_ ? physicsProps_->collisionWorld() : staticCollision_, remotePlayback_.sample(slot).position);
    std::optional<dev::FirstPersonPresentation> presentation;
    bool skinned = false;
    const player::PlayerSkeletalAnimator::AbortUnskinnedSample abortOnExit{animator};
    if (options_.a1MatchPresentation) {
        const auto root = remotePlayback_.sample(slot);
        if (!animator.samplePose(pose, elapsed, {}, player::PlayerGripPose::Standard,
                                 player::ObserverGaitRoot{root.position, root.yaw})) return;
        novacore::animation::Mat4 mount;
        if (!animator.socketTransform("socket_field_ready", mount)) throw std::runtime_error("Missing A1 spine equipment socket");
        dev::DevRangeRenderSceneDesc desc{};
        desc.meshCatalog = &devAssetBindings_.meshCatalog();
        desc.player.view = other.view;
        desc.player.animation = pose;
        desc.player.weapon = input.weapon;
        desc.player.activeWeaponClass = visual.sidearm ? weapons::WeaponClass::Sidearm : weapons::WeaponClass::AssaultRifle;
        desc.player.adsAlpha = other.weapon.adsAlpha;
        if (visual.fireTick && input.weapon.timeSinceLastShotSeconds < 0.115F)
            desc.player.shotFeedback = dev::FirstPersonShotFeedback{input.weapon.weaponId, input.weapon.shotIndex};
        presentation = dev::evaluateA1ObserverEquipment(desc, mount, visual.sidearm);
        if (!presentation->rightGripWorld || !presentation->leftGripWorld) throw std::runtime_error("Missing A1 equipment grip sockets");
        player::PlayerHandTargets targets{player::firstPersonAttachmentMatrix(presentation->rig.arms),
            *presentation->rightGripWorld, *presentation->leftGripWorld};
        player::applyTraversalContacts(targets, pose, input.weapon);
        poseTimer.finish();
        auto timer = measureMatchPhase(matchProfile_.cpu.remoteSkinMs);
        skinned = animator.skinPose(&targets, skinningOutput());
        if (options_.matchCombatCheck && (visual.immediatePose || animator.stats().sampledFrameCount % 30 == 0)) {
            const auto& stats = animator.stats();
            std::cout << "MATCH_A1_POSE slot=" << slot << " tick=" << tick << " clip=" << stats.currentClip
                      << " equipment=" << presentation->weaponAssetId << " right_m=" << stats.handConstraints.residualMeters[0]
                      << " left_m=" << stats.handConstraints.residualMeters[1] << " constrained=" << stats.constrainedFrameCount << '\n';
        }
    } else if (options_.projectRifleReady) {
        // Cache the deformed vertices and weapon in the same local frame.
        // The interpolated remote root places both together when rendered.
        const bool rifle = !visual.sidearm;
        auto observerPose = pose;
        observerPose.upperBodyAlpha = 0.0F;
        const float ads = rifle ? observerPose.adsAlpha : other.weapon.adsAlpha;
        const player::ProjectRifleAim aim{ads,
            other.view.pitchDegrees + player::projectRootWeight(observerPose) * observerPose.thirdPersonBodyPitchDegrees, 0.0F};
        const auto grip = visual.sidearm ? player::PlayerGripPose::Sidearm : player::PlayerGripPose::RifleSupport;
        if (!animator.samplePose(observerPose, elapsed, aim, grip)) return;
        novacore::animation::Mat4 eye, mount;
        if (!animator.socketTransform("socket_fps_eye", eye) ||
            (rifle && !animator.socketTransform("socket_rifle_ready", mount))) return;

        dev::DevRangeRenderSceneDesc desc{};
        desc.projectFPSPreview = true;
        desc.projectRifleReady = rifle;
        desc.useHandConstraints = true;
        desc.meshCatalog = &devAssetBindings_.meshCatalog();
        auto& state = desc.player;
        state.view.pitchDegrees = other.view.pitchDegrees;
        state.cameraView = state.view;
        state.animation = observerPose;
        state.hasAnimationFrame = true;
        state.hasCameraRig = true;
        state.hasMovementState = true;
        state.hasWallRunContact = input.hasWallRunContact;
        state.speed01 = input.speed01;
        state.movementMode = input.movementMode;
        state.activeWeaponId = other.weapon.weaponId;
        state.activeWeaponClass = rifle ? weapons::WeaponClass::AssaultRifle : weapons::WeaponClass::Sidearm;
        state.weapon = input.weapon;
        state.adsAlpha = ads;
        state.weapon.adsAlpha = ads;
        if (visual.fireTick != 0 && input.weapon.timeSinceLastShotSeconds < 0.115F) {
            state.shotFeedback = dev::FirstPersonShotFeedback{input.weapon.weaponId, input.weapon.shotIndex};
        }
        if (rifle) {
            state.rifleReadyMount = mount;
            state.rifleIdleCarryWeight = animator.rifleIdleCarryWeight();
        }
        state.cameraPosition = novacore::animation::transformPoint(
            player::firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(state)),
            novacore::animation::matrixTranslation(eye));

        const auto shown = remotePlayback_.sample(slot);
        const auto root = player::firstPersonAttachmentMatrix({.position = shown.position, .yawDegrees = shown.yaw});
        desc.rifleObstacles = {physicsProps_ ? &physicsProps_->collisionWorld() : &staticCollision_, root};
        presentation = dev::evaluateFirstPersonPresentation(desc);
        if (!presentation->rightGripWorld || !presentation->leftGripWorld) return;
        player::PlayerHandTargets targets{
            player::firstPersonAttachmentMatrix(presentation->rig.arms),
            *presentation->rightGripWorld, *presentation->leftGripWorld, {},
            presentation->weaponAssetId == dev::kProjectReadyWeaponAssetId, presentation->projectSupportRelease};
        player::applyTraversalContacts(targets, pose, rifle ? state.weapon : input.weapon);
        animator.fitGroundedFeet(observerPose, motion.mode, physicsProps_ ? physicsProps_->collisionWorld() : staticCollision_,
            shown.position, novacore::animation::multiply(root, targets.armsWorld));
        animator.fitRifleShoulders(presentation->rifleClearance);
        poseTimer.finish();
        auto timer = measureMatchPhase(matchProfile_.cpu.remoteSkinMs);
        skinned = animator.skinPose(&targets, skinningOutput());
    } else {
        if (!animator.samplePose(pose, elapsed)) return;
        poseTimer.finish();
        auto timer = measureMatchPhase(matchProfile_.cpu.remoteSkinMs);
        skinned = animator.skinPose(nullptr, skinningOutput());
    }
    if (!skinned) return;
    visual.operatorHand.reset();
    visual.clipCorrection = operatorGrip_.clip.empty() || operatorGrip_.clip == animator.stats().currentClip;
    const bool changedBinding = operatorGrip_.handJoint != "socket_hand_r" || operatorGrip_.weaponSocket != "socket_grip_r";
    if (operatorWeaponMarker_ && !options_.a1MatchPresentation && !visual.sidearm &&
        (!options_.projectRifleReady || (customOperatorGrip_ && (visual.clipCorrection || changedBinding)))) {
        novacore::animation::Mat4 hand;
        if (animator.socketTransform(operatorGrip_.handJoint,hand)) visual.operatorHand = hand;
        else {
            const auto index = novacore::animation::findJoint(animator.skeleton(),operatorGrip_.handJoint);
            const auto* pose = animator.globalPose();
            if (index && pose && *index < pose->joints.size()) visual.operatorHand = pose->joints[*index];
            else {
                novacore::core::logWarning("match","Unknown operator hand: " + operatorGrip_.handJoint);
                operatorWeaponMarker_.reset();
            }
        }
    }
    auto uploadTimer = measureMatchPhase(matchProfile_.cpu.remoteUploadMs);
    if (!submitActorMesh(animator, player::PlayerMeshPart::Primary, visual.mesh, false)) return;
    uploadTimer.finish();
    visual.presentation = std::move(presentation);
    visual.firePose = pose.fireAlpha > 0.01F && visual.fireTick != 0;
    visual.poseReady = true;
    visual.immediatePose = false;
    if (options_.profileMatch) {
        auto& metrics = matchProfile_.cpu;
        ++metrics.remotePoseUpdates;
        metrics.updatedRemotes[slot] = true;
    }
}

GameApp::MatchCombatFrame GameApp::drawFacilityMatch(novacore::render::RenderFrameInfo& frame) {
    MatchCombatFrame combat{};
    const auto& snapshot = facilityMatch_->authoritative();
    const auto index = facilityMatch_->slot();
    const auto& me = snapshot.players[index];
    const auto team = index % 2;
    const auto ownScore = snapshot.teamScores[team];
    const auto otherScore = snapshot.teamScores[1-team];
    const auto& predicted = facilityMatch_->predicted();
    auto hudTimer = measureMatchPhase(matchProfile_.cpu.hudMs);
    ui::UiCanvas hud;
    hud.beginFrame();
    if (snapshot.phase == net::MatchPhase::Waiting && !lobbyMapConfirmed_ && !facilityMatch_->isPrivateMatch()) {
        const auto map = displayedMatchWorld_ ? std::string_view(net::matchMapName(snapshot.rules.map)) : std::string_view{};
        unsigned prepared = 0;
        const unsigned total = 2 * snapshot.rules.teamSize;
        for (unsigned slot = 0; slot < total; ++slot)
            if (slot != index && remoteMatchVisuals_[slot].resourcesPrepared) ++prepared;
        ui::drawMatchLoading(hud, map, renderer_.meshResourceStats().pendingUploadResources,
                             prepared, total ? total - 1 : 0, settings_.video.hudScale);
        hud.appendToRenderFrame(frame);
        return combat;
    }
    const auto* definition = weapons_.findWeapon(predicted.weapon.weaponId);
    ui::MatchHudState hudState;
    hudState.waiting = snapshot.phase == net::MatchPhase::Waiting;
    hudState.finished = snapshot.phase == net::MatchPhase::Finished;
    hudState.rematch = facilityMatch_->rematchAvailable();
    hudState.rematchReady = facilityMatch_->rematchReady();
    if (const auto series = facilityMatch_->series(); series &&
        (hudState.waiting || hudState.finished || snapshot.remaining <= 15 * 60)) {
        constexpr std::array names{"OUTER FACILITY", "DEV RANGE", "HELION", "NYSA-3", "AURELIA"};
        const auto& next = series->next;
        const auto size = std::to_string(next.teamSize);
        const auto mode = next.mode == net::MatchMode::Duel ? std::string("DUEL") : "TDM " + size + "V" + size;
        hudState.seriesRound = "SERIES " + std::to_string(series->index) + " / " + std::to_string(series->count)
                             + "   " + names.at(static_cast<unsigned>(snapshot.rules.map));
        hudState.nextMatch = std::string(names.at(static_cast<unsigned>(next.map))) + "   " + mode + "   "
                           + std::to_string(next.scoreLimit) + " PTS   " + std::to_string(next.durationTicks / 60) + " SEC";
        hudState.nextReady = facilityMatch_->nextRoundReady();
        hudState.nextCapacity = 2 * next.teamSize;
        hudState.nextVotes = series->nextVotes;
        hudState.replayVotes = series->replayVotes;
        hudState.participants = series->humans;
    }
    if (hudState.rematch && hudState.seriesRound.empty()) {
        if (const auto count = facilityMatch_->population()) {
            hudState.participants = count->humans;
            hudState.consents = count->ready;
            hudState.bots = count->bots;
        }
    }
    hudState.interrupted = snapshot.interrupted;
    hudState.eliminated = me.health.eliminated;
    hudState.teamMode = snapshot.rules.mode == net::MatchMode::TeamDeathmatch;
    hudState.reloading = predicted.weapon.reloading;
    hudState.showHitMarkers = settings_.gameplay.showHitMarkers;
    hudState.reducedMotion = settings_.video.reducedMotion || settings_.gameplay.screenShakeScale <= 0.0F;
    hudState.ownScore = ownScore;
    hudState.enemyScore = otherScore;
    hudState.scoreLimit = snapshot.rules.scoreLimit;
    hudState.teamSize = snapshot.rules.teamSize;
    hudState.secondsRemaining = (snapshot.remaining + 59) / 60;
    hudState.respawnSeconds = (me.respawn + 59) / 60;
    hudState.ammo = predicted.weapon.ammoInMagazine;
    hudState.magazineSize = definition ? definition->magazineSize : 0;
    hudState.weaponId = predicted.weapon.weaponId;
    hudState.weaponName = definition ? definition->displayName : predicted.weapon.weaponId;
    if (options_.a1MatchPresentation && predicted.weapon.weaponId == "ar_01") {
        hudState.weaponName = "Vesper";
    }
    if (predicted.movement.mode == movement::MovementMode::Sliding) {
        hudState.movement = "SLIDE";
    } else if (predicted.movement.mode == movement::MovementMode::WallRunning) {
        hudState.movement = "WALL RUN";
    }
    hudState.health = me.health.health;
    hudState.maxHealth = me.health.maxHealth;
    hudState.reloadProgress = predicted.weapon.reloadProgress;
    hudState.hitRemaining = snapshot.tick < confirmedHitUntil_
        ? static_cast<float>(confirmedHitUntil_ - snapshot.tick) / hitCueTicks : 0.0F;
    hudState.eliminationRemaining = snapshot.tick < confirmedEliminationUntil_
        ? static_cast<float>(confirmedEliminationUntil_ - snapshot.tick) / eliminationCueTicks : 0.0F;
    const bool markerAlignedSight = (usesProjectRig() && options_.projectRifleReady) ||
        (options_.a1MatchPresentation && predicted.weapon.weaponId == "ar_01");
    hudState.physicalSightWeight = markerAlignedSight
        ? player::projectRifleAimWeight(cameraRig_.adsAlpha) : 0.0F;
    hudState.safeArea = settings_.video.menuSafeArea;
    ui::drawMatchHud(hud, hudState, settings_.video.hudScale);
    if (facilityMatch_->connectionStatus() == "reconnecting") {
        constexpr std::string_view message = "CONNECTION LOST   /   RECOVERING YOUR SEAT...";
        const auto width = ui::UiCanvas::measureText(message, 1.4F).width * settings_.video.hudScale;
        hud.shadowedText(640.F - width * .5F, 146.F, 1.4F, {1.F,.82F,.32F,1.F}, std::string(message));
    }
    if (const auto count = facilityMatch_->population(); count && !hudState.finished) {
        const auto top = 16.F + (1.F - std::clamp(hudState.safeArea, .80F, 1.F)) * 360.F;
        const float scale = std::max(1.F, settings_.video.hudScale);
        std::string label = hudState.teamMode ? "TDM" : "DUEL";
        label += "   /   " + std::to_string(count->humans) + (count->humans == 1 ? " PLAYER" : " PLAYERS");
        label += "   /   " + std::to_string(count->bots) + (count->bots == 1 ? " BOT" : " BOTS");
        if (count->ready < count->humans)
            label += "   /   " + std::to_string(count->humans - count->ready) + " LOADING";
        const auto width = ui::UiCanvas::measureText(label, 1.15F).width * settings_.video.hudScale;
        hud.shadowedText(640.F - width * .5F, top + 24.F + 32.F * scale, 1.15F, {.9F,.96F,1.F,1.F}, label);
    }
    if (!hudState.waiting && !hudState.finished && !hudState.eliminated && !devConsole_.isOpen() && !menu_.debugOverlayEnabled()) {
        std::array<novacore::math::Vec3,net::maxMatchPlayers / 2> teammates{};
        std::size_t count = 0;
        for (unsigned ally = team; ally < 2 * snapshot.rules.teamSize; ally += 2) {
            if (ally != index && !snapshot.players[ally].health.eliminated) {
                teammates[count++] = snapshot.players[ally].movement.position;
            }
        }
        ui::drawCombatMap(hud, greyboxWorld_, predicted.movement.position, predicted.view.yawDegrees,
                          hudState.safeArea, std::span(teammates).first(count));
    }
    if (hudState.waiting) {
        hud.appendToRenderFrame(frame);
        return combat;
    }
    hudTimer.finish();
    auto sceneTimer = measureMatchPhase(matchProfile_.cpu.remoteSceneMs);
    for (unsigned i = 0; i < 2 * snapshot.rules.teamSize; ++i) {
        if (i == index) continue;
        const auto& other = snapshot.players[i];
        if (other.health.eliminated) continue;
        // The abandoned step can stay visible after its owner's mesh
        // leaves the frustum or skips a pose sample.
        if (snapshot.phase == net::MatchPhase::Playing)
            dev::appendHoloStep(frame, other.movement.tech, remotePlayback_.stepOffsetSeconds(i));
        const auto& visual = remoteMatchVisuals_[i];
        if (!visual.poseReady) continue;
        const auto shown = remotePlayback_.sample(i);
        const auto position = shown.position;
        const float heightScale = 1.0F - 0.28F * shown.crouch;
        const player::FirstPersonRigAttachment root{.position = position, .yawDegrees = shown.yaw};
        const auto color = i % 2 == team ? std::array{0.35F,0.65F,0.90F,1.0F} :
            std::array{0.85F,0.52F,0.36F,1.0F};
        if (visual.presentation) {
            const auto& presentation = *visual.presentation;
            frame.worldMeshes.push_back(observerMesh(visual.mesh, options_.a1MatchPresentation ? dev::kA1ObserverAssetId : dev::kProjectObserverAssetId,
                                                     presentation.rig.arms, root, color));
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
            frame.worldMeshes.back().geometryLodHeightMeters = 1.80F * heightScale;
#endif
            const auto custom = visual.operatorHand && operatorWeaponMarker_ ? dev::mountedOperatorWeapon(*visual.operatorHand,presentation.rig.arms,
                *operatorWeaponMarker_,visual.clipCorrection ? operatorGrip_ : neutralOperatorGrip_) : std::nullopt;
            const auto heldId = custom ? std::string_view(operatorGrip_.weaponAsset) : presentation.weaponAssetId;
            if (const auto weapon = devMeshResources_.find(std::string(heldId));
                weapon != devMeshResources_.end()) {
                frame.worldMeshes.push_back(observerMesh(weapon->second, heldId, custom.value_or(presentation.rig.weapon), root, presentation.weaponColor));
                if (options_.matchCombatCheck && frame.camera3D.enabled) {
                    // Measure the raised rifle at chest height. Waist-high
                    // cover hides the capsule centre even while aiming over it.
                    const auto offset = position + novacore::math::Vec3{0, 1.38F * heightScale, 0} - frame.camera3D.position;
                    const float length = std::sqrt(offset.lengthSquared());
                    const auto facing = player::viewVectors({frame.camera3D.yawDegrees, frame.camera3D.pitchDegrees});
                    const float depth = offset.x*facing.forward.x + offset.y*facing.forward.y + offset.z*facing.forward.z;
                    const float right = offset.x*facing.horizontalRight.x + offset.z*facing.horizontalRight.z;
                    const float halfV = frame.camera3D.verticalFovDegrees * 0.00872664626F;
                    const auto backend = renderer_.backendFrameStats();
                    const float aspect = backend.swapchainHeight ? static_cast<float>(backend.swapchainWidth) / backend.swapchainHeight : 1.0F;
                    const bool inView = length > frame.camera3D.nearPlane && length < frame.camera3D.farPlane && depth > 0 &&
                        std::abs(right) <= depth * std::tan(halfV) * aspect &&
                        std::abs(offset.y / length - facing.forward.y) <= std::sin(halfV);
                    if (inView) {
                        weapons::ShotTraceResult ray{};
                        ray.origin = frame.camera3D.position;
                        ray.direction = offset * (1.0F / length);
                        ray.rangeMeters = length;
                        const dev::DevTargetRangeState emptyTargets{{}, 0, false};
                        const auto contact = dev::traceDevRangeShot(emptyTargets, ray, greyboxWorld_.primitives);
                        if (contact.distanceMeters >= length - 0.01F) {
                            combat.remoteBodyWeapon = true;
                            combat.blendedRoot |= (position - other.movement.position).lengthSquared() > 0.000001F;
                            combat.remoteFire |= visual.firePose;
                        }
                    }
                }
                if (!custom && heldId == dev::kProjectReadyWeaponAssetId) {
                    if (const auto trigger = devMeshResources_.find(std::string(dev::kProjectReadyTriggerResourceId));
                        trigger != devMeshResources_.end()) {
                        frame.worldMeshes.push_back(observerMesh(trigger->second, heldId,
                            presentation.rig.trigger.value_or(presentation.rig.weapon), root, presentation.weaponColor));
                    }
                    if (const auto magazine = devMeshResources_.find(std::string(dev::kProjectReadyMagazineResourceId));
                        magazine != devMeshResources_.end()) {
                        frame.worldMeshes.push_back(observerMesh(magazine->second, heldId,
                            presentation.rig.magazineMount(), root, presentation.weaponColor));
                    }
                }
            }
            continue;
        }
        const player::FirstPersonRigAttachment local{.scale = {0.92F, 0.92F * heightScale, 0.92F}};
        frame.worldMeshes.push_back(observerMesh(visual.mesh, dev::kLocalPlayerBodyAssetId, local, root, color));
        if (visual.operatorHand && operatorWeaponMarker_) {
            const auto held = dev::mountedOperatorWeapon(*visual.operatorHand,local,*operatorWeaponMarker_,
                visual.clipCorrection ? operatorGrip_ : neutralOperatorGrip_);
            if (held) frame.worldMeshes.push_back(observerMesh(devMeshResources_.at(operatorGrip_.weaponAsset),operatorGrip_.weaponAsset,
                *held, root, {1,1,1,1}));
        }
    }
    sceneTimer.finish();
    auto hudAppendTimer = measureMatchPhase(matchProfile_.cpu.hudMs);
    hud.appendToRenderFrame(frame);
    return combat;
}
}

#include "nemisis/input/InputBindings.hpp"
