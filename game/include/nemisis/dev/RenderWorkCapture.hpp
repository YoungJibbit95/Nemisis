#pragma once

#include "novacore/render/Renderer.hpp"

#include <cstdint>
#include <ostream>
#include <vector>

namespace nemisis::dev {

// Keep profiling I/O out of the measured render loop. GPU times arrive with the
// completed submission ID, while the draw counters describe the current ID.
class RenderWorkCapture final {
public:
    void append(const novacore::render::RenderBackendFrameStats& stats, const novacore::render::RenderFrameInfo& frame) {
        samples_.push_back({stats.submittedFrames, stats.gpuTimings, stats.worldMeshVisibility,
            stats.lastDirectionalShadowCasterDrawCount, stats.lastDirectionalShadowDynamicCasterDrawCount,
            frame.skyEnvironmentReflectionsEnabled, stats.skyEnvironmentReflectionsReady,
            stats.directionalShadowsReady, frame.lighting.pointLightCount, frame.lighting.heightFog.density});
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
        samples_.back().shadowMeshIndices = stats.lastDirectionalShadowMeshIndexCount;
#endif
    }

    void write(std::ostream& output) const {
        for (const auto& sample : samples_) {
            const auto& work = sample.visibility;
            output << "render_work," << sample.submitted << ',' << work.residentInstances << ','
                   << work.culledInstances << ',' << work.candidatePrimitives << ',' << work.culledPrimitives
                   << ',' << work.indexedDraws << ',' << work.submittedIndices << ',' << sample.casters
                   << ',' << sample.dynamicCasters << ',' << work.pipelineBinds << ',' << work.descriptorBinds
                   << ',' << work.culledRangeIndices << '\n';
            output << "render_scene," << sample.submitted << ',' << sample.environmentRequested << ','
                   << sample.environmentReady << ',' << sample.shadowsReady << ',' << sample.lights << ','
                   << sample.fogDensity << '\n';
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
            output << "render_shadow_indices," << sample.submitted << ',' << sample.shadowMeshIndices << '\n';
#endif
            if (sample.gpu.submittedFrame != 0) {
                output << "render_gpu," << sample.gpu.submittedFrame << ',' << sample.gpu.shadowMs
                       << ',' << sample.gpu.worldMs << ',' << sample.gpu.postMs << ',' << sample.gpu.uiMs << '\n';
            }
        }
    }

private:
    struct Sample {
        std::uint64_t submitted;
        novacore::render::RenderGpuTimings gpu;
        novacore::render::WorldMeshVisibilityStats visibility;
        std::size_t casters;
        std::size_t dynamicCasters;
        bool environmentRequested;
        bool environmentReady;
        bool shadowsReady;
        std::uint32_t lights;
        float fogDensity;
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
        std::uint64_t shadowMeshIndices = 0;
#endif
    };
    std::vector<Sample> samples_;
};

} // namespace nemisis::dev
