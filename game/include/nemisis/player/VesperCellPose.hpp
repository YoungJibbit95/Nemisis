#pragma once

#include "novacore/animation/AnimationTypes.hpp"
#include "novacore/assets/GltfDocument.hpp"

#include <algorithm>
#include <optional>
#include <stdexcept>

namespace nemisis::player {

template<class Keys,class Interpolate>
auto sampleVesperKeys(const Keys& keys,float time,Interpolate interpolate) {
    if (keys.empty()) throw std::runtime_error("Empty Vesper animation track");
    const auto end=std::upper_bound(keys.begin(),keys.end(),time,
                                    [](float t,const auto& key){return t<key.timeSeconds;});
    if (end==keys.begin()) return end->value;
    if (end==keys.end()) return keys.back().value;
    const auto& before=*(end-1);
    return interpolate(before.value,end->value,(time-before.timeSeconds)/(end->timeSeconds-before.timeSeconds));
}

inline float vesperCellContactWeight(float time, float actionWeight) {
    const auto ramp = [](float t, float a, float b) {
        const float x = std::clamp((t-a)/(b-a),0.F,1.F);
        return x*x*(3.F-2.F*x);
    };
    return ramp(time,.075F,.30F) * (1.F-ramp(time,.86F,.98F)) * std::clamp(actionWeight,0.F,1.F);
}

// The imported GLB stores cell mesh vertices in the receiver's bind space.
// Sample the rigid part's actual authored node channels in that same space.
inline std::optional<novacore::animation::Mat4> sampleVesperCellPose(
    const novacore::assets::GltfMeshData& mesh, float normalizedTime, float actionWeight) {
    const auto node=std::ranges::find(mesh.nodes,"VesperCell",&novacore::assets::GltfNodeData::name);
    if (node==mesh.nodes.end()) return std::nullopt;
    if (!mesh.animationData) throw std::runtime_error("Vesper cell animation data missing");
    const auto& clips=mesh.animationData->animations;
    const auto clip=std::ranges::find(clips,"vesper_field_cell_exchange",&novacore::assets::GltfAnimationClipData::name);
    if (clip==clips.end() || clip->channels.size()!=2)
        throw std::runtime_error("Vesper cell exchange requires rigid translation and rotation channels");
    const float time=std::clamp(normalizedTime,0.F,1.F)*clip->durationSeconds;
    const float weight=std::clamp(actionWeight,0.F,1.F);
    novacore::animation::Transform transform;
    for (const auto& channel:clip->channels) {
        if (channel.targetNodeIndex!=node->nodeIndex || channel.interpolation!=novacore::assets::GltfAnimationInterpolation::Linear)
            throw std::runtime_error("Invalid Vesper cell track target or interpolation");
        if (channel.targetPath==novacore::assets::GltfAnimationTargetPath::Translation) {
            transform.translation=sampleVesperKeys(channel.vectorKeyframes,time,
                [](auto a,auto b,float f){return a+(b-a)*f;})*weight;
        } else if (channel.targetPath==novacore::assets::GltfAnimationTargetPath::Rotation) {
            transform.rotation=novacore::animation::slerp({},sampleVesperKeys(channel.rotationKeyframes,time,novacore::animation::slerp),weight);
        } else throw std::runtime_error("Unexpected Vesper cell channel");
    }
    return novacore::animation::matrixFromTransform(transform);
}

} // namespace nemisis::player
