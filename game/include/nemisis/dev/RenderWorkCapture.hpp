#pragma once

#include "novacore/render/Renderer.hpp"

#include <chrono>
#include <cstdint>
#include <ostream>
#include <sstream>
#include <vector>

namespace nemisis::dev {

// Keep profiling I/O out of the measured render loop. GPU times arrive with the
// completed submission ID, while the draw counters describe the current ID.
class RenderWorkCapture final {
public:
    // Keep diagnostics from external Vulkan capture layers out of the middle
    // of a match record, and avoid console I/O during the timed camera turn.
    std::ostream& matchTrace() { return matchTrace_; }

    void append(const novacore::render::RenderBackendFrameStats& stats, const novacore::render::RenderFrameInfo& frame) {
        samples_.push_back({stats.submittedFrames, stats.gpuTimings, stats.worldMeshVisibility,
            stats.lastDirectionalShadowCasterDrawCount, stats.lastDirectionalShadowDynamicCasterDrawCount,
            frame.skyEnvironmentReflectionsEnabled, stats.skyEnvironmentReflectionsReady,
            stats.directionalShadowsReady, frame.lighting.pointLightCount, frame.lighting.heightFog.density});
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
        samples_.back().shadowMeshIndices = stats.lastDirectionalShadowMeshIndexCount;
#endif
    }

#if defined(NOVACORE_RENDER_HAS_RAY_CONTACTS)
    void appendRoute(const novacore::render::RenderBackendFrameStats& stats,
                     const novacore::render::RenderCamera3D& camera) {
        const auto now = Clock::now();
        if (route_.empty()) route_.reserve(2400);
        const double ms = route_.empty() ? 0.0 : std::chrono::duration<double, std::milli>(now - last_).count();
        last_ = now;
        route_.push_back({ms, stats, camera});
    }
#endif

    void write(std::ostream& output) const {
        output << matchTrace_.view();
#if defined(NOVACORE_RENDER_HAS_RAY_CONTACTS)
        // CPU counters are current. GPU queries retire later, keyed by their own submission.
        for (const auto& entry : route_) {
            const auto& s = entry.stats;
            const auto& cpu = s.cpuTimings;
            const auto& g = s.gpuTimings;
            const auto& cam = entry.camera;
            const auto precision = output.precision(9);
            output << "route_camera," << s.submittedFrames << ',' << cam.position.x << ',' << cam.position.y
                   << ',' << cam.position.z << ',' << cam.yawDegrees << ',' << cam.pitchDegrees
                   << ',' << cam.rollDegrees << ',' << cam.verticalFovDegrees << '\n';
            output.precision(precision);
            output << "route_frame," << s.submittedFrames << ',' << entry.ms << ',' << cpu.prepareMs
                   << ',' << cpu.recordMs << ',' << cpu.fenceWaitMs << ',' << cpu.presentMs
                   << ',' << s.lastGpuDrivenMeshDrawCount << ',' << s.lastGpuDrivenShadowMeshDrawCount
                   << ',' << s.worldMeshVisibility.hiZOccluders << ',' << s.worldMeshVisibility.hiZCoveredTiles
                   << ',' << s.residentMaterialImageBytes << ',' << s.materialUploads.pending
                   << ',' << s.rayQueriesRequested << ',' << s.rayQueriesEnabled << ',' << s.rayContactMode
                   << ',' << s.rayContactInstances << ',' << s.raySceneBytes << ',' << s.rayContactImageBytes
                   << ',' << s.worldRenderWidth << ',' << s.worldRenderHeight << '\n';
            if (g.submittedFrame)
                output << "route_pass," << g.submittedFrame << ',' << g.shadowMs << ',' << g.worldMs
                       << ',' << g.opaqueMs << ',' << g.reflectionMs << ',' << g.occlusionMs << ',' << g.historyMs
                       << ',' << g.postMs << ',' << g.rayTimingValid << ',' << g.rayBlasMs << ',' << g.rayTlasMs
                       << ',' << g.rayTraceMs << ',' << g.rayFilterMs << ',' << g.localMistActive
                       << ',' << g.skinningMs << ',' << g.uiMs << '\n';
        }
#endif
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
    std::ostringstream matchTrace_;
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
#if defined(NOVACORE_RENDER_HAS_RAY_CONTACTS)
    using Clock = std::chrono::steady_clock;
    Clock::time_point last_{};
    struct RouteSample {
        double ms;
        novacore::render::RenderBackendFrameStats stats;
        novacore::render::RenderCamera3D camera;
    };
    std::vector<RouteSample> route_;
#endif
};

} // namespace nemisis::dev
