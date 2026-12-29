#include "nemisis/render/ShowcaseAtmosphere.hpp"

#include "novacore/render/Renderer.hpp"
#include "novacore/world/WorldDocument.hpp"
#include "AureliaTwilight.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace nemisis::render {
namespace {
using novacore::math::Vec3;
using novacore::render::RenderFrameInfo;

void sunset(RenderFrameInfo& frame, float seconds) {
    auto& sky = frame.sky;
    sky.enabled = true;
    sky.zenithColor = {0.037F, 0.13F, 0.30F, 1};
    sky.horizonColor = {0.98F, 0.53F, 0.26F, 1};
    sky.groundColor = {0.12F, 0.077F, 0.04F, 1};
    sky.gradientPower = 0.62F;
    sky.horizonHeight = 0.485F;
    sky.hazeStrength = 0.26F;
    sky.cloudStrength = 0.78F;
    sky.exposure = 1.16F;
    sky.sunAngularRadiusDegrees = 0.72F;
    sky.sunIntensity = 4.8F;
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
    sky.solarAtmosphere = true;
    sky.cloudSeconds = seconds;
#else
    (void)seconds;
#endif
    // Keep baked sky inputs stable. The same key lights the scene and
    // projects its shadows. The secondary bounce faces the cabin entrance.
    auto& light = frame.lighting;
    light.sunDirection = {0.55F, 0.32F, 1.0F};
    light.ambientIntensity = 0.39F;
    light.fillDirection = {-0.42F, 0.45F, -0.75F};
    light.fillIntensity = 0.30F;
    light.contrast = 1.07F;
    light.saturation = 1.03F;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    light.keyRadiance = {2.20F, 1.26F, 0.65F};
    light.fillRadiance = {0.91F, 0.92F, 1.03F};
    light.ambientRadiance = {0.71F, 0.84F, 1.06F};
    light.heightFog = {{0.68F, 0.46F, 0.31F}, 0.023F, 1.0F, 0.32F, 3.8F, 0.44F};
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_FOG)
    light.heightFog.solarScattering = true;
#endif
    frame.materialTexturesEnabled = true;
    frame.skyEnvironmentReflectionsEnabled = true;
    frame.directionalShadows.enabled = true;
    frame.directionalShadows.distance = 27.0F;
    frame.directionalShadows.resolution = 2048;
    frame.bloomStrength = 0.23F;
    frame.bloomThreshold = 0.72F;
}

#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
void addLight(RenderFrameInfo& frame, Vec3 origin, float radius, Vec3 color, float intensity) {
    auto& light = frame.lighting;
    if (light.pointLightCount < light.pointLights.size()) {
        light.pointLights[light.pointLightCount++] = {origin, radius, color, intensity};
    }
}
#endif
// The same low key lights the stone, the shadow map and the visible sky.
// Keep the gradient stable while the clouds move so the reflection source
// remains reusable along the entire walkthrough.
void aureliaAfternoon(RenderFrameInfo& frame, std::span<const novacore::world::WorldObject> objects,
                      float seconds, bool effects) {
    auto& sky = frame.sky;
    sky.enabled = true;
    sky.zenithColor = {0.016F, 0.16F, 0.51F, 1};
    sky.horizonColor = {0.66F, 0.60F, 0.49F, 1};
    sky.groundColor = {0.13F, 0.085F, 0.055F, 1};
    sky.gradientPower = 0.31F;
    sky.horizonHeight = 0.46F;
    sky.hazeStrength = 0.09F;
    sky.cloudStrength = 0.40F;
    sky.exposure = 1.10F;
    sky.sunAngularRadiusDegrees = 0.52F;
    sky.sunIntensity = 4.5F;
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
    sky.solarAtmosphere = true;
    sky.cloudSeconds = effects ? seconds : 0.0F;
#endif
    auto& light = frame.lighting;
    light.sunDirection = {-0.87F, 0.54F, -0.46F};
    light.fillDirection = {0.44F, 0.57F, 0.75F};
    light.ambientIntensity = 0.26F;
    light.fillIntensity = 0.23F;
    light.contrast = 1.06F;
    light.saturation = 1.06F;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    light.keyRadiance = {7.90F, 6.23F, 4.52F};
    light.fillRadiance = {0.83F, 1.03F, 1.22F};
    light.ambientRadiance = {0.88F, 0.96F, 1.12F};
    light.heightFog = {{0.49F, 0.52F, 0.57F}, 0.00115F, 1.2F, 0.11F, 18.0F, 0.14F};
#if defined(NOVACORE_RENDER_HAS_SOLAR_FOG)
    light.heightFog.solarScattering = true;
#endif
#endif
    frame.materialTexturesEnabled = true;
    frame.skyEnvironmentReflectionsEnabled = true;
    frame.directionalShadows.enabled = true;
    frame.directionalShadows.distance = 35.0F;
    frame.directionalShadows.resolution = 2048;
    // At 35 m the orthographic depth range is 140 m. With receiver-plane
    // correction a face-on contact needs less than a centimetre of bias.
    frame.directionalShadows.depthBias = 0.00006F;
    frame.directionalShadows.normalBias = 0.00022F;
    frame.bloomStrength = 0.13F;
    frame.bloomThreshold = 0.81F;
#if defined(NOVACORE_RENDER_HAS_GTAO)
    frame.gtaoStrength = 0.95F;
#endif
    if (!effects) return;

    // Both anchors are editable textured objects. Their IDs survive the
    // conversion into render instances, including after a Studio move.
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS) || defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    for (const auto& object : objects) {
        if (object.id == "obj-0848") { // Rubble at the exposed corner house.
            const auto base = object.position + Vec3{0, 0.06F, 0};
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
            const float pulse = 1.0F + 0.08F * std::sin(seconds * 12.3F) + 0.06F * std::sin(seconds * 19.7F);
            addLight(frame, base + Vec3{0, 0.5F, 0}, 4.3F, {1, 0.29F, 0.045F}, 5.2F * pulse);
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
            frame.atmosphericEffects.push_back({.kind = novacore::render::RenderAtmosphericEffectKind::Fire,
                .position = base, .scale = 1.23F, .seconds = seconds, .seed = 59});
        } else if (object.id == "obj-0416") { // Dust above the broken paving.
            frame.atmosphericEffects.push_back({.kind = novacore::render::RenderAtmosphericEffectKind::Dust,
                .position = object.position + Vec3{0, 1.34F, 0},
                .halfExtents = {4.3F, 1.27F, 3.8F}, .tint = {1, 0.78F, 0.55F},
                .scale = 0.80F, .intensity = 0.60F, .seconds = seconds, .seed = 107});
#endif
        }
    }
#else
    (void)objects;
    (void)seconds;
#endif
}
} // namespace

void applyAureliaTwilight(RenderFrameInfo& frame, std::string_view worldId,
    std::span<const novacore::world::WorldObject> objects, const novacore::render::DaylightSample* sample) {
#if defined(NOVACORE_RENDER_HAS_DOWNLIGHTS)
    if (worldId == "aurelia-study" && sample && frame.camera3D.enabled)
        twilight::illuminate(frame, objects, *sample);
#else
    (void)frame; (void)worldId; (void)objects; (void)sample;
#endif
}

void applyNysaWalkthrough(RenderFrameInfo& frame, std::span<const novacore::world::WorldObject> objects,
    float seconds, bool night, bool effects) {
    // The projected panorama and local lights come from the playable map.
    // Keep the reflection source fixed while its visible atmosphere moves.
    frame.materialTexturesEnabled = true;
    frame.skyEnvironmentReflectionsEnabled = true;
    frame.directionalShadows.enabled = true;
    frame.directionalShadows.distance = 34.0F;
    frame.directionalShadows.resolution = 2048;
    const float clock = effects && std::isfinite(seconds) && seconds > 0 ? seconds : 0.0F;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    frame.sky.panoramaSeconds = clock;
    // A second placed copy intersects the camera-centred sphere and leaves
    // a seam that moves with the viewer. Keep the editable placement intact.
    if (std::ranges::any_of(frame.worldMeshes, [](const auto& draw) {
            return draw.skyPanorama && isNysaPanorama(draw.assetId);
        })) {
        std::erase_if(frame.worldMeshes, [](const auto& draw) {
            return !draw.skyPanorama && isNysaPanorama(draw.assetId);
        });
    }
    if (!night) {
        frame.lighting.keyRadiance = {2.16F, 1.87F, 1.42F};
        frame.lighting.fillRadiance = {0.76F, 0.94F, 1.08F};
        frame.lighting.ambientIntensity = 0.37F;
        frame.lighting.contrast = 1.06F;
        frame.lighting.saturation = 1.04F;
    }
#else
    (void)clock;
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
    frame.sky.solarAtmosphere = !night;
    frame.sky.cloudSeconds = clock;
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_FOG)
    frame.lighting.heightFog.solarScattering = !night;
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    if (!effects || night) return;
    for (const auto& object : objects) {
        const bool arrival = object.id == "tradepost-arrival-tree";
        if (!arrival && object.id != "tradepost-levee-tree") continue;
        frame.atmosphericEffects.push_back({
            .kind = novacore::render::RenderAtmosphericEffectKind::Dust,
            .position = object.position + Vec3{0, 1.55F, 0},
            .halfExtents = {3.8F, 1.42F, 3.2F}, .tint = {1, 0.87F, 0.57F},
            .scale = 0.65F, .intensity = 0.56F, .seconds = clock, .seed = arrival ? 23U : 67U});
    }
#else
    (void)objects;
    (void)night;
#endif
}

void applyShowcaseAtmosphere(RenderFrameInfo& frame, std::string_view worldId,
    std::span<const novacore::world::WorldObject> objects, float seconds, bool effects) {
    if (worldId == "aurelia-study") {
        const float clock = std::isfinite(seconds) && seconds > 0 ? seconds : 0.0F;
        aureliaAfternoon(frame, objects, clock, effects);
#if defined(NOVACORE_RENDER_HAS_PLANAR_WATER)
        // Also allow rain pools on the park paving when the lake is off screen.
        frame.planarReflectionsEnabled = true;
#endif
#if defined(NOVACORE_RENDER_HAS_SURFACE_RIPPLES)
        for (auto& draw : frame.worldMeshes) {
            if (draw.assetId == "env_aur_lago_acqua") {
                draw.surfaceRippleSeconds = effects ? clock : 0.0F;
#if defined(NOVACORE_RENDER_HAS_PLANAR_WATER)
                draw.waterDepthMeters = 0.85F;
#if defined(NOVACORE_RENDER_HAS_MESH_WATER_DEPTH)
                // Compare both paths in the same shipping pipeline and map.
                static const bool useDepth = [] {
#if defined(_MSC_VER)
                    char path[4]{};
                    std::size_t length{};
                    return getenv_s(&length, path, sizeof(path), "NEMISIS_WATER_PATH") != 0 ||
                           std::string_view(path) != "r55";
#else
                    const auto* path = std::getenv("NEMISIS_WATER_PATH");
                    return !path || std::string_view(path) != "r55";
#endif
                }();
                frame.meshWaterDepthEnabled = useDepth;
#endif
#endif
            }
        }
#endif
        return;
    }
    const bool forest = worldId == sundownWorld;
    if (!isLandscapeStudy(worldId) && worldId != "nysa-signal-lab") return;
    if (!std::isfinite(seconds) || seconds < 0) seconds = 0;
    if (isLandscapeStudy(worldId)) sunset(frame, effects ? seconds : 0.0F);
    if (isStreetStudy(worldId)) {
        frame.lighting.sunDirection = {-0.62F, 0.81F, -0.63F};
        frame.sky.zenithColor = {0.037F, 0.21F, 0.49F, 1};
        frame.sky.horizonColor = {0.59F, 0.70F, 0.80F, 1};
        frame.sky.cloudStrength = 0.56F;
        frame.lighting.ambientIntensity = 0.32F;
        frame.directionalShadows.distance = 34.0F;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
        frame.lighting.heightFog.radiance = {0.51F, 0.66F, 0.88F};
        frame.lighting.heightFog.density = 0.006F;
        frame.lighting.keyRadiance = {2.32F, 2.12F, 1.84F};
#endif
        return;
    }
    if (worldId == pondWorld) {
        frame.sky.horizonColor = {0.76F, 0.64F, 0.53F, 1};
        frame.sky.groundColor = {0.034F, 0.08F, 0.07F, 1};
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
        frame.lighting.heightFog.radiance = {0.44F, 0.54F, 0.68F};
        frame.lighting.heightFog.density = 0.017F;
        frame.lighting.keyRadiance = {2.41F, 1.92F, 1.45F};
#endif
        frame.lighting.sunDirection = {0.19F, 0.29F, 1.0F};
#if defined(NOVACORE_RENDER_HAS_SURFACE_RIPPLES)
        for (auto& draw : frame.worldMeshes) {
            if (draw.assetId == "env_thd_pond_water") {
                draw.surfaceRippleSeconds = effects ? seconds : 0.0F;
#if defined(NOVACORE_RENDER_HAS_PLANAR_WATER)
                frame.planarReflectionsEnabled = true;
                draw.waterDepthMeters = 0.42F;
#endif
            }
        }
#endif
        return;
    }
    if (worldId == meadowWorld || worldId == terraceWorld) {
        frame.lighting.sunDirection = {0.68F, 0.63F, 0.73F};
        frame.directionalShadows.distance = 12.0F;
        frame.lighting.ambientIntensity = 0.32F;
        frame.sky.cloudStrength = 0.55F;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
        frame.lighting.heightFog.density = 0.008F;
        frame.lighting.keyRadiance = {2.1F, 1.9F, 1.6F};
#endif
        return;
    }
    if (!effects) return;

#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    using Kind = novacore::render::RenderAtmosphericEffectKind;
    if (forest) {
        frame.atmosphericEffects.push_back({.kind = Kind::Dust, .position = {0, 1.9F, -5.3F},
            .halfExtents = {5.9F, 1.7F, 3.9F}, .tint = {1, 0.87F, 0.58F},
            .scale = 0.88F, .intensity = 0.75F, .seconds = seconds, .seed = 21});
    }
#endif
    // Bind to the editable object's ID. Moving or removing it also moves or
    // removes the light and emitter. Never bake game semantics into the GLB.
    const std::string_view anchor = forest ? "hearth-log-cross" : "holo-projector";
    const auto found = std::ranges::find(objects, anchor, &novacore::world::WorldObject::id);
    if (found == objects.end()) return;
    if (forest) {
        const auto fire = found->position + Vec3{0, 0.095F, 0};
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
        const float pulse = 1.0F + 0.085F * std::sin(seconds * 12.3F) + 0.055F * std::sin(seconds * 19.7F);
        addLight(frame, fire + Vec3{0, 0.44F, 0}, 4.8F, {1, 0.31F, 0.065F}, 6.2F * pulse);
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
        frame.atmosphericEffects.push_back({.kind = Kind::Fire, .position = fire,
            .scale = 1.05F, .seconds = seconds, .seed = 77});
#endif
    } else {
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
        // The hologram loops only in the local exhibit. Match effects would
        // instead consume the age of an actual replicated presentation event.
        const float age = std::fmod(seconds, 6.0F);
        if (age >= 1.5F) return;
        const auto source = found->position + Vec3{0, 1.08F, 0};
        frame.atmosphericEffects.push_back({.kind = Kind::EnergyBurst, .position = source,
            .tint = {0.51F, 1.1F, 2.2F}, .scale = 0.66F, .intensity = 0.90F, .seconds = age, .seed = 39});
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
        addLight(frame, source, 3.8F, {0.18F, 0.63F, 1.0F}, 8.0F * std::exp(-4.2F * age));
#endif
#endif
    }
}
} // namespace nemisis::render
