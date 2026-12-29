#pragma once

#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/dev/ErbaDrawDistance.hpp"
#include "novacore/render/WorldMeshDraw.hpp"
#include "../render/SurfaceProfile.hpp"
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
#include "novacore/assets/WorldSurface.hpp"
#include "novacore/render/LocalIrradianceBake.hpp"
#include <chrono>
#include <future>
#include <stop_token>
#include <unordered_map>
#endif

namespace nemisis::dev {

#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
// Authored boxes retain their physical dimensions even when textured draws
// become unit cubes. Use these and the fitted upright mesh proxies. Enclosing
// an entire arcade mesh with an AABB would seal the openings underneath.
[[nodiscard]] inline std::vector<novacore::render::IrradianceBox> authoredIrradianceBoxes(
    const GreyboxWorld& worldData) {
    using novacore::math::Vec3;
    const auto& authored = worldData.authoredMeshes;
    std::unordered_map<std::string_view, Vec3> colors;
    colors.reserve(worldData.primitives.size());
    for (const auto& item : authored.instances) {
        if (item.textureAssetId.empty()) continue;
        const auto texture = authored.surfaces.find(item.textureAssetId);
        if (texture != authored.surfaces.end() && texture->second)
            colors.emplace(item.id, texture->second->diffuseReflectance);
    }
    std::vector<novacore::render::IrradianceBox> boxes;
    boxes.reserve(worldData.primitives.size() + worldData.studioColliders.size());
    for (const auto& primitive : worldData.primitives) {
        const auto color = colors.find(primitive.id);
        const auto& c = primitive.color;
        const auto albedo = color != colors.end() ? color->second : Vec3{c[0],c[1],c[2]};
        boxes.push_back({primitive.center, primitive.halfExtents, albedo, 0.F});
    }
    for (const auto& proxy : worldData.studioColliders) {
        const auto color = colors.find(std::string_view(proxy.id).substr(0, proxy.id.rfind("/box")));
        const auto albedo = color != colors.end() ? color->second : Vec3{.25F,.25F,.25F};
        boxes.push_back({proxy.center, proxy.halfExtents, albedo, proxy.yawDegrees});
    }
    return boxes;
}

// The game prepares a draw plan once per immutable world. A replacement
// invalidates both the draw list and its import ownership, even if the new
// level has the same name and object count. Mutable editor previews continue
// using their ordinary sky until they publish a prepared world.
struct AuthoredIrradiance final {
    using Field = std::shared_ptr<const novacore::render::LocalIrradianceField>;
    std::weak_ptr<const novacore::assets::GltfMeshData> owner;
    const PreparedWorldDraws* plan{};
    const GreyboxPrimitive* primitives{};
    std::future<Field> pending;
    std::stop_source cancellation{std::nostopstate};
    Field ready;

    void invalidate() {
        // Releasing the last asynchronous future can wait for its worker.
        // Keep the retired job until ready. Only the render thread's final
        // teardown can ever join it. No worker holds a pointer to this cache.
        cancellation.request_stop();
        owner.reset();
        plan = nullptr;
        primitives = nullptr;
        ready.reset();
    }

    void update(novacore::render::RenderFrameInfo& frame, const DevRangeRenderSceneDesc& desc, bool rebuilt) {
        using namespace novacore::render;
        frame.localIrradiance.reset();
        const bool enabled = frame.localIrradianceEnabled && localIrradianceAllowed() &&
            desc.greyboxWorld && desc.preparedWorld && desc.greyboxWorld->authored &&
            !desc.greyboxWorld->prototype && !desc.greyboxWorld->authoredMeshes.assets.empty() &&
            !desc.preparedWorld->meshes.empty();
        if (plan && (!enabled || rebuilt || plan != desc.preparedWorld ||
                     primitives != desc.greyboxWorld->primitives.data() || owner.expired())) invalidate();
        if (plan) {
            const auto& anchor = desc.greyboxWorld->authoredMeshes.assets.begin()->second;
            if (owner.owner_before(anchor) || anchor.owner_before(owner)) invalidate();
        }
        if (!plan && pending.valid()) {
            if (pending.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
            pending = {}; // Discard the old result even if the worker finished before cancellation.
        }
        if (!enabled) return;
        if (!plan) {
            const auto& worldData = *desc.greyboxWorld;
            owner = worldData.authoredMeshes.assets.begin()->second;
            plan = desc.preparedWorld;
            primitives = worldData.primitives.data();
            try {
                // The worker never references live world, texture or device state.
                cancellation = std::stop_source{};
                pending = std::async(std::launch::async, [boxes = authoredIrradianceBoxes(worldData),
                                                         token = cancellation.get_token()] {
                    return bakeLocalIrradiance(boxes, token);
                });
            } catch (const std::exception&) {
                // Preserve the sky on thread or memory pressure. Retry with a new world.
                return;
            }
        }
        if (pending.valid() && (frame.waitForSkyEnvironment ||
                pending.wait_for(std::chrono::seconds(0)) == std::future_status::ready)) {
            try {
                ready = pending.get();
            } catch (const std::exception&) {
                ready.reset();
            }
        }
        frame.localIrradiance = ready;
    }
};
#endif

[[nodiscard]] inline bool canReuseAuthoredDraws(
    const novacore::render::RenderFrameInfo& frame, const DevRangeRenderSceneDesc& desc) {
    return desc.authoredDrawScratch && desc.authoredDrawScratch != &frame.worldMeshes &&
        desc.greyboxWorld->authored && !desc.greyboxWorld->prototype && frame.worldMeshes.empty();
}

// Called after the prototype passes. Preserve any draws already appended by
// another producer, including their order. A recycled list has no live prefix.
inline void buildAuthoredSceneDraws(novacore::render::RenderFrameInfo& frame,
                                    const DevRangeRenderSceneDesc& desc,
                                    DevRangeRenderSceneStats& stats, PreparedWorldDraws* plan = nullptr) {
    auto& draws = frame.worldMeshes;
    const auto& worldData = *desc.greyboxWorld;
    auto count = draws.size();
    if (canReuseAuthoredDraws(frame, desc)) {
        draws.swap(*desc.authoredDrawScratch);
        draws.reserve(worldData.authoredMeshes.instances.size() + 13U);
    }

    const ErbaDrawDistance erbaDetail{worldData.id, frame.camera3D};
    std::string key{world::kAuthoredMeshPrefix};
    // Adjacent placements often share one asset. Even a failed lookup can
    // be shared within this call, never across scene changes or frames.
    const std::string* previous = nullptr;
    novacore::render::MeshResourceHandle handle{};
    const auto& authored = worldData.authoredMeshes;
#if defined(NOVACORE_RENDER_HAS_TERRAIN_LAYERS)
    frame.terrain = {};
    frame.terrain.enabled = render::terrainLayersEnabled(worldData.id);
#endif
    for (std::size_t index = 0; index < authored.instances.size(); ++index) {
        const auto& object = authored.instances[index];
        const auto& mesh = std::get<novacore::world::WorldMeshInstance>(object.data);
        const auto detail = plan ? ErbaDrawDetail{} : erbaDetail(object, mesh);
        if (!detail.visible()) continue;
        if (!previous || *previous != mesh.assetId) {
            key.resize(world::kAuthoredMeshPrefix.size());
            key.append(mesh.assetId);
            const auto resource = desc.meshResources->find(key);
            handle = resource == desc.meshResources->end() ? novacore::render::MeshResourceHandle{} : resource->second;
            previous = &mesh.assetId;
        }
        if (!handle.isValid()) {
            ++stats.skippedMeshInstanceCount;
            continue;
        }
        if (count == draws.size()) draws.emplace_back();
        auto& draw = draws[count];
        if (!novacore::render::writeWorldMeshDraw(draw, object, handle)) {
            ++stats.skippedMeshInstanceCount;
            continue;
        }
#if defined(NOVACORE_RENDER_HAS_SURFACE_PROFILE)
        draw.surfaceProfile = render::authoredSurfaceProfile(mesh.assetId, object.textureAssetId);
#if defined(NOVACORE_RENDER_HAS_TERRAIN_LAYERS)
        if (frame.terrain.enabled) {
            render::assignParkSurface(frame.terrain, draw, object.textureAssetId, object.id);
            if (mesh.assetId == "env_aur_lago_acqua" && draw.yawDegrees == 0.F) {
                const auto bounds = authored.geometryBounds.find(mesh.assetId);
                if (bounds != authored.geometryBounds.end()) {
                    const auto& b = bounds->second;
                    frame.terrain.bank = {draw.position.x + b.center.x * draw.scale.x,
                                          draw.position.z + b.center.z * draw.scale.z,
                                          b.halfExtents.x * draw.scale.x, b.halfExtents.z * draw.scale.z};
                }
            }
        }
#endif
#endif
        bool outdoor = false;
#if defined(NOVACORE_RENDER_HAS_SURFACE_WEATHER)
        // The reused slot can now represent a sheltered object or a different season.
        outdoor = index < authored.outdoor.size() && authored.outdoor[index];
#if defined(NOVACORE_RENDER_HAS_TERRAIN_LAYERS)
        // The bank and exposed rock shelves are continuous open ground.
        // Keep the existing shelter mask for the forest, streets and props.
        using Profile = novacore::render::RenderSurfaceProfile;
        outdoor |= draw.surfaceProfile == Profile::Shingle ||
            (draw.surfaceProfile == Profile::WeatheredStone && mesh.assetId == "env_aur_approdo_strati");
#endif
        draw.surfaceWetness = outdoor ? desc.rainFilm : 0.F;
        draw.surfaceSnow = outdoor ? desc.snowCover : 0.F;
#endif
        if (plan) {
            plan->flags.push_back((outdoor ? PreparedWorldDraws::outdoor : 0) |
                (object.id.starts_with("aur-erba-") ? PreparedWorldDraws::distanceScaled : 0));
        }
        draw.scale.y *= detail.heightScale;
        draw.castsShadow &= detail.castsShadow;
        ++count;
        ++stats.meshInstanceCount;
    }
    draws.resize(count);
}

// The game holds asset handles until it releases the scene. Bind them,
// classify surfaces and accumulate terrain contacts once per world, while
// keeping order, grass visibility and seasonal response camera-local.
inline void appendAuthoredSceneDraws(novacore::render::RenderFrameInfo& frame,
                                    const DevRangeRenderSceneDesc& desc,
                                    DevRangeRenderSceneStats& stats) {
    auto* plan = desc.preparedWorld;
    const auto& worldData = *desc.greyboxWorld;
    const auto& instances = worldData.authoredMeshes.instances;
    if (!plan || !canReuseAuthoredDraws(frame, desc) || instances.empty()) {
        buildAuthoredSceneDraws(frame, desc, stats);
        return;
    }
    if (plan->meshes.size() != instances.size()) {
        novacore::render::RenderFrameInfo initial{};
        auto source = desc;
        source.authoredDrawScratch = nullptr;
        source.rainFilm = source.snowCover = 0.F;
        DevRangeRenderSceneStats prepared{};
        initial.worldMeshes.reserve(instances.size());
        plan->flags.clear();
        plan->flags.reserve(instances.size());
        buildAuthoredSceneDraws(initial, source, prepared, plan);
        if (initial.worldMeshes.size() != instances.size()) {
            // An unregistered resource may arrive on the next frame.
            *plan = {};
            buildAuthoredSceneDraws(frame, desc, stats);
            return;
        }
        plan->meshes = std::move(initial.worldMeshes);
#if defined(NOVACORE_RENDER_HAS_TERRAIN_LAYERS)
        plan->terrain = initial.terrain;
#endif
    }
#if defined(NOVACORE_RENDER_HAS_TERRAIN_LAYERS)
    frame.terrain = plan->terrain;
#endif
    auto& draws = frame.worldMeshes;
    draws.swap(*desc.authoredDrawScratch);
    draws.reserve(instances.size() + 13U);
    const ErbaDrawDistance distance{worldData.id, frame.camera3D};
    std::size_t count = 0;
    for (std::size_t i = 0; i < instances.size(); ++i) {
        const auto flags = plan->flags[i];
        ErbaDrawDetail detail{};
        if (flags & PreparedWorldDraws::distanceScaled) {
            const auto& object = instances[i];
            detail = distance(object, std::get<novacore::world::WorldMeshInstance>(object.data));
            if (!detail.visible()) continue;
        }
        if (count == draws.size()) draws.emplace_back();
        auto& draw = draws[count++];
        draw = plan->meshes[i];
        draw.scale.y *= detail.heightScale;
        draw.castsShadow &= detail.castsShadow;
#if defined(NOVACORE_RENDER_HAS_SURFACE_WEATHER)
        if (flags & PreparedWorldDraws::outdoor) {
            draw.surfaceWetness = desc.rainFilm;
            draw.surfaceSnow = desc.snowCover;
        }
#endif
    }
    draws.resize(count);
    stats.meshInstanceCount += count;
}

} // namespace nemisis::dev
