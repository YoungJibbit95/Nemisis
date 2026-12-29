#pragma once

#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/player/PlayerSkeletalAnimator.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>

namespace nemisis::player {

// Optional one-shot geometry capture for inspecting actual hand, sleeve and
// equipment surfaces from the delivered game pose. Normal draws keep their
// usual palette/vertex path when the environment variable is absent.
inline void traceHandGeometry(PlayerSkeletalAnimator& animator, const dev::DevRangeRenderSceneDesc& desc,
                              const dev::FirstPersonPresentation& pose, unsigned observer) {
    static const char* root = std::getenv("NEMISIS_HAND_POSE_DIR");
    if (!root || !*root || !desc.meshCatalog) return;
    const auto& state = desc.player;
    const auto camera = firstPersonAttachmentMatrix({
        .position=state.cameraPosition, .yawDegrees=state.cameraView.yawDegrees,
        .pitchDegrees=-state.cameraView.pitchDegrees, .rollDegrees=-state.cameraRollDegrees});
    const auto actorDirectory = std::filesystem::path(root) / std::to_string(observer) /
        std::string(pose.weaponAssetId);
    static std::map<std::filesystem::path,std::ofstream> cameraTimelines;
    auto& timeline = cameraTimelines[actorDirectory];
    if (!timeline.is_open()) {
        std::filesystem::create_directories(actorDirectory);
        timeline.open(actorDirectory / "camera.csv");
        timeline << std::setprecision(9);
    }
    timeline << state.animation.simulationTick << ',' << state.adsAlpha << ',' << state.verticalFovDegrees
             << ',' << desc.nearPlane;
    for (const auto& frame : {camera,pose.weaponWorld})
        for (float v : frame.values) timeline << ',' << v;
    for (float v : {pose.magazineWorldOffset.x,pose.magazineWorldOffset.y,pose.magazineWorldOffset.z})
        timeline << ',' << v;
    timeline << '\n';
    if (pose.fieldCellWorld) {
        static std::map<std::filesystem::path,std::ofstream> cellTimelines;
        auto& cell=cellTimelines[actorDirectory];
        if (!cell.is_open()) {
            cell.open(actorDirectory/"cell.csv");
            cell << std::setprecision(9);
        }
        cell << state.animation.simulationTick << ',' << state.weapon.reloading << ',' << state.weapon.reloadProgress;
        for (const auto* transform:{&pose.weaponWorld,&*pose.fieldCellWorld})
            for (const auto value:transform->values) cell << ',' << value;
        cell << '\n';
        if (const auto* global = animator.globalPose()) {
            static std::map<std::filesystem::path,std::ofstream> wristTimelines;
            auto& wrist = wristTimelines[actorDirectory];
            if (!wrist.is_open()) {
                wrist.open(actorDirectory / "wrist.csv");
                wrist << std::setprecision(9) << "tick,joint,r00,r01,r02,x,r10,r11,r12,y,r20,r21,r22,z\n";
            }
            for (std::size_t i = 0; i < global->joints.size(); ++i) {
                const auto& name = animator.skeleton().joints[i].name;
                if (!(name.starts_with("lower_arm.") || name.starts_with("hand.") ||
                      name.starts_with("middle.01."))) continue;
                wrist << state.animation.simulationTick << ',' << name;
                for (int row = 0; row < 3; ++row)
                    for (int col = 0; col < 4; ++col) wrist << ',' << global->joints[i].at(row,col);
                wrist << '\n';
            }
        }
    }
    std::string_view phase;
    if (pose.fieldCellWorld && state.weapon.reloading) {
        const auto t=state.weapon.reloadProgress;
        if (t>.14F && t<.19F) phase="approach";
        else if (t>.30F && t<.35F) phase="grasp";
        else if (t>.41F && t<.46F) phase="withdraw";
        else if (t>.57F && t<.66F) phase="reload";
        else if (t>.73F && t<.78F) phase="return";
        else if (t>.86F && t<.90F) phase="seated";
        else if (t>.92F && t<.96F) phase="release";
    } else if (state.weapon.reloading && state.weapon.reloadProgress > .42F && state.weapon.reloadProgress < .72F)
        phase = "reload";
    else if (!state.weapon.reloading && state.adsAlpha > .95F) phase = "ads";
    else if (!state.weapon.reloading && state.adsAlpha < .1F && state.animation.simulationTick >= 7)
        phase = state.speed01 > .15F ? "stride" : "hip";
    if (phase.empty()) return;
    const auto directory = actorDirectory / phase;
    static std::set<std::filesystem::path> saved;
    if (saved.contains(directory)) return;
    const auto resource = desc.meshCatalog->findByAssetId(pose.weaponAssetId);
    if (!resource || !resource->meshData || !animator.ensureCpuVertices() || !animator.skinnedMesh()) return;
    std::filesystem::create_directories(directory);
    std::ofstream info(directory / "pose.txt");
    info << std::setprecision(9);
    const auto arm = firstPersonAttachmentMatrix(pose.rig.arms);
    const auto matrix = [&](std::string_view name, const auto& value) {
        info << name;
        for (int row = 0; row < 4; ++row)
            for (int column = 0; column < 4; ++column) info << ' ' << value.at(row, column);
        info << '\n';
    };
    info << "tick " << state.animation.simulationTick << "\nclip " << animator.stats().currentClip << '\n';
    matrix("arms", arm);
    matrix("equipment", pose.weaponWorld);
    matrix("camera", camera);
    const auto magazine = firstPersonAttachmentMatrix(pose.rig.magazineMount());
    const auto trigger = firstPersonAttachmentMatrix(pose.rig.trigger.value_or(pose.rig.weapon));
    if (pose.rig.magazine) matrix("magazine", magazine);
    if (pose.rig.trigger) matrix("trigger", trigger);
    if (pose.fieldCellWorld) matrix("cell",*pose.fieldCellWorld);
    if (pose.rightGripWorld) matrix("right_target", *pose.rightGripWorld);
    if (pose.leftGripWorld) matrix("left_target", *pose.leftGripWorld);
    if (const auto* global = animator.globalPose()) {
        for (std::size_t i = 0; i < global->joints.size(); ++i)
            matrix(animator.skeleton().joints[i].name, global->joints[i]);
    }
    const auto mesh = [&](const char* name, const auto& data, bool equipment) {
        std::ofstream stream(directory / name, std::ios::binary);
        const auto write = [&](const auto& value) {
            stream.write(reinterpret_cast<const char*>(&value), sizeof(value));
        };
        for (const auto& primitive : data.primitives) {
            for (auto count : {primitive.meshIndex, primitive.primitiveIndex, primitive.positions.size(), primitive.indices.size()})
                write(static_cast<std::uint32_t>(count));
            const novacore::animation::Mat4* mount = nullptr;
            if (equipment && primitive.nodeIndex >= 0 &&
                static_cast<std::size_t>(primitive.nodeIndex) < data.nodes.size()) {
                const auto& node = data.nodes[primitive.nodeIndex].name;
                if (node == "Magazine" && pose.rig.magazine) mount = &magazine;
                if (node == "Trigger" && pose.rig.trigger) mount = &trigger;
                if (node == "VesperCell" && pose.fieldCellWorld) mount = &*pose.fieldCellWorld;
            }
            for (const auto& point : primitive.positions) {
                auto adjusted = point;
                if (mount) {
                    const auto world=novacore::animation::transformPoint(*mount,point)-
                        novacore::animation::matrixTranslation(pose.weaponWorld);
                    const auto axis=[&](unsigned col){return pose.weaponWorld.at(0,col)*world.x+
                        pose.weaponWorld.at(1,col)*world.y+pose.weaponWorld.at(2,col)*world.z;};
                    adjusted={axis(0),axis(1),axis(2)};
                }
                write(adjusted.x); write(adjusted.y); write(adjusted.z);
            }
            for (const auto index : primitive.indices) write(index);
        }
    };
    mesh("hands.bin", *animator.skinnedMesh(),false);
    mesh("equipment.bin", *resource->meshData,true);
    saved.insert(directory);
}

} // namespace nemisis::player
