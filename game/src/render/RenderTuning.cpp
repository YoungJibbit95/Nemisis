#include "nemisis/render/RenderTuning.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace nemisis::render {

namespace {

float numberOr(const novacore::core::ConfigDocument& document, const char* key, float fallback) {
    return static_cast<float>(document.numberOr(key, fallback));
}

bool boolOr(const novacore::core::ConfigDocument& document, const char* key, bool fallback) {
    return document.boolOr(key, fallback);
}

[[nodiscard]] novacore::math::Vec3 vectorOr(
    const novacore::core::ConfigDocument& document,
    const char* prefix,
    novacore::math::Vec3 fallback) {
    const std::string base(prefix);
    fallback.x = numberOr(document, (base + ".x").c_str(), fallback.x);
    fallback.y = numberOr(document, (base + ".y").c_str(), fallback.y);
    fallback.z = numberOr(document, (base + ".z").c_str(), fallback.z);
    return fallback;
}

[[nodiscard]] novacore::math::Vec3 normalizedOr(
    novacore::math::Vec3 value,
    novacore::math::Vec3 fallback) {
    const float lengthSquared = value.lengthSquared();
    if (lengthSquared <= 0.000001F) {
        return fallback;
    }

    const float invLength = 1.0F / std::sqrt(lengthSquared);
    return {value.x * invLength, value.y * invLength, value.z * invLength};
}

[[nodiscard]] std::array<float, 4> colorOr(
    const novacore::core::ConfigDocument& document,
    const char* prefix,
    std::array<float, 4> fallback) {
    const auto value = vectorOr(
        document,
        prefix,
        {fallback[0], fallback[1], fallback[2]});
    fallback[0] = std::clamp(value.x, 0.0F, 1.0F);
    fallback[1] = std::clamp(value.y, 0.0F, 1.0F);
    fallback[2] = std::clamp(value.z, 0.0F, 1.0F);
    return fallback;
}

#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
[[nodiscard]] novacore::render::RenderHeightFog heightFogOr(
    const novacore::core::ConfigDocument& document,
    std::string_view prefix,
    novacore::render::RenderHeightFog fog) {
    const std::string base(prefix);
    fog.radiance = vectorOr(document, (base + ".radiance").c_str(), fog.radiance);
    fog.radiance.x = std::clamp(fog.radiance.x, 0.0F, 4.0F);
    fog.radiance.y = std::clamp(fog.radiance.y, 0.0F, 4.0F);
    fog.radiance.z = std::clamp(fog.radiance.z, 0.0F, 4.0F);
    fog.density = std::clamp(numberOr(document, (base + ".density_per_m").c_str(), fog.density), 0.0F, 0.25F);
    fog.referenceHeight = std::clamp(numberOr(document, (base + ".reference_height_m").c_str(), fog.referenceHeight), -1024.0F, 1024.0F);
    fog.heightFalloff = std::clamp(numberOr(document, (base + ".height_falloff_per_m").c_str(), fog.heightFalloff), 0.0F, 1.0F);
    fog.startDistance = std::clamp(numberOr(document, (base + ".start_distance_m").c_str(), fog.startDistance), 0.0F, 240.0F);
    fog.anisotropy = std::clamp(numberOr(document, (base + ".anisotropy").c_str(), fog.anisotropy), -0.8F, 0.8F);
    return fog;
}
#endif

} // namespace

DevRenderTuning devRenderTuningFromConfig(
    const novacore::core::ConfigDocument& document,
    DevRenderTuning fallback) {
    // Reloading a configuration after removing a weather key clears that
    // layer. Never inherit accumulation from the previously loaded file.
    const auto load = [&](const char* key) {
        const float amount = numberOr(document, key, 0.F);
        return std::isfinite(amount) ? std::clamp(amount, 0.F, 1.F) : 0.F;
    };
    fallback.rainFilm = load("weather.rain_film");
    fallback.snowCover = load("weather.snow_cover");
    fallback.sky.enabled = boolOr(document, "sky.enabled", fallback.sky.enabled);
    fallback.sky.zenithColor = colorOr(document, "sky.zenith_color", fallback.sky.zenithColor);
    fallback.sky.horizonColor = colorOr(document, "sky.horizon_color", fallback.sky.horizonColor);
    fallback.sky.groundColor = colorOr(document, "sky.ground_color", fallback.sky.groundColor);
    fallback.sky.horizonHeight = std::clamp(
        numberOr(document, "sky.horizon_height", fallback.sky.horizonHeight),
        0.05F,
        0.95F);
    fallback.sky.gradientPower = std::clamp(
        numberOr(document, "sky.gradient_power", fallback.sky.gradientPower),
        0.20F,
        5.0F);
    fallback.sky.exposure = std::clamp(
        numberOr(document, "sky.exposure", fallback.sky.exposure),
        0.0F,
        4.0F);
    fallback.sky.sunAngularRadiusDegrees = std::clamp(
        numberOr(document, "sky.sun_angular_radius_degrees", fallback.sky.sunAngularRadiusDegrees),
        0.05F,
        12.0F);
    fallback.sky.sunIntensity = std::clamp(
        numberOr(document, "sky.sun_intensity", fallback.sky.sunIntensity),
        0.0F,
        8.0F);
    fallback.sky.hazeStrength = std::clamp(
        numberOr(document, "sky.haze_strength", fallback.sky.hazeStrength),
        0.0F,
        1.0F);
    fallback.sky.cloudStrength = std::clamp(
        numberOr(document, "sky.cloud_strength", fallback.sky.cloudStrength),
        0.0F,
        1.0F);

    fallback.lighting.sunDirection = normalizedOr(
        vectorOr(document, "lighting.sun_direction", fallback.lighting.sunDirection),
        fallback.lighting.sunDirection);
    fallback.lighting.fillDirection = normalizedOr(
        vectorOr(document, "lighting.fill_direction", fallback.lighting.fillDirection),
        fallback.lighting.fillDirection);
    fallback.lighting.ambientIntensity = std::clamp(
        numberOr(document, "lighting.ambient_intensity", fallback.lighting.ambientIntensity),
        0.02F,
        0.95F);
    fallback.lighting.fillIntensity = std::clamp(
        numberOr(document, "lighting.fill_intensity", fallback.lighting.fillIntensity),
        0.0F,
        1.0F);
    fallback.lighting.rimIntensity = std::clamp(
        numberOr(document, "lighting.rim_intensity", fallback.lighting.rimIntensity),
        0.0F,
        1.0F);
    fallback.lighting.specularIntensity = std::clamp(
        numberOr(document, "lighting.specular_intensity", fallback.lighting.specularIntensity),
        0.0F,
        1.0F);
    fallback.lighting.contrast = std::clamp(
        numberOr(document, "lighting.contrast", fallback.lighting.contrast),
        0.5F,
        1.8F);
    fallback.lighting.saturation = std::clamp(
        numberOr(document, "lighting.saturation", fallback.lighting.saturation),
        0.0F,
        2.0F);
    fallback.lighting.contactShadowsEnabled = boolOr(
        document,
        "lighting.contact_shadows_enabled",
        fallback.lighting.contactShadowsEnabled);
    fallback.lighting.contactShadowOpacity = std::clamp(
        numberOr(document, "lighting.contact_shadow_opacity", fallback.lighting.contactShadowOpacity),
        0.0F,
        1.0F);
    fallback.lighting.contactShadowSoftness = std::clamp(
        numberOr(document, "lighting.contact_shadow_softness", fallback.lighting.contactShadowSoftness),
        0.05F,
        1.0F);

    auto& shadows = fallback.directionalShadows;
    shadows.enabled = boolOr(document, "directional_shadows.enabled", shadows.enabled);
    const double resolution = document.numberOr("directional_shadows.resolution", shadows.resolution);
    if (resolution == 256 || resolution == 512 || resolution == 1024 || resolution == 2048) {
        shadows.resolution = static_cast<std::uint32_t>(resolution);
    }
    const auto bounded = [&](const char* key, float value, float minimum, float maximum) {
        const float number = numberOr(document, key, value);
        return std::isfinite(number) ? std::clamp(number, minimum, maximum) : value;
    };
    shadows.distance = bounded("directional_shadows.distance_m", shadows.distance, 1, 150);
    shadows.depthBias = bounded("directional_shadows.depth_bias", shadows.depthBias, 0, .05F);
    shadows.normalBias = bounded("directional_shadows.normal_bias", shadows.normalBias, 0, .05F);

    fallback.verticalFovDegrees = std::clamp(
        numberOr(document, "camera.vertical_fov_degrees", fallback.verticalFovDegrees),
        55.0F,
        105.0F);
    fallback.nearPlane = std::clamp(
        numberOr(document, "camera.near_plane", fallback.nearPlane),
        0.01F,
        0.50F);
    fallback.farPlane = std::clamp(
        numberOr(document, "camera.far_plane", fallback.farPlane),
        fallback.nearPlane + 1.0F,
        1000.0F);
    fallback.showWorldDebugLines = boolOr(
        document,
        "debug.world_lines",
        fallback.showWorldDebugLines);
    fallback.materialTexturesEnabled = boolOr(document, "material_textures.enabled", fallback.materialTexturesEnabled);
    fallback.bloomStrength = std::clamp(numberOr(document, "post.bloom_strength", fallback.bloomStrength), 0.0F, 1.0F);
    fallback.bloomThreshold = std::clamp(numberOr(document, "post.bloom_threshold", fallback.bloomThreshold), 0.0F, 0.99F);
    fallback.facilitySkyReflections = boolOr(document, "facility.sky_reflections", fallback.facilitySkyReflections);
    fallback.facilityDirectionalShadows = boolOr(document, "facility.directional_shadows", fallback.facilityDirectionalShadows);
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    fallback.lighting.heightFog = heightFogOr(document, "lighting.height_fog", fallback.lighting.heightFog);
    fallback.facilityHeightFog = heightFogOr(document, "facility.height_fog", fallback.facilityHeightFog);
#endif
    return fallback;
}

void applyVideoStartupSettings(novacore::render::RendererCreateInfo& renderer, const settings::VideoSettings& video) {
    renderer.linearHdr = video.worldQuality != settings::WorldQuality::Standard;
    renderer.linearHdrScale = video.worldQuality == settings::WorldQuality::Balanced ? 0.80F : 1.0F;
    if (renderer.linearHdr && video.hdrScalePercent)
        renderer.linearHdrScale = static_cast<float>(video.hdrScalePercent) / 100.F;
    renderer.materialBlockCompression = renderer.linearHdr;
    renderer.materialStreamImagesPerFrame = renderer.linearHdr ? 12U : 0U;
#if defined(NOVACORE_RENDER_HAS_MATERIAL_IMAGE_BUDGET)
    renderer.materialImageBudgetBytes = std::uint64_t{video.materialImageBudgetMiB} * 1024 * 1024;
#endif
#if defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
    renderer.materialAnisotropy = video.materialAnisotropy;
#endif
#if !defined(NOVACORE_RENDER_HAS_MATERIAL_IMAGE_BUDGET) && !defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
    (void)renderer;
    (void)video;
#endif
}

void applyVideoSettings(novacore::render::RenderFrameInfo& frame, const settings::VideoSettings& video,
    bool showWorld, bool localSession, bool activeHdr) {
    if (!video.bloomEnabled) frame.bloomStrength = 0.0F;
    if (!showWorld) return;

    using settings::ShadowMethod;
    if (video.shadowMethod != ShadowMethod::SceneDefault) {
        frame.directionalShadows.enabled = video.shadowMethod == ShadowMethod::Sun ||
            video.shadowMethod == ShadowMethod::SunAndContact;
        frame.lighting.contactShadowsEnabled = video.shadowMethod == ShadowMethod::Contact ||
            video.shadowMethod == ShadowMethod::SunAndContact;
    }
#if defined(NOVACORE_RENDER_HAS_GTAO)
    if (!frame.lighting.contactShadowsEnabled || !video.gtaoEnabled) frame.gtaoStrength = 0.0F;
#endif
    if (video.shadowDistanceMeters) frame.directionalShadows.distance = static_cast<float>(video.shadowDistanceMeters);
    if (video.shadowResolution) frame.directionalShadows.resolution = video.shadowResolution;
    frame.worldMeshFrustumCulling &= video.frustumCullingEnabled;
    frame.worldBoxFrustumCulling &= video.frustumCullingEnabled;
    frame.worldMeshRangeCulling &= video.meshRangeCullingEnabled;
    frame.skyEnvironmentReflectionsEnabled &= video.skyReflectionsEnabled;
    // The target belongs to the running renderer. A pending menu change
    // takes effect together with scale and compression on the next launch.
    frame.gpuDrivenWorldBoxes = activeHdr;
    frame.gpuDrivenMeshes = activeHdr;
    frame.gpuMeshMultiDraw = activeHdr;
    frame.gpuMeshCompaction = activeHdr;
    frame.gpuMeshHiZ = activeHdr && frame.worldMeshFrustumCulling;
    frame.temporalResolve = activeHdr && video.temporalEnabled;
    frame.screenReflectionStrength = activeHdr && video.skyReflectionsEnabled && video.ssrEnabled ? 0.85F : 0.0F;
    frame.indirectLightingStrength = activeHdr && video.indirectLightEnabled ? 0.7F : 0.0F;

#if defined(NOVACORE_RENDER_HAS_FXAA)
    frame.antiAliasing = video.fxaaEnabled ? novacore::render::RenderAntiAliasing::Fxaa
                                          : novacore::render::RenderAntiAliasing::Off;
#endif
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    if (localSession && !video.trainingFogEnabled) frame.lighting.heightFog.density = 0.0F;
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
    if (localSession && !video.atmosphericEffectsEnabled) frame.sky.cloudSeconds = 0.0F;
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    if (localSession && !video.atmosphericEffectsEnabled) frame.atmosphericEffects.clear();
#endif
}

} // namespace nemisis::render
