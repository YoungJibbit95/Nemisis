#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "../game/src/net/FacilityMatchCodec.hpp"

#include "novacore/assets/GltfDocument.hpp"

#include <cmath>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

[[nodiscard]] bool positionsDiffer(
    const novacore::assets::GltfMeshData& lhs,
    const novacore::assets::GltfMeshData& rhs) {
    if (lhs.primitives.size() != rhs.primitives.size()) {
        return true;
    }
    for (std::size_t primitiveIndex = 0; primitiveIndex < lhs.primitives.size(); ++primitiveIndex) {
        const auto& a = lhs.primitives[primitiveIndex].positions;
        const auto& b = rhs.primitives[primitiveIndex].positions;
        if (a.size() != b.size()) {
            return true;
        }
        for (std::size_t vertexIndex = 0; vertexIndex < a.size(); vertexIndex += 97U) {
            const auto delta = a[vertexIndex] - b[vertexIndex];
            if (delta.lengthSquared() > 0.0000001F) {
                return true;
            }
        }
    }
    return false;
}

void testCookedCharacterImportsAndAnimates() {
    const auto path = std::filesystem::path(NEMISIS_SOURCE_ROOT) /
        "assets/export/gltf/characters/chr_a1_stylized_operator_01.glb";
    novacore::assets::GltfMeshData mesh{};
    const auto load = novacore::assets::loadGltfMeshData(path, mesh);
    expect(load.ok(), "cooked A1 character mesh imports");
    if (!load.ok()) {
        return;
    }

    nemisis::player::PlayerSkeletalAnimator animator;
    auto bindMesh = std::make_shared<const novacore::assets::GltfMeshData>(mesh);
    nemisis::player::PlayerSkeletalAnimator observer;
    expect(observer.initializeShared(bindMesh, nemisis::player::SkinningOutput::JointPalettes) &&
        &observer.bindMesh(nemisis::player::PlayerMeshPart::Primary) == bindMesh.get() &&
        !observer.jointPalette(nemisis::player::PlayerMeshPart::Primary).empty() &&
        observer.skinnedMesh() == nullptr && observer.ensureCpuVertices() && observer.skinnedMesh(),
        "shared operator has a usable loading pose on both GPU and CPU paths");
    expect(animator.initialize(mesh), "cooked character skeletal animator initializes");
    const auto initialStats = animator.stats();
    expect(initialStats.jointCount > 10U, "cooked character exposes a real joint hierarchy");
    expect(initialStats.clipCount >= 2U, "cooked character exposes authored looping animation clips");
    expect(initialStats.skinnedVertexCount > 400U, "cooked character has weighted skinned vertices");

    const auto* initialMesh = animator.skinnedMesh();
    expect(initialMesh != nullptr, "initial bind/idle pose produces a skinned mesh");
    if (initialMesh == nullptr) {
        return;
    }
    const auto idleMesh = *initialMesh;

    nemisis::player::CharacterAnimationFrame walk{};
    walk.locomotionClip = nemisis::player::CharacterAnimationClip::Walk;
    walk.stride01 = 0.65F;
    for (int frame = 0; frame < 8; ++frame) {
        expect(animator.update(walk, 1.0F / 60.0F), "walk pose evaluates and skins");
    }
    expect(
        animator.stats().currentClip.find("walk") != std::string::npos ||
            animator.stats().currentClip.find("Walk") != std::string::npos,
        "walk state selects authored Walk clip");
    expect(positionsDiffer(idleMesh, *animator.skinnedMesh()), "walk clip deforms character vertices away from idle pose");

    expect(animator.stats().evaluatedFrameCount >= 8U, "skeletal runtime tracks evaluated frames");

    using namespace nemisis::player;
    expect(animator.samplePose(walk, 1.0F / 60.0F), "sample a pose for palette deformation");
    expect(animator.skinPose(nullptr, SkinningOutput::JointPalettes), "produce the GPU palette for the current pose");
    expect(animator.skinnedMesh() == nullptr && !animator.jointPalette(PlayerMeshPart::Primary).empty(),
           "a palette-only pose never exposes stale CPU vertices");
    const auto poses = animator.stats().sampledFrameCount;
    expect(animator.ensureCpuVertices() && animator.skinnedMesh() != nullptr,
           "a rejected palette can fall back to CPU deformation");
    expect(poses == animator.stats().sampledFrameCount && animator.ensureCpuVertices(),
           "fallback reuses the same solved pose on repeated submissions");

    auto layered = walk;
    layered.upperBodyClip = nemisis::player::CharacterAnimationClip::Ads;
    layered.upperBodyAlpha = 0.85F;
    layered.upperBodyNormalizedTime = 0.5F;
    expect(animator.update(layered, 1.0F / 60.0F), "upper-body aim layer evaluates over locomotion");
    expect(!animator.stats().upperBodyClip.empty(), "skeletal runtime reports the authored upper-body clip");
    expect(animator.stats().upperBodyWeight > 0.84F, "skeletal runtime preserves gameplay upper-body blend weight");

    novacore::animation::Mat4 hand{};
    expect(animator.socketTransform("socket_hand_r", hand), "right-hand runtime socket follows the animated skeleton");
}

void testSelectedCharacterAndArmsKeepAuthoredBindHierarchy() {
    using namespace novacore;
    for (const auto relativePath : {
        "assets/export/gltf/characters/chr_a1_fp_arms_01.glb",
        "assets/processed/normalized/project_assets/chr_project_male1.glb"}) {
        assets::GltfMeshData mesh;
        const auto load = assets::loadGltfMeshData(std::filesystem::path(NEMISIS_SOURCE_ROOT) / relativePath, mesh);
        expect(load.ok() && mesh.animationData != nullptr, "real selected character/arms has imported skin data");
        if (!load.ok() || mesh.animationData == nullptr) {
            continue;
        }
        assets::GltfAnimationAsset asset;
        const auto bridge = assets::buildGltfAnimationAsset(*mesh.animationData, 0U, asset);
        expect(bridge.ok(), "actual character/arms animation bridge succeeds");
        if (!bridge.ok()) {
            continue;
        }
        animation::GlobalPose bind;
        expect(animation::evaluateGlobalPose(asset.skeleton, animation::makeBindPose(asset.skeleton), bind), "actual complete bind hierarchy evaluates");
        for (const auto name : {"socket_camera", "socket_weapon_root", "socket_hand_r", "socket_hand_l"}) {
            const auto marker = std::ranges::find_if(mesh.nodeMarkers, [name](const auto& node) { return node.name == name; });
            animation::Mat4 socket;
            const bool found = animation::evaluateSocket(asset.skeleton, bind, name, socket);
            expect(found && marker != mesh.nodeMarkers.end(), "selected asset has each required authored attachment");
            if (found && marker != mesh.nodeMarkers.end()) {
                expect((animation::matrixTranslation(socket) - marker->worldPosition).lengthSquared() < 0.000001F, "animated bind socket position matches static scene hierarchy");
                for (const auto axis : {math::Vec3{0,0,1}, math::Vec3{0,1,0}}) {
                    const auto direction = animation::transformDirection(socket, axis);
                    const auto length = std::sqrt(direction.lengthSquared());
                    const auto expected = axis.z > 0.0F ? marker->worldForward : marker->worldUp;
                    expect(length > 0.00001F && (direction * (1.0F / length) - expected).lengthSquared() < 0.000001F, "animated bind socket orientation matches authored node frame");
                }
            }
        }
        assets::GltfMeshData skinned;
        expect(assets::skinGltfMesh(mesh, asset, bind, skinned).ok(), "actual bind-pose skinning succeeds");
        float maxBindDrift = 0.0F;
        for (std::size_t p = 0; p < mesh.primitives.size() && p < skinned.primitives.size(); ++p) {
            if (mesh.primitives[p].skinIndex != 0) {
                continue;
            }
            const auto& before = mesh.primitives[p].positions;
            const auto& after = skinned.primitives[p].positions;
            expect(before.size() == after.size(), "bind skinning retains topology");
            for (std::size_t v = 0; v < before.size() && v < after.size(); ++v) {
                maxBindDrift = std::max(maxBindDrift, (before[v] - after[v]).lengthSquared());
            }
        }
        expect(maxBindDrift < 0.000001F, "full joint globals cancel inverse binds rather than rotating geometry away from sockets");

        nemisis::player::PlayerSkeletalAnimator animator;
        expect(animator.initialize(mesh), "selected character/arms initializes one skeletal runtime");
        if (!animator.stats().initialized || animator.skinnedMesh() == nullptr) {
            continue;
        }
        const auto initial = *animator.skinnedMesh();
        nemisis::player::CharacterAnimationFrame frame;
        const bool selectedCharacter = std::string_view(relativePath).find("chr_project_male1") != std::string_view::npos;
        frame.locomotionClip = selectedCharacter
            ? nemisis::player::CharacterAnimationClip::Walk : nemisis::player::CharacterAnimationClip::Ads;
        frame.stride01 = 0.65F;
        const auto started = std::chrono::steady_clock::now();
        for (int i = 0; i < 12; ++i) {
            expect(animator.update(frame, 1.0F / 60.0F), "selected character/arms updates pose and skinned geometry");
        }
        const auto frameMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count() / 12.0;
        expect(animator.stats().evaluatedFrameCount == 12U, "exactly one completed pose/skin update per requested frame");
        expect(positionsDiffer(initial, *animator.skinnedMesh()), "authored movement/aim visibly changes actual mesh vertex positions");
        std::cout << "skeletal CPU sample: " << relativePath << " joints=" << animator.stats().jointCount
            << " vertices=" << animator.stats().skinnedVertexCount << " frame_ms=" << frameMs
            << " max_bind_drift=" << std::sqrt(maxBindDrift) << '\n';
    }
}

void testFirstPersonLanding(const std::filesystem::path& path) {
    using namespace nemisis::player;
    using namespace novacore;
    assets::GltfMeshData mesh;
    const auto load = assets::loadGltfMeshData(path, mesh);
    expect(load.ok() && mesh.animationData != nullptr, "A1 landing rig imports");
    if (!load.ok() || !mesh.animationData) return;

    PlayerSkeletalAnimator animator;
    if (!animator.initialize(mesh)) {
        expect(false, "A1 landing animator initializes");
        return;
    }
    auto position = [&](std::string_view name) {
        animation::Mat4 transform;
        expect(animator.socketTransform(name, transform), "A1 attachment resolves on the evaluated pose");
        return animation::matrixTranslation(transform);
    };
    const auto rightAtRest = position("socket_hand_r");
    const auto handSeparation = position("socket_hand_l") - rightAtRest;
    const auto cameraAtRest = position("socket_camera");
    float maxTravel = 0.0F;
    math::Vec3 atEnd{};
    CharacterAnimationFrame frame;
    frame.locomotionClip = CharacterAnimationClip::Land;
    constexpr float dt = 1.0F / 60.0F;
    for (int tick = 1; tick <= 26; ++tick) {
        frame.locomotionNormalizedTime = std::min(1.0F, tick * dt / 0.24F);
        expect(animator.update(frame, dt), "A1 landing sample evaluates");
        expect(animator.stats().currentClip == "chr_a1_fp_arms_01_land", "authored landing selected");
        const auto right = position("socket_hand_r");
        const auto left = position("socket_hand_l");
        maxTravel = std::max(maxTravel, std::sqrt((right - rightAtRest).lengthSquared()));
        expect((right - animator.equippedGripDisplacement() - rightAtRest).lengthSquared() < 1e-8F,
               "weapon-led A1 mount cancels the measured firing-hand travel");
        expect((position("socket_camera") - cameraAtRest).lengthSquared() < 1e-6F,
               "the authored arm impulse leaves the camera socket at rest");
        expect((left - right - handSeparation).lengthSquared() < 2.5e-5F,
               "hands stay within five millimetres of their relative hold");
        if (tick == 17) atEnd = right;
        if (tick > 17) expect((right - atEnd).lengthSquared() < 1e-8F, "landing holds its last pose");
    }
    expect(maxTravel > 0.025F, "landing compresses the visible arms before recovery");
    frame.locomotionClip = CharacterAnimationClip::Ads;
    for (int tick = 0; tick < 12; ++tick) expect(animator.update(frame, dt), "landing recovers into ADS");
    expect(animator.stats().currentClip == "chr_a1_fp_arms_01_aim", "ADS regains the authored aim pose");
    expect(animator.equippedGripDisplacement().lengthSquared() < 1e-8F, "completed exit restores the existing mount");

    // Interrupt near peak compression. The correction fades with the outgoing pose.
    expect(animator.initialize(mesh), "A1 interruption fixture initializes");
    frame.locomotionClip = CharacterAnimationClip::Land;
    for (int tick = 1; tick <= 7; ++tick) {
        frame.locomotionNormalizedTime = tick * dt / 0.24F;
        expect(animator.update(frame, dt), "landing enters compression");
    }
    float lastCorrection = animator.equippedGripDisplacement().lengthSquared();
    expect(lastCorrection > 0.001F, "interruption begins with displaced hands");
    frame.locomotionClip = CharacterAnimationClip::Ads;
    for (int tick = 0; tick < 12; ++tick) {
        expect(animator.update(frame, dt), "ADS interrupts the compressed arms");
        const float correction = animator.equippedGripDisplacement().lengthSquared();
        expect(correction <= lastCorrection + 1e-8F, "interrupted grip correction recedes monotonically");
        lastCorrection = correction;
    }
    expect(lastCorrection < 1e-8F, "interrupted exit reaches the original ADS mount");

    expect(animator.initialize(mesh), "A1 glove handling fixture initializes");
    frame = {};
    frame.locomotionClip = CharacterAnimationClip::Idle;
    frame.upperBodyClip = CharacterAnimationClip::Reload;
    frame.upperBodyAlpha = 1.0F;
    auto reloadAt = [&](float progress) {
        frame.reloadActionTime = progress;
        expect(animator.update(frame, 0.0F), "A1 glove samples the weapon's reload clock");
        expect(animator.stats().upperBodyClip == "chr_a1_fp_arms_01_reload", "A1 reload selects the finger layer");
        return *animator.skinnedMesh();
    };
    const auto seated = reloadAt(0.0F);
    const auto wristBeforeRelease = position("socket_hand_l");
    const auto released = reloadAt(0.25F);
    expect(positionsDiffer(seated, released), "support fingers release on the authoritative reload clock");
    expect((position("socket_hand_l") - wristBeforeRelease).lengthSquared() < 1e-8F,
           "releasing the support fingers leaves the IK wrist attachment in place");
    frame.upperBodyNormalizedTime = 0.80F;
    expect(!positionsDiffer(released, reloadAt(0.25F)), "generic upper-body phase cannot advance the reload");
    expect(!positionsDiffer(seated, reloadAt(1.0F)), "support fingers reseat at reload completion");

    auto legacy = std::make_shared<assets::GltfAnimationData>(*mesh.animationData);
    std::erase_if(legacy->animations, [](const auto& clip) { return clip.name == "chr_a1_fp_arms_01_land"; });
    mesh.animationData = legacy;
    expect(animator.initialize(mesh), "A1 rig without the new clip initializes");
    frame.locomotionClip = CharacterAnimationClip::Land;
    expect(animator.update(frame, dt) && animator.stats().currentClip == "chr_a1_fp_arms_01_idle",
           "older A1 cook preserves its idle landing fallback");
    std::cout << "A1 landing max hand travel (m): " << maxTravel << '\n';
}

void testObserverLanding() {
    using namespace nemisis;
    using namespace novacore;
    const auto path = std::filesystem::path(NEMISIS_SOURCE_ROOT) /
        "assets/generated/studio/chr_a1_field_observer_01.glb";
    auto mesh = std::make_shared<novacore::assets::GltfMeshData>();
    if (!novacore::assets::loadGltfMeshData(path, *mesh).ok()) {
        expect(false, "cooked observer imports");
        return;
    }
    player::PlayerSkeletalAnimator animator;
    if (!animator.initializeShared(mesh, player::SkinningOutput::JointPalettes)) {
        expect(false, "observer initializes through remote palette path");
        return;
    }
    const auto pelvis = animation::findJoint(animator.skeleton(), "pelvis");
    const auto left = animation::findJoint(animator.skeleton(), "foot.L");
    const auto right = animation::findJoint(animator.skeleton(), "foot.R");
    if (!pelvis || !left || !right) {
        expect(false, "observer exposes pelvis and both ankle joints");
        return;
    }
    auto position = [&](animation::JointIndex joint) {
        return animation::transformPoint(animator.globalPose()->joints[joint], {});
    };
    const auto restPelvis = position(*pelvis);
    const auto restLeft = position(*left);
    const auto restRight = position(*right);
    player::CharacterAnimationState semantic{};
    nemisis::net::MatchFrame host{};
    host.phase = nemisis::net::MatchPhase::Playing;
    host.rules.mode = nemisis::net::MatchMode::TeamDeathmatch;
    host.rules.teamSize = 6;
    constexpr unsigned remoteSlot = 1;
    auto& motion = host.players[remoteSlot].movement;
    constexpr float dt = 1.0F / 60.0F;
    auto sample = [&] {
        ++host.tick;
        const auto packet = nemisis::net::decodeMatch(nemisis::net::encodeMatch(host, 0, 123));
        if (!packet) return false;
        const auto& remote = packet->frame.players[remoteSlot];
        player::CharacterAnimationInput input{};
        input.fixedDeltaSeconds = dt;
        input.movementMode = remote.movement.mode;
        input.velocity = remote.movement.velocity;
        input.weapon = remote.weapon;
        const auto frame = player::updateCharacterAnimation(semantic, input);
        return animator.samplePose(frame, dt) && animator.skinPose(nullptr, player::SkinningOutput::JointPalettes);
    };
    motion.mode = movement::MovementMode::Airborne;
    motion.velocity.y = -7.0F;
    for (int tick = 0; tick < 18; ++tick) expect(sample(), "observer samples falling snapshot");
    motion.mode = movement::MovementMode::Grounded;
    motion.velocity = {};
    float drop = 0, footDrift = 0;
    bool playedLanding = false;
    for (int tick = 0; tick < 30; ++tick) {
        expect(sample(), "observer samples grounded snapshot");
        if (animator.stats().currentClip == "chr_a1_field_observer_01_land") {
            playedLanding = true;
            drop = std::max(drop, restPelvis.y - position(*pelvis).y);
            // Once the short crossfade from the airborne walk fallback is over,
            // each authored ankle stays at its planted position during recovery.
            if (tick >= 5) {
                footDrift = std::max({footDrift, (position(*left) - restLeft).lengthSquared(),
                                      (position(*right) - restRight).lengthSquared()});
            }
        }
    }
    expect(playedLanding && drop > .075F, "remote landing selects authored pelvis compression");
    expect(footDrift < .000025F, "both planted ankles drift less than five millimetres");
    expect(animator.stats().currentClip.find("idle") != std::string::npos &&
           std::abs(position(*pelvis).y - restPelvis.y) < .02F, "observer recovers to standing idle");
    std::cout << "Observer landing drop_m=" << drop << " foot_drift_m=" << std::sqrt(footDrift) << '\n';
}

} // namespace

int main(int argc, char** argv) {
    testObserverLanding();
    testCookedCharacterImportsAndAnimates();
    testSelectedCharacterAndArmsKeepAuthoredBindHierarchy();
    const auto arms = argc == 2 ? std::filesystem::path(argv[1]) :
        std::filesystem::path(NEMISIS_SOURCE_ROOT) / "assets/export/gltf/characters/chr_a1_fp_arms_01.glb";
    testFirstPersonLanding(arms);
    if (failures != 0) {
        std::cerr << failures << " player skeletal animator test(s) failed\n";
        return 1;
    }
    std::cout << "player skeletal animator tests passed\n";
    return 0;
}
