#include "nemisis/settings/GameSettings.hpp"
#include "nemisis/settings/MatchVideo.hpp"

#include "novacore/core/ConfigDocument.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

void testSettingsParseAndClamp() {
    constexpr std::string_view json = R"json(
{
  "mouse": {
    "sensitivity_x": 12.0,
    "sensitivity_y": 0.01,
    "ads_multiplier": 0.5,
    "invert_y": true
  },
  "controller": {
    "look_sensitivity_x": 2.4,
    "look_sensitivity_y": 2.2,
    "left_stick_deadzone": 0.9,
    "right_stick_deadzone": 0.2,
    "response_curve": "linear",
    "aim_assist": {
      "enabled": false,
      "slowdown_strength": 0.35,
      "rotation_strength": 0.12
    }
  },
  "gameplay": {
    "show_damage_numbers": false,
    "screen_shake_scale": 2.5
  },
  "video": {
    "hud_scale": 1.8,
    "menu_safe_area": 0.7,
    "show_debug_world_lines": false
  }
}
)json";

    novacore::core::ConfigDocument document;
    const auto parseResult = novacore::core::parseJsonConfig(json, document);
    expect(parseResult.ok(), "game settings fixture parses");

    const auto settings = nemisis::settings::gameSettingsFromConfig(document);
    expect(settings.mouse.sensitivityX == 8.0F, "mouse sensitivity x clamps high");
    expect(settings.mouse.sensitivityY == 0.05F, "mouse sensitivity y clamps low");
    expect(settings.mouse.invertY, "mouse invert y parses");
    expect(settings.controller.leftStickDeadzone == 0.5F, "controller deadzone clamps high");
    expect(settings.controller.responseCurve == "linear", "controller response curve parses");
    expect(!settings.controller.aimAssistEnabled, "aim assist enabled parses");
    expect(!settings.gameplay.showDamageNumbers, "damage number toggle parses");
    expect(settings.gameplay.screenShakeScale == 2.0F, "screen shake clamps high");
    expect(settings.video.hudScale == 1.35F, "hud scale clamps high");
    expect(settings.video.menuSafeArea == 0.80F, "menu safe area clamps low");
    expect(!settings.video.showDebugWorldLines, "debug world line toggle parses");
    expect(settings.video.shadowMethod == nemisis::settings::ShadowMethod::SceneDefault &&
        settings.video.shadowResolution == 0 && !settings.video.fxaaEnabled && settings.video.materialImageBudgetMiB == 0 &&
        settings.video.materialAnisotropy == 4 && settings.video.worldQuality == nemisis::settings::WorldQuality::Standard &&
        !settings.video.localMistEnabled && settings.video.rayContactMode == 0,
        "legacy profiles keep the existing map and hardware rendering defaults");
    novacore::core::ConfigDocument ray;
    ray.set("video.ray_contact_mode", "2");
    expect(nemisis::settings::gameSettingsFromConfig(ray).video.rayContactMode == 2, "raw ray debug selection loads");
    ray.set("video.ray_contact_mode", "3");
    expect(nemisis::settings::gameSettingsFromConfig(ray).video.rayContactMode == 0, "invalid ray modes stay raster");
}

void testInvalidGraphicsChoicesPreserveFallback() {
    nemisis::settings::GameSettings fallback;
    fallback.video.shadowMethod = nemisis::settings::ShadowMethod::Contact;
    fallback.video.shadowResolution = 512;
    fallback.video.materialImageBudgetMiB = 1536;
    fallback.video.materialAnisotropy = 8;
    fallback.video.worldQuality = nemisis::settings::WorldQuality::Quality;
    novacore::core::ConfigDocument document;
    fallback.video.hdrScalePercent = 80;
    fallback.video.shadowDistanceMeters = 60;
    fallback.video.localMistEnabled = true;
    document.set("video.local_mist_enabled", "invalid");
    document.set("video.hdr_scale_percent", "120");
    document.set("video.shadow_distance_m", "15.5");
    document.set("video.shadow_method", "unknown");
    document.set("video.world_quality", "unknown");
    document.set("video.shadow_resolution", "1024.5");
    document.set("video.material_image_budget_mib", "-512");
    expect(nemisis::settings::gameSettingsFromConfig(document, fallback).video == fallback.video,
        "invalid fog, shadow and texture options leave the fallback intact");
    for (const auto preset : nemisis::settings::kGraphicsPresets) {
        nemisis::settings::VideoSettings video;
        nemisis::settings::applyGraphicsPreset(video, preset);
        expect(!video.localMistEnabled, "graphics presets never opt in to local mist");
    }
    expect(!nemisis::settings::gameSettingsFromConfig(document).video.pipelinedMaterialUploads,
        "asynchronous image staging needs explicit opt-in");
    document.set("video.pipelined_material_uploads", "true");
    expect(nemisis::settings::gameSettingsFromConfig(document).video.pipelinedMaterialUploads,
        "enable bounded image staging");
    document.set("video.pipelined_material_uploads", "false");
    expect(!nemisis::settings::gameSettingsFromConfig(document).video.pipelinedMaterialUploads,
        "disable bounded image staging");
    for (const auto* invalid : {"0", "-1", "2", "7.5", "32", "auto"}) {
        document.set("video.material_anisotropy", invalid);
        expect(nemisis::settings::gameSettingsFromConfig(document, fallback).video.materialAnisotropy == 8,
            "unsupported filtering tiers preserve the previous setting");
    }
    for (const auto tier : {1U, 4U, 8U, 16U}) {
        document.set("video.material_anisotropy", std::to_string(tier));
        expect(nemisis::settings::gameSettingsFromConfig(document).video.materialAnisotropy == tier,
            "all four anisotropy tiers load from the video configuration");
    }
    for (const auto level : nemisis::settings::kWorldQualityLevels) {
        document.set("video.world_quality", std::string(nemisis::settings::worldQualityId(level)));
        expect(nemisis::settings::gameSettingsFromConfig(document).video.worldQuality == level,
            "world quality names round-trip through the video profile");
    }
}

void testVideoProfilesAndBudgets() {
    using namespace nemisis::settings;
    constexpr std::array<std::uint32_t, 14> budgets{
        0, 256, 512, 768, 1024, 1536, 2048, 3072, 4096, 6144, 8192, 12288, 16384, UINT32_MAX};
    static_assert(kMaterialImageBudgetsMiB == budgets);
    static_assert(kGraphicsPresets.size() == 6);
    GameSettings fallback;
    fallback.video.materialImageBudgetMiB = 768;
    novacore::core::ConfigDocument document;
    for (auto budget : budgets) {
        document.set("video.material_image_budget_mib", std::to_string(budget));
        expect(gameSettingsFromConfig(document, fallback).video.materialImageBudgetMiB == budget,
               "every supported budget loads exactly");
    }
    for (const auto* invalid : {"-1", "257", "1024.5", "4294967294", "4294967296"}) {
        document.set("video.material_image_budget_mib", invalid);
        expect(gameSettingsFromConfig(document, fallback).video.materialImageBudgetMiB == 768,
               "invalid or overflowing budgets preserve the old choice");
    }
    VideoSettings video;
    video.materialImageBudgetMiB = UINT32_MAX;
    video.reducedMotion = video.localMistEnabled = video.pipelinedMaterialUploads = true;
    for (const auto source : kGraphicsPresets) {
        for (const auto target : kGraphicsPresets) {
            applyGraphicsPreset(video, source);
            applyGraphicsPreset(video, target);
            expect(graphicsPreset(video) == target, "preset identity survives every transition");
            expect(video.materialImageBudgetMiB == UINT32_MAX && video.reducedMotion &&
                   video.localMistEnabled && video.pipelinedMaterialUploads, "manual preferences stay independent");
        }
    }
    applyGraphicsPreset(video, GraphicsPreset::Economy);
    expect(video.worldQuality == WorldQuality::Balanced && video.hdrScalePercent == 50 &&
           video.shadowMethod == ShadowMethod::Off && !video.temporalEnabled && !video.fxaaEnabled &&
           !video.bloomEnabled && !video.gtaoEnabled && !video.ssrEnabled && !video.indirectLightEnabled,
           "economy uses the scalable HDR path with costly passes off");
    applyGraphicsPreset(video, GraphicsPreset::Cinematic);
    expect(video.worldQuality == WorldQuality::Quality && video.hdrScalePercent == 100 &&
           video.shadowMethod == ShadowMethod::SunAndContact && video.shadowResolution == 2048 &&
           video.shadowDistanceMeters == 60 && video.materialAnisotropy == 16 &&
           video.temporalEnabled && video.fxaaEnabled && video.gtaoEnabled && video.bloomEnabled &&
           video.skyReflectionsEnabled && video.ssrEnabled && video.indirectLightEnabled,
           "cinematic uses native resolution, anti-aliasing and full lighting");
    video.shadowDistanceMeters = 15;
    expect(graphicsPreset(video) == GraphicsPreset::Custom, "manual changes remain identifiable");
}

void testSettingsAdjustmentsAndLookScale() {
    nemisis::settings::GameSettings settings{};
    settings.mouse.sensitivityX = 1.0F;
    settings.mouse.sensitivityY = 2.0F;
    settings.mouse.adsMultiplier = 0.5F;
    settings.mouse.invertY = true;

    nemisis::settings::adjustMouseSensitivity(settings, 0.25F);
    nemisis::settings::adjustControllerSensitivity(settings, 0.75F);
    nemisis::settings::adjustHudScale(settings, 0.10F);
    nemisis::settings::toggleAimAssist(settings);
    nemisis::settings::toggleDamageNumbers(settings);

    expect(settings.mouse.sensitivityX > 1.24F && settings.mouse.sensitivityX < 1.26F, "mouse sensitivity adjusts");
    expect(settings.controller.lookSensitivityX > 1.74F && settings.controller.lookSensitivityX < 1.76F, "controller sensitivity adjusts");
    expect(settings.video.hudScale > 1.09F && settings.video.hudScale < 1.11F, "hud scale adjusts");
    expect(!settings.controller.aimAssistEnabled, "aim assist toggles off");
    expect(!settings.gameplay.showDamageNumbers, "damage numbers toggle off");
    expect(nemisis::settings::effectiveLookScaleX(settings, false, true) > 0.62F, "mouse ADS look scale includes multiplier");
    expect(nemisis::settings::effectiveLookScaleY(settings, false, true) < -0.99F, "mouse Y look scale includes inversion");
}

} // namespace

int main() {
    {
        using namespace nemisis::settings;
        VideoSettings normal{}, native{};
        matchVideo("high")->apply(normal);
        matchVideo("high-native")->apply(native);
        expect(normal.worldQuality == WorldQuality::Balanced && normal.hdrScalePercent == 0 &&
            native.worldQuality == WorldQuality::Balanced && native.hdrScalePercent == 100,
            "native match preset explicitly uses full resolution");
        VideoSettings competitive{};
        matchVideo("competitive")->apply(competitive);
        expect(competitive.temporalEnabled && competitive.hdrScalePercent == 100 &&
               competitive.shadowResolution == native.shadowResolution &&
               competitive.materialAnisotropy == native.materialAnisotropy &&
               !competitive.indirectLightEnabled && !competitive.ssrEnabled &&
               competitive.pipelinedMaterialUploads, "competitive keeps full resolution and sun shadows");
        native.hdrScalePercent = 0;
        expect(native == normal, "native match comparison preserves lighting and detail");
        expect(!matchVideo("") && !matchVideo("invalid"), "unknown presets cannot silently select default");
    }
    testSettingsParseAndClamp();
    testInvalidGraphicsChoicesPreserveFallback();
    testVideoProfilesAndBudgets();
    testSettingsAdjustmentsAndLookScale();

    if (failures > 0) {
        std::cerr << failures << " game settings test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis game settings tests passed\n";
    return EXIT_SUCCESS;
}
