#include "nemisis/player/PlayerSkeletalAnimator.hpp"
#include "../game/src/net/FacilityMatchCodec.hpp"

#include "novacore/assets/GltfDocument.hpp"
#include "novacore/physics/CharacterController.hpp"

#include <cmath>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <stdexcept>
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

    const auto committed = animator.stats().skinnedFrameCount;
    const auto sampled = animator.stats().sampledFrameCount;
    expect(animator.samplePose(walk, 1.0F / 60.0F), "an observer can start a frame before resolving its weapon");
    expect(!animator.socketTransform("unavailable_equipment_socket", hand) &&
               animator.jointPalette(PlayerMeshPart::Primary).empty() && !animator.skinnedMesh(),
           "missing equipment leaves the pending frame unpublished");
    {
        const PlayerSkeletalAnimator::AbortUnskinnedSample nested{animator};
        expect(!animator.samplePose(layered, 1.0F / 60.0F) && animator.stats().sampledFrameCount == sampled + 1,
               "a second sample cannot replace the pending pose");
    }
    expect(animator.socketTransform("socket_hand_r", hand), "nested scope leaves the first sample available");
    animator.abortSample();
    expect(!animator.globalPose() && !animator.skinPose() && !animator.ensureCpuVertices() &&
               animator.jointPalette(PlayerMeshPart::Primary).empty(),
           "discarding the pending pose cannot publish stale sockets or mesh data");
    const auto equip = [&](bool missing, bool invalid) {
        const PlayerSkeletalAnimator::AbortUnskinnedSample abortOnExit{animator};
        if (!animator.samplePose(layered, 1.0F / 60.0F)) return false;
        if (invalid) throw std::runtime_error("invalid equipment marker");
        if (!animator.socketTransform(missing ? "missing_marker" : "socket_hand_r", hand)) return false;
        return animator.skinPose(nullptr, SkinningOutput::JointPalettes);
    };
    expect(!equip(true, false) && !animator.globalPose(), "early equipment return releases its sample");
    try {
        equip(false, true);
        expect(false, "expected the equipment error after a successful sample");
    } catch (const std::runtime_error&) {
        expect(!animator.globalPose() && !animator.skinnedMesh(), "equipment exception releases its sample");
    }
    expect(equip(false, false) && animator.stats().sampledFrameCount == sampled + 4 &&
               animator.stats().skinnedFrameCount == committed + 1 &&
               !animator.jointPalette(PlayerMeshPart::Primary).empty() && !animator.skinnedMesh(),
           "the next sample after explicit cancellation publishes once");
}

void testCookedA1ObserverGroundedGait() {
    using namespace nemisis::player;
    using namespace novacore;
    const auto path = std::filesystem::path(NEMISIS_SOURCE_ROOT) /
        "assets/generated/studio/chr_a1_field_observer_01.glb";
    auto mesh = std::make_shared<assets::GltfMeshData>();
    if (!assets::loadGltfMeshData(path, *mesh).ok() || !mesh->animationData) {
        expect(false, "real A1 field observer imports");
        return;
    }

    // Keep an identical authored pose sampler with the gait binding disabled.
    auto original = std::make_shared<assets::GltfMeshData>(*mesh);
    auto referenceAnimation = std::make_shared<assets::GltfAnimationData>(*mesh->animationData);
    const auto mount = std::ranges::find(referenceAnimation->nodes, "socket_field_ready", &assets::GltfNodeData::name);
    if (mount == referenceAnimation->nodes.end()) {
        expect(false, "real A1 field observer has the field-ready socket");
        return;
    }
    mount->name = "socket_reference_ready";
    original->animationData = referenceAnimation;
    PlayerSkeletalAnimator animator, reference;
    const auto sample = [](auto& runtime, const CharacterAnimationFrame& frame, float dt, ObserverGaitRoot root) {
        return runtime.samplePose(frame, dt, {}, PlayerGripPose::Standard, root) &&
            runtime.skinPose(nullptr, SkinningOutput::JointPalettes);
    };
    const auto closeMount = [](const animation::Mat4& a, const animation::Mat4& b) {
        return std::ranges::equal(a.values, b.values, [](float lhs, float rhs) {
            return std::abs(lhs - rhs) <= 0.00001F;
        });
    };
    const auto dot = [](math::Vec3 a, math::Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
    constexpr float pi = 3.14159265358979323846F;
    struct Route final {
        math::Vec3 travel;
        float speed;
        float dt;
        float yawDegrees = 0.0F;
    };
    constexpr float nearCadence = 1.0F / 60.0F;
    constexpr std::array routes{
        Route{{0, 0, 1}, 4.7F, nearCadence},
        Route{{-1, 0, 0}, 4.7F, nearCadence},
        Route{{1, 0, 0}, 4.7F, 1.0F / 30.0F, 57.0F},
        Route{{0, 0, -1}, 4.7F, nearCadence},
        Route{{0, 0, 1}, 8.6F, nearCadence},
        Route{{0, 0, 1}, 8.6F, 1.0F / 30.0F},
    };
    for (const auto [travel, speed, dt, yawDegrees] : routes) {
        if (!animator.initializeShared(mesh, SkinningOutput::JointPalettes) ||
            !reference.initializeShared(original, SkinningOutput::JointPalettes)) {
            expect(false, "A1 gait and reference pose samplers initialize");
            return;
        }
        const auto joint = [&](std::string_view name) {
            return animation::findJoint(animator.skeleton(), name).value();
        };
        const auto leftFoot = joint("foot.L");
        const auto leftThigh = joint("thigh.L");
        const auto leftCalf = joint("calf.L");
        const auto rightFoot = joint("foot.R");
        const auto location = [](const auto& runtime, auto index) {
            return animation::matrixTranslation(runtime.globalPose()->joints[index]);
        };
        const auto rest = location(animator, leftFoot);
        const auto bootAtRest = animation::transformDirection(animator.globalPose()->joints[leftFoot], {0, 1, 0});
        const float upper = math::length(location(animator, leftCalf) - location(animator, leftThigh));
        const float lower = math::length(rest - location(animator, leftCalf));
        const float yaw = yawDegrees * (pi / 360.0F);
        const math::Quat facing{0, std::sin(yaw), 0, std::cos(yaw)};
        ObserverGaitRoot root{{12.0F, 1.5F, -8.0F}, yawDegrees};
        CharacterAnimationInput input{};
        input.fixedDeltaSeconds = dt;
        input.facingRight = animation::rotate(facing, {-1, 0, 0});
        input.facingForward = animation::rotate(facing, {0, 0, 1});
        input.velocity = animation::rotate(facing, travel * speed);
        input.speed01 = speed / 8.6F;
        CharacterAnimationState state{};
        unsigned contactPairs = 0;
        float worldContactDrift = 0.0F;
        float authoredDrift = 0.0F;
        float swingLift = 0.0F;
        float bootGap = 1.0F;
        float forwardKnee = 1.0F;
        float upperBodyError = 0.0F;
        float maxFrameTravel = 0.0F;
        auto prior = rest;
        auto priorWorld = root.position + animation::rotate(facing, rest);
        auto priorReference = priorWorld;
        bool priorPlanted = false;
        // Multiple translated contacts at the slower pose cadence, including
        // the A1 sprint, whose stance can span only two adjacent samples.
        for (int tick = 0; tick < 585; ++tick) {
            if (tick == 540) input.velocity = input.velocity * -1.0F;
            if (tick == 552) input.movementMode = nemisis::movement::MovementMode::Airborne;
            if (tick == 566) {
                input.movementMode = nemisis::movement::MovementMode::Grounded;
                input.speed01 = 0.0F;
                input.velocity = {};
            }
            root.position = root.position + input.velocity * dt;
            const auto frame = updateCharacterAnimation(state, input);
            if (!sample(animator, frame, dt, root) || !sample(reference, frame, dt, root)) {
                expect(false, "real observer evaluates a walk, reversal, jump and recovery");
                return;
            }
            animation::Mat4 currentMount, oldMount;
            if (!animator.socketTransform("socket_field_ready", currentMount) ||
                !reference.socketTransform("socket_reference_ready", oldMount)) {
                expect(false, "the equipment mount resolves in both poses");
                return;
            }
            if (tick < 552) {
                expect(closeMount(currentMount, oldMount), "grounded gait preserves the full field-ready weapon mount");
                upperBodyError = std::max(upperBodyError,
                    math::length(animation::matrixTranslation(currentMount) - animation::matrixTranslation(oldMount)));
            }
            const auto ankle = location(animator, leftFoot);
            maxFrameTravel = std::max(maxFrameTravel, math::length(ankle - prior));
            prior = ankle;
            const auto hip = location(animator, leftThigh);
            const auto knee = location(animator, leftCalf);
            expect(std::abs(math::length(knee - hip) - upper) < 0.0001F &&
                std::abs(math::length(ankle - knee) - lower) < 0.0001F,
                "gait keeps both authored leg segment lengths");
            if (tick < 30 || tick >= 540) continue;

            const auto worldAnkle = root.position + animation::rotate(facing, ankle);
            const auto referenceAnkle = root.position + animation::rotate(facing, location(reference, leftFoot));
            // Near toe-off a swinging ankle can still pass within microns of
            // floor height. Require the stance sole orientation as well.
            const auto bootUp = animation::transformDirection(animator.globalPose()->joints[leftFoot], {0, 1, 0});
            const bool planted = std::abs(ankle.y - rest.y) < 0.000002F &&
                math::length(bootUp - bootAtRest) < 0.000002F;
            if (planted && priorPlanted) {
                ++contactPairs;
                worldContactDrift = std::max(worldContactDrift, math::length(worldAnkle - priorWorld));
                authoredDrift = std::max(authoredDrift, math::length(referenceAnkle - priorReference));
            }
            priorWorld = worldAnkle;
            priorReference = referenceAnkle;
            priorPlanted = planted;
            swingLift = std::max(swingLift, ankle.y - rest.y);
            bootGap = std::min(bootGap, location(animator, rightFoot).x - ankle.x);
            const auto axis = (ankle - hip) * (1.0F / math::length(ankle - hip));
            const auto projectedKnee = (knee - hip) - axis * dot(knee - hip, axis);
            forwardKnee = std::min(forwardKnee, projectedKnee.z);
        }
        expect(contactPairs >= 5, "world-space drift is measured across multiple stance contacts");
        expect(worldContactDrift < 0.002F && authoredDrift > speed * dt * 0.5F,
               "the planted ankle holds its world-space position as the root translates");
        expect(swingLift > 0.08F, "swing visibly clears the floor");
        expect(bootGap > 0.15F, "directional steps keep the boots on their own sides");
        expect(forwardKnee > 0.014F, "the knee flexes forward even in reverse travel");
        expect(maxFrameTravel < 0.32F, "walk, reversal, takeoff and stop stay within the leg travel envelope");
        std::cout << "A1 observer gait direction x/z " << travel.x << '/' << travel.z
                  << ", speed " << speed << " m/s, sample rate " << 1.0F / dt
                  << " Hz, stance pairs " << contactPairs << ", world contact drift " << worldContactDrift
                  << " m (authored " << authoredDrift << " m), swing lift " << swingLift
                  << " m, boot gap " << bootGap << " m, knee "
                  << forwardKnee << " m, maximum frame travel " << maxFrameTravel
                  << " m, equipment socket error " << upperBodyError << " m\n";
    }
}

void testFullBodyTraversalPoses() {
    using namespace nemisis::player;
    using namespace novacore;
    struct Rig final {
        std::string_view path;
        std::string_view pelvis;
        std::string_view thigh;
        std::string_view calf;
        std::string_view foot;
        std::string_view shoulder;
        float minimumSlideDrop;
    };
    constexpr std::array rigs{
        Rig{"assets/generated/studio/chr_a1_field_observer_01.glb",
            "pelvis", "thigh.", "calf.", "foot.", "upper_arm.", 0.25F},
        Rig{"assets/processed/normalized/project_assets/chr_project_male1.glb",
            "ORG-spine", "DEF-thigh.", "DEF-shin.", "DEF-foot.", "DEF-upper_arm.", 0.43F},
    };
    for (const auto& rig : rigs) {
        auto mesh = std::make_shared<assets::GltfMeshData>();
        PlayerSkeletalAnimator animator;
        if (!assets::loadGltfMeshData(std::filesystem::path(NEMISIS_SOURCE_ROOT) / rig.path, *mesh).ok() ||
            !mesh->animationData) {
            expect(false, "traversal rig imports");
            continue;
        }
        // The procedural test below deliberately holds the peak for 20 ticks.
        // Preserve that fallback on the A1 hierarchy as well as on the project
        // rig. The unmodified 240 ms action is exercised by testObserverLanding.
        if (rig.pelvis == "pelvis") {
            auto fallback = std::make_shared<assets::GltfAnimationData>(*mesh->animationData);
            expect(std::erase_if(fallback->animations, [](const auto& clip) {
                return clip.name == "chr_a1_field_observer_01_land";
            }) == 1, "only the observer landing is removed for the fallback test");
            mesh->animationData = fallback;
        }
        if (!animator.initializeShared(mesh, SkinningOutput::JointPalettes)) {
            for (const auto& error : animator.errors()) std::cerr << error << '\n';
            expect(false, "real full-body rig binds traversal poses");
            continue;
        }
        const auto find = [&](std::string_view name) {
            return animation::findJoint(animator.skeleton(), name).value();
        };
        const auto hip = find(rig.pelvis);
        std::array<animation::JointIndex, 2> thigh, calf, foot, shoulder;
        for (std::size_t i = 0; i < foot.size(); ++i) {
            const char side = i == 0 ? 'L' : 'R';
            thigh[i] = find(std::string(rig.thigh) + side);
            calf[i] = find(std::string(rig.calf) + side);
            foot[i] = find(std::string(rig.foot) + side);
            shoulder[i] = find(std::string(rig.shoulder) + side);
        }
        const auto location = [&](animation::JointIndex index) {
            return animation::matrixTranslation(animator.globalPose()->joints[index]);
        };
        const auto eye = [&] {
            animation::Mat4 socket;
            expect(animator.socketTransform("socket_camera", socket), "camera marker follows the full-body pose");
            return animation::matrixTranslation(socket);
        };
        const auto sample = [&](const CharacterAnimationFrame& frame, int ticks = 1) {
            for (int tick = 0; tick < ticks; ++tick) {
                if (!animator.samplePose(frame, 1.0F / 60.0F) || !animator.skinPose(nullptr, SkinningOutput::JointPalettes)) {
                    expect(false, "traversal pose samples and skins through the joint palette");
                    return;
                }
            }
        };

        sample({}, 24);
        const auto standingPelvis = location(hip);
        const auto standingEye = eye();
        const std::array standingBoots{location(foot[0]), location(foot[1])};
        const std::array upperLength{math::length(location(calf[0]) - location(thigh[0])),
            math::length(location(calf[1]) - location(thigh[1]))};
        const std::array lowerLength{math::length(standingBoots[0] - location(calf[0])),
            math::length(standingBoots[1] - location(calf[1]))};
        const std::size_t worldLeft = standingBoots[0].x > standingBoots[1].x ? 0 : 1;
        const std::size_t worldRight = 1 - worldLeft;
        const auto checkLegs = [&] {
            for (std::size_t i = 0; i < foot.size(); ++i) {
                const auto ankle = location(foot[i]);
                const auto knee = location(calf[i]);
                const auto origin = location(thigh[i]);
                expect(animation::isFinite(ankle) && math::length(knee - origin) > 0.1F &&
                    std::abs(math::length(knee - origin) - upperLength[i]) < 0.025F &&
                    std::abs(math::length(ankle - knee) - lowerLength[i]) < 0.025F,
                    "traversal rotates both leg segments within their authored lengths");
            }
            expect(location(foot[worldLeft]).x - location(foot[worldRight]).x > 0.065F,
                "both traversal boots stay on their respective sides");
        };

        CharacterAnimationFrame slide;
        slide.locomotionClip = CharacterAnimationClip::Slide;
        slide.locomotionForward = 1.0F;
        for (int step = 1; step <= 8; ++step) {
            const auto prior = location(hip);
            slide.slideAlpha = static_cast<float>(step) / 8.0F;
            sample(slide);
            expect(math::length(location(hip) - prior) < 0.21F, "slide entry lowers the pelvis continuously");
        }
        sample(slide, 24);
        const auto slideEye = eye();
        const auto seatedPelvis = location(hip);
        sample(slide, 16);
        expect(math::length(location(hip) - seatedPelvis) < 0.02F,
            "the seated slide remains low throughout its moving hold");
        expect(standingPelvis.y - location(hip).y > rig.minimumSlideDrop,
            "the slide lowers the full pelvis into a seated silhouette");
        expect(standingEye.y - slideEye.y > rig.minimumSlideDrop,
            "the seated slide lowers the head with the torso");
        expect(location(foot[worldLeft]).z - location(foot[worldRight]).z > 0.11F,
            "the slide puts one boot forward while the other leg folds under the pelvis");
        expect(std::abs(location(foot[0]).y - standingBoots[0].y) < 0.095F &&
            std::abs(location(foot[1]).y - standingBoots[1].y) < 0.095F,
            "both slide boots track the standing floor");
        checkLegs();
        std::cout << rig.pelvis << " seated slide eye drop " << standingEye.y - slideEye.y << " m\n";

        CharacterAnimationFrame wall;
        wall.locomotionClip = CharacterAnimationClip::WallRun;
        wall.wallRunAlpha = 1.0F;
        wall.airborneAlpha = 1.0F;
        wall.locomotionForward = 1.0F;
        for (const float side : {-1.0F, 1.0F}) {
            wall.wallRunLean = side;
            sample(wall, 12);
            constexpr float halfYaw = 0.3228859F; // 37 degrees of scene yaw.
            const math::Quat turn{0.0F, side * std::sin(halfYaw), 0.0F, std::cos(halfYaw)};
            const auto inWorld = [&](math::Vec3 p) {
                return math::Vec3{3.0F, 0.9F, -11.0F} + animation::rotate(turn, p);
            };
            const auto normal = animation::rotate(turn, {side, 0, 0});
            const auto plane = inWorld({-0.425F * side, 0, 0});
            const auto projected = [&](math::Vec3 delta) {
                return normal.x * delta.x + normal.y * delta.y + normal.z * delta.z;
            };
            const auto distanceFromWall = [&](math::Vec3 p) { return projected(inWorld(p) - plane); };
            expect(projected(inWorld(eye()) - inWorld(location(hip))) > 0.135F,
                "the running torso tilts away from either wall");
            const float nearShoulder = std::min(distanceFromWall(location(shoulder[0])),
                distanceFromWall(location(shoulder[1])));
            expect(nearShoulder > 0.015F && nearShoulder < 0.31F,
                "the near shoulder stays in front of the wall and within bracing reach");
            const auto near = side > 0.0F ? worldRight : worldLeft;
            const auto far = 1 - near;
            const float nearHeight = inWorld(location(foot[near])).y - inWorld(location(foot[far])).y;
            const float nearBoot = distanceFromWall(location(foot[near]));
            const float farBoot = distanceFromWall(location(foot[far]));
            std::cout << rig.pelvis << " wall " << side << " shoulder clearance " << nearShoulder
                      << " m, boot clearance " << nearBoot << " / " << farBoot << " m, lift " << nearHeight << " m\n";
            expect(nearHeight > 0.07F && nearBoot > 0.02F && nearBoot < farBoot,
                "the wall-side boot reaches higher and stays on the playable side of the panel");
            checkLegs();
        }

        CharacterAnimationFrame air;
        air.locomotionClip = CharacterAnimationClip::Jump;
        air.airborneAlpha = 1.0F;
        air.jumpAlpha = 1.0F;
        sample(air, 14);
        const auto highFoot = location(foot[worldLeft]);
        expect(highFoot.y > standingBoots[worldLeft].y + 0.18F &&
            highFoot.z > location(foot[worldRight]).z + 0.20F, "takeoff tucks one knee ahead of the other boot");
        checkLegs();
        air.locomotionClip = CharacterAnimationClip::Airborne;
        air.jumpAlpha = 0.0F;
        sample(air, 14);
        expect(std::abs(location(foot[worldLeft]).z - location(foot[worldRight]).z) <
            std::abs(highFoot.z - standingBoots[worldLeft].z) + 0.08F,
            "the apex gathers the legs between launch and descent");
        air.locomotionClip = CharacterAnimationClip::Fall;
        air.fallAlpha = 1.0F;
        sample(air, 14);
        expect(location(foot[worldLeft]).y < highFoot.y - 0.11F,
            "descent extends the raised boot to prepare for the landing");
        checkLegs();

        air.platformThrowAlpha = 1.0F;
        air.platformThrowPhase = 0.2F;
        sample(air);
        const auto draw = eye();
        air.platformThrowPhase = 0.65F;
        sample(air);
        expect(math::length(eye() - draw) > 0.012F, "the platform toss follows through the upper body while airborne");
        checkLegs();

        CharacterAnimationFrame land;
        land.locomotionClip = CharacterAnimationClip::Land;
        for (int tick = 1; tick <= 8; ++tick) {
            const auto prior = location(hip);
            land.airborneAlpha = 1.0F - static_cast<float>(tick) / 8.0F;
            land.landAlpha = static_cast<float>(tick) / 8.0F;
            sample(land);
            expect(math::length(location(hip) - prior) < 0.17F, "landing absorbs the catch across successive poses");
        }
        sample(land, 20);
        expect(location(hip).y <= standingPelvis.y - 0.075F &&
            std::abs(location(foot[0]).y - standingBoots[0].y) < 0.065F &&
            std::abs(location(foot[1]).y - standingBoots[1].y) < 0.065F,
            "landing flexes the pelvis over two floor-level boots");
        checkLegs();
        for (int tick = 7; tick >= 0; --tick) {
            land.landAlpha = static_cast<float>(tick) / 8.0F;
            sample(land);
        }
        expect(std::abs(location(hip).y - standingPelvis.y) < 0.035F, "the landing pose releases into the normal stance");
    }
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

void testObserverLanding(int hz) {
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
    const auto validPose = [&] {
        const auto* pose = animator.globalPose();
        return pose && pose->joints.size() > std::max({*pelvis, *left, *right});
    };
    if (!validPose()) {
        expect(false, "observer has a complete initial pose");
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
    const float dt = 1.0F / static_cast<float>(hz);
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
        return animator.samplePose(frame, dt) && animator.skinPose(nullptr, player::SkinningOutput::JointPalettes)
            && validPose();
    };
    motion.mode = movement::MovementMode::Airborne;
    motion.velocity.y = -7.0F;
    for (int tick = 0; tick < hz * 3 / 10; ++tick) {
        if (!sample()) {
            expect(false, "observer samples falling snapshot");
            return;
        }
    }
    motion.mode = movement::MovementMode::Grounded;
    motion.velocity = {};
    float drop = 0, footDrift = 0;
    bool playedLanding = false;
    int planted = 0;
    for (int tick = 0; tick < hz / 2; ++tick) {
        if (!sample()) {
            expect(false, "observer samples grounded snapshot");
            return;
        }
        if (animator.stats().currentClip == "chr_a1_field_observer_01_land") {
            playedLanding = true;
            drop = std::max(drop, restPelvis.y - position(*pelvis).y);
            // Once the short crossfade from the airborne walk fallback is over,
            // each authored ankle stays at its planted position during recovery.
            if ((tick + 1) * dt >= .09F) {
                ++planted;
                footDrift = std::max({footDrift, (position(*left) - restLeft).lengthSquared(),
                                      (position(*right) - restRight).lengthSquared()});
            }
        }
    }
    expect(playedLanding && drop > .075F, "remote landing selects authored pelvis compression");
    expect(planted >= 3 && footDrift < .000025F, "both planted ankles drift less than five millimetres");
    expect(animator.stats().currentClip.find("idle") != std::string::npos &&
           std::abs(position(*pelvis).y - restPelvis.y) < .02F, "observer recovers to standing idle");
    std::cout << "Observer landing hz=" << hz << " drop_m=" << drop << " foot_drift_m=" << std::sqrt(footDrift) << '\n';
}

void testStudioSaves() {
    using namespace novacore::animation;
    using namespace nemisis::studio;
    MapWatch watch;
    const Revision first{{},"world.json",12}, second{{},"world.json",13};
    expect(!watch.changed(first) && !watch.changed(second) && watch.changed(second) &&
           !watch.changed(second) && !watch.changed({}), "only a settled new map restarts once");
    const std::string identity = "0 0 0 0 0 0 1 1 1 1";
    const std::string header = "NOVA_TAKE 1 30 chr_project_male1 1\nwrist -1 " + identity + "\n";
    const std::string keys = " 2\n0 0 " + identity + "\n0 30 1 0 0 0 0 0 1 1 1 1\nEND\n";
    Skeleton rig;
    rig.joints.push_back({"wrist",-1,{}});
    const std::size_t map[]{0};
    AnimationClip clip;
    const auto parse = [&](const std::string& data) {
        std::istringstream input(data);
        return ArmTake::decode(input,rig,rig,map,{},clip);
    };
    expect(parse(header+"30 0"+keys) && clip.tracks.size()==1 &&
           sampleVec3Track(clip.tracks.front().translation,0.5F,{}).x==0.5F,"linear studio key");
    expect(parse(header+"30 1"+keys) && clip.tracks.size()==1 &&
           sampleVec3Track(clip.tracks.front().translation,0.5F,{}).x==0,"stepped studio key");
    expect(!parse(header+"30 0"+keys+"junk") && !parse(header+"30 0 8193") &&
           !parse(header+"29 0"+keys) && !parse(header+"30 0"+keys.substr(0,20)) &&
           !parse("NOVA_TAKE 1 30 chr_a1 1\\n"+header) && clip.tracks.size()==1,
           "invalid takes cannot replace a good take");
}

// The game retains the bound animator across lives. Leave a sprint fade in
// progress, reset only the fixed-step state and skip the first two draws.
// The new idle must match a cold sample even at the same simulation tick.
void checkProjectSpawnCut(nemisis::player::PlayerSkeletalAnimator& actor) {
    using namespace nemisis::player;
    constexpr float dt = 1.F / 60.F;
    CharacterAnimationInput input{};
    input.fixedDeltaSeconds = dt;
    CharacterAnimationState state{};
    const auto sample = [&](bool sprint) {
        input.sprintHeld = sprint;
        input.speed01 = sprint ? 1.F : 0.F;
        input.velocity.z = sprint ? 8.F : 0.F;
        auto frame = updateCharacterAnimation(state, input);
        frame.upperBodyAlpha = 0.F;
        return actor.samplePose(frame, dt, {}, PlayerGripPose::RifleSupport) &&
               actor.skinPose(nullptr, SkinningOutput::JointPalettes);
    };
    const auto snapshot = [&] {
        const auto bones = actor.jointPalette(PlayerMeshPart::Primary);
        std::vector<float> result{actor.rifleIdleCarryWeight()};
        for (const auto& bone : bones) result.insert(result.end(), bone.values.begin(), bone.values.end());
        return result;
    };
    const auto idle = [&] {
        input = {};
        input.fixedDeltaSeconds = dt;
        (void)updateCharacterAnimation(state, input);
        (void)updateCharacterAnimation(state, input);
        return sample(false);
    };
    expect(idle(), "initial Project pose");
    const auto fresh = snapshot();
    resetCharacterAnimation(state);
    expect(fresh.size() > 1 && sample(true) && sample(true) && sample(true) && snapshot() != fresh,
           "sprint changes the outgoing palette");
    resetCharacterAnimation(state);
    expect(idle() && snapshot() == fresh, "spawn cut drops the old fade, carry and pose history");
}

// Optional production-cook check. Only run with an isolated, empty project root.
void testProjectSupport(const std::filesystem::path& cook, bool observer) {
    using namespace novacore;
    using namespace nemisis::player;
    using Mode = nemisis::movement::MovementMode;
    using Kind = physics::SurfaceKind;
    assets::GltfMeshData character, body;
    PlayerSkeletalAnimator actor;
    if (!assets::loadGltfMeshData(cook / (observer ? "observer_ready.glb" : "arms_ready.glb"), character).ok() ||
        (!observer && !assets::loadGltfMeshData(cook / "body_ready.glb", body).ok()) ||
        !actor.initialize(character, observer ? nullptr : &body)) {
        expect(false, "load grounded Project rig");
        return;
    }
    checkProjectSpawnCut(actor);
    const auto left = animation::findJoint(actor.skeleton(), "DEF-foot.L");
    const auto right = animation::findJoint(actor.skeleton(), "DEF-foot.R");
    if (!left || !right) {
        expect(false, "Project ankle joints");
        return;
    }
    physics::PhysicsWorld step, ramp, empty;
    empty.setImplicitBoundaryCollision(false);
    step.addStaticCollider({"step", Kind::Cover, {.5F,.1F,0}, {.5F,.1F,1}});
    step.addStaticCollider({"trigger", Kind::Trigger, {0,.15F,0}, {1,.15F,1}});
    step.addStaticCollider({"decoration", Kind::Floor, {0,.18F,0}, {1,.18F,1}, false});
    ramp.addStaticCollider({"slope", Kind::Ramp, {0,.2F,0}, {1,.2F,1}, true, physics::RampDirection::PositiveZ});
    for (int hz : {30, 60, 120}) {
        CharacterAnimationFrame frame{};
        frame.crouchAlpha = 1.F;
        const auto solve = [&](const physics::PhysicsWorld& world, Mode mode, unsigned expected) {
            if (!actor.samplePose(frame, 1.F / hz, {}, PlayerGripPose::RifleSupport)) return false;
            animation::Mat4 before, after;
            if (!actor.socketTransform("socket_rifle_ready", before)) return false;
            expect(actor.fitGroundedFeet(frame, mode, world, {}, {}) == expected, "only supported feet contact");
            if (!actor.skinPose(nullptr, SkinningOutput::JointPalettes) ||
                !actor.socketTransform("socket_rifle_ready", after)) return false;
            expect(before.values == after.values, "pelvis fit preserves rifle mount");
            return true;
        };
        const auto ankle = [&](auto joint) { return animation::matrixTranslation(actor.globalPose()->joints[*joint]); };
        if (!solve(step, Mode::Grounded, 3)) {
            expect(false, "skin planted actor");
            return;
        }
        expect(std::abs(ankle(left).y - ankle(right).y - .2F) < .006F, "split stance on a riser");
        expect(solve(step, Mode::Airborne, 0), "takeoff releases both feet");
        expect(solve(empty, Mode::Grounded, 0), "no ground inherited after relocation");
        if (!solve(ramp, Mode::Grounded, 3)) {
            expect(false, "skin actor on ramp");
            return;
        }
        for (auto foot : {ankle(left), ankle(right)}) {
            const float distance = (foot.y - .2F - .2F * foot.z) / std::sqrt(1.04F);
            expect(std::abs(distance - .0803F) < .006F, "Project ankle follows ramp plane");
        }

        for (const float lead : {-1.F, 1.F}) {
            frame = {};
            frame.slideAlpha = 1.F;
            frame.step.lead = lead;
            frame.slideLoad.speed = 9.F;
            frame.slideLoad.drift = .35F * lead;
            frame.slideLoad.turn = -.5F * lead;
            frame.slideLoad.settle = 1.F;
            frame.locomotionClip = CharacterAnimationClip::Slide;
            if (!solve(ramp, Mode::Sliding, 3)) {
                expect(false, "solve weighted slide on grade");
                return;
            }
            const auto toe = ankle(lead > 0.F ? left : right);
            const auto brake = ankle(lead > 0.F ? right : left);
            expect(toe.z - brake.z > .12F, "the lead tracks the slide and the rear leg stays folded");
            for (auto foot : {toe, brake}) {
                const float distance = (foot.y - .2F - .2F * foot.z) / std::sqrt(1.04F);
                expect(distance > .078F && distance < .10F, "slide heel remains on the ramp");
            }
            expect(solve(ramp, Mode::Airborne, 0), "takeoff releases the slide even during its blend");
            expect(solve(empty, Mode::Sliding, 0), "a slide over a missing surface cannot plant a boot");
        }

        // On a cut the current leg must absorb the actual displacement.
        // Leave the locomotion phase in the first half of each stance to
        // exercise braking without a second, accidental heel strike.
        physics::PhysicsWorld flat;
        flat.addStaticCollider({"floor", Kind::Floor, {0,-.1F,0}, {8,.1F,8}});
        for (const bool startLeft : {true,false}) {
            frame = {};
            frame.step.drive = 1.F;
            frame.step.speed = 3.F;
            frame.step.heading = {0,0,1};
            const auto leg = startLeft ? left : right;
            const auto phase = startLeft ? 0.F : 3.14159265F;
            const auto sample = [&](const physics::PhysicsWorld& world, Mode mode, math::Vec3 feet, bool loaded) {
                ++frame.simulationTick;
                animation::Mat4 placement = animation::matrixFromTransform({feet});
                if (!actor.samplePose(frame, 1.F / hz, {}, PlayerGripPose::RifleSupport)) return false;
                animation::Mat4 mount, result;
                if (!actor.socketTransform("socket_rifle_ready", mount)) return false;
                const auto mask = actor.fitGroundedFeet(frame, mode, world, feet, placement);
                if (bool(mask & (startLeft ? 1U : 2U)) != loaded ||
                    !actor.skinPose(nullptr, SkinningOutput::JointPalettes) ||
                    !actor.socketTransform("socket_rifle_ready", result)) return false;
                return mount.values == result.values;
            };
            frame.gaitPhase = phase;
            if (!sample(flat, Mode::Grounded, {}, true)) {
                expect(false, "load first boot");
                return;
            }
            const auto planted = ankle(leg);
            math::Vec3 feet{};
            float drift = 0;
            for (int tick = 1; tick <= hz / 10; ++tick) {
                const float t = float(tick) / float(hz / 10);
                frame.step.heading = {.35F * std::sin(t * 3.14159265F), 0, 1.F - 2.F * t};
                frame.step.braking = .65F * t;
                frame.gaitPhase = phase + .34F * t;
                feet = {.026F * t, 0, .068F * t};
                if (!sample(flat, Mode::Grounded, feet, true)) {
                    expect(false, "keep support and rifle mount through direction change");
                    return;
                }
                drift = std::max(drift, std::sqrt((ankle(leg) + feet - planted).lengthSquared()));
            }
            expect(drift < .001F, "final world ankle keeps its stance through braking and reversal");
            expect(sample(empty, Mode::Grounded, feet, false) && sample(flat, Mode::Airborne, feet, false),
                   "lost surface and jump release both boots");
            frame.simulationTick = 0;
            frame.gaitPhase = phase;
            frame.step.heading = {0,0,1};
            frame.step.braking = 0.F;
            expect(sample(flat, Mode::Grounded, {.7F,0,0}, true) &&
                   std::abs(ankle(leg).x - planted.x) < .001F, "spawn discards old world support");
        }
    }
}

void testStudioArmCook(const std::filesystem::path& cook, bool scaledChain = false) {
    using namespace novacore;
    using namespace nemisis::player;
    namespace fs = std::filesystem;
    assets::GltfMeshData arms, body;
    assets::GltfAnimationAsset source;
    PlayerSkeletalAnimator animator;
    if (!assets::loadGltfMeshData(cook/"arms_ready.glb",arms).ok() || !arms.animationData ||
        !assets::loadGltfMeshData(cook/"body_ready.glb",body).ok() ||
        !assets::buildGltfAnimationAsset(*arms.animationData,0U,source).ok() ||
        !animator.initialize(arms,&body) || source.clips.empty()) {
        expect(false,"real Studio arm and companion import");
        return;
    }
    const auto hand = animation::findJoint(source.skeleton,"DEF-hand.R");
    const auto mapped = animation::findJoint(animator.skeleton(),"DEF-hand.R");
    const auto upper = animation::findJoint(source.skeleton,"DEF-upper_arm.L");
    const auto elbow = animation::findJoint(source.skeleton,"DEF-forearm.L");
    const auto mappedElbow = animation::findJoint(animator.skeleton(),"DEF-forearm.L");
    animation::LocalPose pose;
    if (!hand || !mapped || !upper || !elbow || !mappedElbow ||
        !animation::sampleClip(source.clips.front(),source.skeleton,0,
        animation::WrapMode::Clamp,pose) || !fs::create_directory("StudioClips")) {
        expect(false,"isolated arm fixture");
        return;
    }
    const fs::path folder="StudioClips/take-test";
    fs::create_directory(folder);
    std::ofstream file(folder/"motion.nct");
    file << std::setprecision(9) << "NOVA_TAKE 2 30 chr_project_male1 " << pose.joints.size() << '\n';
    const auto emit = [&](const animation::Transform& v) {
        const auto q=v.rotation;
        file << v.translation.x << ' ' << v.translation.y << ' ' << v.translation.z << ' '
             << q.x << ' ' << q.y << ' ' << q.z << ' ' << q.w << ' '
             << v.scale.x << ' ' << v.scale.y << ' ' << v.scale.z << '\n';
    };
    for (const auto& j : source.skeleton.joints) {
        file << std::quoted(j.name) << ' ' << j.parent << ' ';
        emit(j.bindLocal);
    }
    file << "0 0 " << std::quoted(source.clips.front().name) << "\n30 0 "
         << pose.joints.size() + (scaledChain ? 6 : 4) << '\n';
    auto rotated = pose.joints[*hand];
    rotated.rotation = animation::multiply(rotated.rotation, {0.04997917F, 0, 0, 0.99875026F});
    if (scaledChain) rotated.scale.y *= 1.5F;
    auto bent = pose.joints[*elbow];
    bent.rotation = animation::multiply(bent.rotation, {0, 0, 0.09983342F, 0.99500417F});
    for (std::size_t i=0;i<pose.joints.size();++i) {
        file << i << " 0 ";
        emit(pose.joints[i]);
        const auto& name = source.skeleton.joints[i].name;
        const bool right = scaledChain && (name=="DEF-upper_arm.R" || name=="DEF-forearm.R" || name=="DEF-forearm.R.001");
        if (i==*hand || i==*elbow || i==*upper || right || (!scaledChain && name=="ORG-shoulder.L")) {
            file << i << " 15 ";
            auto key = i==*hand ? rotated : i==*elbow ? bent : pose.joints[i];
            if (right && name=="DEF-upper_arm.R") key.scale.x *= 1.4F;
            emit(key);
        }
    }
    file << "END\n";
    file.close();
    const auto freeElbow = [&] {
        if (!animator.globalPose()) return false;
        const auto& joints = animator.globalPose()->joints;
        const auto parent = animator.skeleton().joints[*mappedElbow].parent;
        const auto expected = animation::multiply(joints[parent], animation::matrixFromTransform(bent));
        for (std::size_t i = 0; i < expected.values.size(); ++i)
            if (std::abs(expected.values[i] - joints[*mappedElbow].values[i]) > .00001F) return false;
        return true;
    };
    if (animator.samplePose({},0.016F) && animator.globalPose()) {
        const auto before=animator.globalPose()->joints[*mapped].values;
        animator.previewStudioTake(0.5F);
        expect(animator.skinPose(nullptr,SkinningOutput::JointPalettes) && animator.globalPose() &&
               animator.globalPose()->joints[*mapped].values!=before,"Studio wrist reaches the shared skinned pose");
        expect(freeElbow(), "an unconstrained Studio arm retains its authored elbow");
#if defined(NEMISIS_ENABLE_HAND_IK)
        // Hold both gameplay palm targets and the Studio playhead still.
        // The wrist key must survive the final solve in the new parent frame.
        PlayerHandTargets targets;
        targets.projectRifleGrip = true;
        if (animator.samplePose({}, .016F, {}, PlayerGripPose::RifleSupport) &&
            animator.socketTransform("socket_palm_r", targets.rightGripWorld) &&
            animator.socketTransform("socket_palm_l", targets.leftGripWorld)) {
            animator.previewStudioTake(0.F);
            const auto clavicle = animation::findJoint(animator.skeleton(), "ORG-shoulder.L").value();
            const auto authored = animator.globalPose()->joints[clavicle].values;
            if (!scaledChain) animator.fitRifleShoulders(.85F);
            const auto fitted = animator.globalPose()->joints[clavicle].values;
            animator.fitElbowPolesToHands(targets);
            const auto contacts = [&] {
                const auto& result = animator.stats().handConstraints;
                for (std::size_t side = 0; side < 2; ++side) {
                    animation::Mat4 palm;
                    expect(animator.socketTransform(side ? "socket_palm_l" : "socket_palm_r", palm),
                           "final Studio palm socket");
                    const auto& goal = side ? targets.leftGripWorld : targets.rightGripWorld;
                    const auto world = animation::transformPoint(targets.armsWorld, animation::matrixTranslation(palm));
                    const auto error = std::sqrt((world - animation::matrixTranslation(goal)).lengthSquared());
                    expect(std::abs(error - result.residualMeters[side]) < 1.e-6F,
                           "reported residual matches the final Studio palm");
                    if (error > .001F) expect(!result.reached[side] &&
                        result.status == HandConstraintStatus::Unreachable, "a detached palm cannot report success");
                }
            };
            if (animator.skinPose(&targets, SkinningOutput::JointPalettes) && animator.globalPose() &&
                animator.stats().handConstraints.applied()) {
                const auto& joints = animator.globalPose()->joints;
                if (!scaledChain) expect(fitted != authored && fitted == joints[clavicle].values,
                    "Studio must not restore a keyed clavicle over the solved grip");
                const auto parent = animator.skeleton().joints[*mapped].parent;
                const auto expected = animation::multiply(joints[parent], animation::matrixFromTransform(rotated));
                for (std::size_t i = 0; i < expected.values.size(); ++i)
                    expect(std::abs(expected.values[i] - joints[*mapped].values[i]) < .00001F,
                           "the authored Studio wrist wins over the rifle hand solve");
                contacts();
                expect(animator.stats().handConstraints.reached[1] && !freeElbow(),
                       "upper arm and forearm keys feed the held rifle solve");
                expect(!animator.stats().handConstraints.reached[0] &&
                       animator.stats().handConstraints.orientationResidualDegrees[0] > .5F,
                       "an explicit wrist override reports its real angular error");
            } else expect(false, "solve the Studio wrist with both real arms");
            targets.projectSupportRelease = 1.F;
            expect(animator.samplePose({}, .016F, {}, PlayerGripPose::RifleSupport), "sample open support fingers");
            animator.previewStudioTake(0.F);
            if (!scaledChain) animator.fitRifleShoulders(.85F);
            expect(animator.skinPose(&targets, SkinningOutput::JointPalettes) &&
                   animator.stats().handConstraints.reached[1] && !freeElbow(),
                   "opening fingers for a magazine target does not release the palm");
            contacts();
            if (scaledChain) {
                // Nonuniform scale leaves the intermediate IK outside tolerance.
                // The authored chain restores the exact requested right palm.
                targets.projectSupportRelease = 0.F;
                expect(animator.samplePose({}, .016F, {}, PlayerGripPose::RifleSupport), "sample authored chain");
                animator.previewStudioTake(0.F);
                const auto misses = animator.stats().unreachableHandFrameCount;
                expect(animator.socketTransform("socket_palm_r", targets.rightGripWorld) &&
                       animator.skinPose(&targets, SkinningOutput::JointPalettes), "solve authored palm target");
                contacts();
                const auto& result = animator.stats().handConstraints;
                expect(result.reached[0] && result.reached[1] && result.status == HandConstraintStatus::Applied &&
                       animator.stats().unreachableHandFrameCount == misses,
                       "two final contacts supersede the intermediate IK miss");
            }
            targets.projectRifleGrip = false;
            targets.projectSupportRelease = 0.F;
            expect(animator.samplePose({}, .016F), "sample without a rifle grip");
            animator.previewStudioTake(0.F);
            expect(animator.skinPose(&targets, SkinningOutput::JointPalettes) && freeElbow(),
                   "non-rifle arm retains the Studio elbow");
            contacts();
        } else expect(false, "sample rifle hands before the Studio override");
#endif
    } else expect(false,"sample arm fixture");
    fs::remove(folder/"motion.nct");
    fs::remove(folder);
    fs::remove("StudioClips");
}

} // namespace

int main(int argc, char** argv) {
    testStudioSaves();
    if (argc == 3 && std::string_view(argv[1]) == "--studio-cook") {
        testProjectSupport(argv[2], false);
        testProjectSupport(argv[2], true);
        testStudioArmCook(argv[2]);
#if defined(NEMISIS_ENABLE_HAND_IK)
        testStudioArmCook(argv[2], true);
#endif
        return failures ? 1 : 0;
    }
    for (int hz : {30, 60, 120}) testObserverLanding(hz);
    testCookedCharacterImportsAndAnimates();
    testCookedA1ObserverGroundedGait();
    testFullBodyTraversalPoses();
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
