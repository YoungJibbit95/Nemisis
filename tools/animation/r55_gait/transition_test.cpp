#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "../../../game/src/player/locomotion/TraversalContacts.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {
using namespace nemisis::player;
namespace dev = nemisis::dev;
namespace anim = novacore::animation;
namespace assets = novacore::assets;
using Mode = nemisis::movement::MovementMode;
using Vec = novacore::math::Vec3;
using anim::Mat4;
using novacore::math::length;

void check(bool ok, std::string_view message) {
    if (!ok) throw std::runtime_error(std::string(message));
}

assets::GltfMeshData readMesh(const std::filesystem::path& path) {
    assets::GltfMeshData mesh;
    check(assets::loadGltfMeshData(path, mesh).ok(), path.string());
    return mesh;
}

struct Fixture {
    assets::GltfMeshData arms, body, observer;
    novacore::render::MeshCatalog catalog;
    Vec sight;

    explicit Fixture(const std::filesystem::path& root)
        : arms(readMesh(root / "arms_ready.glb")), body(readMesh(root / "body_ready.glb")),
          observer(readMesh(root / "observer_ready.glb")) {
        assets::AssetRecord record;
        record.id = dev::kProjectReadyWeaponAssetId;
        record.kind = assets::AssetKind::Mesh;
        record.cookedPath = root / "iris_ready.glb";
        auto rifle = readMesh(record.cookedPath);
        const auto marker = std::ranges::find(rifle.nodeMarkers, "socket_ads_sight", &assets::GltfNodeMarker::name);
        check(marker != rifle.nodeMarkers.end(), "missing sight");
        sight = marker->worldPosition;
        assets::GltfAssetMetadata meta;
        meta.id = record.id;
        meta.exportPath = record.cookedPath;
        meta.scaleMeters = true;
        meta.runtimeUpAxis = "Y";
        meta.gameplayForwardAxis = "+Z";
        meta.license = "original_project_asset + CC BY 4.0";
        check(catalog.registerImportedGltfAsset(record, meta, std::move(rifle)).isValid(), "Iris catalog");
    }
};

struct Trace {
    std::string steps;
    float hip{}, stagger{}, slide{}, shoulder{}, catchDepth{}, carrySide{};
    float worstDrift{}, worstGrip{}, worstAxis{}, worstSight{};
    int planted{}, shots{}, sightSamples{};
};

// One piecewise-constant velocity command per 1/30 s. Subdivision tests
// animation time, without changing the route, initial foot or weapon timing.
Trace run(const Fixture& rig, bool local, int hz, int foot, float speed, int drawInterval = 1) {
    PlayerSkeletalAnimator actor;
    check(actor.initialize(local ? rig.arms : rig.observer, local ? &rig.body : nullptr), "rig binding");
    dev::DevRangeRenderSceneDesc scene{};
    scene.meshCatalog = &rig.catalog;
    scene.projectFPSPreview = scene.projectRifleReady = scene.useHandConstraints = true;
    auto& p = scene.player;
    p.hasAnimationFrame = p.hasCameraRig = p.hasMovementState = true;
    p.activeWeaponId = p.weapon.weaponId = "ar_01";
    p.activeWeaponClass = nemisis::weapons::WeaponClass::AssaultRifle;
    p.weapon.timeSinceLastShotSeconds = 1.F;
    const auto socket = [&](std::string_view name) {
        Mat4 result;
        check(actor.socketTransform(name, result), name);
        return result;
    };
    constexpr std::array joints{
        "ORG-spine",     "DEF-foot.L",        "DEF-foot.R", "ORG-shoulder.L",  "ORG-shoulder.R", "DEF-upper_arm.R",
        "DEF-forearm.R", "DEF-forearm.R.001", "DEF-hand.R", "DEF-upper_arm.L", "DEF-forearm.L",  "DEF-forearm.L.001",
        "DEF-hand.L",    "DEF-thigh.L",       "DEF-shin.L", "DEF-thigh.R",     "DEF-shin.R"};
    std::array<anim::JointIndex, joints.size()> ids{};
    for (size_t j = 0; j < ids.size(); ++j)
        ids[j] = anim::findJoint(actor.skeleton(), joints[j]).value();
    std::array<std::array<Vec, 3>, joints.size()> priorAxes{};
    CharacterAnimationState state{};
    state.locomotionPhase = foot * std::numbers::pi_v<float>;
    CameraRigState camera{};
    Trace trace;
    std::array<Vec, 2> anchors{};
    const float dt = 1.F / hz;
    for (int tick = 0; tick < 5 * hz; ++tick) {
        const int i = tick / (hz / 30);
        const float t = (tick + 1) * dt;
        Vec velocity{};
        if (i < 30)
            velocity.z = speed;
        else if (i < 36)
            velocity.z = speed * (35.5F - i) / 6.F;
        else if (i >= 60 && i < 72)
            velocity.x = i < 66 ? 4.F : -4.F;
        else if (i >= 72 && i < 102)
            velocity.z = speed;
        else if (i >= 102 && i < 120)
            velocity = {.6F, i < 111 ? 4.F : -7.F, 1.F};
        const auto ramp = [](float x) { return std::clamp(x * 5.F, 0.F, 1.F); };
        p.weapon.adsAlpha = i >= 40 && i < 59 ? std::min(ramp(t - 40.F / 30.F), ramp(59.F / 30.F - t)) : ramp(t - 4.4F);
        p.movementMode = i >= 90 && i < 102 ? Mode::Sliding : i >= 102 && i < 120 ? Mode::Airborne : Mode::Grounded;
        const bool fire = tick == hz * 5 / 3 || tick == hz * 14 / 3;
        p.weapon.shotIndex += fire;
        p.weapon.timeSinceLastShotSeconds = fire ? 0.F : p.weapon.timeSinceLastShotSeconds + dt;
        if (p.weapon.timeSinceLastShotSeconds < .115F)
            p.shotFeedback = dev::FirstPersonShotFeedback{"ar_01", p.weapon.shotIndex};
        else
            p.shotFeedback.reset();

        CharacterAnimationInput input{};
        input.velocity = velocity;
        input.fixedDeltaSeconds = dt;
        input.movementMode = p.movementMode;
        input.weapon = p.weapon;
        input.weaponFired = fire;
        input.adsHeld = p.weapon.adsAlpha > .5F;
        input.crouchHeld = (i >= 34 && i < 60) || p.movementMode == Mode::Sliding;
        input.sprintHeld = i < 30 || (i >= 72 && i < 90);
        input.facingRight = {-1, 0, 0};
        p.adsAlpha = p.weapon.adsAlpha;
        p.speed01 = std::clamp(std::hypot(velocity.x, velocity.z) / 8.6F, 0.F, 1.F);
        if (local) {
            input.landingSpeed = tick == 4 * hz ? 7.F : 0.F;
            const auto cam = updateCameraRig(camera, {.playerVelocity = velocity,
                                                      .movementMode = p.movementMode,
                                                      .weapon = p.weapon,
                                                      .adsHeld = input.adsHeld,
                                                      .sprintHeld = input.sprintHeld,
                                                      .crouchFraction = input.crouchHeld ? 1.F : 0.F,
                                                      .fixedDeltaSeconds = dt,
                                                      .landingSpeed = input.landingSpeed});
            p.adsAlpha = cam.adsAlpha;
            p.cameraRollDegrees = input.cameraRollDegrees = cam.rollDegrees;
            p.cameraView = cam.view;
            p.speed01 = cam.speed01;
        }
        input.speed01 = p.speed01;
        const float previous = state.locomotionPhase;
        auto& pose = p.animation;
        pose = updateCharacterAnimation(state, input);
        if (p.movementMode != Mode::Grounded || velocity.lengthSquared() == 0.F)
            check(previous == pose.gaitPhase, "step clock advanced with no ground travel");
        if (hasCharacterAnimationEvent(pose, CharacterAnimationEvent::FootstepLeft)) trace.steps += 'L';
        if (hasCharacterAnimationEvent(pose, CharacterAnimationEvent::FootstepRight)) trace.steps += 'R';
        trace.shots += hasCharacterAnimationEvent(pose, CharacterAnimationEvent::Fire);
        // A direction reversal brakes the moving body even at unchanged speed.
        if (tick + 1 == hz * 34 / 15) check(pose.step.braking > .75F, "missing reversal load");
        if ((tick + 1) % drawInterval) continue;
        pose.upperBodyAlpha = 0.F;
        const ProjectRifleAim aim{local ? projectWeaponChestFollowWeight(pose, p.adsAlpha, 0.F) : p.adsAlpha,
                                  projectRootWeight(pose) * pose.thirdPersonBodyPitchDegrees, 0};
        check(actor.samplePose(pose, dt * drawInterval, aim, PlayerGripPose::RifleSupport), "pose");
        const auto root = firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(p));
        p.cameraPosition = anim::transformPoint(root, anim::matrixTranslation(socket("socket_fps_eye")));
        if (local) p.cameraPosition.y += camera.airEyeOffset - camera.landingEyeOffset;
        p.rifleReadyMount = socket("socket_rifle_ready");
        p.rifleIdleCarryWeight = actor.rifleIdleCarryWeight();
        const auto held = dev::evaluateFirstPersonPresentation(scene);
        check(held.muzzleWorld && held.rightGripWorld && held.leftGripWorld, "missing weapon socket");
        auto neutral = scene;
        neutral.player.animation.step = {};
        const auto reference = dev::evaluateFirstPersonPresentation(neutral);
        check(reference.muzzleWorld.has_value(), "reference muzzle");
        for (const Vec axis : {Vec{1, 0, 0}, Vec{0, 1, 0}, Vec{0, 0, 1}})
            check(length(anim::transformDirection(*held.muzzleWorld, axis) -
                         anim::transformDirection(*reference.muzzleWorld, axis)) < 1.e-6F,
                  "muzzle turned");
        if (i >= 30 && i < 40) {
            const auto delta =
                anim::matrixTranslation(held.weaponWorld) - anim::matrixTranslation(reference.weaponWorld);
            trace.catchDepth = std::max(trace.catchDepth, length(delta));
        }
        if (p.weapon.adsAlpha == 1.F) {
            check(length(anim::matrixTranslation(held.weaponWorld) - anim::matrixTranslation(reference.weaponWorld)) <
                      1.e-6F,
                  "aim moved");
            if (p.weapon.timeSinceLastShotSeconds > .115F) {
                ++trace.sightSamples;
                trace.worstSight = std::max(trace.worstSight, length(anim::transformPoint(held.weaponWorld, rig.sight) -
                                                                     (p.cameraPosition + Vec{0, 0, .14F})));
            }
        }
        PlayerHandTargets targets{root, *held.rightGripWorld,      *held.leftGripWorld, {},
                                  true, held.projectSupportRelease};
        applyTraversalContacts(targets, pose, p.weapon);
        if (local) actor.fitElbowPolesToHands(targets);
        check(actor.skinPose(&targets, SkinningOutput::JointPalettes), "skin");
        check(!actor.jointPalette(PlayerMeshPart::Primary).empty() &&
                  (!local || !actor.jointPalette(PlayerMeshPart::Companion).empty()),
              "empty draw palette");
        const auto& solve = actor.stats().handConstraints;
        check(solve.reached[0] && solve.reached[1], "hand target unreachable");
        const auto point = [&](const Mat4& joint) {
            return anim::transformPoint(root, anim::matrixTranslation(joint));
        };
        const auto palmError = [&](const char* name, const Mat4& grip) {
            return length(point(socket(name)) - anim::matrixTranslation(grip));
        };
        trace.worstGrip = std::max(trace.worstGrip, palmError("socket_palm_r", *held.rightGripWorld));
        // A slide deliberately puts the support palm out on the ground.
        if (targets.slideAlpha == 0.F)
            trace.worstGrip = std::max(trace.worstGrip, palmError("socket_palm_l", *held.leftGripWorld));
        const auto& model = actor.globalPose()->joints;
        for (size_t j = 0; j < ids.size(); ++j) {
            const auto& joint = model[ids[j]];
            check(anim::isFinite(anim::matrixTranslation(joint)), joints[j]);
            for (int axis = 0; axis < 3; ++axis) {
                Vec v{joint.at(0, axis), joint.at(1, axis), joint.at(2, axis)};
                check(length(v) > 1.e-6F && anim::isFinite(v), joints[j]);
                v = v * (1.F / length(v));
                auto& prior = priorAxes[j][axis];
                if (tick) trace.worstAxis = std::max(trace.worstAxis, length(prior - v));
                prior = v;
            }
        }
        const std::array boots{point(model[ids[1]]), point(model[ids[2]])};
        if (tick + 1 == hz * 4 / 3) {
            trace.hip = point(model[ids[0]]).x;
            trace.stagger = boots[0].z - boots[1].z;
            trace.shoulder = model[ids[3]].at(2, 0);
            trace.carrySide =
                anim::matrixTranslation(held.weaponWorld).x - anim::matrixTranslation(reference.weaponWorld).x;
        }
        if (tick + 1 == hz * 10 / 3) trace.slide = boots[0].z - boots[1].z;
        if (t >= 4.09F && t <= 4.24F) {
            if (!trace.planted++) anchors = boots;
            for (int j = 0; j < 2; ++j)
                trace.worstDrift = std::max(trace.worstDrift, length(boots[j] - anchors[j]));
        }
    }
    const float axisDegrees = 2.F * std::asin(std::min(1.F, trace.worstAxis * .5F)) * 180.F / std::numbers::pi_v<float>;
    std::cout << (local ? "FP" : "TP") << " Hz=" << hz << " draw=" << hz / drawInterval << " seed=" << foot
              << " m/s=" << speed << " steps=" << trace.steps << " pelvis_mm=" << trace.hip * 1000
              << " stance_mm=" << trace.stagger * 1000 << " slide_mm=" << trace.slide * 1000
              << " catch_mm=" << trace.catchDepth * 1000 << " shoulder=" << trace.shoulder
              << " carry_mm=" << trace.carrySide * 1000 << " drift_mm=" << trace.worstDrift * 1000
              << " grip_mm=" << trace.worstGrip * 1000 << " ads_mm=" << trace.worstSight * 1000
              << " axis_deg=" << axisDegrees << '\n';
    check(trace.steps.size() >= 4 && trace.steps.find("LL") == std::string::npos &&
              trace.steps.find("RR") == std::string::npos,
          "strike order");
    check(trace.shots == 2, "fire markers");
    check(trace.planted >= 4 && trace.worstDrift < .002F, "landing");
    check(trace.worstGrip < .00101F && trace.sightSamples > 0 && trace.worstSight < .001F, "contact or sight");
    check(axisDegrees < 70.F * 30.F * drawInterval / hz, "abrupt axis change");
    return trace;
}
} // namespace

int main(int argc, char** argv) try {
    check(argc >= 2, "pass the path to the cooked Project FPS candidate");
    const Fixture rig(argv[1]);
    float leastFastCatch = 1.F;
    for (const auto speed : {8.6F, 6.2F}) {
        std::array<Trace, 2> reference{};
        for (int hz : {60, 30, 120})
            for (bool local : {true, false}) {
                std::array<Trace, 2> sample;
                for (int foot : {0, 1}) {
                    auto& result = sample[foot];
                    result = run(rig, local, hz, foot, speed);
                    if (speed == 8.6F)
                        leastFastCatch = std::min(leastFastCatch, result.catchDepth);
                    else
                        check(result.catchDepth > .015F && result.catchDepth + .004F < leastFastCatch,
                              "braking response");
                    if (hz == 60 && local) reference[foot] = result;
                    const auto& other = reference[foot];
                    check(result.steps == other.steps && result.stagger * other.stagger > 0 &&
                              result.slide * other.slide > 0 && result.hip * other.hip > 0,
                          "support mismatch between views or cadences");
                    if (!local && hz == 120) {
                        const auto skipped = run(rig, false, hz, foot, speed, 4);
                        check(skipped.steps == result.steps && std::abs(skipped.stagger - result.stagger) < .002F &&
                                  std::abs(skipped.slide - result.slide) < .002F &&
                                  std::abs(skipped.hip - result.hip) < .002F,
                              "missed draw changed supporting leg");
                    }
                }
                check(sample[0].stagger * sample[1].stagger < -.001F && sample[0].slide * sample[1].slide < -.04F &&
                          sample[0].hip * sample[1].hip < -.00001F && sample[0].carrySide * sample[1].carrySide < 0.F &&
                          std::abs(sample[0].shoulder - sample[1].shoulder) > .001F,
                      "foot choice not visible in pose");
            }
    }
} catch (const std::exception& error) {
    std::cerr << "Transition failed: " << error.what() << '\n';
    return 1;
}
