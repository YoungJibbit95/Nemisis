#pragma once

#include "novacore/core/ConfigDocument.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace nemisis::settings {

struct MouseSettings final {
    float sensitivityX = 1.0F;
    float sensitivityY = 1.0F;
    float adsMultiplier = 0.85F;
    bool invertY = false;
    bool operator==(const MouseSettings&) const = default;
};

struct ControllerSettings final {
    float lookSensitivityX = 1.0F;
    float lookSensitivityY = 1.0F;
    float leftStickDeadzone = 0.08F;
    float rightStickDeadzone = 0.06F;
    float aimAssistSlowdown = 0.22F;
    float aimAssistRotation = 0.08F;
    bool aimAssistEnabled = true;
    std::string responseCurve = "dynamic";
    bool operator==(const ControllerSettings&) const = default;
};

struct GameplaySettings final {
    bool holdToSprint = true;
    bool toggleAds = false;
    bool showHitMarkers = true;
    bool showDamageNumbers = true;
    float screenShakeScale = 0.65F;
    bool operator==(const GameplaySettings&) const = default;
};

enum class ShadowMethod { SceneDefault, Off, Contact, Sun, SunAndContact };
enum class GraphicsPreset { Default, Performance, High, Ultra, Custom };
inline constexpr std::array kGraphicsPresets{
    GraphicsPreset::Default, GraphicsPreset::Performance, GraphicsPreset::High, GraphicsPreset::Ultra};
inline constexpr std::array<std::uint32_t, 7> kHdrScalePercents{0, 50, 60, 70, 80, 90, 100};
inline constexpr std::array<std::uint32_t, 5> kShadowDistances{0, 15, 25, 40, 60};

enum class WorldQuality { Standard, Balanced, Quality };
inline constexpr std::array kWorldQualityLevels{
    WorldQuality::Standard, WorldQuality::Balanced, WorldQuality::Quality};
[[nodiscard]] std::string_view worldQualityId(WorldQuality quality);

inline constexpr std::array kShadowMethods{
    ShadowMethod::SceneDefault, ShadowMethod::Off, ShadowMethod::Contact,
    ShadowMethod::Sun, ShadowMethod::SunAndContact};
inline constexpr std::array<std::uint32_t, 4> kShadowResolutions{0, 512, 1024, 2048};
inline constexpr std::array<std::uint32_t, 6> kMaterialImageBudgetsMiB{0, 512, 768, 1024, 1536, 2048};
inline constexpr std::array<std::uint32_t, 4> kMaterialAnisotropyLevels{1, 4, 8, 16};

[[nodiscard]] std::string_view shadowMethodId(ShadowMethod method);

struct VideoSettings final {
    float hudScale = 1.0F;
    float menuSafeArea = 0.96F;
    bool showDebugWorldLines = false;
    bool bloomEnabled = true;
    ShadowMethod shadowMethod = ShadowMethod::SceneDefault;
    std::uint32_t shadowResolution = 0; // 0 keeps the map's authored resolution.
    bool fxaaEnabled = false;
    std::uint32_t materialImageBudgetMiB = 0; // 0 requests the renderer's automatic budget.
    bool frustumCullingEnabled = true;
    bool meshRangeCullingEnabled = true;
    bool skyReflectionsEnabled = true;
    bool trainingFogEnabled = true;
    bool atmosphericEffectsEnabled = true;
    std::uint32_t materialAnisotropy = 4; // Startup cap for trilinear material maps. 1 keeps ordinary filtering.
    WorldQuality worldQuality = WorldQuality::Standard;
    bool gtaoEnabled = true;
    bool temporalEnabled = true;
    bool ssrEnabled = true;
    bool indirectLightEnabled = true;
    bool reducedMotion = false;
    std::uint32_t hdrScalePercent = 0; // 0 uses the chosen world profile's scale.
    std::uint32_t shadowDistanceMeters = 0; // 0 preserves the scene's receiver radius.
    bool operator==(const VideoSettings&) const = default;
};

void applyGraphicsPreset(VideoSettings& video, GraphicsPreset preset);
[[nodiscard]] GraphicsPreset graphicsPreset(const VideoSettings& video);

struct GameSettings final {
    MouseSettings mouse{};
    ControllerSettings controller{};
    GameplaySettings gameplay{};
    VideoSettings video{};
    bool operator==(const GameSettings&) const = default;
};

[[nodiscard]] GameSettings gameSettingsFromConfig(
    const novacore::core::ConfigDocument& document,
    GameSettings fallback = {});

void adjustMouseSensitivity(GameSettings& settings, float delta);
void adjustControllerSensitivity(GameSettings& settings, float delta);
void adjustHudScale(GameSettings& settings, float delta);
void toggleAimAssist(GameSettings& settings);
void toggleDamageNumbers(GameSettings& settings);

[[nodiscard]] float effectiveLookScaleX(const GameSettings& settings, bool controller, bool adsHeld);
[[nodiscard]] float effectiveLookScaleY(const GameSettings& settings, bool controller, bool adsHeld);

} // namespace nemisis::settings
