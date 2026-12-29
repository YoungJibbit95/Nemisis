#include "../game/src/player/FirstPersonElbow.hpp"
#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/player/PlayerHandConstraints.hpp"
#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/weapons/WeaponSimulation.hpp"
#include "nemisis/weapons/WeaponSystem.hpp"
#include "../game/src/dev/TraversalCheck.hpp"
#include "novacore/core/FixedStep.hpp"
#include "../game/src/player/locomotion/TraversalContacts.hpp"
#include "../game/src/player/locomotion/TraversalMotion.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace {
using namespace novacore;
using namespace nemisis::player;
int failures = 0;
void expect(bool condition, const char* message) {
    if (!condition) { ++failures; std::cerr << "FAIL: " << message << '\n'; }
}
float distance(math::Vec3 a, math::Vec3 b) { return std::sqrt((a - b).lengthSquared()); }
math::Vec3 unit(math::Vec3 value) { return value * (1.0F / std::sqrt(value.lengthSquared())); }
bool near(const animation::Mat4& a, const animation::Mat4& b) {
    for (std::size_t i = 0; i < a.values.size(); ++i) {
        if (!std::isfinite(a.values[i]) || !std::isfinite(b.values[i]) || std::abs(a.values[i] - b.values[i]) > 0.00001F) return false;
    }
    return true;
}
bool samePose(const animation::LocalPose& a, const animation::LocalPose& b) {
    if (a.joints.size() != b.joints.size()) return false;
    for (std::size_t i = 0; i < a.joints.size(); ++i) {
        if (!near(animation::matrixFromTransform(a.joints[i]), animation::matrixFromTransform(b.joints[i]))) return false;
    }
    return true;
}
bool sameGlobals(const animation::GlobalPose& a, const animation::GlobalPose& b) {
    if (a.joints.size() != b.joints.size()) return false;
    for (std::size_t i = 0; i < a.joints.size(); ++i) if (!near(a.joints[i], b.joints[i])) return false;
    return true;
}
float meshDifference(const assets::GltfMeshData& a, const assets::GltfMeshData& b) {
    if (a.primitives.size() != b.primitives.size()) return std::numeric_limits<float>::infinity();
    float maximum = 0;
    for (std::size_t p = 0; p < a.primitives.size(); ++p) {
        if (a.primitives[p].positions.size() != b.primitives[p].positions.size()) return std::numeric_limits<float>::infinity();
        for (std::size_t v = 0; v < a.primitives[p].positions.size(); ++v) maximum = std::max(maximum, distance(a.primitives[p].positions[v], b.primitives[p].positions[v]));
    }
    return maximum;
}
struct Fixture {
    assets::GltfMeshData mesh;
    assets::GltfAnimationAsset asset;
    PlayerHandConstraintRig rig;
    render::MeshCatalog catalog;
    render::Renderer renderer;
    nemisis::dev::MeshResourceLookup lookup;
    animation::Mat4 presentedWeaponWorld;
    bool initialize() {
        for (const auto& [id, path] : std::array{
                 std::pair{"chr_a1_fp_arms_01", "assets/export/gltf/characters/chr_a1_fp_arms_01.glb"},
                 std::pair{"wpn_a1_vesper_field_01", "assets/generated/studio/wpn_a1_vesper_field_01.glb"},
                 std::pair{"wpn_project_rifle_m4a1", "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb"},
                 std::pair{"wpn_project_smg_fr17", "assets/processed/normalized/project_assets/wpn_project_smg_fr17.glb"},
                 std::pair{"wpn_project_sidearm_glock19", "assets/processed/normalized/project_assets/wpn_project_sidearm_glock19.glb"}}) {
            assets::GltfMeshData imported;
            if (!assets::loadGltfMeshData(std::filesystem::path(NEMISIS_SOURCE_ROOT) / path, imported).ok()) return false;
            if (std::string_view(id) == "chr_a1_fp_arms_01") {
                std::erase_if(imported.primitives, [&](const auto& primitive) {
                    const auto node = std::ranges::find_if(imported.nodes, [&](const auto& value) {
                        return primitive.nodeIndex >= 0 && value.nodeIndex == static_cast<std::size_t>(primitive.nodeIndex);
                    });
                    return node != imported.nodes.end() && (node->name == "lod0_weapon_alignment_bar" || node->name == "lod1_blockout");
                });
                mesh = imported;
            }
            assets::AssetRecord record; record.id = id; record.kind = assets::AssetKind::Mesh; record.cookedPath = path;
            assets::GltfAssetMetadata metadata; metadata.id = id; metadata.exportPath = path;
            metadata.scaleMeters = true; metadata.runtimeUpAxis = "Y"; metadata.gameplayForwardAxis = "+Z";
            metadata.license = "original_project_asset";
            lookup.emplace(id, renderer.registerMeshResource(id, imported));
            if (!catalog.registerImportedGltfAsset(record, metadata, std::move(imported)).isValid()) return false;
        }
        return mesh.animationData && assets::buildGltfAnimationAsset(*mesh.animationData, 0U, asset).ok() &&
            buildPlayerHandConstraintRig(asset.skeleton, rig);
    }
    PlayerHandTargets targets(int index, float adsOverride = -1.0F, std::string_view weaponId = "ar_01") {
        nemisis::dev::DevRangeRenderSceneDesc desc;
        desc.meshResources = &lookup; desc.meshCatalog = &catalog; desc.useHandConstraints = true;
        auto& player = desc.player;
        player.activeWeaponId = weaponId;
        player.activeWeaponClass = weaponId == "smg_01" ? nemisis::weapons::WeaponClass::Smg :
                                                       nemisis::weapons::WeaponClass::AssaultRifle;
        player.hasCameraRig = true; player.hasAnimationFrame = true;
        player.cameraPosition = {3.0F, 1.65F, -2.0F};
        player.adsAlpha = std::array{0.0F, 1.0F, 0.65F, 0.2F}[index]; player.weapon.adsAlpha = player.adsAlpha;
        if (adsOverride >= 0.0F) player.weapon.adsAlpha = player.adsAlpha = adsOverride;
        if (index >= 2) {
            player.cameraView = {37.0F, 19.0F}; player.cameraRollDegrees = -13.0F;
            player.weapon.recoilPitchOffsetDegrees = 3.0F; player.weapon.recoilYawOffsetDegrees = -2.0F;
            player.weapon.reloading = true; player.weapon.reloadProgress = 0.4F;
            player.weaponSwayOffset = {0.03F, -0.015F, -0.02F};
            player.animation.reloadAlpha = 0.8F;
            player.animation.firstPersonWeaponOffset = {0.01F, -0.02F, 0.025F};
            player.animation.firstPersonWeaponYawAddDegrees = 1.5F;
            player.animation.firstPersonWeaponPitchAddDegrees = -2.0F;
            player.animation.firstPersonWeaponRollAddDegrees = 3.0F;
        }
        const auto presentation = nemisis::dev::evaluateFirstPersonPresentation(desc);
        presentedWeaponWorld = presentation.weaponWorld;
        expect(presentation.rightGripWorld && presentation.leftGripWorld, "actual M4 has both final cooked grip frames");
        expect(presentation.armsBoundCount == 0U, "IK placement skips whole-mesh socket averaging");
        return {firstPersonAttachmentMatrix(presentation.rig.arms),
                presentation.rightGripWorld.value_or(animation::Mat4{}), presentation.leftGripWorld.value_or(animation::Mat4{})};
    }
};

void verifyContacts(const Fixture& f, const animation::GlobalPose& global, const PlayerHandTargets& targets);

void testA1SupportPalmOnReachableWall(Fixture& f) {
    auto targets = f.targets(0);
    CharacterAnimationFrame frame{};
    PlayerSkeletalAnimator animator;
    if (!animator.initialize(f.mesh)) {
        expect(false, "the authored A1 arm rig initializes for a wall contact");
        return;
    }
    // A NaN can silently disappear in std::max or a closest-point comparison.
    // Check both meshes before comparing them, including the withdrawal ticks.
    const auto finitePose = [&](const PlayerSkeletalAnimator& pose) {
        const auto* mesh = pose.skinnedMesh();
        if (!mesh || mesh->primitives.size() != f.mesh.primitives.size()) return false;
        for (std::size_t p = 0; p < mesh->primitives.size(); ++p) {
            const auto& positions = mesh->primitives[p].positions;
            if (positions.size() != f.mesh.primitives[p].positions.size()) return false;
            for (const auto& point : positions) {
                if (!animation::isFinite(point) ||
                    !animation::isFinite(animation::transformPoint(targets.armsWorld, point))) return false;
            }
        }
        for (const auto* name : {"socket_hand_l", "socket_hand_r"}) {
            animation::Mat4 hand;
            if (!pose.socketTransform(name, hand) ||
                !std::ranges::all_of(hand.values, [](float v) { return std::isfinite(v); }) ||
                !animation::isFinite(animation::transformPoint(targets.armsWorld, animation::matrixTranslation(hand)))) return false;
        }
        const auto& brace = pose.stats().handConstraints.brace;
        return !brace || (animation::isFinite(brace->offset) && animation::isFinite(brace->palm) &&
                          animation::isFinite(brace->fingers) && animation::isFinite(brace->bend) &&
                          std::isfinite(brace->weight));
    };
    const auto sample = [&](float dt = 0.F) {
        const bool ok = animator.update(frame, dt, &targets) && finitePose(animator);
        expect(ok, "the wall contact samples finite arm vertices and hands");
        return ok;
    };
    if (!sample()) return;
    const auto original = *animator.skinnedMesh();
    targets.supportWall = SupportWall{{5.10F, 1.5F, -2.0F}, {.18F, 1.5F, 3.4F}, {-1, 0, 0}, 1.0F};
    if (!sample()) return;
    expect(meshDifference(original, *animator.skinnedMesh()) < 0.00001F,
           "unreachable walls leave the ordinary two-hand pose intact");
    targets.supportWall->center.x = 3.60F;
    if (!sample()) return;
    expect(animator.stats().handConstraints.brace && animator.stats().handConstraints.brace->side == 1,
           "the finite panel receives only the support hand");
    const auto& mesh = *animator.skinnedMesh();
    float palmX = -std::numeric_limits<float>::infinity();
    float gloveX = palmX;
    std::string closestJoint;
    for (std::size_t p = 0; p < f.mesh.primitives.size(); ++p) {
        const auto& source = f.mesh.primitives[p];
        if (source.skinIndex < 0) continue;
        const auto& joints = f.mesh.animationData->skins[source.skinIndex].joints;
        for (std::size_t v = 0; v < source.positions.size(); ++v) {
            const auto x = animation::transformPoint(targets.armsWorld, mesh.primitives[p].positions[v]).x;
            for (std::size_t j = 0; j < 4; ++j) {
                if (source.weights[v][j] <= 0.5F) continue;
                const auto& name = joints[source.joints[v][j]].name;
                if (name == "hand.L") palmX = std::max(palmX, x);
                if (name.ends_with(".L") && x > gloveX) { gloveX = x; closestJoint = name; }
            }
        }
    }
    std::cout << "A1 wall clearance (palm / whole left arm, m): " << 3.42F - palmX << " / " << 3.42F - gloveX << " at " << closestJoint << '\n';
    expect(std::abs(3.42F - palmX) < 0.003F, "deformed support palm reaches the face within three millimetres");
    expect(gloveX <= 3.42F, "the rendered left arm and fingers stay outside the wall");
    animation::Mat4 firing;
    expect(animator.socketTransform("socket_hand_r", firing) &&
        distance(animation::transformPoint(targets.armsWorld, animation::matrixTranslation(firing)),
                 animation::matrixTranslation(targets.rightGripWorld)) < 0.001F,
        "right hand retains its equipment grip while the left palm takes load");
    targets.supportWall->center.x += 1.50F;
    // Keep the new finite face in the input. It cannot renew the old brace,
    // even while a short, shoulder-relative withdrawal is allowed to finish.
    PlayerSkeletalAnimator baseline;
    auto neutral = targets;
    neutral.supportWall.reset();
    if (!baseline.initialize(f.mesh) || !baseline.update(frame, 0.F, &neutral) || !finitePose(baseline)) {
        expect(false, "ordinary two-hand control initializes with finite vertices and hands");
        return;
    }
    for (int tick = 0; tick < 8; ++tick) {
        if (!sample(1.F / 60.F)) return;
        if (!baseline.update(frame, 1.F / 60.F, &neutral) || !finitePose(baseline)) {
            expect(false, "two-hand control advances with finite vertices and hands");
            return;
        }
        expect(!animator.stats().handConstraints.brace, "a distant panel cannot renew contact");
    }
    expect(meshDifference(*baseline.skinnedMesh(), *animator.skinnedMesh()) < 0.00001F,
           "release from a lost face rejoins the current two-hand pose");
}

void testPhysicalOwnershipAcrossRifleSmgSwitch(Fixture& f) {
    PlayerSkeletalAnimator animator, unconstrained;
    expect(animator.initialize(f.mesh) && unconstrained.initialize(f.mesh), "actual weighted legacy arms initialize");
    float largestResidual = 0;
    for (const auto weapon : {"ar_01", "smg_01", "ar_01", "smg_01"}) {
        for (int step = 0; step <= 8; ++step) {
            const float ads = static_cast<float>(step) / 8;
            const auto targets = f.targets(step < 2 ? 0 : 2, ads, weapon);
            const auto firing = animation::matrixTranslation(targets.rightGripWorld),
                       support = animation::matrixTranslation(targets.leftGripWorld);
            const auto forward = unit(animation::transformDirection(f.presentedWeaponWorld, {0, 0, 1}));
            const auto separation = support - firing;
            expect(separation.x * forward.x + separation.y * forward.y + separation.z * forward.z > .15F,
                   "support remains ahead of actual pistol grip along final weapon-forward through ADS/recoil/switch");
            CharacterAnimationFrame frame;
            frame.locomotionClip = step < 2 ? CharacterAnimationClip::Idle : CharacterAnimationClip::Walk;
            frame.stride01 = .65F;
            expect(animator.update(frame, 1.F / 60, &targets), "existing production IK consumes current weapon targets");
            expect(animator.stats().handConstraints.status == HandConstraintStatus::Applied,
                   "both real firing/support targets are reachable for M4 and FR17");
            if (!animator.globalPose() || !animator.skinnedMesh()) { continue; }
            verifyContacts(f, *animator.globalPose(), targets);
            for (std::size_t side = 0; side < 2; ++side) {
                const auto& arm = f.rig.arms[side];
                expect(f.asset.skeleton.joints[arm.wrist].name == (side == 0 ? "hand.R" : "hand.L"),
                       "actual source wrist owns its anatomical side rather than exchanged target labels");
                const auto ownGoal = side == 0 ? firing : support;
                const auto otherGoal = side == 0 ? support : firing;
                animation::Mat4 palm;
                expect(animation::evaluateSocket(f.asset.skeleton, *animator.globalPose(), arm.socketIndex, palm),
                       "actual solved hand socket evaluates");
                const auto actual = animation::transformPoint(targets.armsWorld, animation::matrixTranslation(palm));
                largestResidual = std::max(largestResidual, distance(actual, ownGoal));
                expect(distance(actual, ownGoal) < .001F && distance(actual, otherGoal) > .15F,
                       "right firing and left support cannot be exchanged while retaining a passing contact residual");
                math::Vec3 center{};
                std::size_t count = 0;
                for (std::size_t p = 0; p < f.mesh.primitives.size(); ++p) {
                    const auto& source = f.mesh.primitives[p];
                    const auto& skinned = animator.skinnedMesh()->primitives[p];
                    if (source.skinIndex < 0) { continue; }
                    for (std::size_t v = 0; v < source.positions.size(); ++v) {
                        bool ownHand = false;
                        for (std::size_t j = 0; j < 4; ++j) {
                            const auto& joint = f.mesh.animationData->skins[source.skinIndex].joints[source.joints[v][j]];
                            ownHand |= source.weights[v][j] > .75F && joint.name == (side == 0 ? "hand.R" : "hand.L");
                        }
                        if (ownHand) { center = center + skinned.positions[v]; ++count; }
                    }
                }
                expect(count > 0, "actual hand geometry is weighted to the independently selected source wrist");
                if (count) {
                    center = animation::transformPoint(targets.armsWorld, center * (1.F / static_cast<float>(count)));
                    expect(distance(center, ownGoal) < .10F && distance(center, ownGoal) < distance(center, otherGoal),
                           "visible skinned hand follows its physical grip, not only a debug socket");
                }
            }
            if (step == 0) {
                expect(unconstrained.update(frame, 1.F / 60), "historical no-IK negative control samples actual source");
                animation::Mat4 palm;
                expect(unconstrained.socketTransform("socket_hand_r", palm), "historical actual right socket exists");
                expect(distance(animation::transformPoint(targets.armsWorld, animation::matrixTranslation(palm)), firing) > .01F,
                       "historical uncorrected path fails physical contact even with correctly named rig sockets");
            }
        }
    }
    std::cout << "Actual M4/FR17 ownership: 4 switches x 9 ADS/recoil/movement samples; max palm error "
              << largestResidual << "m; GPU anatomy acceptance remains open\n";
}
void verifyLengths(const Fixture& f, const animation::GlobalPose& base, const animation::GlobalPose& solved) {
    expect(solved.joints.size() == base.joints.size(), "constraints retain the complete joint topology");
    if (solved.joints.size() != base.joints.size()) return;
    for (const auto& arm : f.rig.arms) {
        for (const auto pair : {std::pair{arm.shoulder, arm.elbow}, std::pair{arm.elbow, arm.wrist}}) {
            expect(std::abs(distance(animation::matrixTranslation(base.joints[pair.first]), animation::matrixTranslation(base.joints[pair.second])) -
                            distance(animation::matrixTranslation(solved.joints[pair.first]), animation::matrixTranslation(solved.joints[pair.second]))) < 0.00001F,
                "IK preserves each actual upper-arm and forearm length");
        }
    }
    for (const auto& joint : solved.joints) expect(near(joint, joint), "every corrected joint matrix remains finite");
}
void verifyContacts(const Fixture& f, const animation::GlobalPose& global, const PlayerHandTargets& targets) {
    for (std::size_t side = 0; side < 2; ++side) {
        animation::Mat4 socket;
        expect(animation::evaluateSocket(f.asset.skeleton, global, f.rig.arms[side].socketIndex, socket), "final authored hand socket evaluates");
        const auto actual = animation::multiply(targets.armsWorld, socket);
        const auto& goal = side == 0 ? targets.rightGripWorld : targets.leftGripWorld;
        expect(distance(animation::matrixTranslation(actual), animation::matrixTranslation(goal)) < 0.001F,
            "actual hand socket reaches its final weapon grip within one millimetre");
        for (const auto axis : {math::Vec3{0,0,1}, math::Vec3{0,1,0}}) {
            expect(distance(unit(animation::transformDirection(actual, axis)), unit(animation::transformDirection(goal, axis))) < 0.0001F,
                "authored hand socket rotation matches full weapon-grip orientation");
        }
    }
}
void testAlternateWeaponFirstPersonActions(const Fixture& f, std::string_view weaponId,
                                           nemisis::weapons::WeaponClass weaponClass,
                                           std::string_view expectedAssetId, int reloadTicks) {
    nemisis::dev::DevRangeRenderSceneDesc desc{};
    desc.meshCatalog = &f.catalog;
    desc.meshResources = &f.lookup;
    desc.useHandConstraints = true;
    auto& player = desc.player;
    player.activeWeaponId = weaponId;
    player.activeWeaponClass = weaponClass;
    player.hasCameraRig = true;
    player.hasAnimationFrame = true;
    player.cameraPosition = {3.0F, 1.65F, -2.0F};

    PlayerSkeletalAnimator animator;
    const bool ready = animator.initialize(f.mesh);
    expect(ready, "alternate weapon uses the actual A1 arms");
    if (!ready) { return; }
    CharacterAnimationState state{};
    constexpr float stepSeconds = 1.0F / 60.0F;
    constexpr int reloadStart = 75;
    for (int step = 0; step < reloadStart + reloadTicks + 15; ++step) {
        player.adsAlpha = std::min(std::clamp((step - 20) / 9.0F, 0.0F, 1.0F),
                                   std::clamp((65 - step) / 9.0F, 0.0F, 1.0F));
        player.weapon.adsAlpha = player.adsAlpha;
        player.weapon.shotIndex = step >= 37 ? 1U : 0U;
        player.weapon.recoilPitchOffsetDegrees = step >= 37 && step < 51 ? (51 - step) * 0.22F : 0.0F;
        player.weapon.reloading = step >= reloadStart && step < reloadStart + reloadTicks;
        player.weapon.reloadProgress = player.weapon.reloading
            ? static_cast<float>(step - reloadStart) / reloadTicks : 0.0F;
        player.cameraView = {20.0F * std::sin(step * 0.4F), 30.0F * std::sin(step * 0.2F)};
        player.cameraRollDegrees = 8.0F * std::sin(step * 0.3F);

        CharacterAnimationInput input{};
        input.adsHeld = player.adsAlpha > 0.35F;
        input.weapon = player.weapon;
        input.weaponFired = step == 37;
        player.animation = updateCharacterAnimation(state, input);
        auto armsFrame = player.animation;
        armsFrame.locomotionClip = armsFrame.upperBodyClip == CharacterAnimationClip::Idle
            ? CharacterAnimationClip::Idle : CharacterAnimationClip::Ads;

        const auto presentation = nemisis::dev::evaluateFirstPersonPresentation(desc);
        const bool hasContacts = presentation.weaponAssetId == expectedAssetId &&
            presentation.armsAssetId == "chr_a1_fp_arms_01" &&
            presentation.muzzleWorld && presentation.rightGripWorld && presentation.leftGripWorld;
        expect(hasContacts, "alternate weapon uses its cooked asset and both of its grips");
        if (!hasContacts) { return; }
        const PlayerHandTargets targets{firstPersonAttachmentMatrix(presentation.rig.arms),
            *presentation.rightGripWorld, *presentation.leftGripWorld};
        const bool updated = animator.update(armsFrame, stepSeconds, &targets);
        const bool applied = updated && animator.stats().handConstraints.status == HandConstraintStatus::Applied;
        if (!applied) {
            std::cerr << weaponId << " action tick " << step << " hand residuals "
                      << animator.stats().handConstraints.residualMeters[0] << ", "
                      << animator.stats().handConstraints.residualMeters[1] << '\n';
        }
        expect(applied, "alternate weapon grips stay reachable through hip, ADS, firing and a complete reload");
        if (!updated || !animator.globalPose()) { return; }
        verifyContacts(f, *animator.globalPose(), targets);
    }
}
void testForearmRollAtFixedContacts(const Fixture& f) {
    const auto& skeleton = f.asset.skeleton;
    const auto bind = animation::makeBindPose(skeleton);
    animation::GlobalPose global;
    if (!animation::evaluateGlobalPose(skeleton, bind, global)) {
        expect(false, "field forearm roll fixture evaluates the real bind");
        return;
    }
    PlayerHandTargets targets;
    std::array<math::Vec3, 2> poles;
    for (std::size_t side = 0; side < poles.size(); ++side) {
        const auto& arm = f.rig.arms[side];
        const auto shoulder = animation::matrixTranslation(global.joints[arm.shoulder]);
        const auto elbow = animation::matrixTranslation(global.joints[arm.elbow]);
        const auto wrist = animation::matrixTranslation(global.joints[arm.wrist]);
        const auto axis = unit(wrist - elbow);
        // The field exchange put over 118 degrees of roll in the wrist. Turn each
        // actual grip through 120 degrees without moving the wrist pivot.
        const math::Quat roll{.8660254F * axis.x, .8660254F * axis.y, .8660254F * axis.z, .5F};
        animation::Transform aboutWrist;
        aboutWrist.rotation = roll;
        aboutWrist.translation = wrist - animation::rotate(roll, wrist);
        animation::Mat4 socket;
        expect(animation::evaluateSocket(skeleton, global, arm.socketIndex, socket), "field wrist socket resolves");
        auto& grip = side == 0 ? targets.rightGripWorld : targets.leftGripWorld;
        grip = animation::multiply(animation::matrixFromTransform(aboutWrist), socket);
        poles[side] = unit(elbow - shoulder);
    }
    targets.elbowPolesModel = poles;
    animation::LocalPose local;
    animation::GlobalPose posed;
    const auto result = applyPlayerHandConstraints(f.rig, skeleton, bind, global, targets, local, posed);
    expect(result.status == HandConstraintStatus::Applied, "forearm roll keeps both grip targets reachable");
    if (!result.applied()) return;
    verifyContacts(f, posed, targets);
    verifyLengths(f, global, posed);
    for (const auto& arm : f.rig.arms) {
        const auto rotation = animation::multiply(local.joints[arm.wrist].rotation,
                                                   animation::conjugate(bind.joints[arm.wrist].rotation));
        const auto axis = unit(bind.joints[arm.wrist].translation);
        const float axial = rotation.x * axis.x + rotation.y * axis.y + rotation.z * axis.z;
        const float wristRoll = 2.F * std::atan2(std::abs(axial), std::abs(rotation.w));
        expect(wristRoll < 1.05F, "wrist retains less than 60 degrees of a 120 degree forearm twist");
    }
}

void testActualWeaponConstraints(Fixture& f) {
    animation::GlobalPoseEvaluator evaluator;
    expect(evaluator.prepare(f.asset.skeleton).valid(), "real arms prepare an immutable global pose evaluator");
    for (const auto& arm : f.rig.arms) {
        const auto& socket = f.asset.skeleton.sockets[arm.socketIndex];
        expect(socket.local.translation.lengthSquared() > 0.0001F && std::abs(socket.local.rotation.w) < 0.99F,
            "actual hand joint and socket differ in both authored translation and rotation");
    }
    for (int index = 0; index < 4; ++index) {
        auto base = animation::makeBindPose(f.asset.skeleton);
        if (index > 0) {
            const auto clip = std::ranges::find_if(f.asset.clips, [&](const auto& value) {
                return value.name.ends_with(index == 1 ? "_idle" : "_aim");
            });
            expect(clip != f.asset.clips.end(), "actual arms retain authored Idle and Aim clips");
            if (clip == f.asset.clips.end()) continue;
            expect(animation::sampleClip(*clip, f.asset.skeleton, clip->duration * (index == 3 ? 0.7F : 0.35F), animation::WrapMode::Clamp, base), "NovaCore samples the authored pose once");
        }
        animation::GlobalPose global, solved;
        animation::LocalPose corrected;
        expect(animation::evaluateGlobalPose(f.asset.skeleton, base, global), "base local pose evaluates");
        const auto targets = f.targets(index);
        const auto result = applyPlayerHandConstraints(f.rig, f.asset.skeleton, base, global, targets, corrected, solved);
        expect(result.applied() && result.status == HandConstraintStatus::Applied && result.reached[0] && result.reached[1], "both real M4 grips are reachable for bind/Idle/Aim and hip/ADS/recoil poses");
        animation::LocalPose cachedLocal;
        animation::GlobalPose cachedGlobal;
        const auto cached = applyPlayerHandConstraints(f.rig, f.asset.skeleton, base, global, targets,
                                                       cachedLocal, cachedGlobal, &evaluator);
        expect(cached.status == result.status && cached.reached == result.reached &&
            samePose(cachedLocal, corrected) && sameGlobals(cachedGlobal, solved),
            "prepared evaluation preserves the legacy hand-constraint result on the cooked arms");
        verifyContacts(f, solved, targets); verifyLengths(f, global, solved);
        for (std::size_t joint = 0; joint < base.joints.size() && joint < corrected.joints.size(); ++joint) {
            expect(distance(base.joints[joint].translation, corrected.joints[joint].translation) < 0.000001F &&
                   distance(base.joints[joint].scale, corrected.joints[joint].scale) < 0.000001F, "constraints change rotations, preserving local translations and scales");
        }
        assets::GltfMeshData before, after;
        expect(assets::skinGltfMesh(f.mesh, f.asset, global, before).ok() && assets::skinGltfMesh(f.mesh, f.asset, solved, after).ok(), "NovaCore skins the final constrained globals");
        std::array<bool, 2> changed{};
        expect(before.primitives.size() == after.primitives.size(), "skinning retains the filtered mesh primitive topology");
        for (std::size_t p = 0; p < before.primitives.size() && p < after.primitives.size(); ++p) {
            const auto& primitive = f.mesh.primitives[p];
            expect(before.primitives[p].indices == after.primitives[p].indices && before.primitives[p].positions.size() == after.primitives[p].positions.size(), "IK retains all indices and vertex counts");
            for (std::size_t v = 0; v < before.primitives[p].positions.size() && v < after.primitives[p].positions.size(); ++v) {
                if (primitive.skinIndex < 0 || distance(before.primitives[p].positions[v], after.primitives[p].positions[v]) < 0.0001F) continue;
                for (std::size_t side = 0; side < 2; ++side) for (std::size_t influence = 0; influence < 4; ++influence) {
                    const auto joint = primitive.joints[v][influence]; const auto& arm = f.rig.arms[side];
                    changed[side] = changed[side] || (primitive.weights[v][influence] > 0.0F && (joint == arm.shoulder || joint == arm.elbow || joint == arm.wrist));
                }
            }
        }
        expect(changed[0] && changed[1], "both independently weighted arms deform actual visible vertices");
    }
    const auto aim = std::ranges::find_if(f.asset.clips, [](const auto& clip) { return clip.name.ends_with("_aim"); });
    if (aim == f.asset.clips.end()) return;
    auto base = animation::makeBindPose(f.asset.skeleton);
    expect(animation::sampleClip(*aim, f.asset.skeleton, aim->duration * 0.5F, animation::WrapMode::Clamp, base), "continuous ADS uses one fixed sampled Aim pose");
    animation::GlobalPose global, previous; expect(animation::evaluateGlobalPose(f.asset.skeleton, base, global), "ADS sweep base globals evaluate");
    const auto bendNormal = [](const animation::GlobalPose& pose, const HandIKArm& arm) {
        const auto upper = animation::matrixTranslation(pose.joints[arm.elbow]) - animation::matrixTranslation(pose.joints[arm.shoulder]);
        const auto lower = animation::matrixTranslation(pose.joints[arm.wrist]) - animation::matrixTranslation(pose.joints[arm.elbow]);
        return unit({upper.y * lower.z - upper.z * lower.y, upper.z * lower.x - upper.x * lower.z, upper.x * lower.y - upper.y * lower.x});
    };
    for (int step = 0; step <= 8; ++step) {
        animation::LocalPose corrected; animation::GlobalPose solved;
        const auto targets = f.targets(2, static_cast<float>(step) / 8.0F);
        const auto result = applyPlayerHandConstraints(f.rig, f.asset.skeleton, base, global, targets, corrected, solved);
        expect(result.status == HandConstraintStatus::Applied && result.reached[0] && result.reached[1], "both real grips stay reachable throughout continuous ADS");
        verifyContacts(f, solved, targets); verifyLengths(f, global, solved);
        if (step > 0 && previous.joints.size() == solved.joints.size()) for (const auto& arm : f.rig.arms) {
            const auto a = bendNormal(previous, arm); const auto b = bendNormal(solved, arm);
            expect(a.x * b.x + a.y * b.y + a.z * b.z > 0.0F &&
                   distance(animation::matrixTranslation(previous.joints[arm.elbow]), animation::matrixTranslation(solved.joints[arm.elbow])) < 0.1F,
                "each authored side retains a continuous elbow bend throughout ADS");
        }
        previous = solved;
    }
}
void testBoundsAndInvalidInputs(Fixture& f) {
    const auto base = animation::makeBindPose(f.asset.skeleton);
    animation::GlobalPose global; expect(animation::evaluateGlobalPose(f.asset.skeleton, base, global), "bind globals evaluate for failure cases");
    PlayerHandTargets targets;
    animation::GlobalPose previous;
    for (int boundary = 0; boundary < 4; ++boundary) {
        for (std::size_t side = 0; side < 2; ++side) {
            const auto& arm = f.rig.arms[side]; auto& goal = side == 0 ? targets.rightGripWorld : targets.leftGripWorld;
            expect(animation::evaluateSocket(f.asset.skeleton, global, arm.socketIndex, goal), "boundary test uses the authored socket rotation");
            const auto shoulder = animation::matrixTranslation(global.joints[arm.shoulder]);
            const auto wrist = animation::matrixTranslation(global.joints[arm.wrist]);
            const auto offset = animation::matrixTranslation(goal) - wrist;
            const float length = distance(shoulder, animation::matrixTranslation(global.joints[arm.elbow])) + distance(animation::matrixTranslation(global.joints[arm.elbow]), wrist);
            const auto desired = boundary == 0 ? shoulder + math::Vec3{100,200,300} : boundary == 1 ? shoulder :
                shoulder + unit(wrist - shoulder) * (length * 0.999F) + math::Vec3{boundary == 3 ? 0.00001F : 0.0F,0,0};
            goal.at(0,3) = desired.x + offset.x; goal.at(1,3) = desired.y + offset.y; goal.at(2,3) = desired.z + offset.z;
        }
        animation::LocalPose corrected; animation::GlobalPose solved;
        const auto result = applyPlayerHandConstraints(f.rig, f.asset.skeleton, base, global, targets, corrected, solved);
        expect(result.applied(), "unreachable and nearly straight targets produce controlled bounded corrections");
        if (boundary < 2) expect(result.status == HandConstraintStatus::Unreachable && !result.reached[0] && !result.reached[1], "far and shoulder-coincident targets report both arms unreachable");
        for (const auto residual : result.residualMeters) expect(std::isfinite(residual), "unreachable residual is finite");
        verifyLengths(f, global, solved);
        if (boundary == 3 && previous.joints.size() == solved.joints.size()) {
            for (const auto& arm : f.rig.arms) expect(distance(animation::matrixTranslation(previous.joints[arm.elbow]), animation::matrixTranslation(solved.joints[arm.elbow])) < 0.01F, "tiny near-extension target motion does not flip either elbow");
        }
        previous = solved;
    }
    for (int invalid = 0; invalid < 6; ++invalid) {
        auto rig = f.rig; auto badTargets = f.targets(0); auto skeleton = f.asset.skeleton;
        if (invalid == 0) rig.arms[1].wrist = animation::invalidJointIndex;
        if (invalid == 1) badTargets.armsWorld = animation::matrixFromTransform({{}, {}, {0,0,0}});
        if (invalid == 2) badTargets.rightGripWorld.at(0,3) = std::numeric_limits<float>::quiet_NaN();
        if (invalid == 3) rig.arms[0].socketIndex = skeleton.sockets.size();
        if (invalid == 4) skeleton.joints[rig.arms[1].wrist].parent = static_cast<int>(rig.arms[1].shoulder);
        if (invalid == 5) badTargets.armsWorld = animation::matrixFromTransform({{}, {}, {1.0F,1.0F,1.2F}});
        animation::LocalPose corrected; animation::GlobalPose solved;
        const auto result = applyPlayerHandConstraints(rig, skeleton, base, global, badTargets, corrected, solved);
        expect(result.status == HandConstraintStatus::Invalid && !result.applied(), "malformed chain, socket, transform and non-finite targets are rejected");
        expect(samePose(base, corrected) && sameGlobals(global, solved), "invalid input transactionally retains both base poses");
    }
    const auto other = f.asset.skeleton;
    animation::GlobalPoseEvaluator evaluator;
    expect(evaluator.prepare(other).valid(), "identical topology in another rig can be prepared");
    animation::LocalPose corrected;
    animation::GlobalPose solved;
    const auto rejected = applyPlayerHandConstraints(f.rig, f.asset.skeleton, base, global, f.targets(0),
                                                      corrected, solved, &evaluator);
    expect(rejected.status == HandConstraintStatus::Invalid && samePose(base, corrected) && sameGlobals(global, solved),
           "a prepared evaluator for another skeleton cannot bypass hand-constraint validation");
}
void testAnimatorUsesOneFinalPose(Fixture& f) {
    PlayerSkeletalAnimator constrained, legacy, explicitLegacy;
    expect(constrained.initialize(f.mesh) && legacy.initialize(f.mesh) && explicitLegacy.initialize(f.mesh), "actual filtered arms initialize through the production animator");
    CharacterAnimationFrame frame; frame.locomotionClip = CharacterAnimationClip::Ads;
    for (int index = 0; index < 4; ++index) {
        const auto targets = f.targets(index); const auto before = constrained.stats();
        expect(constrained.update(frame, 1.0F / 60.0F, &targets) && legacy.update(frame, 1.0F / 60.0F) && explicitLegacy.update(frame, 1.0F / 60.0F, nullptr), "productive constraints and unchanged legacy paths update successfully");
        const auto& stats = constrained.stats();
        expect(stats.sampledFrameCount == before.sampledFrameCount + 1 && stats.skinnedFrameCount == before.skinnedFrameCount + 1 && stats.evaluatedFrameCount == before.evaluatedFrameCount + 1, "one update advances animation and skins exactly once");
        expect(stats.handConstraints.status == HandConstraintStatus::Applied, "production animator reports applied real-grip constraints");
        expect(legacy.stats().handConstraints.status == HandConstraintStatus::Disabled && meshDifference(*legacy.skinnedMesh(), *explicitLegacy.skinnedMesh()) < 0.000001F, "default and explicit-null paths preserve identical legacy animation");
        if (!constrained.globalPose() || !constrained.skinnedMesh()) { expect(false, "final constrained geometry is ready"); continue; }
        verifyContacts(f, *constrained.globalPose(), targets);
        for (std::size_t side = 0; side < 2; ++side) {
            animation::Mat4 actual, expected;
            const auto& socket = f.asset.skeleton.sockets[f.rig.arms[side].socketIndex];
            expect(constrained.socketTransform(socket.name, actual) && animation::evaluateSocket(f.asset.skeleton, *constrained.globalPose(), f.rig.arms[side].socketIndex, expected) && near(actual, expected), "animator socket access exposes its final corrected globals");
        }
        assets::GltfMeshData oracle;
        expect(assets::skinGltfMesh(f.mesh, f.asset, *constrained.globalPose(), oracle).ok() && meshDifference(oracle, *constrained.skinnedMesh()) < 0.000001F, "uploaded source geometry is skinned from the same final globals exposed to sockets");
        expect(meshDifference(*legacy.skinnedMesh(), *constrained.skinnedMesh()) > 0.001F, "productive IK changes weighted geometry rather than only debug sockets");
    }
}
void testFieldObserver(const Fixture& fixture) {
    using namespace nemisis::dev;
    DevRangeRenderSceneDesc firstPerson{};
    firstPerson.a1MatchPrimary = true;
    firstPerson.useHandConstraints = true;
    firstPerson.meshCatalog = &fixture.catalog;
    firstPerson.meshResources = &fixture.lookup;
    firstPerson.player.activeWeaponId = "ar_01";
    firstPerson.player.activeWeaponClass = nemisis::weapons::WeaponClass::AssaultRifle;
    firstPerson.player.hasCameraRig = true;
    firstPerson.player.cameraPosition = {3.0F,1.6F,-2.0F};
    firstPerson.player.cameraView = {21.0F,-5.0F};
    firstPerson.player.adsAlpha = 1.0F;
    const auto field = evaluateFirstPersonPresentation(firstPerson);
    const auto asset = fixture.catalog.findByAssetId(kVesperAssetId);
    const auto& markers = asset->meshData->nodeMarkers;
    const auto sight = std::ranges::find_if(markers, [](const auto& n){ return n.name == "socket_ads_sight"; });
    if (sight == markers.end()) { expect(false,"Vesper field optic contains its authored reference"); return; }
    const auto view = viewVectors(firstPerson.player.cameraView);
    expect(field.weaponAssetId == kVesperAssetId &&
        distance(animation::transformPoint(field.weaponWorld, sight->worldPosition),
                 firstPerson.player.cameraPosition + view.forward * .52F) < .0001F &&
        distance(unit(animation::transformDirection(field.weaponWorld, sight->worldForward)),view.forward) < .0001F,
        "Vesper ADS maps the actual, unobstructed reference to the camera ray at authored eye relief");
    firstPerson.player.hasAnimationFrame = true;
    firstPerson.player.weapon.weaponId = "ar_01";
    firstPerson.player.animation.fireAlpha = 1.0F;
    const auto shot = evaluateFirstPersonPresentation(firstPerson);
    const auto shotAxis = unit(animation::transformDirection(shot.weaponWorld, sight->worldForward));
    expect(shotAxis.y > view.forward.y + .025F && distance(shot.rig.weapon.position, field.rig.weapon.position) > .012F,
        "Vesper impulse remains visible after full sight alignment");
    firstPerson.player.animation.fireAlpha = 0.0F;
    const auto recovered = evaluateFirstPersonPresentation(firstPerson);
    expect(distance(animation::transformPoint(recovered.weaponWorld, sight->worldPosition),
                    firstPerson.player.cameraPosition + view.forward * .52F) < .0001F,
        "Vesper returns the physical sight to the ray after the shot");
    auto mesh = std::make_shared<assets::GltfMeshData>();
    auto path = std::filesystem::path(NEMISIS_SOURCE_ROOT) / "assets/generated/studio/chr_a1_field_observer_01.glb";
    const bool loaded = assets::loadGltfMeshData(path, *mesh).ok();
    expect(loaded && mesh->primitives.size() == 7, "A1 observer imports exactly the seven weighted material groups");
    if (!loaded) return;
    for (const auto& primitive : mesh->primitives) {
        expect(primitive.indexLods && (*primitive.indexLods)[1].size() < (*primitive.indexLods)[0].size() &&
            (*primitive.indexLods)[0].size() < primitive.indices.size(), "A1 material has three descending skinned index tiers");
    }
    PlayerSkeletalAnimator walking, stationary;
    expect(walking.initializeShared(mesh, SkinningOutput::JointPalettes) && stationary.initializeShared(mesh, SkinningOutput::JointPalettes),
        "Two A1 actors own separate pose state over the same bind mesh");
    const auto still = *stationary.globalPose();
    float maxGap = 0.0F;
    for (unsigned tick = 1; tick <= 60; ++tick) {
        DevRangeRenderSceneDesc desc{};
        desc.meshCatalog = &fixture.catalog;
        desc.player.animation.locomotionClip = CharacterAnimationClip::Walk;
        desc.player.view.pitchDegrees = 8.0F * std::sin(static_cast<float>(tick) / 10.0F);
        const bool sidearm = tick > 30;
        desc.player.activeWeaponClass = sidearm ? nemisis::weapons::WeaponClass::Sidearm : nemisis::weapons::WeaponClass::AssaultRifle;
        if (!walking.samplePose(desc.player.animation, 1.0F / 60)) { expect(false, "A1 walk samples"); return; }
        animation::Mat4 mount;
        if (!walking.socketTransform("socket_field_ready", mount)) { expect(false, "A1 authored chest mount exists"); return; }
        const auto equipped = evaluateA1ObserverEquipment(desc, mount, sidearm);
        if (!equipped.leftGripWorld || !equipped.rightGripWorld) { expect(false, "A1 resolves both active weapon grips"); return; }
        const PlayerHandTargets targets{firstPersonAttachmentMatrix(equipped.rig.arms), *equipped.rightGripWorld, *equipped.leftGripWorld};
        expect(walking.skinPose(&targets, SkinningOutput::JointPalettes), "A1 updates the real skinned pose");
        animation::Mat4 postSolve;
        expect(walking.socketTransform("socket_field_ready", postSolve) && near(mount, postSolve), "Solving A1 hands cannot move their weapon owner");
        for (auto gap : walking.stats().handConstraints.residualMeters) maxGap = std::max(maxGap, gap);
    }
    expect(walking.stats().invalidHandFrameCount == 0 && walking.stats().constrainedFrameCount >= 60 && maxGap < 0.001F,
        "A1 walk and sidearm switch meet both grip sockets throughout the sampled motion");
    expect(sameGlobals(still, *stationary.globalPose()) && !sameGlobals(still, *walking.globalPose()),
        "Moving the equipped A1 leaves a second observer's global pose unchanged");
    std::cout << "A1 field observer maximum grip distance: " << maxGap << " m\n";
}
void checkWallClearance(const assets::GltfMeshData& mesh, const assets::GltfMeshData& skin,
                        const PlayerHandTargets& grips, std::size_t side, float face) {
    const float sign = side == 1 ? 1.F : -1.F;
    float closest = -10.F;
    for (std::size_t p = 0; p < mesh.primitives.size(); ++p) {
        const auto& source = mesh.primitives[p];
        if (source.skinIndex < 0) continue;
        for (std::size_t v = 0; v < source.positions.size(); ++v) {
            float weight = 0;
            for (std::size_t j = 0; j < 4; ++j) {
                const auto& joint = mesh.animationData->skins[source.skinIndex].joints[source.joints[v][j]];
                if (joint.name.ends_with(side ? ".L" : ".R") || joint.name.ends_with(side ? ".L.001" : ".R.001"))
                    weight += source.weights[v][j];
            }
            if (weight <= .5F) continue;
            const auto point = animation::transformPoint(grips.armsWorld, skin.primitives[p].positions[v]);
            closest = std::max(closest, sign * (point.x - face));
        }
    }
    std::cout << (grips.projectRifleGrip ? "Iris" : "A1") << " wall " << side
              << " closest surface m=" << closest << '\n';
    expect(closest > -.012F && closest < .004F, "weighted arm touches the wall without pushing through it");
}

void testTraversalHands(const assets::GltfMeshData& mesh, const assets::GltfAnimationAsset& asset,
                        const PlayerHandConstraintRig& rig, PlayerHandTargets grips) {
    const auto& skeleton = asset.skeleton;
    const auto base = animation::makeBindPose(skeleton);
    animation::GlobalPose global, solved, neutral;
    animation::LocalPose local;
    expect(animation::evaluateGlobalPose(skeleton, base, global), "traversal bind pose evaluates");
    auto solve = [&](const PlayerHandTargets& targets) {
        const auto result = applyPlayerHandConstraints(rig, skeleton, base, global, targets, local, solved);
        expect(result.applied(), "traversal pose remains valid");
        return result;
    };
    solve(grips);
    neutral = solved;
    const auto hand = [&](std::size_t side) {
        return animation::matrixTranslation(solved.joints[rig.arms[side].wrist]);
    };
    const auto shoulder = [&](std::size_t side) {
        return animation::matrixTranslation(global.joints[rig.arms[side].shoulder]);
    };
    const auto origin = animation::matrixTranslation(grips.armsWorld);
    for (std::size_t side = 0; side < 2; ++side) {
        auto targets = grips;
        const float sign = side == 1 ? 1.F : -1.F;
        const float face = origin.x + sign * .41F;
        targets.supportWall = SupportWall{{face + sign * .1F, origin.y + (grips.projectRifleGrip ? 1.5F : 0.F), origin.z},
            {.1F, 1.F, 2.F}, {-sign, 0, 0}, 1.F};
        const auto contact = solve(targets);
        expect(contact.reached[side], "the bracing arm reaches its new socket");
        expect(near(solved.joints[rig.arms[1-side].wrist], neutral.joints[rig.arms[1-side].wrist]),
            "the other arm still carries the weapon");
        assets::GltfMeshData skin;
        if (!assets::skinGltfMesh(mesh, asset, solved, skin).ok()) {
            expect(false, "traversal hands skin");
            return;
        }
        checkWallClearance(mesh, skin, grips, side, face);
        targets.supportWall->center.x += sign * 2.F;
        solve(targets);
        expect(sameGlobals(solved, neutral), "out of reach wall does not disturb the grip");
        targets.supportWall->center.x -= sign * 2.F;
        targets.supportWall->halfExtents.z = .03F;
        solve(targets);
        expect(sameGlobals(solved, neutral), "a finite face must fit the glove");
    }
    auto targets = grips;
    targets.slideAlpha = 1.F;
    expect(solve(targets).reached[1] && hand(1).x > shoulder(1).x && hand(1).y < shoulder(1).y -.12F,
           "slide extends the support arm low and outside");
    targets.slideAlpha = 0.F;
    targets.platformThrowAlpha = 1.F;
    targets.platformThrowPhase = .15F;
    solve(targets);
    const auto windup = hand(1);
    targets.platformThrowPhase = .48F;
    expect(solve(targets).reached[1] && hand(1).z > windup.z + .12F && hand(1).y < windup.y - .1F,
           "platform cast drives the wrist forward and down");
    expect(near(solved.joints[rig.arms[0].wrist], neutral.joints[rig.arms[0].wrist]),
           "platform cast preserves the firing contact");
    targets.platformThrowAlpha = 0.F;
    solve(targets);
    expect(sameGlobals(solved, neutral), "interrupting the gesture restores both contacts");
}

void testWallContactPolicy() {
    using namespace nemisis;
    const auto world = dev::createDevRangeGreyboxWorld();
    movement::PlayerMovementState motion{};
    motion.mode = movement::MovementMode::WallRunning;
    motion.hasWallRunContact = true;
    dev::GreyboxCollisionResult hit{};
    hit.wallPrimitiveId = "wallrun_right_panel_a";
    hit.wallNormal = {-1, 0, 0};
    expect(!confirmedSupportWall(world, hit, motion), "motor grace cannot keep a stale panel");
    hit.nearWallRunSurface = true;
    const auto panel = confirmedSupportWall(world, hit, motion);
    expect(panel && panel->normal.x == -1, "current solid wall supplies its outward normal");
    motion.hasWallRunContact = false;
    expect(!confirmedSupportWall(world, hit, motion), "losing motor contact releases the hand");
    motion.hasWallRunContact = true;
    hit.wallPrimitiveId = "cover_right_mid";
    expect(!confirmedSupportWall(world, hit, motion), "ordinary cover cannot become a brace");
    dev::GreyboxWorld street;
    street.primitives.push_back({"house", dev::GreyboxPrimitiveKind::Cover, {0, 3, 0}, {.2F, 3, 4}, {}, true});
    hit.wallPrimitiveId = "house";
    expect(confirmedSupportWall(street, hit, motion).has_value(), "a fresh facade contact supplies hand support");
    hit.wallNormal = {0, 0, 1};
    expect(!confirmedSupportWall(street, hit, motion), "a thin end face cannot support a wallrun");
    hit.wallNormal = {-1, 0, 0};
    hit.wallPrimitiveId = "absent";
    expect(!confirmedSupportWall(world, hit, motion), "missing panel cannot become a brace");

    PlayerHandTargets targets{};
    CharacterAnimationFrame pose{};
    pose.wallRunAlpha = 1.F;
    weapons::WeaponRuntimeState state{};
    applyTraversalContacts(targets, pose, state, panel);
    expect(targets.supportWall && targets.supportWall->weight == 1.F && targets.allowWallWithdrawal,
           "free hand can follow and leave the panel");
    state.reloading = true;
    applyTraversalContacts(targets, pose, state, panel);
    expect(targets.supportWall && targets.supportWall->weight == 0.F && !targets.allowWallWithdrawal,
           "a reload immediately owns the hand even before the pose catches up");
    state.reloading = false;
    state.adsAlpha = 1.F;
    applyTraversalContacts(targets, pose, state);
    expect(!targets.supportWall && !targets.allowWallWithdrawal,
           "aiming on detach cancels residual hand travel");
}

void testWallWithdrawal(Fixture& fixture) {
    PlayerSkeletalAnimator animator;
    if (!animator.initialize(fixture.mesh)) {
        expect(false, "wall release arm fixture initializes");
        return;
    }
    CharacterAnimationFrame frame;
    auto targets = fixture.targets(0);
    const auto origin = animation::matrixTranslation(targets.armsWorld);
    SupportWall panel{origin + math::Vec3{.51F, 0, 0}, {.1F, 1.F, 2.F}, {-1.F, 0, 0}, 1.F};
    const auto sampleGap = [&] {
        animation::Mat4 palm;
        if (!animator.update(frame, 1.F / 60.F, &targets) || !animator.socketTransform("socket_hand_l", palm)) {
            expect(false, "wall withdrawal evaluates the real left socket");
            return -1.F;
        }
        return distance(animation::matrixTranslation(animation::multiply(targets.armsWorld, palm)),
                        animation::matrixTranslation(targets.leftGripWorld));
    };
    targets.supportWall = panel;
    float previous = sampleGap();
    expect(previous > .15F && animator.stats().handConstraints.brace.has_value(), "a reached wall starts the brace");
    targets.supportWall.reset();
    // A render-root displacement must not drag the hand toward the old panel.
    for (auto* matrix : {&targets.armsWorld, &targets.rightGripWorld, &targets.leftGripWorld})
        matrix->at(0, 3) += 2.F;
    for (int tick = 0; tick < 8; ++tick) {
        const float gap = sampleGap();
        expect(gap >= 0.F && gap < previous && previous - gap < .15F,
               "lost wall releases smoothly toward the moving grip");
        expect(!animator.stats().handConstraints.brace, "withdrawal never reports a fresh wall hit");
        previous = gap;
    }
    expect(previous < .001F, "return to grip completes within 8 frames at 60 Hz");
    panel.center.x += 2.F;
    targets.supportWall = panel;
    expect(sampleGap() > .15F, "fresh contact can rebrace");
    targets.supportWall.reset();
    frame.adsAlpha = 1.F;
    expect(sampleGap() < .001F, "aim interrupts withdrawal immediately");
    frame.adsAlpha = 0.F;
    panel.halfExtents.z = .02F;
    targets.supportWall = panel;
    expect(sampleGap() < .001F, "rejected panel never activates a brace");
    targets.supportWall.reset();
    expect(sampleGap() < .001F, "no withdrawal without a solved contact");

    // The feet can detect a replacement face before the old hand has
    // cleared the previous one. An opposite panel that's outside the
    // arm's reach must release it on the same path as an absent panel.
    panel.halfExtents.z = 2.F;
    targets.supportWall = panel;
    previous = sampleGap();
    expect(previous > .15F, "the actual arms brace again before a face change");
    const auto moved = animation::matrixTranslation(targets.armsWorld);
    targets.supportWall = SupportWall{moved + math::Vec3{-1.2F, 0, 0}, {.1F, 1.F, 2.F}, {1.F, 0, 0}, 1.F};
    float step = 0.F;
    for (int tick = 0; tick < 8; ++tick) {
        const float gap = sampleGap();
        if (tick == 0) step = previous - gap;
        expect(gap >= 0.F && gap < previous && previous - gap < .15F,
               "an ineligible replacement panel cannot interrupt the returning palm");
        expect(!animator.stats().handConstraints.brace, "an ineligible replacement cannot renew the brace");
        previous = gap;
    }
    expect(previous < .001F, "the replaced-panel return ends on the real M4 grip");
    std::cout << "M4 replacement panel first-step grip gap change=" << step << " m\n";
}

// Distances come from the solved deform chains, including the split Rigify
// sleeve. Compare each distal joint in wrist coordinates so a fast magazine
// movement is not mistaken for a finger popping out of the grip.
struct ArmContinuity {
    std::array<math::Vec3, 2> previousElbow{}, previousCuff{};
    std::array<math::Vec3, 5> previousFingers{};
    float elbowStep{}, fingerStep{}, cuffStep{}, maxPhase{}, fingerTravel{};
    bool hadSample{};

    void sample(const PlayerSkeletalAnimator& animator, bool project, float phase) {
        const auto& skeleton = animator.skeleton();
        const auto& pose = *animator.globalPose();
        const auto bone = [&](const std::string& name) -> const animation::Mat4& {
            return pose.joints.at(animation::findJoint(skeleton, name).value());
        };
        maxPhase = std::max(maxPhase, phase);
        for (std::size_t side = 0; side < 2; ++side) {
            const std::string suffix = side ? ".L" : ".R";
            const auto elbow = animation::matrixTranslation(bone((project ? "DEF-forearm" : "lower_arm") + suffix));
            const auto cuff = unit(animation::transformDirection(
                bone((project ? "DEF-forearm" + suffix + ".001" : "lower_arm" + suffix)), {1, 0, 0}));
            expect(animation::isFinite(elbow) && animation::isFinite(cuff), "finite solved arm landmarks");
            if (hadSample) {
                elbowStep = std::max(elbowStep, distance(elbow, previousElbow[side]));
                cuffStep = std::max(cuffStep, distance(cuff, previousCuff[side]));
            }
            previousElbow[side] = elbow;
            previousCuff[side] = cuff;
        }
        const auto& wrist = bone(project ? "DEF-hand.L" : "hand.L");
        const auto frame = pose_detail::InverseBasis::from(wrist).value();
        constexpr std::array digits{"index", "middle", "ring", "little", "thumb"};
        for (std::size_t i = 0; i < digits.size(); ++i) {
            const std::string prefix = project ? (i == 4 ? "DEF-" : "DEF-f_") : "";
            const auto& segment = bone(prefix + (project && i == 3 ? "pinky" : digits[i]) + ".03.L");
            const auto local = frame(animation::matrixTranslation(segment) - animation::matrixTranslation(wrist));
            expect(animation::isFinite(local), "finite distal joint in wrist space");
            if (hadSample) {
                const float delta = distance(local, previousFingers[i]);
                fingerStep = std::max(fingerStep, delta);
                if (phase > .01F) fingerTravel += delta;
            }
            previousFingers[i] = local;
        }
        hadSample = true;
    }

    void verify(bool project, bool exchange) const {
        expect(elbowStep < .205F && cuffStep < .72F, "a grip change cannot flip the elbow or roll the cuff in one tick");
        expect(fingerStep < .010F, "walking and exchange share the same calibrated finger base");
        if (exchange) expect(maxPhase > .93F && fingerTravel > .01F, "the route includes actual finger articulation");
        std::cout << "arm_continuity " << (project ? "M4" : "Vesper") << " exchange=" << exchange
                  << " elbow_m=" << elbowStep << " cuff_chord=" << cuffStep << " finger_local=" << fingerStep
                  << " finger_travel=" << fingerTravel << " phase=" << maxPhase << '\n';
    }
};

void testSwivelFrame() {
    const math::Vec3 reach{0, 0, 1}, outside{1, 0, 0}, previous{0, -1, 0}, opposite{0, 1, 0};
    for (const int hz : {30, 60, 120, 165, 240}) {
        const auto step = pose_detail::limitSwivel(opposite, reach, previous, outside, 1.F / hz);
        expect(step.x > 0.F && std::abs(step.y + std::cos(26.F / hz)) < 1.e-5F &&
               std::abs(step.lengthSquared() - 1.F) < 1.e-5F, "a half turn opens outward at the same angular speed");
    }
    expect(distance(pose_detail::limitSwivel(opposite, reach, previous, outside, 0.F), opposite) < 1.e-6F &&
           distance(pose_detail::limitSwivel(opposite, reach, reach, outside, .01F), opposite) < 1.e-6F,
           "a seek or an axial prior cannot pin the new grip");
    animation::Mat4 collapsed{};
    collapsed.at(0, 0) = 0.F;
    expect(!pose_detail::InverseBasis::from(collapsed), "reject a singular attachment basis");
}

enum class RifleRoute { Traversal, Brake, SprintToAim, FastAim, InterruptedAim, WalkingExchange };

// Measure the finished sleeve relative to both the rotating torso and the
// moving eye. A slide can move the entire character by more than an arm width.
struct IrisArmTrace {
    math::Vec3 clavicle{}, upper{}, eyeElbow{}, cuff{}, thumb{}, middle{};
    float clavicleStep{}, upperStep{}, eyeStep{}, cuffStep{}, digitStep{}, wristBend{};

    void sample(const PlayerSkeletalAnimator& animator, const PlayerHandTargets& targets,
                math::Vec3 camera, std::size_t side, bool cut) {
        const auto& skeleton = animator.skeleton();
        const auto& pose = *animator.globalPose();
        const auto joint = [&](std::string prefix) {
            return animation::findJoint(skeleton, prefix + (side ? ".L" : ".R")).value();
        };
        const auto point = [&](std::string name) { return animation::matrixTranslation(pose.joints[joint(name)]); };
        const auto chest = pose_detail::InverseBasis::from(
            pose.joints[animation::findJoint(skeleton, "ORG-spine.003").value()]).value();
        const auto hand = pose_detail::InverseBasis::from(pose.joints[joint("DEF-hand")]).value();
        const auto shoulder = point("DEF-upper_arm"), elbow = point("DEF-forearm"), wrist = point("DEF-hand");
        const auto step = [&](math::Vec3& previous, math::Vec3 now, float& peak) {
            expect(animation::isFinite(now), "finite Iris landmark");
            if (!cut) peak = std::max(peak, distance(now, previous));
            previous = now;
        };
        step(clavicle, chest(shoulder - point("ORG-shoulder")), clavicleStep);
        step(upper, chest(elbow - shoulder), upperStep);
        step(eyeElbow, animation::transformPoint(targets.armsWorld, elbow) - camera, eyeStep);
        const auto split = animation::findJoint(skeleton, side ? "DEF-forearm.L.001" : "DEF-forearm.R.001");
        step(cuff, unit(animation::transformDirection(pose.joints[split.value()], {1, 0, 0})), cuffStep);
        step(thumb, hand(point("DEF-thumb.03") - wrist), digitStep);
        step(middle, hand(point("DEF-f_middle.03") - wrist), digitStep);
        const auto bind = skeleton.joints[joint("DEF-upper_arm")].bindLocal.translation;
        expect(std::abs(bind.lengthSquared() - clavicle.lengthSquared()) < .00001F,
               "carrying the rifle rotates the clavicle without stretching it");
        const float cosine = pose_detail::dot(unit(wrist - elbow), unit(point("DEF-f_middle.01") - wrist));
        expect(std::isfinite(cosine), "the wrist and middle knuckle have a defined bend");
        wristBend = std::max(wristBend, std::acos(std::clamp(cosine, -1.F, 1.F)) * 57.29578F);
    }

    void verify(RifleRoute route, bool support) const {
        const bool released = support && route == RifleRoute::Traversal;
        expect(clavicleStep < .025F, "a stride change cannot pull the shoulder back to bind pose");
        expect(upperStep < (released ? .12F : .10F) && eyeStep < (released ? .12F : .10F),
               "the elbow follows the chest and hand without a one-tick snap");
        expect(wristBend < 85.F && cuffStep < (released ? 1.12F : .50F),
               "the palm cannot fold back or flip the split sleeve");
        expect(digitStep < (released ? .045F : .006F), "thumb and fingers open progressively from the grip");
        std::cout << "iris_arm route=" << static_cast<int>(route) << " support=" << support
                  << " clavicle_m=" << clavicleStep << " chest_elbow_m=" << upperStep << " eye_elbow_m=" << eyeStep
                  << " wrist_deg=" << wristBend << " cuff_chord=" << cuffStep << " digit_m=" << digitStep << '\n';
    }
};

// Match the opening of --m4-handling-check and --a1-handling-check.
// Brake repeats the same approach, then lets go without aiming.
PlayerInputCommand handlingInput(unsigned tick, RifleRoute route) {
    PlayerInputCommand cmd{};
    cmd.tick = tick;
    cmd.sprintHeld = cmd.tacticalSprintHeld = tick >= 12 && tick < 66;
    cmd.move.y = cmd.sprintHeld ? 1.F : 0.F;
    cmd.adsHeld = route != RifleRoute::Brake && tick >= 66 && tick < 98;
    cmd.fireHeld = cmd.adsHeld && tick >= 86 && tick < 94;
    if (route == RifleRoute::InterruptedAim) {
        cmd.adsHeld = tick >= 66 && (tick < 70 || (tick >= 73 && tick < 80) || tick >= 85);
    } else if (route == RifleRoute::WalkingExchange) {
        cmd.move.y = .7F;
        cmd.adsHeld = cmd.sprintHeld = cmd.tacticalSprintHeld = false;
        cmd.fireHeld = tick >= 57 && tick < 65;
        cmd.reloadPressed = tick == 87;
    }
    return cmd;
}

struct RifleDrawTrace {
    math::Vec3 previousMuzzle{};
    math::Vec3 previousSupport{};
    float peakMuzzleStep = 0.F;
    float peakSupportStep = 0.F;
    bool aimedBeforeZoom = false;
    bool firedFromAim = false;

    void sample(unsigned tick, const nemisis::dev::DevRangeRenderSceneDesc& scene,
                const nemisis::dev::FirstPersonPresentation& active, bool fired) {
        const auto& p = scene.player;
        if (!active.muzzleWorld || !active.leftGripWorld) {
            expect(false, "handling capture needs both the muzzle and support grip");
            return;
        }
        // Stationary look until the shot. Exclude translation of the running player.
        const auto muzzle = animation::matrixTranslation(*active.muzzleWorld) - p.cameraPosition;
        const auto support = animation::matrixTranslation(*active.leftGripWorld) - p.cameraPosition;
        expect(animation::isFinite(muzzle) && animation::isFinite(support), "finite rifle draw");
        if (tick == 65) expect(p.animation.sprintCarryAlpha > .99F, "capture starts in full carry");
        if (tick >= 66 && tick < 86) {
            peakMuzzleStep = std::max(peakMuzzleStep, distance(muzzle, previousMuzzle));
            peakSupportStep = std::max(peakSupportStep, distance(support, previousSupport));
        }
        previousMuzzle = muzzle;
        previousSupport = support;
        if (tick == 85) expect(p.animation.sprintCarryAlpha < .001F, "the carry has finished");

        if (p.weapon.adsAlpha < .999F || (tick >= 86 && !fired)) return;
        checkSight(tick, scene, active, fired);
    }

    void checkSight(unsigned tick, const nemisis::dev::DevRangeRenderSceneDesc& scene,
                    const nemisis::dev::FirstPersonPresentation& active, bool fired) {
        const auto& p = scene.player;
        const auto* asset = scene.meshCatalog ? scene.meshCatalog->findByAssetId(active.weaponAssetId) : nullptr;
        if (!asset || !asset->meshData) {
            expect(false, "handling capture uses the imported weapon");
            return;
        }
        const auto& markers = asset->meshData->nodeMarkers;
        const auto sight = std::ranges::find_if(markers, [](const auto& m) { return m.name == "socket_ads_sight"; });
        if (sight == markers.end()) {
            expect(false, "the physical sight marker exists");
            return;
        }
        const auto forward = viewVectors(p.cameraView).forward;
        const auto axis = unit(animation::transformDirection(active.weaponWorld, sight->worldForward));
        if (fired) {
            firedFromAim |= tick == 86;
            expect(p.animation.fireAlpha > .99F && distance(axis, forward) > .01F, "ADS retains the shot impulse");
            return;
        }
        expect(p.animation.sprintCarryAlpha < .001F, "a completed draw leaves no sprint pose to resurface");
        const auto optic = animation::transformPoint(active.weaponWorld, sight->worldPosition);
        const auto target = p.cameraPosition + forward * (scene.projectRifleReady ? .14F : .52F);
        expect(distance(optic, target) < .0005F && distance(axis, forward) < .0001F,
               "the physical sight stays centered from the first fully aimed tick until fire");
        aimedBeforeZoom |= p.adsAlpha < .8F;
    }

    void verify(bool project, RifleRoute route) const {
        expect(peakMuzzleStep > .01F && peakMuzzleStep < (project ? .08F : .18F),
               "the rifle leaves sprint without a one-tick muzzle sweep");
        expect(peakSupportStep < .05F, "the forward grip travels less than five cm per tick during the draw");
        if (route != RifleRoute::Brake) expect(aimedBeforeZoom && firedFromAim, "the capture includes early lock and aimed fire");
        const char* phase = route == RifleRoute::Brake ? "brake" : route == RifleRoute::FastAim ? "fast" : "ADS";
        std::cout << "rifle_draw " << (project ? "M4 " : "Vesper ") << phase
                  << " muzzle_step_m=" << peakMuzzleStep << " support_step_m=" << peakSupportStep << '\n';
    }
};


void checkIrisPoleFallback(const PlayerSkeletalAnimator& animator, const PlayerHandTargets& targets) {
    auto skeleton = animator.skeleton();
    auto pose = *animator.globalPose();
    PlayerHandConstraintRig rig;
    if (!buildPlayerHandConstraintRig(skeleton, rig) || !targets.elbowPolesModel) {
        expect(false, "Iris has two fitted poles");
        return;
    }
    auto& arm = skeleton.joints[rig.arms[0].shoulder];
    const auto parent = arm.parent;
    auto& clavicle = skeleton.joints[parent];
    const auto chest = clavicle.parent;
    const auto fit = [&] { return pose_detail::fittedElbows(skeleton, pose, rig, targets, {}, 0.F); };
    clavicle.name = "other";
    const auto generic = fit();
    if (!generic) {
        expect(false, "an alternate hierarchy can use the general elbow plane");
        return;
    }
    expect(distance((*generic)[0], (*targets.elbowPolesModel)[0]) > .01F, "Iris uses the chest-relative pole");
    const auto fallsBack = [&] {
        const auto result = fit();
        return result && distance((*result)[0], (*generic)[0]) < .00001F;
    };
    clavicle.name = "ORG-shoulder.R";
    arm.parent = -1;
    expect(fallsBack(), "an absent clavicle falls back to the general pole");
    arm.parent = static_cast<int>(skeleton.joints.size());
    expect(fallsBack(), "an invalid clavicle index cannot be dereferenced");
    arm.parent = parent;
    clavicle.parent = static_cast<int>(skeleton.joints.size());
    expect(fallsBack(), "an invalid chest index cannot be dereferenced");
    clavicle.parent = chest;
    pose.joints[chest].values.fill(0.F);
    expect(fallsBack(), "a degenerate chest frame cannot rotate the trigger pole");
}

void testRifleCapture(nemisis::dev::DevRangeRenderSceneDesc scene, const assets::GltfMeshData& arms,
                      const assets::GltfMeshData* body, RifleRoute route) {
    using namespace nemisis;
    constexpr float dt = 1.F / 60.F;
    const auto world = dev::createDevRangeGreyboxWorld();
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor;
    movement::PlayerMovementState motion{};
    CameraRigState camera{};
    CharacterAnimationState state{};
    PlayerSkeletalAnimator animator;
    weapons::WeaponSystem loadout;
    loadout.registerPrototypeLoadout();
    const auto* rifle = loadout.findWeapon("ar_01");
    if (!rifle || !animator.initialize(arms, body)) {
        expect(false, "traversal rig and rifle initialize");
        return;
    }
    // Exercise both the base rifle and a quick-handling kit, without
    // depending on a particular set of attachments in this rig test.
    auto weapon = *rifle;
    if (route == RifleRoute::FastAim) weapon.adsTimeSeconds = .13F;
    auto& p = scene.player;
    p.activeWeaponId = p.weapon.weaponId = rifle->id;
    p.weapon.ammoInMagazine = 30;
    p.hasCameraRig = p.hasAnimationFrame = p.hasMovementState = true;
    unsigned seen = 0;
    unsigned withoutRightWall = 0;
    const bool traversal = route == RifleRoute::Traversal;
    RifleDrawTrace draw;
    ArmContinuity continuity;
    std::array<IrisArmTrace, 2> iris;
    const bool exchange = route == RifleRoute::WalkingExchange;
    const bool trackArms = exchange || route == RifleRoute::InterruptedAim;
    if (!traversal) motion.position = {9.5F, 0.F, -19.F};
    const unsigned duration = traversal ? 300U : exchange ? 270U : route == RifleRoute::InterruptedAim ? 120U : 98U;
    for (unsigned tick = 0; tick < duration; ++tick) {
        const auto cmd = traversal ? dev::traversalCheckInput(tick, motion, p.view, camera, state)
                                   : handlingInput(tick, route);
        applyLook(p.view, cmd.look);
        const auto view = viewVectors(p.view);
        const auto hit = movement::stepFacilityMotor(motion, motor, world, collision,
            commandRelativeToView(cmd, p.view), view.forward, dt);
        const auto wall = confirmedSupportWall(world, hit, motion);
        p.position = motion.position;
        p.movementMode = motion.mode;
        p.movementTech = motion.tech;
        p.wallRunTimeRemaining = motion.wallRunTimeRemaining;
        p.hasWallRunContact = motion.hasWallRunContact;
        weapons::FireRequest request{};
        request.adsHeld = cmd.adsHeld;
        request.sprinting = cmd.sprintHeld;
        request.triggerHeld = cmd.fireHeld;
        request.reloadPressed = cmd.reloadPressed;
        request.movementSpeed = cameraRigHorizontalSpeed(motion.velocity);
        request.airborne = motion.mode == movement::MovementMode::Airborne;
        request.fixedDeltaSeconds = dt;
        const auto shot = weapons::simulateWeaponTick(weapon, p.weapon, request);
        if (shot.fired) p.shotFeedback = dev::FirstPersonShotFeedback{p.weapon.weaponId, shot.shotIndex};
        const auto cam = updateCameraRig(camera, {motion.position, motion.velocity, motion.mode, p.view,
            p.weapon, cmd.adsHeld, cmd.sprintHeld, cmd.tacticalSprintHeld, motion.crouchFraction, dt, .65F, motion.wallRunNormal,
            motion.landedThisTick ? motion.lastLandingSpeed : 0.F});
        p.cameraPosition = cam.position;
        p.cameraView = cam.view;
        p.cameraRollDegrees = cam.rollDegrees;
        p.headBobOffset = cam.headBobOffset;
        p.weaponSwayOffset = cam.weaponSwayOffset;
        p.speed01 = cam.speed01;
        p.adsAlpha = cam.adsAlpha;
        p.verticalFovDegrees = cam.verticalFovDegrees;
        p.animation = updateCharacterAnimation(state, {.velocity = motion.velocity, .movementMode = motion.mode,
            .movementTech = motion.tech, .weapon = p.weapon, .speed01 = cam.speed01, .cameraRollDegrees = cam.rollDegrees,
            .fixedDeltaSeconds = dt, .hasWallRunContact = motion.hasWallRunContact, .adsHeld = cmd.adsHeld,
            .sprintHeld = cmd.sprintHeld, .tacticalSprintHeld = cmd.tacticalSprintHeld, .crouchHeld = motion.crouched,
            .facingForward = view.horizontalForward, .facingRight = view.horizontalRight, .weaponFired = shot.fired,
            .landingSpeed = motion.landedThisTick ? motion.lastLandingSpeed : 0.F});
        auto pose = p.animation;
        animation::Mat4 eye, mount;
        if (body) {
            pose.upperBodyAlpha = 0.F;
            const ProjectRifleAim aim{projectWeaponChestFollowWeight(pose, cam.adsAlpha, cam.view.pitchDegrees),
                cam.view.pitchDegrees + projectRootWeight(pose) * pose.thirdPersonBodyPitchDegrees,
                cam.view.yawDegrees - p.view.yawDegrees};
            if (!animator.samplePose(pose, dt, aim, PlayerGripPose::RifleSupport) ||
                !animator.socketTransform("socket_fps_eye", eye) || !animator.socketTransform("socket_rifle_ready", mount)) {
                expect(false, "Project samples the animated eye and rifle mount");
                return;
            }
            const auto root = firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(p));
            p.cameraPosition = animation::transformPoint(root, animation::matrixTranslation(eye));
            p.cameraPosition.y += camera.airEyeOffset - camera.landingEyeOffset;
            p.rifleReadyMount = mount;
            p.rifleIdleCarryWeight = animator.rifleIdleCarryWeight();
        } else {
            using Clip = CharacterAnimationClip;
            if (pose.upperBodyClip != Clip::Idle) pose.locomotionClip = Clip::Ads;
            else if (pose.locomotionClip != Clip::Land && pose.locomotionClip != Clip::Sprint) pose.locomotionClip = Clip::Idle;
            if (!animator.samplePose(pose, dt, {}, PlayerGripPose::Vesper)) {
                expect(false, "A1 samples the traversal pose");
                return;
            }
        }
        if (exchange && !body && pose.reloadAlpha > 0.F) {
            const auto* field = scene.meshCatalog->findByAssetId(dev::kVesperAssetId);
            if (!field || !field->meshData ||
                !animator.applyVesperCup(*field->meshData, pose.reloadActionTime, pose.reloadAlpha)) {
                expect(false, "Vesper cup follows the moving exchange");
                return;
            }
        }
        const auto active = dev::evaluateFirstPersonPresentation(scene);
        if (active.weaponAssetId != (body ? dev::kProjectReadyWeaponAssetId : dev::kVesperAssetId) ||
            !active.rightGripWorld || !active.leftGripWorld) {
            expect(false, "traversal has the selected rifle and both weapon grips");
            return;
        }
        PlayerHandTargets targets{firstPersonAttachmentMatrix(active.rig.arms), *active.rightGripWorld,
                                   *active.leftGripWorld, {}, body != nullptr};
        targets.projectSupportRelease = active.projectSupportRelease;
        applyTraversalContacts(targets, pose, p.weapon, wall);
        animator.fitElbowPolesToHands(targets);
        if (body && traversal && tick == 0) checkIrisPoleFallback(animator, targets);
        if (!animator.skinPose(&targets, SkinningOutput::JointPalettes)) {
            expect(false, "the route solves both hand targets");
            return;
        }
        const auto& contacts = animator.stats().handConstraints;
        if (body) {
            animation::Mat4 solvedEye, solvedMount;
            expect(animator.socketTransform("socket_fps_eye", solvedEye) && near(eye, solvedEye) &&
                   animator.socketTransform("socket_rifle_ready", solvedMount) && near(mount, solvedMount),
                   "the final arm solve preserves the sampled camera and rifle mount");
            if (route == RifleRoute::InterruptedAim && tick + 1 == duration) {
                expect(p.weapon.adsAlpha > .999F && pose.fireAlpha < .001F,
                       "interrupted ADS returns to a steady aim after the shot");
                draw.checkSight(tick, scene, active, false);
            }
            const bool cut = tick == 0 || (traversal && (tick == 150 || tick == 225));
            for (std::size_t side = 0; side < iris.size(); ++side) {
                expect(contacts.reached[side] && contacts.residualMeters[side] <= .00101F &&
                       contacts.orientationResidualDegrees[side] < .1F, "both Iris palms reach their current targets");
                iris[side].sample(animator, targets, p.cameraPosition, side, cut);
            }
        }
        if (!traversal) {
            expect(contacts.reached[0] && contacts.reached[1] && !contacts.brace &&
                   contacts.residualMeters[0] < .001F && contacts.residualMeters[1] < .001F,
                   "both hands stay on the rifle through sprint, braking and recoil");
            if (trackArms) continuity.sample(animator, body != nullptr, pose.reloadActionTime);
            else draw.sample(tick, scene, active, shot.fired);
            continue;
        }
        std::optional<float> triggerGap;
        if (body) {
            animation::Mat4 palm;
            if (!animator.socketTransform("socket_palm_r", palm)) {
                expect(false, "Project exposes the right palm");
                return;
            }
            triggerGap = distance(animation::transformPoint(targets.armsWorld, animation::matrixTranslation(palm)),
                                  animation::matrixTranslation(targets.rightGripWorld));
        }
        const unsigned prior = seen;
        dev::recordTraversalCheck(seen, p.animation, contacts, cam.rollDegrees, tick, wall, triggerGap);
        if (seen != prior && tick >= 150) {
            std::cout << "traversal witness tick=" << tick << " roll=" << cam.rollDegrees
                      << " pressure=" << (contacts.brace ? contacts.brace->weight : 0.F);
            if (triggerGap) std::cout << " trigger_gap_m=" << *triggerGap;
            std::cout << '\n';
        }
        // The lean, camera and even a solved hand from a discarded sample
        // cannot stand in for the live right-hand panel.
        if (tick < 299) {
            dev::recordTraversalCheck(withoutRightWall, p.animation, contacts, cam.rollDegrees, tick,
                                      tick < 225 ? wall : std::nullopt, triggerGap);
        }
    }
    if (body) {
        iris[0].verify(route, false);
        iris[1].verify(route, true);
    }
    if (!traversal) {
        if (trackArms) continuity.verify(body != nullptr, exchange);
        else draw.verify(body != nullptr, route);
        return;
    }
    expect(withoutRightWall == 31U, "losing the second panel leaves the capture incomplete");
    expect(seen == (body ? 95U : 63U), "each capture must satisfy its own complete traversal contract");
    std::cout << "traversal_mask " << (body ? "Project" : "A1") << ' ' << seen << '\n';
}

void testRifleCaptures(const nemisis::dev::DevRangeRenderSceneDesc& scene, const assets::GltfMeshData& arms,
                       const assets::GltfMeshData* body = nullptr) {
    for (const auto route : {RifleRoute::Traversal, RifleRoute::Brake, RifleRoute::SprintToAim, RifleRoute::FastAim,
                             RifleRoute::InterruptedAim, RifleRoute::WalkingExchange}) {
        testRifleCapture(scene, arms, body, route);
    }
}


// The panel remains valid throughout the yaw sweep. Measure in the arm rig so
// camera travel cannot mask a discontinuity in either the glove or the elbow.
void testVesperWallTurn(Fixture& f, int hz, float direction, bool left) {
    namespace dev = nemisis::dev;
    PlayerSkeletalAnimator animator;
    if (!animator.initialize(f.mesh)) {
        expect(false, "Vesper turn rig initializes");
        return;
    }
    dev::DevRangeRenderSceneDesc scene{};
    scene.a1MatchPrimary = scene.useHandConstraints = true;
    scene.meshCatalog = &f.catalog;
    scene.meshResources = &f.lookup;
    auto& p = scene.player;
    p.activeWeaponId = p.weapon.weaponId = "ar_01";
    p.activeWeaponClass = nemisis::weapons::WeaponClass::AssaultRifle;
    p.hasAnimationFrame = p.hasCameraRig = p.hasWallRunContact = true;
    p.movementMode = nemisis::movement::MovementMode::WallRunning;
    p.cameraPosition = {3.F, 1.65F, -2.F};
    p.animation.wallRunAlpha = 1.F;
    // On the right, pitch and bank put the near shoulder across the plane
    // before the view reaches the side-facing limit.
    p.cameraView.pitchDegrees = left ? 0.F : 25.F;
    p.cameraRollDegrees = left ? 0.F : 12.F;
    const float sign = left ? 1.F : -1.F;
    const std::size_t side = left ? 1 : 0;
    const SupportWall wall{{3.F + sign * .60F, 1.5F, -2.F}, {.18F, 1.5F, 3.4F}, {-sign, 0, 0}, 1.F};
    float maxStep = 0, palmSpeed = 0, elbowSpeed = 0, axisSpeed = 0, retained = 0;
    math::Vec3 previous{}, previousAxis{}, previousElbow{};
    constexpr std::array irregular{.008, .015, .004, .012, .007, .011};
    double time = 0;
    bool returned = false;
    bool interrupt = false;
    for (unsigned i = 0; ; ++i) {
        const double step = hz ? 1. / hz : irregular[i % irregular.size()];
        const double next = time + step >= 1. - 1e-8 ? 1. : time + step;
        const float dt = interrupt ? 1.F / 60.F : i ? static_cast<float>(next - time) : 0.F;
        if (i) time = next;
        // 180 degrees/s out to 60 degrees, hold, then reverse to the panel.
        const float yaw = std::min(60.F, static_cast<float>(.5 - std::abs(time - .5)) * 180.F);
        p.cameraView.yawDegrees = direction * yaw;
        if (interrupt) {
            if (direction > 0) p.adsAlpha = p.weapon.adsAlpha = p.animation.adsAlpha = 1.F;
            else p.animation.fireAlpha = 1.F;
        }
        if (!animator.samplePose(p.animation, dt, {}, PlayerGripPose::Vesper)) {
            expect(false, "Vesper turning pose samples");
            return;
        }
        const auto active = dev::evaluateFirstPersonPresentation(scene);
        if (!active.rightGripWorld || !active.leftGripWorld) {
            expect(false, "Vesper turn retains both authored grips");
            return;
        }
        PlayerHandTargets targets{firstPersonAttachmentMatrix(active.rig.arms),
                                  *active.rightGripWorld, *active.leftGripWorld};
        applyTraversalContacts(targets, p.animation, p.weapon, wall);
        animator.fitElbowPolesToHands(targets);
        animation::Mat4 palm, other;
        if (!animator.skinPose(&targets, SkinningOutput::JointPalettes) ||
            !animator.socketTransform(left ? "socket_hand_l" : "socket_hand_r", palm) ||
            !animator.socketTransform(left ? "socket_hand_r" : "socket_hand_l", other)) {
            expect(false, "Vesper wall turn solves both actual hands");
            return;
        }
        const auto residual = [&](const animation::Mat4& socket, const animation::Mat4& grip) {
            return distance(animation::transformPoint(targets.armsWorld, animation::matrixTranslation(socket)),
                            animation::matrixTranslation(grip));
        };
        const auto at = animation::matrixTranslation(palm);
        const auto axis = unit(animation::transformDirection(palm, {0, 0, 1}));
        const auto elbow = animation::matrixTranslation(animator.globalPose()->joints[f.rig.arms[side].elbow]);
        const auto gap = residual(palm, left ? targets.leftGripWorld : targets.rightGripWorld);
        const auto& brace = animator.stats().handConstraints.brace;
        retained = std::max(retained, residual(other, left ? targets.rightGripWorld : targets.leftGripWorld));
        if (interrupt) {
            expect(!brace && gap < .001F, "full ADS or firing reclaims the brace hand in the same tick");
            break;
        }
        if (!i || time == 1.)
            expect(brace && brace->side == side && gap > .25F, "turn begins and ends with a solved brace");
        if (time > .45 && time < .55) {
            expect(!brace && gap < .001F, "looking off the panel returns to the moving weapon");
            returned = true;
        }
        if (i) {
            maxStep = std::max(maxStep, distance(previous, at));
            palmSpeed = std::max(palmSpeed, distance(previous, at) / dt);
            elbowSpeed = std::max(elbowSpeed, distance(previousElbow, elbow) / dt);
            axisSpeed = std::max(axisSpeed, distance(previousAxis, axis) / dt);
        }
        previous = at;
        previousAxis = axis;
        previousElbow = elbow;
        interrupt = time == 1.;
    }
    expect(returned && retained < .001F, "the opposite hand stays on its actual grip");
    expect(palmSpeed < 7.F && elbowSpeed < 7.F && axisSpeed < 14.F,
           "palm, elbow and glove axis travel continuously on both sides of the turn");
    std::cout << "Vesper turn hz=" << hz << " direction=" << direction << " left=" << left
              << " peak_m=" << maxStep << " palm_mps=" << palmSpeed << " elbow_mps=" << elbowSpeed
              << " axis_per_s=" << axisSpeed << " retained_m=" << retained << '\n';
}

#ifdef NEMISIS_PROJECT_FPS_CANDIDATE_ROOT
// Fixed-step presentation inputs only. The real motor, prediction, hit and
// ammunition checks live in the match fixtures. Keep the 31 -> 34 sample
// boundary of the measured wall route, including the shot on tick 31.
void advanceIrisRoute(nemisis::dev::DevRangePlayerRenderState& player, CharacterAnimationState& state,
                      int tick, float side) {
    using namespace nemisis::movement;
    constexpr float dt = 1.F / 60.F;
    const bool wall = tick >= 24 && tick < 30;
    const bool grounded = tick <= 20 || tick == 111;
    const bool fired = tick == 31 || tick == 71 || tick == 111;
    CharacterAnimationInput input{};
    input.fixedDeltaSeconds = dt;
    input.facingRight = {-1, 0, 0};
    input.hasWallRunContact = wall;
    input.movementMode = wall ? MovementMode::WallRunning : grounded ? MovementMode::Grounded : MovementMode::Airborne;
    input.sprintHeld = tick < 30;
    input.adsHeld = tick >= 30 && (tick < 71 || tick >= 77);
    input.weaponFired = fired;
    input.speed01 = .94F;
    input.velocity = {0, grounded ? 0.F : 7.F - .37F * (tick - 21), 8.F};
    if (wall) input.movementTech.wallRunNormal = {-side, 0, 0};
    if (tick >= 30) {
        const float rise = tick < 71 ? 6.78F - .367F * (tick - 30) :
            tick < 111 ? 7.35F - .367F * (tick - 71) : 7.35F - .367F * (tick - 112);
        input.velocity = {tick < 72 ? -6.2F * side : 6.2F * side, grounded ? 0.F : rise, 6.F};
        player.position = player.position + input.velocity * dt;
    }
    // The early cast is cancelled by ground support, with an immediate
    // rebound at 71. A second landing at 111 lasts a single tick.
    if (tick == 69 || tick == 70) {
        triggerDoubleJumpPlatform(input.movementTech, {});
        input.movementTech.doubleJumpPlatformThrown = tick == 69;
    }
    auto& weapon = player.weapon;
    weapon.adsAlpha = std::clamp(weapon.adsAlpha + (input.adsHeld ? dt : -dt) / .18F, 0.F, 1.F);
    weapon.timeSinceLastShotSeconds += dt;
    if (fired) {
        ++weapon.shotIndex;
        --weapon.ammoInMagazine;
        weapon.timeSinceLastShotSeconds = 0.F;
    }
    input.weapon = weapon;
    player.movementMode = input.movementMode;
    player.hasWallRunContact = wall;
    player.speed01 = input.speed01;
    player.adsAlpha = std::lerp(player.adsAlpha, weapon.adsAlpha, 1.F - std::exp(-10.F * dt));
    player.animation = updateCharacterAnimation(state, input);
    player.animation.upperBodyAlpha = 0.F;
    if (fired) expect(player.animation.fireAlpha == 1.F, "each route shot kicks in its own fixed tick");
    if (tick == 111) expect(hasCharacterAnimationEvent(player.animation, CharacterAnimationEvent::Land),
                            "a one-tick landing keeps its contact");
    if (tick == 112) expect(hasCharacterAnimationEvent(player.animation, CharacterAnimationEvent::JumpStart),
                            "the following jump is immediate");
}

void checkIrisWallReturn(const assets::GltfMeshData& arms, const assets::GltfMeshData& body,
                         nemisis::dev::DevRangeRenderSceneDesc desc, math::Vec3 localSight, float side, int hz,
                         bool replacement = false) {
    namespace dev = nemisis::dev;
    PlayerSkeletalAnimator animator;
    if (!animator.initialize(arms, &body)) {
        expect(false, "Iris wall return binds both meshes");
        return;
    }
    const auto wrist = animation::findJoint(animator.skeleton(), "DEF-hand.L");
    if (!wrist) {
        expect(false, "Iris has a support wrist");
        return;
    }
    auto& p = desc.player;
    p.weapon.ammoInMagazine = 30;
    p.weapon.timeSinceLastShotSeconds = 1.F;
    CharacterAnimationState state{};
    core::FixedStepAccumulator clock({60., .25});
    constexpr std::array intervals{.004, .011, .038, .006, .015};
    constexpr int end = 128;
    int tick = 0;
    float maxStep = 0.F, maxTriggerGap = 0.F, maxGripGap = 0.F, gap34 = 0.F, settledSight = 0.F;
    math::Vec3 previousWrist{};
    std::optional<animation::Mat4> shotMount;
    float turn = 0.F;
    bool braced = false, grouped = false, reboundGrouped = false;
    for (unsigned present = 0; tick < end && present < 800; ++present) {
        clock.advance(hz ? 1. / hz : intervals[present % intervals.size()]);
        const int before = tick;
        while (clock.shouldStep() && tick < end) {
            advanceIrisRoute(p, state, ++tick, side);
            clock.consumeStep();
        }
        if (before == tick) continue;
        const auto& pose = p.animation;
        const ProjectRifleAim aim{projectWeaponChestFollowWeight(pose, p.adsAlpha, 0),
                                  projectRootWeight(pose) * pose.thirdPersonBodyPitchDegrees, 0};
        animation::Mat4 eye, mount;
        if (!animator.samplePose(pose, (tick - before) / 60.F, aim, PlayerGripPose::RifleSupport) ||
            !animator.socketTransform("socket_fps_eye", eye) || !animator.socketTransform("socket_rifle_ready", mount)) {
            expect(false, "the route samples the eye and weapon on the same skeleton");
            return;
        }
        const auto root = firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(p));
        p.cameraPosition = animation::transformPoint(root, animation::matrixTranslation(eye));
        p.rifleReadyMount = mount;
        p.rifleIdleCarryWeight = animator.rifleIdleCarryWeight();
        const auto active = dev::evaluateFirstPersonPresentation(desc);
        if (!active.rightGripWorld || !active.leftGripWorld || !active.muzzleWorld) {
            expect(false, "the moving Iris provides both grips and its muzzle");
            return;
        }
        PlayerHandTargets targets{root, *active.rightGripWorld, *active.leftGripWorld, {}, true};
        std::optional<SupportWall> panel;
        if (p.hasWallRunContact) panel = SupportWall{{.64F * side, 1.5F, 0}, {.1F, 1.45F, 2.F}, {-side, 0, 0}, 1.F};
        if (replacement && tick >= 30 && tick <= 35) {
            // The new panel's near face is inside the previous arm's reach
            // plane behind the shoulder. The rig cannot plant on it.
            panel = SupportWall{p.position + math::Vec3{.07F, 1.5F, 0}, {.1F, 1.45F, 2.F}, {-1.F, 0, 0}, 1.F};
        }
        applyTraversalContacts(targets, pose, p.weapon, panel);
        animator.fitElbowPolesToHands(targets);
        animation::Mat4 left, right, solvedEye;
        if (!animator.skinPose(&targets, SkinningOutput::JointPalettes) || !animator.globalPose() ||
            !animator.socketTransform("socket_fps_eye", solvedEye) ||
            !(animator.socketTransform("socket_palm_l", left) || animator.socketTransform("socket_palm_l_proposal", left)) ||
            !(animator.socketTransform("socket_palm_r", right) || animator.socketTransform("socket_palm_r_proposal", right))) {
            expect(false, "the final Iris pose resolves both authored palms");
            return;
        }
        expect(near(eye, solvedEye), "neither arm correction moves the sampled eye");
        const auto& contacts = animator.stats().handConstraints;
        if (tick == 29) braced = contacts.brace && contacts.brace->side == 1 && contacts.reached[1];
        if (tick >= 30 || side < 0.F) expect(!contacts.brace, "a missing or trigger-side panel cannot renew a brace");
        const auto world = [&](const animation::Mat4& socket) {
            return animation::transformPoint(root, animation::matrixTranslation(socket));
        };
        const float leftGap = distance(world(left), animation::matrixTranslation(*active.leftGripWorld));
        const float rightGap = distance(world(right), animation::matrixTranslation(*active.rightGripWorld));
        const auto relative = world(animator.globalPose()->joints[*wrist]) - p.position;
        const float step = distance(relative, previousWrist);
        previousWrist = relative;
        expect(std::isfinite(step + leftGap + rightGap), "socket measurements are finite");
        if (tick >= 30 && tick <= 39) maxStep = std::max(maxStep, step);
        if (tick == 31) shotMount = active.weaponWorld;
        if (tick == 34 && shotMount) {
            grouped = before == 31;
            gap34 = leftGap;
            float trace = 0.F;
            for (const auto axis : {math::Vec3{1, 0, 0}, math::Vec3{0, 1, 0}, math::Vec3{0, 0, 1}}) {
                const auto a = unit(animation::transformDirection(*shotMount, axis));
                const auto b = unit(animation::transformDirection(active.weaponWorld, axis));
                trace += a.x * b.x + a.y * b.y + a.z * b.z;
            }
            turn = std::acos(std::clamp(.5F * (trace - 1.F), -1.F, 1.F)) * 57.29578F;
        }
        if (tick == 114) reboundGrouped = before == 111;
        if (tick >= 29) maxTriggerGap = std::max(maxTriggerGap, rightGap);
        if (tick >= 39) maxGripGap = std::max(maxGripGap, leftGap);
        // Seven fixed ticks after the landing shot the 105 ms recoil
        // envelope has ended. Check the entire remaining upward flight.
        if (tick >= 118) {
            const float gap = distance(animation::transformPoint(active.weaponWorld, localSight),
                                       p.cameraPosition + viewVectors(p.cameraView).forward * .14F);
            expect(std::isfinite(gap), "the authored sight remains finite");
            settledSight = std::max(settledSight, gap);
        }
    }
    std::cout << "IRIS_RETURN side=" << side << " hz=" << hz << " replacement=" << replacement
              << " peakStep=" << maxStep << " gap34=" << gap34
              << " turn31to34=" << turn
              << " trigger=" << maxTriggerGap << " returned=" << maxGripGap << " settledSight=" << settledSight << '\n';
    expect(tick == end && p.weapon.shotIndex == 3 && grouped == (hz == 0) && reboundGrouped == (hz == 0),
           "the route includes all shots and both irregular three-tick catch-ups");
    expect(shotMount && turn > 0.F && turn < 13.F, "the sight settles after the shot without excessive wall roll");
    expect(braced == (side > 0.F) && (side > 0.F ? gap34 > .06F : gap34 < .002F),
           "only the panel-side support hand is still returning through the grouped sample");
    expect(maxStep < (hz ? .14F : .27F), "the returning wrist has a bounded root-relative step");
    expect(maxTriggerGap <= .00101F && maxGripGap < .002F, "both palms stay on the grips after return through rebound");
    expect(p.adsAlpha > .999F && settledSight < .001F, "the settled sight is on the displayed ray at 14 cm");
}

// Hold the actual sampled shoulder and eye still. This isolates the exchange
// mount from gait, which would otherwise mask a second muzzle displacement.
void checkIrisExchangeReturn(nemisis::dev::DevRangeRenderSceneDesc desc, math::Vec3 sight) {
    namespace dev = nemisis::dev;
    auto& p = desc.player;
    CharacterAnimationState state{};
    CharacterAnimationInput input{};
    input.weapon = p.weapon;
    input.weapon.ammoInMagazine = 1;
    input.weapon.timeSinceLastShotSeconds = 1.F;
    input.movementMode = nemisis::movement::MovementMode::Sliding;
    input.velocity = {0, 0, 7};
    input.speed01 = .8F;
    p.movementMode = input.movementMode;
    for (int tick = 0; tick <= 168; ++tick) {
        input.weapon.reloading = tick < 114;
        input.weapon.reloadProgress = std::min(1.F, tick / 114.F);
        input.weaponFired = tick == 114;
        if (input.weaponFired) {
            ++input.weapon.shotIndex;
            input.weapon.ammoInMagazine = 29;
            input.weapon.timeSinceLastShotSeconds = 0.F;
        } else input.weapon.timeSinceLastShotSeconds += input.fixedDeltaSeconds;
        input.adsHeld = tick >= 114;
        input.weapon.adsAlpha = std::clamp((tick - 114) / 10.8F, 0.F, 1.F);
        p.adsAlpha = std::lerp(p.adsAlpha, input.weapon.adsAlpha, 1.F - std::exp(-10.F / 60.F));
        p.weapon = input.weapon;
        p.animation = updateCharacterAnimation(state, input);
        if (tick != 57 && tick != 113 && tick != 114 && tick != 168) continue;
        const auto active = dev::evaluateFirstPersonPresentation(desc);
        if (!active.muzzleWorld || !active.leftGripWorld || !active.rightGripWorld) {
            expect(false, "Iris exchange retains muzzle and both grip sockets");
            return;
        }
        if (tick == 57) {
            expect(active.projectSupportRelease > .99F && active.magazineWorldOffset.lengthSquared() > .0001F,
                   "the actual Iris magazine still leaves the receiver and takes the palm with it");
            continue;
        }
        expect(active.projectSupportRelease == 0.F && active.magazineWorldOffset.lengthSquared() == 0.F,
               "the magazine and palm are home before the first shot");
        if (tick == 113) expect(p.animation.reloadAlpha < .043F, "last locked tick is already level");
        if (tick == 114) {
            auto reference = desc;
            reference.player.animation.reloadAlpha = 0.F;
            const auto ready = dev::evaluateFirstPersonPresentation(reference);
            reference.player.animation.reloadAlpha = .8F; // former post-completion weight
            const auto prior = dev::evaluateFirstPersonPresentation(reference);
            if (!ready.muzzleWorld || !prior.muzzleWorld) {
                expect(false, "Iris reference sockets are required");
                return;
            }
            const auto muzzle = animation::matrixTranslation(*ready.muzzleWorld);
            const float oldGap = distance(muzzle, animation::matrixTranslation(*prior.muzzleWorld));
            const float gap = distance(muzzle, animation::matrixTranslation(*active.muzzleWorld));
            expect(p.animation.fireAlpha == 1.F && near(active.weaponWorld, ready.weaponWorld) &&
                   oldGap > .01F && gap < .00001F, "first shot uses the ready mount with full recoil");
            std::cout << "PLAY35_IRIS legacyMuzzleGap=" << oldGap << " muzzleGap=" << gap << '\n';
        }
        if (tick == 168) {
            const auto ray = p.cameraPosition + viewVectors(p.cameraView).forward * .14F;
            expect(p.adsAlpha > .999F && distance(animation::transformPoint(active.weaponWorld, sight), ray) < .001F,
                   "Iris returns to its authored sight line through slide and ADS");
        }
    }
}

void checkIrisResolvedLanding(const assets::GltfMeshData& arms, const assets::GltfMeshData& body,
                              nemisis::dev::DevRangeRenderSceneDesc scene) {
    using namespace nemisis;
    constexpr float dt = 1.F / 60.F;
    const auto* rifle = scene.meshCatalog->findByAssetId(dev::kProjectReadyWeaponAssetId);
    if (!rifle || !rifle->meshData) {
        expect(false, "Iris has a loaded rifle for the landing route");
        return;
    }
    const auto& markers = rifle->meshData->nodeMarkers;
    const auto sight = std::ranges::find(markers, "socket_ads_sight", &novacore::assets::GltfNodeMarker::name);
    if (sight == markers.end()) {
        expect(false, "the landed Iris has an authored sight");
        return;
    }
    dev::GreyboxWorld world;
    world.authored = true;
    world.primitives.push_back({"deck", dev::GreyboxPrimitiveKind::Floor, {0, -.5F, 0}, {3, .5F, 3}, {}, true});
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    std::array<float, 2> peaks{}, shoulderLoads{};
    for (int route = 0; route < 3; ++route) {
        PlayerSkeletalAnimator animator, unloaded;
        if (!animator.initialize(arms, &body) || !unloaded.initialize(arms, &body)) {
            expect(false, "Iris resolves the weighted arms as part of the full operator");
            return;
        }
        movement::PlayerMovementState motion;
        motion.mode = movement::MovementMode::Airborne;
        motion.position.y = .21F;
        motion.velocity.y = route == 0 ? -1.F : -10.F;
        motion.groundJumpAvailable = false;
        CharacterAnimationState character{};
        auto& p = scene.player;
        p.adsAlpha = p.weapon.adsAlpha = route == 2 ? 1.F : 0.F;
        float maxGrip = 0.F, maxSight = 0.F, peak = 0.F, measuredSpeed = 0.F;
        float shoulderLoad = 0.F;
        int contacts = 0;
        for (int tick = 0; tick < 25; ++tick) {
            const auto sweep = movement::stepFacilityMotor(motion, motor, world, collision, {}, {0, 0, 1}, dt);
            p.position = motion.position;
            p.movementMode = motion.mode;
            const float impact = motion.landedThisTick ? motion.lastLandingSpeed : 0.F;
            p.animation = updateCharacterAnimation(character, {.velocity = motion.velocity,
                .movementMode = motion.mode, .movementTech = motion.tech, .weapon = p.weapon,
                .fixedDeltaSeconds = dt, .adsHeld = route == 2, .facingRight = {-1, 0, 0}, .landingSpeed = impact});
            expect(hasCharacterAnimationEvent(p.animation, CharacterAnimationEvent::Land) == motion.landedThisTick,
                   "the Iris landing marker follows the motor's single support edge");
            if (motion.landedThisTick) {
                expect(sweep.grounded, "the Iris impact comes from confirmed support");
                ++contacts;
                measuredSpeed = impact;
            }
            peak = std::max(peak, landingCompression(p.animation));
            const ProjectRifleAim aim{
                projectWeaponChestFollowWeight(p.animation, p.adsAlpha, 0),
                projectRootWeight(p.animation) * p.animation.thirdPersonBodyPitchDegrees, 0};
            animation::Mat4 eye, mount;
            if (!animator.samplePose(p.animation, dt, aim, PlayerGripPose::RifleSupport) ||
                !animator.socketTransform("socket_fps_eye", eye) || !animator.socketTransform("socket_rifle_ready", mount)) {
                expect(false, "the Iris impact samples the anatomical eye and chest mount");
                return;
            }
            const auto root = firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(p));
            p.cameraPosition = animation::transformPoint(root, animation::matrixTranslation(eye));
            p.rifleReadyMount = mount;
            p.rifleIdleCarryWeight = animator.rifleIdleCarryWeight();
            const auto held = dev::evaluateFirstPersonPresentation(scene);
            if (!held.rightGripWorld || !held.leftGripWorld) {
                expect(false, "the Iris impact provides both cooked palm targets");
                return;
            }
            PlayerHandTargets target{root, *held.rightGripWorld, *held.leftGripWorld, {}, true};
            animator.fitElbowPolesToHands(target);
            animation::Mat4 solvedEye;
            if (!animator.skinPose(&target, SkinningOutput::JointPalettes) ||
                !animator.socketTransform("socket_fps_eye", solvedEye)) {
                expect(false, "the final Iris pose contains the same eye and the solved hands");
                return;
            }
            expect(near(eye, solvedEye), "landing grip IK leaves the sampled eye unchanged");
            // Ground snapping can resolve on tick zero. Compare with the
            // same clip and aim sampled without the impulse, even then.
            auto reference = p.animation;
            reference.landAlpha = 0.F;
            if (!unloaded.samplePose(reference, dt, aim, PlayerGripPose::RifleSupport) ||
                !unloaded.skinPose(nullptr, SkinningOutput::JointPalettes)) {
                expect(false, "sample an unloaded shoulder on the same timeline");
                return;
            }
            if (p.animation.landAlpha > 0.F || motion.landedThisTick) {
                const auto clavicle = [](const PlayerSkeletalAnimator& sample) {
                    const auto bone = [&](std::string_view name) -> const animation::Mat4& {
                        return sample.globalPose()->joints[animation::findJoint(sample.skeleton(), name).value()];
                    };
                    const auto toChest = pose_detail::InverseBasis::from(bone("ORG-spine.003")).value();
                    return toChest(animation::matrixTranslation(bone("DEF-upper_arm.R")) -
                                   animation::matrixTranslation(bone("ORG-shoulder.R")));
                };
                const float load = distance(clavicle(animator), clavicle(unloaded));
                if (motion.landedThisTick) expect(load > .0001F, "the trigger shoulder responds on the contact tick");
                shoulderLoad = std::max(shoulderLoad, load);
            }
            const auto& result = animator.stats().handConstraints;
            expect(result.applied() && result.reached[0] && result.reached[1],
                   "the landing pose solves both grips, including the first frame after contact");
            maxGrip = std::max({maxGrip, result.residualMeters[0], result.residualMeters[1]});
            const auto sightPosition = animation::transformPoint(held.weaponWorld, sight->worldPosition);
            maxSight = std::max(maxSight, distance(sightPosition, p.cameraPosition + math::Vec3{0, 0, .14F}));
        }
        if (route < 2) {
            peaks[route] = peak;
            shoulderLoads[route] = shoulderLoad;
        }
        expect(contacts == 1 && measuredSpeed > 0.F && std::isfinite(peak),
               "each real fall contributes exactly one measured impact");
        expect(maxGrip <= .00101F && (route != 2 || maxSight < .001F),
               "both palms and the ADS sight retain their authored alignment during load transfer");
        std::cout << "IRIS_CONTACT route=" << route << " speed_mps=" << measuredSpeed << " compression=" << peak
                  << " grip_m=" << maxGrip << " sight_m=" << maxSight << " shoulder_m=" << shoulderLoad << '\n';
    }
    expect(peaks[1] > 2.F * peaks[0] && peaks[0] > .05F,
           "the fast landing loads the body more than the soft catch");
    expect(shoulderLoads[1] > 2.F * shoulderLoads[0] && shoulderLoads[0] > .0001F && shoulderLoads[1] < .01F,
           "the trigger shoulder takes more load over the hard landing");
}

void checkIrisArmedIdle(assets::GltfMeshData arms, assets::GltfMeshData body) {
    // Both endpoints in the current idle cook are identical. Give two tracks
    // distinct end keys in memory so freezing them at key zero is observable.
    for (auto* mesh : {&arms, &body}) {
        auto data = std::make_shared<assets::GltfAnimationData>(*mesh->animationData);
        for (auto& clip : data->animations) {
            if (clip.name != "Project M4 Armed Idle") continue;
            for (auto& track : clip.channels) {
                if (track.rotationKeyframes.size() < 2) continue;
                const auto node = std::ranges::find(data->nodes, track.targetNodeIndex, &assets::GltfNodeData::nodeIndex);
                if (node == data->nodes.end() || (node->name != "DEF-thumb.01.L" && node->name != "DEF-f_index.01.R"))
                    continue;
                auto& q = track.rotationKeyframes.back().value;
                q = animation::multiply(q, {0.09983342F, 0, 0, 0.99500417F});
            }
        }
        mesh->animationData = std::move(data);
    }
    PlayerSkeletalAnimator animator;
    if (!animator.initialize(arms, &body)) {
        expect(false, "Iris imports the matching animated idle curves");
        return;
    }
    const auto direction = [&](std::string_view name) {
        const auto id = animation::findJoint(animator.skeleton(), name).value();
        const auto& joints = animator.globalPose()->joints;
        const auto parent = pose_detail::InverseBasis::from(joints[animator.skeleton().joints[id].parent]).value();
        return parent(animation::transformDirection(joints[id], {0, 1, 0}));
    };
    for (const auto* digit : {"DEF-thumb.01.L", "DEF-f_index.01.R"}) {
        const auto start = direction(digit);
        if (!animator.samplePose({}, .25F)) {
            expect(false, "sample an authored idle interval");
            return;
        }
        const auto animated = direction(digit);
        if (!animator.skinPose(nullptr, SkinningOutput::JointPalettes) ||
            !animator.samplePose({}, 0.F, {}, PlayerGripPose::RifleSupport)) {
            expect(false, "compare the same idle time with the rifle shoulder layer");
            return;
        }
        expect(distance(start, animated) > .01F && distance(animated, direction(digit)) < .00001F,
               "the shoulder layer preserves the authored thumb and index curves");
        expect(animator.skinPose(nullptr, SkinningOutput::JointPalettes), "publish the idle comparison");
    }
}

void testIrisTraversal() {
    namespace dev = nemisis::dev;
    const std::filesystem::path root{NEMISIS_PROJECT_FPS_CANDIDATE_ROOT};
    assets::GltfMeshData arms, iris, body;
    if (!assets::loadGltfMeshData(root / "body_ready.glb", body).ok() ||
        !assets::loadGltfMeshData(root / "arms_ready.glb", arms).ok() ||
        !assets::loadGltfMeshData(root / "iris_ready.glb", iris).ok()) {
        expect(false, "actual Iris arms and weapon import");
        return;
    }
    render::MeshCatalog catalog;
    assets::AssetRecord record;
    record.id = dev::kProjectReadyWeaponAssetId;
    record.kind = assets::AssetKind::Mesh;
    record.cookedPath = root / "iris_ready.glb";
    assets::GltfAssetMetadata metadata;
    metadata.id = record.id;
    metadata.exportPath = record.cookedPath;
    metadata.scaleMeters = true;
    metadata.runtimeUpAxis = "Y";
    metadata.gameplayForwardAxis = "+Z";
    metadata.license = "original_project_asset";
    if (!catalog.registerImportedGltfAsset(record, metadata, std::move(iris)).isValid()) {
        expect(false, "Iris markers registered");
        return;
    }
    dev::DevRangeRenderSceneDesc desc;
    desc.meshCatalog = &catalog;
    desc.projectFPSPreview = desc.projectRifleReady = desc.useHandConstraints = true;
    desc.player.hasCameraRig = desc.player.hasMovementState = desc.player.hasAnimationFrame = true;
    desc.player.activeWeaponId = desc.player.weapon.weaponId = "ar_01";
    desc.player.activeWeaponClass = nemisis::weapons::WeaponClass::AssaultRifle;
    checkIrisArmedIdle(arms, body);
    testRifleCaptures(desc, arms, &body);
    checkIrisResolvedLanding(arms, body, desc);
    const auto* asset = catalog.findByAssetId(record.id);
    if (!asset || !asset->meshData) {
        expect(false, "Iris retains its imported mesh");
        return;
    }
    const auto& markers = asset->meshData->nodeMarkers;
    const auto sight = std::ranges::find_if(markers, [](const auto& marker) { return marker.name == "socket_ads_sight"; });
    if (sight == markers.end()) {
        expect(false, "Iris carries the authored sight marker");
        return;
    }
    for (float side : {-1.F, 1.F}) for (int hz : {60, 120, 165, 240, 0}) {
        checkIrisWallReturn(arms, body, desc, sight->worldPosition, side, hz);
    }
    for (int hz : {165, 0}) {
        checkIrisWallReturn(arms, body, desc, sight->worldPosition, 1.F, hz, true);
    }
    using Clip = CharacterAnimationClip;
    struct Sample { Clip clip; float panelX; float phase; };
    math::Vec3 windup{};
    for (const auto& sample : std::array{
        Sample{Clip::WallRun, -.54F, .3F}, Sample{Clip::WallRun, -.54F, .7F}, Sample{Clip::WallRun, -.54F, 1.F},
        Sample{Clip::WallRun, .54F, .3F}, Sample{Clip::WallRun, .54F, .7F}, Sample{Clip::WallRun, .54F, 1.F},
        Sample{Clip::WallRun, -.425F, 0}, Sample{Clip::WallRun, -.64F, 0},
        Sample{Clip::WallRun, .425F, 0}, Sample{Clip::WallRun, .64F, 0},
        Sample{Clip::Slide, 0, .50F}, Sample{Clip::Slide, 0, 1.F},
        Sample{Clip::Jump, 0, .15F}, Sample{Clip::Jump, 0, .48F}}) {
        PlayerSkeletalAnimator animator;
        auto& frame = desc.player.animation;
        frame = {};
        frame.locomotionClip = sample.clip;
        const float sign = sample.panelX < 0.F ? -1.F : 1.F;
        if (sample.clip == Clip::WallRun) {
            frame.airborneAlpha = 1.F;
            frame.wallRunAlpha = sample.phase > 0.F ? sample.phase : 1.F;
            frame.wallRunLean = -sign * frame.wallRunAlpha;
        } else if (sample.clip == Clip::Slide) {
            frame.slideAlpha = sample.phase;
            frame.airborneAlpha = 1.F - frame.slideAlpha;
        } else {
            frame.airborneAlpha = frame.platformThrowAlpha = 1.F;
            frame.platformThrowPhase = sample.phase;
        }
        animation::Mat4 eye, mount;
        if (!animator.initialize(arms, &body) ||
            !animator.samplePose(frame, 1.F/60.F, {}, PlayerGripPose::RifleSupport) ||
            !animator.socketTransform("socket_fps_eye", eye) || !animator.socketTransform("socket_rifle_ready", mount)) {
            expect(false, "Iris first person sockets evaluate");
            return;
        }
        const auto rootMatrix = firstPersonAttachmentMatrix(dev::projectFPSPlayerAttachment(desc.player));
        desc.player.cameraPosition = animation::transformPoint(rootMatrix, animation::matrixTranslation(eye));
        desc.player.rifleReadyMount = mount;
        desc.player.rifleIdleCarryWeight = animator.rifleIdleCarryWeight();
        if (sample.clip == Clip::Slide && sample.phase == 1.F)
            checkIrisExchangeReturn(desc, sight->worldPosition);
        const auto active = dev::evaluateFirstPersonPresentation(desc);
        if (!active.rightGripWorld || !active.leftGripWorld) {
            expect(false, "Iris produces both contacts");
            return;
        }
        PlayerHandTargets targets{rootMatrix, *active.rightGripWorld, *active.leftGripWorld, {}, true};
        animator.fitElbowPolesToHands(targets);
        targets.slideAlpha = frame.slideAlpha;
        targets.platformThrowAlpha = frame.platformThrowAlpha;
        targets.platformThrowPhase = frame.platformThrowPhase;
        if (sample.clip == Clip::WallRun) {
            // At the apex of the Dev Range wall run the top of the panel
            // is only 1.60 m above the moving character root.
            const float centerY = sample.phase > 0.F ? .15F : 1.5F;
            targets.supportWall = SupportWall{{sample.panelX + sign * .1F, centerY, 0}, {.1F, 1.45F, 2.F},
                                              {-sign, 0, 0}, frame.wallRunAlpha};
        }
        if (!animator.skinPose(&targets) || !animator.skinnedMesh() || !animator.globalPose()) {
            expect(false, "real Project traversal pose skins");
            return;
        }
        const std::size_t side = sign > 0.F ? 1U : 0U;
        const auto& skeleton = animator.skeleton();
        const auto shoulder = animation::findJoint(skeleton, side ? "DEF-upper_arm.L" : "DEF-upper_arm.R").value();
        const auto wrist = animation::findJoint(skeleton, side ? "DEF-hand.L" : "DEF-hand.R").value();
        const auto position = [&](auto joint) {
            return animation::transformPoint(rootMatrix, animation::matrixTranslation(animator.globalPose()->joints[joint]));
        };
        const auto& status = animator.stats().handConstraints;
        const auto elbow = animation::findJoint(skeleton, side ? "DEF-forearm.L" : "DEF-forearm.R").value();
        const auto knuckle = animation::findJoint(skeleton, side ? "DEF-f_middle.01.L" : "DEF-f_middle.01.R").value();
        const auto forearm = unit(position(wrist) - position(elbow));
        const auto hand = unit(position(knuckle) - position(wrist));
        const auto alignment = forearm.x * hand.x + forearm.y * hand.y + forearm.z * hand.z;
        std::cout << "Iris panel=" << sample.panelX << " shoulder=" << position(shoulder).x
                  << " wrist=" << position(wrist).x << " residual=" << status.residualMeters[side]
                  << " retained=" << status.residualMeters[1-side] << " alignment=" << alignment << '\n';
        expect(alignment > .25F, "Iris hand direction stays within 76 degrees of the forearm");
        expect(status.reached[side] && status.reached[1-side], "released Iris palm reaches and other hand retains grip");
        const auto reach = position(wrist) - position(shoulder);
        if (sample.clip == Clip::WallRun || sample.clip == Clip::Slide) {
            for (const auto suffix : {".R", ".L"}) {
                const auto sleeveAxis = [&](std::string jointName) {
                    const auto joint = animation::findJoint(skeleton, jointName).value();
                    return unit(animation::transformDirection(animator.globalPose()->joints[joint], {1, 0, 0}));
                };
                const auto name = std::string("DEF-forearm") + suffix;
                const auto proximal = sleeveAxis(name);
                const auto distal = sleeveAxis(name + ".001");
                const float cosine = proximal.x * distal.x + proximal.y * distal.y + proximal.z * distal.z;
                expect(cosine > -.25F, "neither cuff folds over its sleeve on the wall or leaving the slide");
            }
        }
        if (sample.clip == Clip::WallRun) {
            if (frame.wallRunAlpha < 1.F) continue;
            expect(std::abs(position(wrist).x - sample.panelX) < .045F, "Iris wrist reaches the panel at full lean");
            checkWallClearance(arms, *animator.skinnedMesh(), targets, side, sample.panelX);
        } else if (sample.clip == Clip::Slide) {
            if (frame.slideAlpha == 1.F)
                expect(reach.x > 0 && reach.y < -.12F && reach.z > .35F, "Iris slide reaches low and wide");
        } else if (sample.phase < .2F) {
            windup = reach;
        } else {
            expect(reach.y < windup.y - .1F && reach.z > windup.z + .12F, "Iris double jump casts the hand down");
        }
    }
}
#endif
} // namespace
int main() {
    testSwivelFrame();
    testWallContactPolicy();
    Fixture fixture;
    const bool ready = fixture.initialize(); expect(ready, "actual M4 and filtered weighted arms import into one NovaCore rig");
    if (ready) { testFieldObserver(fixture); testActualWeaponConstraints(fixture); testBoundsAndInvalidInputs(fixture); testAnimatorUsesOneFinalPose(fixture);
        nemisis::dev::DevRangeRenderSceneDesc scene{};
        scene.meshCatalog = &fixture.catalog;
        scene.meshResources = &fixture.lookup;
        scene.a1MatchPrimary = scene.useHandConstraints = true;
        testRifleCaptures(scene, fixture.mesh);
        testA1SupportPalmOnReachableWall(fixture);
        testForearmRollAtFixedContacts(fixture);
        testTraversalHands(fixture.mesh, fixture.asset, fixture.rig, fixture.targets(0));
        testWallWithdrawal(fixture);
        for (int hz : {60, 120, 165, 240, 0}) {
            for (float direction : {-1.F, 1.F}) {
                testVesperWallTurn(fixture, hz, direction, true);
                testVesperWallTurn(fixture, hz, direction, false);
            }
        }
#ifdef NEMISIS_PROJECT_FPS_CANDIDATE_ROOT
        testIrisTraversal();
#endif
        testPhysicalOwnershipAcrossRifleSmgSwitch(fixture);
        testAlternateWeaponFirstPersonActions(fixture, "smg_01", nemisis::weapons::WeaponClass::Smg,
                                               "wpn_project_smg_fr17", 99);
        testAlternateWeaponFirstPersonActions(fixture, "sidearm_01", nemisis::weapons::WeaponClass::Sidearm,
                                               "wpn_project_sidearm_glock19", 81);
    }
    if (failures) { std::cerr << failures << " player hand constraint checks failed\n"; return 1; }
    std::cout << "Player hand constraint tests passed\n";
    return 0;
}
