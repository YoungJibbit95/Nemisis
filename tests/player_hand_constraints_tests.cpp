#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/player/PlayerHandConstraints.hpp"
#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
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
    expect(animator.initialize(f.mesh), "the authored A1 arm rig initializes for a wall contact");
    const auto sample = [&] {
        expect(animator.update(frame, 0.0F, &targets), "the wall contact samples the equipped pose");
    };
    sample();
    const auto original = *animator.skinnedMesh();
    targets.supportWall = A1SupportWall{{3.60F, 1.5F, -2.0F}, {.18F, 1.5F, 3.4F}, {-1, 0, 0}, 1.0F};
    sample();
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
    expect(gloveX < 3.423F, "the rendered left arm and fingers stay outside the wall");
    animation::Mat4 firing;
    expect(animator.socketTransform("socket_hand_r", firing) &&
        distance(animation::transformPoint(targets.armsWorld, animation::matrixTranslation(firing)),
                 animation::matrixTranslation(targets.rightGripWorld)) < 0.001F,
        "right hand retains its equipment grip while the left palm takes load");
    targets.supportWall->center.x += 1.50F;
    sample();
    expect(meshDifference(original, *animator.skinnedMesh()) < 0.00001F,
           "unreachable walls leave the ordinary two-hand pose intact");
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
} // namespace
int main() {
    Fixture fixture;
    const bool ready = fixture.initialize(); expect(ready, "actual M4 and filtered weighted arms import into one NovaCore rig");
    if (ready) { testFieldObserver(fixture); testActualWeaponConstraints(fixture); testBoundsAndInvalidInputs(fixture); testAnimatorUsesOneFinalPose(fixture);
        testA1SupportPalmOnReachableWall(fixture);
        testForearmRollAtFixedContacts(fixture);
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
