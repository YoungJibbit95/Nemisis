#include "nemisis/settings/GameSettings.hpp"

#include <algorithm>

namespace nemisis::settings {

namespace {

[[nodiscard]] float numberOr(const novacore::core::ConfigDocument& document, const char* key, float fallback) {
    return static_cast<float>(document.numberOr(key, fallback));
}

[[nodiscard]] bool boolOr(const novacore::core::ConfigDocument& document, const char* key, bool fallback) {
    return document.boolOr(key, fallback);
}

[[nodiscard]] float clamped(float value, float minValue, float maxValue) {
    return std::clamp(value, minValue, maxValue);
}

template <std::size_t Size>
[[nodiscard]] std::uint32_t videoNumberOr(const novacore::core::ConfigDocument& document,
    std::string_view key, std::uint32_t fallback, const std::array<std::uint32_t, Size>& choices) {
    // Keep the full unsigned range, including the Maximum sentinel. A float
    // would round UINT32_MAX to 2^32 before checking the allowed choices.
    const double value = document.numberOr(key, fallback);
    const auto choice = std::ranges::find(choices, value);
    return choice != choices.end() ? *choice : fallback;
}

} // namespace

std::string_view shadowMethodId(ShadowMethod method) {
    switch (method) {
    case ShadowMethod::SceneDefault: return "scene_default";
    case ShadowMethod::Off: return "off";
    case ShadowMethod::Contact: return "contact";
    case ShadowMethod::Sun: return "sun";
    case ShadowMethod::SunAndContact: return "sun_and_contact";
    }
    return "scene_default";
}

std::string_view worldQualityId(WorldQuality quality) {
    switch (quality) {
    case WorldQuality::Standard: return "standard";
    case WorldQuality::Balanced: return "balanced";
    case WorldQuality::Quality: return "quality";
    }
    return "standard";
}

void applyGraphicsPreset(VideoSettings& video, GraphicsPreset preset) {
    if (preset == GraphicsPreset::Custom) return;
    // Leave accessibility, memory limits, streaming and local weather under user control.
    const VideoSettings defaults{};
    const bool economy = preset == GraphicsPreset::Economy;
    const bool cinematic = preset == GraphicsPreset::Cinematic;
    const bool low = economy || preset == GraphicsPreset::Performance;
    const bool ultra = cinematic || preset == GraphicsPreset::Ultra;
    const bool standard = preset == GraphicsPreset::Default;
    video.worldQuality = standard ? defaults.worldQuality : ultra ? WorldQuality::Quality : WorldQuality::Balanced;
    video.hdrScalePercent = economy ? 50U : low ? 60U : cinematic ? 100U : 0U;
    video.shadowMethod = standard ? defaults.shadowMethod : low ? ShadowMethod::Off : ShadowMethod::SunAndContact;
    video.shadowResolution = ultra ? 2048U : preset == GraphicsPreset::High ? 1024U : 0U;
    video.shadowDistanceMeters = cinematic ? 60U : 0U;
    video.materialAnisotropy = standard ? defaults.materialAnisotropy : low ? 1U : ultra ? 16U : 8U;
    video.frustumCullingEnabled = video.meshRangeCullingEnabled = true;
    video.localIrradianceEnabled = ultra;
    video.shadowCascades = ultra ? 2U : 1U;
    video.sunContactQuality = cinematic ? 2U : ultra ? 1U : 0U;
    video.detailPercent = economy ? 0U : cinematic ? 60U : defaults.detailPercent;
    video.temporalEnabled = !economy;
    video.fxaaEnabled = cinematic;
    video.bloomEnabled = video.skyReflectionsEnabled = video.gtaoEnabled = !low;
    video.ssrEnabled = video.indirectLightEnabled = !low;
}

GraphicsPreset graphicsPreset(const VideoSettings& video) {
    for (const auto preset : kGraphicsPresets) {
        auto candidate = video;
        applyGraphicsPreset(candidate, preset);
        if (candidate == video) return preset;
    }
    return GraphicsPreset::Custom;
}

GameSettings gameSettingsFromConfig(
    const novacore::core::ConfigDocument& document,
    GameSettings fallback) {
    fallback.mouse.sensitivityX = numberOr(document, "mouse.sensitivity_x", fallback.mouse.sensitivityX);
    fallback.mouse.sensitivityY = numberOr(document, "mouse.sensitivity_y", fallback.mouse.sensitivityY);
    fallback.mouse.adsMultiplier = numberOr(document, "mouse.ads_multiplier", fallback.mouse.adsMultiplier);
    fallback.mouse.invertY = boolOr(document, "mouse.invert_y", fallback.mouse.invertY);

    fallback.controller.lookSensitivityX = numberOr(document, "controller.look_sensitivity_x", fallback.controller.lookSensitivityX);
    fallback.controller.lookSensitivityY = numberOr(document, "controller.look_sensitivity_y", fallback.controller.lookSensitivityY);
    fallback.controller.leftStickDeadzone = numberOr(document, "controller.left_stick_deadzone", fallback.controller.leftStickDeadzone);
    fallback.controller.rightStickDeadzone = numberOr(document, "controller.right_stick_deadzone", fallback.controller.rightStickDeadzone);
    fallback.controller.responseCurve = document.stringOr("controller.response_curve", fallback.controller.responseCurve);
    fallback.controller.aimAssistEnabled = boolOr(document, "controller.aim_assist.enabled", fallback.controller.aimAssistEnabled);
    fallback.controller.aimAssistSlowdown = numberOr(document, "controller.aim_assist.slowdown_strength", fallback.controller.aimAssistSlowdown);
    fallback.controller.aimAssistRotation = numberOr(document, "controller.aim_assist.rotation_strength", fallback.controller.aimAssistRotation);

    fallback.gameplay.holdToSprint = boolOr(document, "gameplay.hold_to_sprint", fallback.gameplay.holdToSprint);
    fallback.gameplay.toggleAds = boolOr(document, "gameplay.toggle_ads", fallback.gameplay.toggleAds);
    fallback.gameplay.showHitMarkers = boolOr(document, "gameplay.show_hit_markers", fallback.gameplay.showHitMarkers);
    fallback.gameplay.showDamageNumbers = boolOr(document, "gameplay.show_damage_numbers", fallback.gameplay.showDamageNumbers);
    fallback.gameplay.screenShakeScale = numberOr(document, "gameplay.screen_shake_scale", fallback.gameplay.screenShakeScale);

    fallback.video.hudScale = numberOr(document, "video.hud_scale", fallback.video.hudScale);
    fallback.video.menuSafeArea = numberOr(document, "video.menu_safe_area", fallback.video.menuSafeArea);
    fallback.video.showDebugWorldLines = boolOr(document, "video.show_debug_world_lines", fallback.video.showDebugWorldLines);
    fallback.video.bloomEnabled = boolOr(document, "video.bloom_enabled", fallback.video.bloomEnabled);
    auto& video = fallback.video;
    if (const auto id = document.stringValue("video.world_quality")) {
        const auto level = std::ranges::find(kWorldQualityLevels, *id, worldQualityId);
        if (level != kWorldQualityLevels.end()) video.worldQuality = *level;
    }
    if (const auto id = document.stringValue("video.shadow_method")) {
        const auto method = std::ranges::find(kShadowMethods, *id, shadowMethodId);
        if (method != kShadowMethods.end()) video.shadowMethod = *method;
    }
    video.hdrScalePercent = videoNumberOr(document, "video.hdr_scale_percent", video.hdrScalePercent, kHdrScalePercents);
    video.shadowDistanceMeters = videoNumberOr(document, "video.shadow_distance_m", video.shadowDistanceMeters, kShadowDistances);
    video.shadowResolution = videoNumberOr(document, "video.shadow_resolution", video.shadowResolution, kShadowResolutions);
    video.fxaaEnabled = boolOr(document, "video.fxaa_enabled", video.fxaaEnabled);
    video.gtaoEnabled = boolOr(document, "video.gtao_enabled", video.gtaoEnabled);
    video.shadowCascades = videoNumberOr(document, "video.shadow_cascades", video.shadowCascades, kShadowCascades);
    video.sunContactQuality = videoNumberOr(document, "video.sun_contact_quality", video.sunContactQuality, kSunContactLevels);
    video.rayContactMode = videoNumberOr(document, "video.ray_contact_mode", video.rayContactMode, kRayContactModes);
    video.detailPercent = videoNumberOr(document, "video.detail_percent", video.detailPercent, kDetailLevels);
    video.temporalEnabled = boolOr(document, "video.temporal_enabled", video.temporalEnabled);
    video.ssrEnabled = boolOr(document, "video.ssr_enabled", video.ssrEnabled);
    video.indirectLightEnabled = boolOr(document, "video.indirect_light_enabled", video.indirectLightEnabled);
    video.reducedMotion = boolOr(document, "video.reduced_motion", video.reducedMotion);
    video.materialImageBudgetMiB = videoNumberOr(document, "video.material_image_budget_mib",
        video.materialImageBudgetMiB, kMaterialImageBudgetsMiB);
    video.pipelinedMaterialUploads = boolOr(document, "video.pipelined_material_uploads", video.pipelinedMaterialUploads);
    video.materialAnisotropy = videoNumberOr(document, "video.material_anisotropy",
        video.materialAnisotropy, kMaterialAnisotropyLevels);
    video.frustumCullingEnabled = boolOr(document, "video.frustum_culling_enabled", video.frustumCullingEnabled);
    video.meshRangeCullingEnabled = boolOr(document, "video.mesh_range_culling_enabled", video.meshRangeCullingEnabled);
    video.skyReflectionsEnabled = boolOr(document, "video.sky_reflections_enabled", video.skyReflectionsEnabled);
    video.trainingFogEnabled = boolOr(document, "video.training_fog_enabled", video.trainingFogEnabled);
    video.localIrradianceEnabled = boolOr(document, "video.local_irradiance", video.localIrradianceEnabled);
    video.localMistEnabled = boolOr(document, "video.local_mist_enabled", video.localMistEnabled);
    video.atmosphericEffectsEnabled = boolOr(document, "video.atmospheric_effects_enabled", video.atmosphericEffectsEnabled);

    fallback.mouse.sensitivityX = clamped(fallback.mouse.sensitivityX, 0.05F, 8.0F);
    fallback.mouse.sensitivityY = clamped(fallback.mouse.sensitivityY, 0.05F, 8.0F);
    fallback.mouse.adsMultiplier = clamped(fallback.mouse.adsMultiplier, 0.10F, 2.0F);
    fallback.controller.lookSensitivityX = clamped(fallback.controller.lookSensitivityX, 0.05F, 8.0F);
    fallback.controller.lookSensitivityY = clamped(fallback.controller.lookSensitivityY, 0.05F, 8.0F);
    fallback.controller.leftStickDeadzone = clamped(fallback.controller.leftStickDeadzone, 0.0F, 0.5F);
    fallback.controller.rightStickDeadzone = clamped(fallback.controller.rightStickDeadzone, 0.0F, 0.5F);
    fallback.controller.aimAssistSlowdown = clamped(fallback.controller.aimAssistSlowdown, 0.0F, 1.0F);
    fallback.controller.aimAssistRotation = clamped(fallback.controller.aimAssistRotation, 0.0F, 1.0F);
    fallback.gameplay.screenShakeScale = clamped(fallback.gameplay.screenShakeScale, 0.0F, 2.0F);
    fallback.video.hudScale = clamped(fallback.video.hudScale, 0.75F, 1.35F);
    fallback.video.menuSafeArea = clamped(fallback.video.menuSafeArea, 0.80F, 1.0F);
    return fallback;
}

void adjustMouseSensitivity(GameSettings& settings, float delta) {
    settings.mouse.sensitivityX = clamped(settings.mouse.sensitivityX + delta, 0.05F, 8.0F);
    settings.mouse.sensitivityY = clamped(settings.mouse.sensitivityY + delta, 0.05F, 8.0F);
}

void adjustControllerSensitivity(GameSettings& settings, float delta) {
    settings.controller.lookSensitivityX = clamped(settings.controller.lookSensitivityX + delta, 0.05F, 8.0F);
    settings.controller.lookSensitivityY = clamped(settings.controller.lookSensitivityY + delta, 0.05F, 8.0F);
}

void adjustHudScale(GameSettings& settings, float delta) {
    settings.video.hudScale = clamped(settings.video.hudScale + delta, 0.75F, 1.35F);
}

void toggleAimAssist(GameSettings& settings) {
    settings.controller.aimAssistEnabled = !settings.controller.aimAssistEnabled;
}

void toggleDamageNumbers(GameSettings& settings) {
    settings.gameplay.showDamageNumbers = !settings.gameplay.showDamageNumbers;
}

float effectiveLookScaleX(const GameSettings& settings, bool controller, bool adsHeld) {
    const float base = controller ? settings.controller.lookSensitivityX : settings.mouse.sensitivityX;
    return base * (adsHeld ? settings.mouse.adsMultiplier : 1.0F);
}

float effectiveLookScaleY(const GameSettings& settings, bool controller, bool adsHeld) {
    const float base = controller ? settings.controller.lookSensitivityY : settings.mouse.sensitivityY;
    const float invert = settings.mouse.invertY ? -1.0F : 1.0F;
    return base * invert * (adsHeld ? settings.mouse.adsMultiplier : 1.0F);
}

} // namespace nemisis::settings
