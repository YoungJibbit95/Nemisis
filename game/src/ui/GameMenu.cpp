#include "nemisis/ui/GameMenu.hpp"
#include "nemisis/ui/MenuLayout.hpp"

#include "nemisis/input/InputBindings.hpp"
#include "nemisis/dev/OuterFacility.hpp"
#include "nemisis/ui/UiCanvas.hpp"
#include "nemisis/weapons/WeaponMetrics.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <limits>
#include <sstream>
#include <span>
#include <string>
#include <utility>

namespace nemisis::ui {

namespace {

constexpr std::array<MenuTab, 6> kTabs{
    MenuTab::Play,
    MenuTab::Gamemodes,
    MenuTab::Loadout,
    MenuTab::Character,
    MenuTab::Settings,
    MenuTab::Account,
};

constexpr float kHudVirtualWidth = 1280.0F;
constexpr float kHudVirtualHeight = 720.0F;

struct HudLayout final {
    float screenWidth = kHudVirtualWidth;
    float screenHeight = kHudVirtualHeight;
    float scale = 1.0F;
    float textScale = 1.0F;
    float originX = 0.0F;
    float originY = 0.0F;
    float safeInsetX = 24.0F;
    float safeInsetY = 20.0F;
};

[[nodiscard]] novacore::platform::InputActionState state(
    const novacore::platform::InputActionMap& actions,
    std::string_view action) {
    return actions.stateOrDefault(action);
}

[[nodiscard]] bool pressed(const novacore::platform::InputActionMap& actions, std::string_view action) {
    return state(actions, action).pressed;
}

[[nodiscard]] bool pointerInside(MenuPointerState pointer, UiRect rect) {
    if (!pointer.available) {
        return false;
    }
    return pointer.x >= rect.x &&
        pointer.x <= rect.x + rect.width &&
        pointer.y >= rect.y &&
        pointer.y <= rect.y + rect.height;
}

[[nodiscard]] UiRect tabRect(std::size_t index) {
    return {48.0F + static_cast<float>(index) * 142.0F, 20.0F, 134.0F, 36.0F};
}

enum class Symbol { Deploy, Target, Case, Squad, Settings, Exit, Controller, Interface, Display, Identity };

constexpr std::array<std::size_t,3> kSettingsFirst{0,2,6};
constexpr std::size_t kAimAssistSetting = 3;
constexpr std::size_t kGraphicsPageSetting = 7;
constexpr std::size_t kHudSafeAreaSetting = 8;
constexpr std::array<unsigned,9> kSettingGroups{0,0,1,0,1,1,2,2,1};

enum class GraphicsSetting {
    Shadows, ShadowResolution, AntiAliasing, ImageBudget, Bloom, Anisotropy,
    FrustumCulling, MeshRangeCulling, SkyReflections, TrainingFog, TrainingAtmosphere,
    WorldQuality, Gtao, ScreenReflections, IndirectLight, ReduceMotion, PipelinedUploads, Preset, HdrScale, ShadowDistance,
    FogLighting, Detail, SunContact, RayContact, ShadowCascades, LocalIrradiance,
};

struct GraphicsEntry final {
    GraphicsSetting setting;
    std::string_view label;
    std::string_view detail;
    bool adjustable = true;
};

constexpr std::array kGraphicsEntries{
    GraphicsEntry{GraphicsSetting::Shadows, "Shadow method", "Choose sun shadow maps, contact shadows, or the map default."},
    GraphicsEntry{GraphicsSetting::ShadowResolution, "Sun shadow resolution", "Higher resolutions sharpen edges when sun shadows are active."},
#if defined(NOVACORE_RENDER_HAS_FXAA)
    GraphicsEntry{GraphicsSetting::AntiAliasing, "Anti-aliasing", "FXAA smooths edges in one frame. TAA reduces shimmer over time. Combine both for softer edges."},
#else
    GraphicsEntry{GraphicsSetting::AntiAliasing, "Antialiasing", "This renderer version has no antialiasing pass.", false},
#endif
#if defined(NOVACORE_RENDER_HAS_MATERIAL_IMAGE_BUDGET)
    GraphicsEntry{GraphicsSetting::ImageBudget, "Material image budget",
        "Restart to apply. Maximum uses the safe device limit. Small budgets reduce texture detail."},
#else
    GraphicsEntry{GraphicsSetting::ImageBudget, "Material image budget",
        "The renderer sets the limit for resident material and sky images.", false},
#endif
    GraphicsEntry{GraphicsSetting::Bloom, "Bloom", "Glow around bright scene highlights."},
#if defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
    GraphicsEntry{GraphicsSetting::Anisotropy, "Anisotropic filtering", "Sharper textures at an angle. Restart to apply."},
#else
    GraphicsEntry{GraphicsSetting::Anisotropy, "Anisotropic filtering", "This renderer version uses fixed texture filtering.", false},
#endif
    GraphicsEntry{GraphicsSetting::FrustumCulling, "Frustum culling", "Skip geometry outside the view when drawing the world."},
    GraphicsEntry{GraphicsSetting::MeshRangeCulling, "Mesh range culling", "Skip out-of-view spans within meshes that have spatial ranges."},
    GraphicsEntry{GraphicsSetting::SkyReflections, "Reflections", "Reflect the environment. Balanced and Quality also reflect visible nearby surfaces."},
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    GraphicsEntry{GraphicsSetting::TrainingFog, "Training fog", "Show the map's height fog in local sessions. Match visibility is set by the map."},
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY) || defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    GraphicsEntry{GraphicsSetting::TrainingAtmosphere, "Training weather effects",
        "Allow map-authored cloud motion and atmospheric effects in local sessions."},
#endif
    GraphicsEntry{GraphicsSetting::Gtao, "Ambient occlusion", "Ground nearby surfaces with contact occlusion."},
    GraphicsEntry{GraphicsSetting::WorldQuality, "World rendering",
        "Restart for HDR, temporal AA and reflections. Default scales are 80% and 100%."},
    GraphicsEntry{GraphicsSetting::ScreenReflections, "Local reflections", "Reflect visible surfaces in the current view."},
    GraphicsEntry{GraphicsSetting::IndirectLight, "Indirect lighting", "Add diffuse light bounced from the environment."},
    GraphicsEntry{GraphicsSetting::ReduceMotion, "Reduce motion", "Hold the lobby camera and use instant menu transitions."},
#if defined(NOVACORE_RENDER_HAS_PIPELINED_MATERIAL_UPLOADS)
    GraphicsEntry{GraphicsSetting::PipelinedUploads, "Texture upload overlap",
        "Queue texture transfers while drawing. Balanced or Quality. Restart to apply."},
#endif
    GraphicsEntry{GraphicsSetting::Preset, "Graphics preset",
        "Replace image and lighting settings. Restart for full effect. Keeps your texture budget."},
    GraphicsEntry{GraphicsSetting::HdrScale, "HDR render scale",
        "Lower the world resolution for fewer shaded pixels. HUD stays native. Restart to apply."},
    GraphicsEntry{GraphicsSetting::ShadowDistance, "Sun shadow distance",
        "A wider radius covers more ground but softens nearby shadows. Requires sun shadows."},
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
    GraphicsEntry{GraphicsSetting::LocalIrradiance, "Local bounce light",
        "Let walls and roofs shade the sky and reflect daylight onto nearby surfaces. Used on authored maps."},
#endif
#if defined(NOVACORE_RENDER_HAS_SHADOW_CASCADES)
    GraphicsEntry{GraphicsSetting::ShadowCascades, "Sun shadow cascades",
        "Add a second shadow map for sharper nearby shadows. Requires sun shadows and extra GPU work."},
#endif
#if defined(NOVACORE_RENDER_HAS_SUN_CONTACTS)
    GraphicsEntry{GraphicsSetting::SunContact, "Sun contact shadows",
        "Trace small sun shadows from visible geometry. Requires an HDR world and sun shadows."},
#endif
#if defined(NOVACORE_RENDER_HAS_RAY_CONTACTS)
    GraphicsEntry{GraphicsSetting::RayContact, "Ray-traced contacts",
        "Include nearby off-screen casters. Requires sun contacts. Restart to enable hardware support."},
#endif
#if defined(NOVACORE_RENDER_HAS_DETAIL_RECOVERY)
    GraphicsEntry{GraphicsSetting::Detail, "Distance clarity",
        "Recover fine texture contrast after scaling or TAA. Applies to HDR worlds only."},
#endif
#if defined(NOVACORE_RENDER_HAS_LOCAL_MIST)
    GraphicsEntry{GraphicsSetting::FogLighting, "Fog lighting",
        "Scatter sunlight in mist banks. Uses the map's fog, sun shadows and temporal AA."},
#endif
};

constexpr UiRect kGraphicsBack{1004, 192, 230, 33};
constexpr UiRect kPlayModes{844, 300, 184, 34};
constexpr UiRect kPlayDuel{1040, 300, 184, 34};

constexpr std::size_t kGraphicsVisible = 7;
constexpr UiRect kGraphicsPrevious{248, 577, 134, 30};
constexpr UiRect kGraphicsNext{762, 577, 134, 30};
constexpr std::size_t graphicsFirst(std::size_t active) { return (active / kGraphicsVisible) * kGraphicsVisible; }
constexpr UiRect graphicsSettingRect(std::size_t index, std::size_t active) {
    return {248.F, 270.F + static_cast<float>(index - graphicsFirst(active)) * 42.F, 648.F, 37.F};
}

template <typename Choice, std::size_t Size>
Choice cycleChoice(const std::array<Choice, Size>& choices, Choice current, int direction) {
    const auto found = std::ranges::find(choices, current);
    const auto index = found == choices.end() ? 0 : static_cast<int>(found - choices.begin());
    const auto count = static_cast<int>(Size);
    return choices[static_cast<std::size_t>((index + direction + count) % count)];
}

std::string_view shadowMethodLabel(settings::ShadowMethod method) {
    switch (method) {
    case settings::ShadowMethod::SceneDefault: return "Map default";
    case settings::ShadowMethod::Off: return "Off";
    case settings::ShadowMethod::Contact: return "Contact only";
    case settings::ShadowMethod::Sun: return "Sun only";
    case settings::ShadowMethod::SunAndContact: return "Sun + contact";
    }
    return "Map default";
}

// Preserve both switches in saved profiles. Standard has no history target.
constexpr std::array kAaModes{"Off", "FXAA", "TAA", "TAA + FXAA"};
unsigned aaMode(const settings::VideoSettings& video) {
    const bool temporal = video.temporalEnabled && video.worldQuality != settings::WorldQuality::Standard;
    return (temporal ? 2U : 0U) | (video.fxaaEnabled ? 1U : 0U);
}

std::string graphicsValue(const GraphicsEntry& entry, const settings::VideoSettings& video) {
    const auto stateLabel = [](bool enabled) { return enabled ? "On" : "Off"; };
    switch (entry.setting) {
    case GraphicsSetting::Preset:
        switch (settings::graphicsPreset(video)) {
        case settings::GraphicsPreset::Default: return "Default";
        case settings::GraphicsPreset::Performance: return "Performance";
        case settings::GraphicsPreset::High: return "High";
        case settings::GraphicsPreset::Ultra: return "Ultra";
        case settings::GraphicsPreset::Economy: return "Economy";
        case settings::GraphicsPreset::Cinematic: return "Cinematic";
        case settings::GraphicsPreset::Custom: return "Custom";
        }
        return "Custom";
    case GraphicsSetting::HdrScale:
        return video.hdrScalePercent ? std::to_string(video.hdrScalePercent) + "%" : "Profile";
    case GraphicsSetting::ShadowDistance:
        return video.shadowDistanceMeters ? std::to_string(video.shadowDistanceMeters) + " m" : "Map default";
    case GraphicsSetting::Shadows: return std::string(shadowMethodLabel(video.shadowMethod));
    case GraphicsSetting::ShadowResolution:
        return video.shadowResolution ? std::to_string(video.shadowResolution) : "Map default";
    case GraphicsSetting::AntiAliasing:
        return entry.adjustable ? kAaModes[aaMode(video)] : "Unavailable";
    case GraphicsSetting::ImageBudget:
        if (entry.adjustable && video.materialImageBudgetMiB == UINT32_MAX) return "Maximum";
        return entry.adjustable && video.materialImageBudgetMiB ? std::to_string(video.materialImageBudgetMiB) + " MiB" : "Automatic";
    case GraphicsSetting::Anisotropy:
        return entry.adjustable ? std::to_string(video.materialAnisotropy) + "x" : "Unavailable";
    case GraphicsSetting::Bloom: return stateLabel(video.bloomEnabled);
    case GraphicsSetting::FrustumCulling: return stateLabel(video.frustumCullingEnabled);
    case GraphicsSetting::MeshRangeCulling: return stateLabel(video.meshRangeCullingEnabled);
    case GraphicsSetting::SkyReflections: return stateLabel(video.skyReflectionsEnabled);
    case GraphicsSetting::TrainingFog: return stateLabel(video.trainingFogEnabled);
    case GraphicsSetting::LocalIrradiance: return video.localIrradianceEnabled ? "On" : "Off";
    case GraphicsSetting::ShadowCascades: return video.shadowCascades == 2 ? "Near + far" : "Single";
    case GraphicsSetting::SunContact: return video.sunContactQuality == 2 ? "High" : video.sunContactQuality ? "Low" : "Off";
    case GraphicsSetting::RayContact: return video.rayContactMode == 2 ? "RT mask" : video.rayContactMode ? "Ray query" : "Raster";
    case GraphicsSetting::Detail: return video.detailPercent ? std::to_string(video.detailPercent) + "%" : "Off";
    case GraphicsSetting::FogLighting: return video.localMistEnabled ? "Local mist" : "Height fog";
    case GraphicsSetting::TrainingAtmosphere: return stateLabel(video.atmosphericEffectsEnabled);
    case GraphicsSetting::Gtao: return stateLabel(video.gtaoEnabled);
    case GraphicsSetting::ScreenReflections: return stateLabel(video.ssrEnabled);
    case GraphicsSetting::ReduceMotion: return stateLabel(video.reducedMotion);
    case GraphicsSetting::PipelinedUploads: return stateLabel(video.pipelinedMaterialUploads);
    case GraphicsSetting::IndirectLight: return stateLabel(video.indirectLightEnabled);
    case GraphicsSetting::WorldQuality:
        switch (video.worldQuality) {
        case settings::WorldQuality::Standard: return "Standard";
        case settings::WorldQuality::Balanced: return "Balanced";
        case settings::WorldQuality::Quality: return "Quality";
        }
        return "Standard";
    }
    return {};
}

constexpr UiRect categoryRect(std::size_t index) { return {248+index*188.F,192,178,36}; }

constexpr UiRect settingRect(std::size_t index) {
    constexpr std::array<UiRect,kSettingGroups.size()> rows{{
        {244,269,339,55},{244,330,339,55},{617,269,339,55},{244,391,339,55},
        {617,330,339,55},{617,391,339,55},{244,520,339,55},{617,520,339,55},
        {617,452,339,55}}};
    return rows[index];
}
constexpr bool isSlider(std::size_t index) { return index<3 || index==6 || index==kHudSafeAreaSetting; }
constexpr UiRect sliderTrack(std::size_t index) {
    const auto r=settingRect(index);
    return {r.x+16,r.y+33,r.width-32,16};
}

[[nodiscard]] UiRect menuRowRect(MenuTab tab, std::size_t index) {
    switch (tab) {
    case MenuTab::Play:
        return UiRect{844.0F, 347.0F + static_cast<float>(index) * 49.0F, 380.0F, 43.0F};
    case MenuTab::Gamemodes:
        if (index >= 3) return UiRect{604, 248.F + 54.F * ((index - 3) % 6), 606, 44};
        return UiRect{66.0F, 222.0F + static_cast<float>(index) * 60.0F, 500.0F, 44.0F};
    case MenuTab::Loadout:
        return index == 0U
            ? UiRect{52.0F, 216.0F, 274.0F, 44.0F}
            : UiRect{52.0F, 278.0F + static_cast<float>(index - 1U) * 48.0F, 274.0F, 44.0F};
    case MenuTab::Character:
        return UiRect{906.0F, 272.0F + static_cast<float>(index) * 55.0F, 302.0F, 44.0F};
    case MenuTab::Settings:
        return settingRect(index);
    case MenuTab::Account:
        return UiRect{};
    }
    return UiRect{};
}

void addRect(
    novacore::render::RenderFrameInfo& frame,
    float x,
    float y,
    float width,
    float height,
    std::array<float, 4> color) {
    appendUiRect(frame, UiRect{x, y, width, height}, color);
}

void addPanel(
    novacore::render::RenderFrameInfo& frame,
    float x,
    float y,
    float width,
    float height,
    float radius = 8.0F,
    std::array<float, 4> accent = palette::Accent,
    bool showAccent = false) {
    UiCanvas canvas;
    canvas.beginFrame();
    canvas.panel(
        {x, y, width, height},
        UiPanelStyle{
            palette::Panel,
            {0.08F, 0.18F, 0.20F, 0.72F},
            accent,
            radius,
            1.0F,
            true,
            showAccent,
        });
    canvas.appendToRenderFrame(frame);
}

void addLine(
    novacore::render::RenderFrameInfo& frame,
    float x0,
    float y0,
    float x1,
    float y1,
    std::array<float, 4> color) {
    appendUiLine(frame, x0, y0, x1, y1, color);
}

void addText(
    novacore::render::RenderFrameInfo& frame,
    float x,
    float y,
    float scale,
    std::array<float, 4> color,
    std::string text) {
    UiCanvas canvas;
    canvas.beginFrame();
    if (scale >= 4.0F) {
        canvas.outlinedText(x, y, scale, color, std::move(text), {0.0F, 0.0F, 0.0F, 0.85F});
    } else {
        canvas.shadowedText(x, y, scale, color, std::move(text), {0.0F, 0.0F, 0.0F, 0.68F}, std::max(1.0F, scale * 0.55F));
    }
    canvas.appendToRenderFrame(frame);
}

void addProgress(
    novacore::render::RenderFrameInfo& frame,
    UiRect rect,
    float value,
    std::array<float, 4> background,
    std::array<float, 4> foreground) {
    UiCanvas canvas;
    canvas.beginFrame();
    canvas.progressBar(rect, value, background, foreground);
    canvas.appendToRenderFrame(frame);
}

void addHeader(novacore::render::RenderFrameInfo& frame, std::string_view title, std::string_view subtitle) {
    addRect(frame, 54.0F, 49.0F, 5.0F, 48.0F, palette::Accent);
    addText(frame, 74.0F, 47.0F, 5.8F, palette::TextPrimary, std::string(title));
    addText(frame, 76.0F, 109.0F, 1.65F, palette::TextSecondary, std::string(subtitle));
}

void addMetric(
    novacore::render::RenderFrameInfo& frame,
    float x,
    float y,
    std::string label,
    std::string value) {
    addText(frame, x, y, 2.0F, {0.48F, 0.58F, 0.64F, 1.0F}, std::move(label));
    addText(frame, x + 168.0F, y, 2.0F, palette::TextPrimary, std::move(value));
}

[[nodiscard]] HudLayout makeHudLayout(
    const novacore::render::RenderBackendFrameStats& stats,
    const settings::GameSettings& settings) {
    HudLayout layout{};
    layout.screenWidth = stats.swapchainWidth > 0U
        ? static_cast<float>(stats.swapchainWidth)
        : kHudVirtualWidth;
    layout.screenHeight = stats.swapchainHeight > 0U
        ? static_cast<float>(stats.swapchainHeight)
        : kHudVirtualHeight;
    if (!std::isfinite(layout.screenWidth) || layout.screenWidth <= 1.0F) {
        layout.screenWidth = kHudVirtualWidth;
    }
    if (!std::isfinite(layout.screenHeight) || layout.screenHeight <= 1.0F) {
        layout.screenHeight = kHudVirtualHeight;
    }

    layout.scale = std::min(layout.screenWidth / kHudVirtualWidth, layout.screenHeight / kHudVirtualHeight);
    if (!std::isfinite(layout.scale) || layout.scale <= 0.001F) {
        layout.scale = 1.0F;
    }
    layout.originX = (layout.screenWidth - (kHudVirtualWidth * layout.scale)) * 0.5F;
    layout.originY = (layout.screenHeight - (kHudVirtualHeight * layout.scale)) * 0.5F;

    const float safeArea = std::clamp(settings.video.menuSafeArea, 0.80F, 1.0F);
    layout.safeInsetX = ((1.0F - safeArea) * 0.5F * kHudVirtualWidth) + 18.0F;
    layout.safeInsetY = ((1.0F - safeArea) * 0.5F * kHudVirtualHeight) + 16.0F;
    layout.textScale = std::clamp(layout.scale * settings.video.hudScale, 0.72F, 1.85F);
    return layout;
}

[[nodiscard]] float hudX(const HudLayout& layout, float x) {
    return layout.originX + (x * layout.scale);
}

[[nodiscard]] float hudY(const HudLayout& layout, float y) {
    return layout.originY + (y * layout.scale);
}

[[nodiscard]] float hudScale(const HudLayout& layout, float value) {
    return value * layout.scale;
}

[[nodiscard]] UiRect hudRect(const HudLayout& layout, float x, float y, float width, float height) {
    return UiRect{
        hudX(layout, x),
        hudY(layout, y),
        hudScale(layout, width),
        hudScale(layout, height),
    };
}

void addHudPanel(
    novacore::render::RenderFrameInfo& frame,
    const HudLayout& layout,
    float x,
    float y,
    float width,
    float height,
    float radius,
    std::array<float, 4> accent,
    bool showAccent = false) {
    const auto rect = hudRect(layout, x, y, width, height);
    addPanel(frame, rect.x, rect.y, rect.width, rect.height, hudScale(layout, radius), accent, showAccent);
}

void addHudText(
    novacore::render::RenderFrameInfo& frame,
    const HudLayout& layout,
    float x,
    float y,
    float scale,
    std::array<float, 4> color,
    std::string text) {
    addText(frame, hudX(layout, x), hudY(layout, y), scale * layout.textScale, color, std::move(text));
}

void addHudLine(
    novacore::render::RenderFrameInfo& frame,
    const HudLayout& layout,
    float x0,
    float y0,
    float x1,
    float y1,
    std::array<float, 4> color) {
    addLine(frame, hudX(layout, x0), hudY(layout, y0), hudX(layout, x1), hudY(layout, y1), color);
}

void addHudProgress(
    novacore::render::RenderFrameInfo& frame,
    const HudLayout& layout,
    UiRect rect,
    float value,
    std::array<float, 4> background,
    std::array<float, 4> foreground) {
    addProgress(frame, hudRect(layout, rect.x, rect.y, rect.width, rect.height), value, background, foreground);
}

void addHudMetric(
    novacore::render::RenderFrameInfo& frame,
    const HudLayout& layout,
    float x,
    float y,
    std::string label,
    std::string value,
    float width = 160.F) {
    const float space = layout.scale / layout.textScale;
    const float labelScale = UiCanvas::fitTextScale(label, 48.F * space, 0.92F, 0.1F);
    const float valueScale = UiCanvas::fitTextScale(value, (width - 54.F) * space, 0.96F, 0.1F);
    addHudText(frame, layout, x, y, labelScale, {0.48F, 0.58F, 0.64F, 1.0F}, std::move(label));
    addHudText(frame, layout, x + 54.F, y, valueScale, palette::TextPrimary, std::move(value));
}

[[nodiscard]] std::string fixedOne(float value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << value;
    return stream.str();
}

[[nodiscard]] std::string fixedTwo(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << value;
    return stream.str();
}

[[nodiscard]] std::string percent(float value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(0) << (value * 100.0F) << "%";
    return stream.str();
}

[[nodiscard]] std::string secondsOrDash(float value) {
    if (value < 0.0F) {
        return "--";
    }
    return fixedTwo(value) + "s";
}

[[nodiscard]] std::string vec3Summary(novacore::math::Vec3 value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1)
           << value.x << ", " << value.y << ", " << value.z;
    return stream.str();
}

[[nodiscard]] std::string_view movementModeName(movement::MovementMode mode) {
    switch (mode) {
    case movement::MovementMode::Grounded:
        return "Grounded";
    case movement::MovementMode::Airborne:
        return "Airborne";
    case movement::MovementMode::Sliding:
        return "Sliding";
    case movement::MovementMode::Dashing:
        return "Dashing";
    case movement::MovementMode::WallRunning:
        return "Wall Run";
    case movement::MovementMode::Mantling:
        return "Mantle";
    }
    return "Unknown";
}

[[nodiscard]] std::string_view yesNo(bool value) {
    return value ? "Yes" : "No";
}

[[nodiscard]] std::string contactRoleSummary(const dev::GreyboxCollisionResult& collision) {
    std::size_t ground = 0;
    std::size_t step = 0;
    std::size_t wall = 0;
    std::size_t bounds = 0;
    std::size_t sweep = 0;
    std::size_t ceiling = 0;
    for (const auto& contact : collision.contacts) {
        switch (contact.role) {
        case dev::GreyboxContactRole::Ground:
            ++ground;
            break;
        case dev::GreyboxContactRole::Step:
            ++step;
            break;
        case dev::GreyboxContactRole::Wall:
            ++wall;
            break;
        case dev::GreyboxContactRole::Bounds:
            ++bounds;
            break;
        case dev::GreyboxContactRole::Ceiling:
            ++ceiling;
            break;
        case dev::GreyboxContactRole::Sweep:
            ++sweep;
            break;
        }
    }

    std::ostringstream stream;
    stream << "G" << ground << " S" << step << " W" << wall << " B" << bounds << " X" << sweep << " C" << ceiling;
    return stream.str();
}

[[nodiscard]] std::string shortId(std::string value, std::size_t maxChars = 17) {
    if (value.size() <= maxChars) {
        return value;
    }
    return value.substr(0, maxChars);
}

[[nodiscard]] std::string_view weaponClassName(weapons::WeaponClass weaponClass) {
    switch (weaponClass) {
    case weapons::WeaponClass::AssaultRifle:
        return "Assault Rifle";
    case weapons::WeaponClass::Smg:
        return "SMG";
    case weapons::WeaponClass::Shotgun:
        return "Shotgun";
    case weapons::WeaponClass::Sidearm:
        return "Sidearm";
    }
    return "Weapon";
}

[[nodiscard]] std::string selectedAttachmentName(
    const weapons::WeaponLoadout& loadout,
    weapons::AttachmentSlot slot,
    const weapons::AttachmentRegistry& attachments) {
    const auto id = weapons::selectedAttachmentId(loadout, slot);
    if (id.empty()) {
        return "None";
    }
    const auto* definition = attachments.find(id);
    if (definition == nullptr) {
        return std::string(id);
    }
    return definition->displayName;
}

[[nodiscard]] std::string selectedAttachmentDesc(
    const weapons::WeaponLoadout& loadout,
    weapons::AttachmentSlot slot,
    const weapons::AttachmentRegistry& attachments) {
    const auto id = weapons::selectedAttachmentId(loadout, slot);
    const auto* definition = attachments.find(id);
    if (definition == nullptr) {
        return "No attachment selected";
    }
    return definition->shortDescription;
}

constexpr UiColor kLime{.61F,.98F,.015F,1};
constexpr UiColor kMuted{.77F,.80F,.76F,1};
constexpr UiColor kIvory{.97F,.96F,1,1};
constexpr UiColor kInk{.025F,.032F,.042F,.94F};
constexpr UiColor kEdge{.185F,.21F,.235F,.72F};

void glass(novacore::render::RenderFrameInfo& frame, UiRect r, UiColor fill=kInk,
           UiColor edge=kEdge, float cut=6) {
    // Chamfer the upper left and lower right corners. All sizes are in UI units.
    addRect(frame,r.x,r.y+cut,r.width,r.height-2*cut,fill);
    for (int i=0; i<3; ++i) {
        const float h=cut/3, inset=cut-(i+.5F)*h;
        addRect(frame,r.x+inset,r.y+i*h,r.width-inset,h,fill);
        addRect(frame,r.x,r.y+r.height-(i+1)*h,r.width-inset,h,fill);
    }
    const float x=r.x,y=r.y,w=r.width,h=r.height;
    addLine(frame,x+cut,y,x+w,y,edge);
    addLine(frame,x+w,y,x+w,y+h-cut,edge);
    addLine(frame,x+w,y+h-cut,x+w-cut,y+h,edge);
    addLine(frame,x+w-cut,y+h,x,y+h,edge);
    addLine(frame,x,y+h,x,y+cut,edge);
    addLine(frame,x,y+cut,x+cut,y,edge);
}

void icon(novacore::render::RenderFrameInfo& frame,Symbol which,float x,float y,float size,UiColor ink) {
    using Point = std::array<float,2>;
    const auto stroke=[&](std::initializer_list<Point> points) {
        auto a=points.begin();
        for (auto b=a+1;b!=points.end();++a,++b)
            addLine(frame,x+size*(*a)[0],y+size*(*a)[1],x+size*(*b)[0],y+size*(*b)[1],ink);
    };
    switch(which) {
    case Symbol::Deploy: stroke({{.16F,.04F},{.95F,.50F},{.16F,.97F},{.16F,.04F}}); break;
    case Symbol::Target:
        stroke({{.5F,.1F},{.84F,.23F},{.95F,.5F},{.84F,.77F},{.5F,.9F},{.16F,.77F},{.05F,.5F},{.16F,.23F},{.5F,.1F}});
        stroke({{.5F,0},{.5F,.31F}}); stroke({{.5F,.69F},{.5F,1}}); stroke({{0,.5F},{.31F,.5F}}); stroke({{.69F,.5F},{1,.5F}}); break;
    case Symbol::Case: stroke({{.03F,.32F},{.97F,.32F},{.97F,.88F},{.03F,.88F},{.03F,.32F},{.34F,.32F},{.34F,.13F},{.66F,.13F},{.66F,.32F}}); stroke({{.07F,.53F},{.93F,.53F}}); break;
    case Symbol::Squad: case Symbol::Identity:
        stroke({{.19F,.36F},{.15F,.18F},{.27F,.06F},{.45F,.09F},{.50F,.25F},{.40F,.42F},{.24F,.42F},{.19F,.36F}});
        stroke({{.02F,.93F},{.07F,.64F},{.24F,.52F},{.48F,.52F},{.65F,.67F},{.68F,.93F},{.02F,.93F}});
        if(which==Symbol::Squad) {stroke({{.6F,.1F},{.8F,.12F},{.85F,.28F},{.73F,.43F},{.6F,.43F}});stroke({{.68F,.54F},{.9F,.59F},{.98F,.9F},{.8F,.9F}});} break;
    case Symbol::Exit: stroke({{.52F,.05F},{.08F,.05F},{.08F,.95F},{.52F,.95F}});stroke({{.34F,.5F},{1,.5F},{.74F,.25F}});stroke({{1,.5F},{.74F,.75F}}); break;
    case Symbol::Controller: stroke({{.08F,.33F},{.24F,.17F},{.76F,.17F},{.92F,.33F},{1,.83F},{.87F,.89F},{.68F,.67F},{.32F,.67F},{.13F,.89F},{0,.83F},{.08F,.33F}});stroke({{.16F,.42F},{.42F,.42F}});stroke({{.29F,.29F},{.29F,.55F}});stroke({{.68F,.41F},{.78F,.41F}});break;
    case Symbol::Interface: case Symbol::Display:
        stroke({{.03F,.11F},{.97F,.11F},{.97F,.74F},{.03F,.74F},{.03F,.11F}});stroke({{.5F,.74F},{.5F,.93F}});stroke({{.23F,.93F},{.77F,.93F}});if(which==Symbol::Interface) stroke({{.28F,.14F},{.28F,.71F}});break;
    case Symbol::Settings:
        for(int i=0;i<16;++i) {
            const auto pt=[](int j) -> Point {const float r=(j%4==1||j%4==2)?.49F:.37F, a=j*.392699F;
                return {.5F+r*std::cos(a),.5F+r*std::sin(a)};};
            stroke({pt(i),pt(i+1)});
        }
        stroke({{.5F,.32F},{.68F,.5F},{.5F,.68F},{.32F,.5F},{.5F,.32F}});break;
    }
}

void illuminated(novacore::render::RenderFrameInfo& frame,UiRect r) {
#if defined(NOVACORE_RENDER_HAS_UI_SURFACES)
    novacore::render::DebugRect glow{r.x - 12, r.y - 8, r.width + 24, r.height + 16,
        {.57F,.85F,.09F,.22F}};
    glow.surface = novacore::render::UiSurface::Glow;
    frame.debugRects.push_back(glow);
#endif
    glass(frame,{r.x-2,r.y-2,r.width+4,r.height+4},{.48F,.66F,.10F,.17F},{.62F,.84F,.15F,.48F},8);
    glass(frame,r,{.117F,.21F,.006F,.96F},{.69F,.89F,.15F,1},6);
#if defined(NOVACORE_RENDER_HAS_UI_SURFACES)
    novacore::render::DebugRect gradient{r.x+6,r.y+2,r.width-12,r.height-4,{.014F,.03F,.003F,.83F}};
    gradient.surface = novacore::render::UiSurface::VerticalGradient;
    gradient.endColor = {.44F,.72F,.012F,.52F};
    frame.debugRects.push_back(gradient);
#else
    for(int i=0;i<6;++i) {
        const float h=(r.height-4)/6;
        addRect(frame,r.x+6,r.y+2+i*h,r.width-12,h,{.67F,.91F,.12F,.25F-.037F*i});
    }
#endif
    addRect(frame,r.x+5,r.y+r.height-2,r.width-13,2,{.93F,.36F,.18F,1});
}

void addTopTabs(novacore::render::RenderFrameInfo& frame, MenuTab selectedTab) {
    constexpr std::array names{"PLAY","MULTIPLAYER","LOADOUT","OPERATOR","SETTINGS","ACCOUNT"};
    for (std::size_t i=0; i<kTabs.size(); ++i) {
        const auto r=tabRect(i);
        const bool active=kTabs[i]==selectedTab;
        if (active) {
            illuminated(frame,r);
            addRect(frame,r.x+4,r.y+r.height-2,r.width-12,2,kLime);
        }
        constexpr std::array glyphs{Symbol::Deploy,Symbol::Squad,Symbol::Case,Symbol::Identity,Symbol::Settings,Symbol::Interface};
        icon(frame,glyphs[i],r.x+12,r.y+10,15,active?kIvory:kMuted);
        addText(frame,r.x+37,r.y+11,i==1?1.18F:1.63F,active?kIvory:kMuted,names[i]);
    }
}

void addSelectableRow(novacore::render::RenderFrameInfo& frame, float x, float y, float width,
                      std::string title, std::string value, bool selected, UiColor = kLime) {
    if (selected) illuminated(frame,{x,y,width,44});
    else glass(frame,{x,y,width,44},kInk,kEdge);
    if (selected) {
        addRect(frame,x+1,y+8,3,28,kLime);
        addLine(frame,x+7,y+42,x+width-9,y+42,{.71F,.39F,1,.85F});
    }
    const float labelScale=width<300?1.52F:1.9F;
    addText(frame,x+16,y+15,labelScale,selected?kIvory:kMuted,std::move(title));
    if (!value.empty()) {
        const float maxWidth=width*(width<300?.52F:.48F)-18;
        // The layout reserves a fixed column for values across different typefaces.
        const float scale=std::min(width<300?1.35F:1.58F,maxWidth/std::max(1.0F,6.65F*value.size()));
        addText(frame,x+width-maxWidth-7,y+17,scale,kIvory,std::move(value));
    }
}

void renderDeploymentPlan(novacore::render::RenderFrameInfo& frame, bool range,
                          UiRect panel = {66.0F, 216.0F, 310.0F, 186.0F}, const dev::GreyboxWorld* prototype = nullptr) {
    static const auto facilityWorld = dev::createOuterFacilityWorld();
    static const auto rangeWorld = dev::createDevRangeGreyboxWorld();
    const auto& world = range ? rangeWorld : prototype ? *prototype : facilityWorld;
    glass(frame,panel,{.065F,.057F,.115F,.92F},kEdge,7);
    const float scale = std::min((panel.width - 48.0F) / (2.0F * world.boundsHalfExtents.x),
                                 (panel.height - 48.0F) / (2.0F * world.boundsHalfExtents.z));
    const auto x = [&](float coord) { return panel.x + panel.width * 0.5F + coord * scale; };
    const auto y = [&](float coord) { return panel.y + panel.height * 0.5F - coord * scale; };
    if (!range && !prototype) {
        static const auto targets = dev::makeOuterFacilityTargets();
        for (const auto& lane : targets.lanes) {
            const float tx = x(lane.target.position.x), ty = y(lane.target.position.z);
            addLine(frame, tx - 3, ty, tx, ty - 3, palette::Warning);
            addLine(frame, tx, ty - 3, tx + 3, ty, palette::Warning);
            addLine(frame, tx + 3, ty, tx, ty + 3, palette::Warning);
            addLine(frame, tx, ty + 3, tx - 3, ty, palette::Warning);
        }
    }
    for (const auto& shape : world.primitives) {
        if (!shape.blocksMovement || shape.kind == dev::GreyboxPrimitiveKind::Floor) { continue; }
        const auto color = shape.kind == dev::GreyboxPrimitiveKind::WallRunPanel ? kLime : kMuted;
        addRect(frame, x(shape.center.x - shape.halfExtents.x), y(shape.center.z + shape.halfExtents.z),
                std::max(1.2F, 2.0F * shape.halfExtents.x * scale),
                std::max(1.2F, 2.0F * shape.halfExtents.z * scale), color);
    }
    const float sx = x(world.playerSpawn.x);
    const float sy = y(world.playerSpawn.z);
    addLine(frame, sx - 4.0F, sy + 4.0F, sx, sy - 3.0F, palette::Warning);
    addLine(frame, sx, sy - 3.0F, sx + 4.0F, sy + 4.0F, palette::Warning);
    addText(frame, panel.x + 12.0F, panel.y + 10.0F, 1.2F, kLime, range ? "RANGE" : prototype ? std::string(prototype->prototype->title) : "FREIGHT DOCK");
    addText(frame, panel.x + 12.0F, panel.y + panel.height - 17.0F, 1.0F, palette::Warning, "INSERTION");
}

int deploymentMapIndex(const dev::PrototypeMap* map) {
    if (!map) return 0;
    const auto& maps = dev::kPrototypeMaps;
    const auto it = std::ranges::find(maps, map->slug, &dev::PrototypeMap::slug);
    return it == maps.end() ? 0 : static_cast<int>(it-maps.begin()) + 1;
}

void renderPlayTab(
    novacore::render::RenderFrameInfo& frame,
    std::size_t selectedIndex,
    const weapons::AttachmentBuildSummary& buildSummary, const dev::GreyboxWorld* prototype, bool aurelia) {
    glass(frame, kPlayModes, kInk, kEdge, 4);
    glass(frame, kPlayDuel, kInk, kLime, 4);
    addText(frame, kPlayModes.x + 14, kPlayModes.y + 11, 1.32F, kIvory, "MULTIPLAYER");
    addText(frame, kPlayDuel.x + 14, kPlayDuel.y + 11, 1.32F, kIvory, "JOIN LOCAL DUEL");
    const bool helion = prototype && prototype->prototype->slug == "helion";
    const std::string destination = aurelia ? "Aurelia" : (prototype ? std::string(prototype->prototype->title) : "Outer Facility");
    const std::array<std::string,6> labels{destination,"FIRING RANGE","LOADOUT","PRIVATE MATCH","SETTINGS","EXIT TO DESKTOP"};
    const auto index=deploymentMapIndex(prototype ? prototype->prototype : nullptr);
    const auto mapType = aurelia ? std::string("Park / Solo exploration") : (prototype ? "Solo exploration   "+std::to_string(index)+" / "+std::to_string(dev::kPrototypeMaps.size()) :
        std::string("Freight dock / Target practice"));
    const std::array<std::string,6> values{mapType,"Training drills","Weapons & attachments",
                                           helion?"Helion / 2v2 / 3 bots":"Nysa-3 / 2v2 / 3 bots","",""};
    constexpr std::array glyphs{Symbol::Deploy,Symbol::Target,Symbol::Case,Symbol::Squad,Symbol::Settings,Symbol::Exit};
    for (std::size_t i=0; i<labels.size(); ++i) {
        const auto r=menuRowRect(MenuTab::Play,i);
        if (selectedIndex==i) illuminated(frame,r); else glass(frame,r);
        icon(frame,glyphs[i],r.x+17,r.y+11,22,kIvory);
        addText(frame,r.x+59,r.y+14,2.1F,kIvory,labels[i]);
        if (!values[i].empty()) {
            addLine(frame,r.x+218,r.y+10,r.x+218,r.y+34,kEdge);
            addText(frame,r.x+230,r.y+17,1.0F,kMuted,i == 0 ? shortId(values[i], 12) : values[i]);
            if (i == 0) addText(frame,r.x+307,r.y+14,1.55F,kIvory,"<   >");
        }
    }
    addText(frame, 844, 643, UiCanvas::fitTextScale(mapType, 380, 1.25F), kMuted, mapType);
    addText(frame,58,576,1.27F,kMuted,"EQUIPPED");
    addText(frame,58,598,2.05F,kIvory,buildSummary.effectiveWeapon.displayName);
}


std::size_t firstServer(std::size_t selected) {
    return selected < 3 ? 0 : (selected - 3) / 6 * 6;
}

constexpr UiRect kServerNext{1064, 578, 146, 40};

constexpr UiRect kServerList{66,402,500,44};
constexpr UiRect kAddress{66,264,369,49};
constexpr UiRect kPaste{446,264,120,49};
constexpr UiRect kAddServer{66,356,179,46};
constexpr UiRect kConnect{258,356,308,46};
constexpr UiRect kBackServers{66,556,174,42};
constexpr UiRect kRefreshServers{1024,201,177,40};

UiRect savedAddress(std::size_t i) { return {619,251+73.F*i,460,65}; }
UiRect forgetAddress(std::size_t i) { return {1089,251+73.F*i,112,65}; }

std::string statusMap(const net::ServerStatus& status) {
    constexpr std::array maps{"Outer Facility","Dev Range","Helion","Nysa","Aurelia"};
    const auto team = std::to_string(status.team);
    return std::string(maps[static_cast<unsigned>(status.map)]) + " / " +
           (status.mode == net::MatchMode::Duel ? "DUEL" : "TDM " + team + "v" + team);
}

std::string statusPhase(net::ServerPhase phase) {
    switch (phase) {
    case net::ServerPhase::Waiting: return "LOBBY";
    case net::ServerPhase::Playing: return "LIVE";
    case net::ServerPhase::Rematch: return "REMATCH";
    default: return "ENDED";
    }
}

std::string statusSeats(const net::ServerStatus& s) {
    return std::to_string(s.humans) + "/" + std::to_string(2 * s.team) +
           " P  " + std::to_string(s.bots) + " B";
}

void renderServerList(novacore::render::RenderFrameInfo& frame, const ServerList& list) {
    auto button = [&](UiRect r, std::string label, bool primary=false) {
        if (primary) illuminated(frame,r);
        else glass(frame,r,kInk,kEdge,5);
        addText(frame,r.x+16,r.y+(r.height-13)*.5F,1.65F,primary?kLime:kIvory,std::move(label));
    };
    const auto* direct = list.status(list.input);
    const bool mismatch = direct && direct->incompatible;
    const bool locked = direct && direct->status && !direct->status->freeSeats();
    addText(frame,66,213,2.25F,kIvory,"DIRECT CONNECT");
    addText(frame,406,218,1.35F,kMuted,"IPv4 / PORT");
    glass(frame,kAddress,kInk,kLime,5);
    if (list.selected) addRect(frame,76,275,346,26,{.24F,.35F,.085F,.85F});
    addText(frame,82,281,1.85F,list.input.empty()?kMuted:kIvory,
            list.input.empty()?"IP address or IP:port":list.input);
    if (!list.selected && !list.input.empty())
        addRect(frame,83+1.85F*6*list.input.size(),279,2,17,kLime);
    button(kPaste,"PASTE");
    addText(frame,68,326,1.32F,list.notice.empty()?kMuted:palette::Warning,
        list.notice.empty()?"Default port 27015    /    Ctrl + V to paste":list.notice);
    button(kAddServer,"ADD SERVER");
    button(kConnect,mismatch ? "CHECK VERSION" :
           locked ? (direct->status->phase == net::ServerPhase::Finished ? "ROUND ENDED" : "SERVER FULL") :
           list.retry ? "RETRY        /      ENTER" : "CONNECT      /      ENTER",!locked && !mismatch);
    glass(frame,{66,422,500,110},kInk,kEdge,5);
    if (mismatch) {
        addText(frame,82,438,1.6F,palette::Warning,"INCOMPATIBLE VERSION");
        addText(frame,82,470,1.42F,kMuted,"Use the same game version as the host.");
        addText(frame,82,498,1.42F,kMuted,"Refresh after the server restarts.");
    } else if (direct && direct->status) {
        const auto& s=*direct->status;
        addText(frame,82,437,1.8F,kIvory,statusMap(s));
        addText(frame,455,438,1.52F,kMuted,std::to_string(direct->milliseconds)+" ms");
        addText(frame,82,469,1.5F,kMuted,statusSeats(s) + "    " + std::to_string(s.ready) + " READY");
        addText(frame,82,499,1.53F,locked?kMuted:kLime,statusPhase(s.phase) + "   /   " +
                std::to_string(s.freeSeats()) + " OPEN");
    } else {
        const bool offline = direct && direct->timedOut;
        addText(frame,82,438,1.6F,offline?palette::Warning:kIvory,
                offline?"NO REPLY":direct?"CHECKING SERVER":"PLAY WITH FRIENDS");
        addText(frame,82,470,1.42F,kMuted,offline?"Check the IP, port and host. Retrying...":
                "Paste the address from LocalMatch.");
        addText(frame,82,498,1.42F,kMuted,offline?"Retry to check this address again.":
                "Connect once or save the server for later.");
    }
    button(kBackServers,"BACK   /   ESC");
    addText(frame,619,213,2.25F,kIvory,"SAVED SERVERS");
    addText(frame,833,218,1.5F,kLime,std::to_string(list.saved.size())+" / 5");
    button(kRefreshServers,"REFRESH ALL");
    if (list.saved.empty()) {
        glass(frame,{619,257,582,114},kInk,kEdge,6);
        addText(frame,639,283,1.85F,kIvory,"No saved addresses");
        addText(frame,639,323,1.46F,kMuted,"Choose Add server to keep a shortcut here.");
    }
    for (std::size_t i=0;i<list.saved.size();++i) {
        const auto row=savedAddress(i);
        const auto* result = list.status(list.saved[i]);
        const bool offline = result && result->timedOut;
        glass(frame,row,kInk,kEdge,5);
        addText(frame,row.x+14,row.y+12,1.6F,kIvory,list.saved[i]);
        if (result && result->incompatible) {
            addText(frame,row.x+14,row.y+39,1.41F,palette::Warning,"INCOMPATIBLE VERSION");
            addText(frame,row.x+367,row.y+25,1.42F,kMuted,"CHECK");
        } else if (result && result->status) {
            const auto& s=*result->status;
            const auto open=s.freeSeats();
            const auto accent=open?kLime:kMuted;
            addRect(frame,row.x,row.y+9,3,47,accent);
            addText(frame,row.x+14,row.y+39,1.41F,kMuted,statusMap(s));
            addText(frame,row.x+241,row.y+12,1.45F,kIvory,statusPhase(s.phase));
            addText(frame,row.x+241,row.y+39,1.36F,kMuted,statusSeats(s));
            addText(frame,row.x+367,row.y+12,1.43F,accent,open?"JOIN "+std::to_string(open):
                    s.phase==net::ServerPhase::Finished?"CLOSED":"FULL");
            addText(frame,row.x+367,row.y+39,1.38F,kMuted,std::to_string(result->milliseconds)+" ms");
        } else {
            addText(frame,row.x+14,row.y+39,1.41F,offline?palette::Warning:kMuted,
                    offline?"NO REPLY   /   RETRYING":"CHECKING SERVER");
            addText(frame,row.x+367,row.y+25,1.42F,kMuted,offline?"TRY JOIN":"JOIN");
        }
        button(forgetAddress(i),"REMOVE");
    }
    addText(frame,619,618,1.32F,kMuted,"P  Players    B  Bots    JOIN  Open seats    /    Auto refresh");
}

void renderGamemodesTab(novacore::render::RenderFrameInfo& frame, std::size_t selectedIndex,
                        const std::vector<net::local::Listing>& servers) {
    addSelectableRow(frame, 66, 222, 500, "Direct connect", "127.0.0.1:27015", selectedIndex == 0U);
    addSelectableRow(frame, 66, 282, 500, "Team Deathmatch", "Preview", selectedIndex == 1U);
    addSelectableRow(frame, 66, 342, 500, "Control", "Preview", selectedIndex == 2U);
    addText(frame, 604, 199, 2.45F, kIvory, "LOCAL SERVERS");
    addText(frame, 1050, 204, 1.48F, kLime, "AUTO REFRESH");
    if (servers.empty()) {
        addPanel(frame, 604, 248, 606, 148, 10, palette::Accent, true);
        addText(frame, 625, 271, 1.9F, kIvory, "No local rounds online");
        addText(frame, 625, 310, 1.5F, kMuted, "Open LocalMatch.cmd in the game folder.");
        addText(frame, 625, 346, 1.5F, kLime, "Choose a map, bots and a free port.");
        return;
    }
    const auto first = selectedIndex==3+servers.size()?0:firstServer(selectedIndex);
    for (auto i = first; i < std::min(first + 6, servers.size()); ++i) {
        const auto& s = servers[i];
        const auto rect = menuRowRect(MenuTab::Gamemodes, i + 3);
        const auto name = s.map + "  /  " + std::to_string(s.port);
        const auto status = s.open() ? (s.state == "playing" ? "JOIN LIVE" : "JOIN") :
            s.state == "finished" ? "END" : "FULL";
        const auto mode = s.mode == "duel" ? std::string("DUEL") :
            "TDM " + std::to_string(s.team) + "v" + std::to_string(s.team);
        const auto detail = std::to_string(s.humans) + "P " + std::to_string(s.bots) + "B  " +
            mode + "  " + status;
        addSelectableRow(frame, rect.x, rect.y, rect.width, name, detail, selectedIndex == i + 3);
    }
    if (servers.size() > 6) {
        glass(frame, kServerNext, kInk, kLime, 3);
        addText(frame, 1076, 590, 1.42F, kLime, "NEXT PAGE");
    }
    if (selectedIndex >= 3 && selectedIndex - 3 < servers.size()) {
        const auto& s = servers[selectedIndex - 3];
        addText(frame, 604, 588, 1.52F, kIvory, s.mode + "   " + std::to_string(s.score) +
            " points   " + std::to_string(s.remaining) + "s   " + s.state);
    } else {
        addText(frame, 604, 588, 1.46F, kMuted, "P  Players     B  Bots     Select a round");
    }
}

void renderLoadoutTab(
    novacore::render::RenderFrameInfo& frame,
    std::size_t selectedIndex,
    const weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments,
    const weapons::AttachmentBuildSummary& buildSummary) {
    const auto& weapon=buildSummary.effectiveWeapon;
    const auto weaponRow=menuRowRect(MenuTab::Loadout,0);
    addSelectableRow(frame,weaponRow.x,weaponRow.y,weaponRow.width,"Weapon",
        std::string(weaponClassName(weapon.weaponClass)),selectedIndex==0);
    for (std::size_t i=0; i<weapons::kAttachmentSlotCount; ++i) {
        const auto slot=static_cast<weapons::AttachmentSlot>(i);
        const auto r=menuRowRect(MenuTab::Loadout,i+1);
        addSelectableRow(frame,r.x,r.y,r.width,std::string(weapons::attachmentSlotName(slot)),
                         selectedAttachmentName(loadout,slot,attachments),selectedIndex==i+1);
    }
    glass(frame,{343,216,568,353},{.03F,.04F,.052F,.86F},kEdge,10);
    addText(frame,365,236,1.25F,kLime,std::string(weaponClassName(weapon.weaponClass)));
    addText(frame,365,259,3.55F,kIvory,weapon.displayName);
    glass(frame,{927,216,303,353});
    addText(frame,946,240,2.25F,kIvory,"Build statistics");
    const auto metric=[&](float y,std::string label,std::string value,float fraction) {
        addText(frame,946,y,1.48F,kMuted,std::move(label));
        addText(frame,1112,y,1.62F,kIvory,std::move(value));
        addProgress(frame,{946,y+23,258,4},fraction,{.20F,.17F,.26F,1},kLime);
    };
    metric(296,"Range",fixedOne(weapon.maxRangeMeters)+" m",weapon.maxRangeMeters/120);
    metric(350,"Sight time",fixedTwo(weapon.adsTimeSeconds)+" s",1-weapon.adsTimeSeconds);
    metric(404,"Reload",fixedTwo(weapon.reloadTimeSeconds)+" s",weapon.reloadTimeSeconds/4);
    metric(458,"Magazine",std::to_string(buildSummary.effectiveMagazineSize),buildSummary.effectiveMagazineSize/64.F);
    if (selectedIndex==0) {
        addText(frame,945,515,1.45F,kMuted,"Cyclic rate");
        addText(frame,1112,515,1.62F,kIvory,std::to_string(weapon.fireRateRpm)+" RPM");
    } else {
        const auto slot=static_cast<weapons::AttachmentSlot>(selectedIndex-1);
        addText(frame,54,590,1.6F,kIvory,selectedAttachmentName(loadout,slot,attachments));
        addText(frame,54,617,1.22F,kMuted,shortId(selectedAttachmentDesc(loadout,slot,attachments),44));
    }
    constexpr std::array names{"ASSAULT RIFLE","SMG","SIDEARM","BREACH RIFLE"};
    for (std::size_t i=0;i<kArmoryWeapons.size();++i) {
        const auto r=armoryCard(i);
        if (loadout.weaponId==kArmoryWeapons[i]) illuminated(frame,r); else glass(frame,r);
        addText(frame,r.x+8,r.y+47,1.26F,kIvory,names[i]);
    }
}


constexpr std::array inspectionAngles{0.F, -78.F, 78.F, 180.F};

void renderCharacterTab(novacore::render::RenderFrameInfo& frame, std::size_t selectedIndex,
                        const weapons::AttachmentBuildSummary& attachment) {
    glass(frame, {52, 218, 325, 210});
    addText(frame, 72, 240, 1.4F, kLime, "ACTIVE OPERATOR");
    addText(frame, 72, 272, 3.2F, kIvory, "Vanguard Pilot");
    addLine(frame, 72, 318, 357, 318, kEdge);
    addText(frame, 72, 343, 1.4F, kMuted, "EQUIPPED");
    addText(frame, 72, 374, 2.1F, kIvory, attachment.effectiveWeapon.displayName);
    constexpr std::array labels{"Front", "Left side", "Right side", "Back"};
    static_assert(labels.size() == inspectionAngles.size());
    glass(frame, {886, 218, 342, 316});
    addText(frame, 908, 240, 1.4F, kLime, "INSPECT OPERATOR");
    for (std::size_t i = 0; i < labels.size(); ++i) {
        const auto row = menuRowRect(MenuTab::Character, i);
        addSelectableRow(frame, row.x, row.y, row.width, labels[i], selectedIndex == i ? "Active" : "", selectedIndex == i);
    }
    addText(frame, 910, 496, 1.22F, kMuted, "Hover or use Up / Down to rotate");
}

void renderSafeAreaPreview(novacore::render::RenderFrameInfo& frame, float safeArea) {
    constexpr UiRect viewport{45, 490, 160, 90};
    addText(frame, viewport.x, viewport.y - 22, 1.4F, kMuted, "HUD PREVIEW");
    glass(frame, viewport, kInk, kEdge, 2);
    const float margin = (1.F - std::clamp(safeArea, .80F, 1.F)) * .5F;
    const float left = viewport.x + 4 + margin * viewport.width;
    const float right = viewport.x + viewport.width - 4 - margin * viewport.width;
    const float top = viewport.y + 4 + margin * viewport.height;
    const float bottom = viewport.y + viewport.height - 4 - margin * viewport.height;
    for (const bool rightSide : {false, true}) {
        const float x = rightSide ? right : left;
        const float insideX = rightSide ? x - 8 : x + 8;
        for (const bool lower : {false, true}) {
            const float y = lower ? bottom : top;
            addLine(frame, x, y, insideX, y, kMuted);
            addLine(frame, x, y, x, lower ? y - 6 : y + 6, kMuted);
        }
    }
    addText(frame, left + 4, bottom - 13, 1.18F, kIvory, "HP");
    addText(frame, right - 32, bottom - 13, 1.18F, kIvory, "AMMO");
}

void renderGraphicsSettings(novacore::render::RenderFrameInfo& frame, std::size_t selectedIndex,
    const settings::VideoSettings& video, bool vulkanAvailable, const novacore::render::RenderBackendFrameStats& backend) {
    addText(frame, 45, 245, 1.35F, kMuted, "VIDEO");
    addLine(frame, 247, 233, 1236, 233, kEdge);
    glass(frame, kGraphicsBack, kInk, kEdge, 4);
    addText(frame, kGraphicsBack.x + 14, kGraphicsBack.y + 9, 1.55F, kMuted, "Preferences    Esc / B");
    if (!vulkanAvailable) {
        addText(frame, 250, 266, 1.8F, kMuted, "Graphics options require an active Vulkan renderer.");
        return;
    }

    const auto active = std::min(selectedIndex, kGraphicsEntries.size() - 1);
    const auto first = graphicsFirst(active);
    addText(frame, 250, 246, 1.45F, kLime, "VIDEO OPTIONS");
    for (std::size_t i = first; i < std::min(first + kGraphicsVisible, kGraphicsEntries.size()); ++i) {
        const auto row = graphicsSettingRect(i, active);
        const auto& option = kGraphicsEntries[i];
        glass(frame, row, i == active ? UiColor{.092F,.135F,.021F,.96F} : kInk, i == active ? kLime : kEdge, 3);
        addText(frame, row.x + 12, row.y + 11, 1.58F, kIvory, std::string(option.label));
        const auto value = graphicsValue(option, video);
        glass(frame, {row.x + 427, row.y + 4, 33, 29}, kInk, kEdge, 2);
        glass(frame, {row.x + 464, row.y + 4, 139, 29}, kInk, kEdge, 2);
        glass(frame, {row.x + 607, row.y + 4, 33, 29}, kInk, kEdge, 2);
        addText(frame, row.x + 438, row.y + 11, 1.35F, option.adjustable ? kIvory : kEdge, "<");
        addText(frame, row.x + 476, row.y + 11, UiCanvas::fitTextScale(value, 114, 1.42F), kIvory, value);
        addText(frame, row.x + 618, row.y + 11, 1.35F, option.adjustable ? kIvory : kEdge, ">");
        // Each divider is a discrete setting step. The orange segment is the saved value.
        const auto step = [](const auto& values, const auto& selected) {
            return std::pair{static_cast<int>(values.size()), static_cast<int>(std::ranges::find(values, selected) - values.begin())};
        };
        const auto [count, selected] = [&] {
            switch (option.setting) {
            case GraphicsSetting::Preset: return step(settings::kGraphicsPresets, settings::graphicsPreset(video));
            case GraphicsSetting::HdrScale: return step(settings::kHdrScalePercents, video.hdrScalePercent);
            case GraphicsSetting::ShadowDistance: return step(settings::kShadowDistances, video.shadowDistanceMeters);
            case GraphicsSetting::Shadows: return step(settings::kShadowMethods, video.shadowMethod);
            case GraphicsSetting::ShadowResolution: return step(settings::kShadowResolutions, video.shadowResolution);
            case GraphicsSetting::AntiAliasing: return std::pair{int(kAaModes.size()), int(aaMode(video))};
            case GraphicsSetting::ImageBudget: return step(settings::kMaterialImageBudgetsMiB, video.materialImageBudgetMiB);
            case GraphicsSetting::Anisotropy: return step(settings::kMaterialAnisotropyLevels, video.materialAnisotropy);
            case GraphicsSetting::WorldQuality: return step(settings::kWorldQualityLevels, video.worldQuality);
            case GraphicsSetting::LocalIrradiance: return std::pair{2, video.localIrradianceEnabled ? 1 : 0};
            case GraphicsSetting::ShadowCascades: return step(settings::kShadowCascades, video.shadowCascades);
            case GraphicsSetting::SunContact: return step(settings::kSunContactLevels, video.sunContactQuality);
            case GraphicsSetting::RayContact: return step(settings::kRayContactModes, video.rayContactMode);
            case GraphicsSetting::Detail: return step(settings::kDetailLevels, video.detailPercent);
            case GraphicsSetting::FogLighting: return std::pair{2, video.localMistEnabled ? 1 : 0};
            default: return std::pair{2, value == "On" ? 1 : 0};
            }
        }();
        const float span = 136.F / count;
        for (int j = 0; j < count; ++j) {
            addRect(frame, row.x + 466 + span * j, row.y + 31, span - 3, 2,
                j == selected && option.adjustable ? UiColor{.99F,.14F,.035F,1} : kEdge);
        }
    }
    glass(frame, kGraphicsPrevious, kInk, kEdge, 3);
    glass(frame, kGraphicsNext, kInk, kEdge, 3);
    addText(frame, 263, 585, 1.35F, first ? kIvory : kEdge, "< Previous");
    addText(frame, 788, 585, 1.35F, first + kGraphicsVisible < kGraphicsEntries.size() ? kIvory : kEdge, "Next >");
    addText(frame, 495, 585, 1.25F, kMuted, std::to_string(active + 1) + " / " + std::to_string(kGraphicsEntries.size()));
    glass(frame, {914, 270, 322, 291}, {.052F,.060F,.075F,.84F}, kEdge, 3);
    const auto& entry = kGraphicsEntries[active];
    addText(frame, 932, 290, 1.25F, kLime, "SELECTED OPTION");
    addText(frame, 932, 320, UiCanvas::fitTextScale(std::string(entry.label), 286, 1.75F), kIvory, std::string(entry.label));
    addLine(frame, 932, 350, 1218, 350, kEdge);
    std::string detail(entry.detail);
    float lineY = 367.F;
    while (!detail.empty() && lineY < 430.F) {
        std::size_t end = std::min<std::size_t>(33, detail.size());
        if (end < detail.size()) {
            const auto space = detail.rfind(' ', end);
            if (space != std::string::npos && space > 0) end = space;
        }
        addText(frame, 932, lineY, 1.35F, kMuted, detail.substr(0, end));
        detail.erase(0, end);
        while (!detail.empty() && detail.front() == ' ') detail.erase(0, 1);
        lineY += 20.F;
    }
    addText(frame, 932, 505, 1.2F, kMuted, entry.adjustable ? "Left / Right    Adjust" : "Unavailable");
#if defined(NOVACORE_RENDER_HAS_FXAA)
    if (entry.setting == GraphicsSetting::AntiAliasing) {
        const auto activeMode = (backend.temporalResolveActive ? 2U : 0U) | (backend.fxaaActive ? 1U : 0U);
        addText(frame, 932, 445, 1.35F, kIvory, std::string("Last frame   ") + kAaModes[activeMode]);
        if (aaMode(video) >= 2 && !backend.linearHdrActive)
            addText(frame, 932, 465, 1.16F, kMuted, "Restart to activate HDR and TAA");
        else if (video.worldQuality == settings::WorldQuality::Standard)
            addText(frame, 932, 465, 1.16F, kMuted, "TAA selects Balanced rendering");
        if (video.fxaaEnabled && !backend.fxaaSupported)
            addText(frame, 932, 485, 1.16F, kMuted, "FXAA unavailable on this target");
    }
#endif
#if defined(NOVACORE_RENDER_HAS_RAY_CONTACTS)
    if (entry.setting == GraphicsSetting::RayContact && video.rayContactMode) {
        const bool sun = video.shadowMethod != settings::ShadowMethod::Off &&
                         video.shadowMethod != settings::ShadowMethod::Contact;
        const char* reason = !backend.linearHdrActive ? "Requires Balanced or Quality" :
            !sun ? "Requires sun shadows" : !video.sunContactQuality ? "Enable sun contact shadows" :
            !backend.rayQueriesRequested ? "Restart to request ray queries" :
            !backend.rayQueriesEnabled ? "No ray queries   Raster fallback" :
            backend.rayContactMode == 2 ? "Raw visibility mask active" :
            backend.rayContactMode == 1 ? "Ray queries active" : "Ray queries ready   Raster now";
        addText(frame, 932, 485, UiCanvas::fitTextScale(reason, 286, 1.16F, .1F), kMuted, reason);
    }
#endif
    if (((entry.setting == GraphicsSetting::SunContact && video.sunContactQuality && backend.linearHdrActive) ||
         (entry.setting == GraphicsSetting::ShadowCascades && video.shadowCascades > 1)) &&
        (video.shadowMethod == settings::ShadowMethod::Off || video.shadowMethod == settings::ShadowMethod::Contact))
        addText(frame, 932, 485, 1.16F, kMuted, "Requires sun shadows");
    if ((entry.setting == GraphicsSetting::SunContact || entry.setting == GraphicsSetting::Detail ||
         entry.setting == GraphicsSetting::ScreenReflections ||
         entry.setting == GraphicsSetting::IndirectLight) && !backend.linearHdrActive)
        addText(frame, 932, 485, 1.16F, kMuted, "Requires Balanced or Quality");
    if (entry.setting == GraphicsSetting::ScreenReflections && !video.skyReflectionsEnabled)
        addText(frame, 932, 465, 1.16F, kMuted, "Requires environment reflections");
    if (entry.setting == GraphicsSetting::Gtao && (video.shadowMethod == settings::ShadowMethod::Off ||
        video.shadowMethod == settings::ShadowMethod::Sun))
        addText(frame, 932, 485, 1.16F, kMuted, "Requires contact shadows");
    if (entry.setting == GraphicsSetting::HdrScale && video.worldQuality == settings::WorldQuality::Standard)
        addText(frame, 932, 485, 1.16F, kMuted, "Requires Balanced or Quality");
    if (entry.setting == GraphicsSetting::WorldQuality || entry.setting == GraphicsSetting::HdrScale ||
        entry.setting == GraphicsSetting::Preset) {
        std::string status = backend.linearHdrActive ? "Linear HDR" : "Standard";
        if (backend.worldRenderWidth && backend.worldRenderHeight)
            status += "   " + std::to_string(backend.worldRenderWidth) + " x " + std::to_string(backend.worldRenderHeight);
        if (backend.temporalResolveActive) status += "   TAA";
        if (backend.screenReflectionsActive) status += "   SSR";
        if (backend.indirectLightingActive) status += "   Indirect light";
        addText(frame, 932, 445, UiCanvas::fitTextScale(status, 286, 1.54F, .1F), kIvory, status);
    }
#if defined(NOVACORE_RENDER_HAS_LOCAL_MIST)
    if (entry.setting == GraphicsSetting::FogLighting && video.localMistEnabled) {
        const char* status = "Requires fog and sun shadows";
        if (backend.localMistActive) status = "Local mist active";
        else if (!backend.linearHdrActive) status = "Requires Balanced or Quality";
        else if (!video.temporalEnabled) status = "Requires temporal antialiasing";
        else if (backend.localMistBudgetBlocked) status = "Height fog   GPU limit";
        addText(frame, 932, 465, 1.24F, kIvory, status);
    }
#endif
#if defined(NOVACORE_RENDER_HAS_PIPELINED_MATERIAL_UPLOADS)
    if (entry.setting == GraphicsSetting::PipelinedUploads) {
        const auto& uploads = backend.materialUploads;
        const auto row = [&](float y, const std::string& text) {
            addText(frame, 932, y, UiCanvas::fitTextScale(text, 286, 1.54F, .1F), kIvory, text);
        };
        if (uploads.enabled) {
            row(445, "Active   In flight " + std::to_string(uploads.pending) + "   Peak " + std::to_string(uploads.peakPending));
            row(465, "Peak staging " + std::to_string((uploads.peakStagingBytes + 1023) / 1024) + " KiB");
            row(485, "Queued " + std::to_string(uploads.submissions) + "   Pressure waits " + std::to_string(uploads.pressureWaits));
        } else {
            row(445, "Active mode   Serial");
            if (video.worldQuality == settings::WorldQuality::Standard) row(465, "Requires Balanced or Quality");
            else if (video.pipelinedMaterialUploads) row(465, "Restart to enable overlap");
        }
    }
#endif
    if (entry.setting == GraphicsSetting::ImageBudget) {
        constexpr std::uint64_t bytesPerMiB = 1024 * 1024;
        if (backend.materialImageBudgetBytes) {
            const auto resident = "Resident " + std::to_string(backend.residentMaterialImageBytes / bytesPerMiB) +
                " / " + std::to_string(backend.materialImageBudgetBytes / bytesPerMiB) + " MiB active";
            addText(frame, 932, 445, UiCanvas::fitTextScale(resident, 286, 1.54F, 0.1F), kIvory, resident);
#if defined(NOVACORE_RENDER_HAS_MATERIAL_MIP_REDUCTION)
            const auto counts = "Reduced images " + std::to_string(backend.residentReducedMaterialImageCount) +
                "   Total rejections " + std::to_string(backend.materialImageBudgetRejectCount);
#else
            const auto counts = "Total rejections " + std::to_string(backend.materialImageBudgetRejectCount);
#endif
            addText(frame, 932, 465, UiCanvas::fitTextScale(counts, 286, 1.54F, 0.1F), kIvory, counts);
        } else {
            addText(frame, 932, 445, 1.54F, kIvory, "Waiting for image budget status");
        }
    }
#if defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
    if (entry.setting == GraphicsSetting::Anisotropy) {
        std::ostringstream status;
        if (backend.materialAnisotropySupported <= 1.F) status << "Anisotropy is unavailable on this device.";
        else status << "Active " << backend.materialAnisotropyEnabled << "x    Device limit "
                    << backend.materialAnisotropySupported << "x";
        addText(frame, 932, 445, 1.54F, kIvory, status.str());
    }
#endif
    if (entry.adjustable) addText(frame, 932, 532, 1.2F, kMuted, "Enter / arrows");
}

void renderSettingsTab(
    novacore::render::RenderFrameInfo& frame,
    std::size_t selectedIndex,
    const settings::GameSettings& settings,
    bool graphicsPage, bool vulkanAvailable, const novacore::render::RenderBackendFrameStats& backend) {
    constexpr std::array labels{"Mouse sensitivity","Controller sensitivity","HUD scale","Aim assist",
                                "Damage numbers","Hit markers","Camera motion","Graphics options","HUD safe area"};
    constexpr std::array notes{
        "Horizontal and vertical mouse response.", "Right-stick turning response.",
        "Size of the in-game HUD.", "Controller aiming is manual in this build.",
        "Show damage after a confirmed hit.", "Mark a confirmed hit at the reticle.",
        "Strength of camera motion effects.", "Open graphics preferences.",
        "Move the HUD closer to or farther from the edges."};
    const std::array values{fixedTwo(settings.mouse.sensitivityX),fixedTwo(settings.controller.lookSensitivityX),
        percent(settings.video.hudScale),std::string("Unavailable"),
        std::string(yesNo(settings.gameplay.showDamageNumbers)),std::string(yesNo(settings.gameplay.showHitMarkers)),
        percent(settings.gameplay.screenShakeScale),std::string("Open"),
        percent(settings.video.menuSafeArea)};
    const std::array<float,kSettingGroups.size()> fractions{(settings.mouse.sensitivityX-.05F)/7.95F,
        (settings.controller.lookSensitivityX-.05F)/7.95F,(settings.video.hudScale-.75F)/.60F,
        0.F,float(settings.gameplay.showDamageNumbers),
        float(settings.gameplay.showHitMarkers),settings.gameplay.screenShakeScale/2,0.F,
        (settings.video.menuSafeArea - .80F) / .20F};
    const auto active=std::min(selectedIndex,labels.size()-1);
    if (graphicsPage) glass(frame,{232,180,1022,440},{.018F,.023F,.030F,.84F});
    else glass(frame,{232,180,734,440},{.018F,.023F,.030F,.84F});
    constexpr std::array categories{"Controls","Interface","Graphics"};
    constexpr std::array symbols{Symbol::Controller,Symbol::Interface,Symbol::Display};
    for(std::size_t i=0;i<categories.size();++i) {
        const auto r=categoryRect(i);
        if ((graphicsPage ? 2 : kSettingGroups[active]) == i) illuminated(frame,r); else glass(frame,r);
        icon(frame,symbols[i],r.x+12,r.y+9,17,kMuted);
        addText(frame,r.x+40,r.y+10,1.65F,kIvory,categories[i]);
    }
    if (graphicsPage) {
        renderGraphicsSettings(frame, selectedIndex, settings.video, vulkanAvailable, backend);
        return;
    }
    renderSafeAreaPreview(frame, settings.video.menuSafeArea);
    addText(frame,45,245,1.35F,kMuted,"GAME PREFERENCES");
    addLine(frame,247,233,950,233,kEdge);
    addText(frame,251,245,1.50F,kLime,"INPUT");
    addText(frame,626,245,1.50F,kLime,"COMBAT INTERFACE");
    addLine(frame,247,468,583,468,kEdge);
    addText(frame,251,488,1.50F,kLime,"CAMERA & RENDERING");
    for (std::size_t i=0; i<labels.size(); ++i) {
        const auto r=settingRect(i);
        glass(frame,r,i==active?UiColor{.092F,.135F,.021F,.96F}:kInk,i==active?kLime:kEdge,4);
        const bool slider=isSlider(i);
        addText(frame,r.x+14,r.y+(slider?9:18),1.75F,kIvory,labels[i]);
        if (i == kAimAssistSetting) {
            addText(frame, r.x + r.width - 125, r.y + 18, 1.55F, kMuted, values[i]);
            continue;
        }
        if (i == kGraphicsPageSetting) {
            addText(frame, r.x + r.width - 61, r.y + 18, 1.55F, kMuted, "Open >");
            continue;
        }
        addText(frame,r.x+r.width-(slider?59:107),r.y+(slider?9:18),1.55F,kMuted,values[i]);
        if(slider) {
            const auto track=sliderTrack(i);
            const float ratio=std::clamp(fractions[i],0.F,1.F);
            addProgress(frame,{track.x,track.y+5,track.width,4},ratio,kEdge,kLime);
            glass(frame,{track.x+ratio*track.width-4,track.y+1,8,12},kIvory,kLime,2);
        } else {
            const bool enabled=fractions[i]>.5F;
            glass(frame,{r.x+r.width-54,r.y+15,38,19},enabled?UiColor{.54F,.72F,.10F,1}:kInk,kEdge,4);
            glass(frame,{r.x+r.width-(enabled?31:50),r.y+18,12,13},kIvory,kIvory,2);
        }
    }
    glass(frame,{979,180,275,440});
    icon(frame,Symbol::Interface,997,203,17,kLime);
    addText(frame,1023,204,1.38F,kLime,"SELECTED SETTING");
    addText(frame,998,251,2.1F,kIvory,labels[active]);
    addLine(frame,998,302,1231,302,kEdge);
    if (active == kAimAssistSetting) {
        addText(frame,998,492,1.45F,kLime,"AVAILABILITY");
        addText(frame,998,525,2.35F,kIvory,values[active]);
    } else if (active == kGraphicsPageSetting) {
        addText(frame,998,580,1.37F,kMuted,"Enter / A     Open");
    } else {
        addText(frame,998,492,1.45F,kLime,"CURRENT VALUE");
        addText(frame,998,525,2.85F,kIvory,values[active]);
        addText(frame,998,580,1.37F,kMuted,"Left / Right    Adjust");
    }
    const std::string desc=notes[active];
    const auto split=desc.size()>23?desc.rfind(' ',24):std::string::npos;
    addText(frame,994,325,1.4F,kMuted,desc.substr(0,split));
    if (split!=std::string::npos) addText(frame,994,347,1.4F,kMuted,desc.substr(split+1));
}


void renderAccountTab(
    novacore::render::RenderFrameInfo& frame,
    std::size_t selectedIndex,
    const player::AccountStats& accountStats) {
    (void)selectedIndex;
    glass(frame,{52,217,490,253});
    addText(frame, 94.0F, 244.0F, 3.0F, palette::TextPrimary, accountStats.accountName);
    addMetric(frame, 96.0F, 304.0F, "LEVEL", std::to_string(accountStats.level));
    addMetric(frame, 96.0F, 338.0F, "K/D", fixedTwo(player::killDeathRatio(accountStats)));
    addMetric(frame, 96.0F, 372.0F, "WIN RATE", percent(player::winRate(accountStats)));
    addMetric(frame, 96.0F, 406.0F, "DAMAGE/MATCH", fixedOne(accountStats.damagePerMatch));

    glass(frame,{559,217,546,253});
    addText(frame, 596.0F, 244.0F, 2.0F, kLime, "BEST WEAPON");
    addMetric(frame, 596.0F, 290.0F, "NAME", accountStats.bestWeapon.displayName);
    addMetric(frame, 596.0F, 324.0F, "ELIMS", std::to_string(accountStats.bestWeapon.eliminations));
    addMetric(frame, 596.0F, 358.0F, "ACCURACY", percent(player::weaponAccuracy(accountStats.bestWeapon)));
    addText(frame, 596.0F, 410.0F, 2.0F, kMuted, "BEST OPERATOR  " + accountStats.bestOperator.displayName);
}

void renderMainMenuShell(
    novacore::render::RenderFrameInfo& frame,
    MenuTab tab,
    std::size_t selectedIndex,
    bool graphicsPage,
    const weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments,
    const weapons::AttachmentBuildSummary& attachmentSummary,
    const player::AccountStats& accountStats, const dev::GreyboxWorld* prototype, bool aurelia,
    const std::vector<net::local::Listing>& servers, const ServerList& list) {
    addRect(frame,0,0,1280,70,{.007F,.010F,.014F,.965F});
    addLine(frame,0,70,1280,70,kEdge);
    if (tab!=MenuTab::Play && tab!=MenuTab::Character) addRect(frame,0,71,1280,589,{.008F,.012F,.022F,.72F});
    novacore::render::DebugRect edgeWash{0, 0, 330, 69, {.22F, .36F, .012F, .60F}};
    edgeWash.surface = novacore::render::UiSurface::HorizontalGradient;
    edgeWash.endColor = {.06F,.12F,0,0};
    frame.debugRects.push_back(edgeWash);
    if (tab == MenuTab::Play || tab == MenuTab::Character) {
        novacore::render::DebugRect scrim{0, 71, 490, 592, {.005F,.008F,.015F,.61F}};
        scrim.surface = novacore::render::UiSurface::HorizontalGradient;
        scrim.endColor = {0,0,0,0};
        frame.debugRects.push_back(scrim);
    }
    addTopTabs(frame,tab);
    glass(frame,{977,20,252,36},kInk,kEdge,5);
    addText(frame,1026,31,1.45F,kIvory,shortId(accountStats.accountName,17));
    addText(frame,1160,32,1.28F,kLime,"LV  "+std::to_string(accountStats.level));
    constexpr std::array headings{"NEMISIS","MULTIPLAYER","WEAPON LOADOUT","OPERATOR","SETTINGS","ACCOUNT"};
    addText(frame,56,105,1.36F,kMuted,tab==MenuTab::Play?"P R O J E C T":"P R O J E C T    N E M I S I S");
    addText(frame,54,132,tab==MenuTab::Play?6.75F:4.7F,kIvory,headings[static_cast<std::size_t>(tab)]);
    if (tab==MenuTab::Play) {
        for (int i=0;i<3;++i) {
            const float x=365+i*13.F;
            for (int j=0;j<4;++j) addLine(frame,x+j,181,x+17+j,145,kLime);
        }
    }
    addRect(frame,0,663,1280,57,{.008F,.010F,.016F,.925F});
    addLine(frame,0,663,1280,663,kEdge);
    addText(frame,56,683,1.42F,kMuted,list.open?"Ctrl + V     Paste":"Q / E   or   LB / RB     Tabs");
    if (tab != MenuTab::Settings || graphicsPage || selectedIndex != kAimAssistSetting)
        addText(frame,322,683,1.42F,kMuted,list.open?"Enter / A     Connect":"Enter / A     Select");
    addText(frame,548,683,1.42F,kMuted,"Esc / B     Back");


    switch (tab) {
    case MenuTab::Play:
        renderPlayTab(frame, selectedIndex, attachmentSummary, prototype, aurelia);
        break;
    case MenuTab::Gamemodes:
        if (list.open) renderServerList(frame,list);
        else {
            const bool browsing=selectedIndex==3+servers.size();
            renderGamemodesTab(frame, selectedIndex, servers);
            addSelectableRow(frame,kServerList.x,kServerList.y,kServerList.width,"Server List","IP  /  SAVED SERVERS",browsing);
        }
        break;
    case MenuTab::Loadout:
        renderLoadoutTab(frame, selectedIndex, loadout, attachments, attachmentSummary);
        break;
    case MenuTab::Character:
        renderCharacterTab(frame, selectedIndex, attachmentSummary);
        break;
    case MenuTab::Settings:
        break;
    case MenuTab::Account:
        renderAccountTab(frame, selectedIndex, accountStats);
        break;
    }
}

void renderLoadingScreen(
    novacore::render::RenderFrameInfo& frame,
    GameScreen target,
    float progress,
    const weapons::AttachmentBuildSummary& attachmentSummary, const dev::GreyboxWorld* prototype, bool aurelia) {
    const auto destination = target == GameScreen::OuterFacility ? (aurelia ? std::string("Aurelia") : (prototype ? std::string(prototype->prototype->title) : "Outer Facility")) :
        target == GameScreen::DevRange ? "Firing Range" : "Match preview";
    addRect(frame,0,0,1280,720,{.008F,.012F,.02F,.85F});
    glass(frame,{58,120,745,404},{.056F,.041F,.10F,.86F},kEdge,10);
    if (target == GameScreen::OuterFacility && aurelia) {
        addRect(frame, 70, 132, 721, 298, kInk);
        addRect(frame, 70, 430, 721, 2, kLime);
        addRect(frame, 70, 432, 721, 80, kInk);
        addText(frame, 88, 451, 1.35F, kLime, "AURELIA / PARK");
        addText(frame, 88, 477, 2.2F, kIvory, "Solo exploration");
        addText(frame, 475, 483, 1.45F, kMuted, "Market square   /   Park   /   Arcades");
    } else if (target == GameScreen::OuterFacility || target == GameScreen::DevRange) {
        renderDeploymentPlan(frame,target==GameScreen::DevRange,{82,147,697,350},prototype);
    }
    glass(frame,{819,120,405,404});
    addText(frame,845,153,1.46F,kLime,"MISSION DEPLOYMENT");
    addText(frame,844,200,3.8F,kIvory,destination);
    addLine(frame,845,269,1195,269,kEdge);
    addText(frame,845,304,1.4F,kMuted,"EQUIPPED");
    addText(frame,844,340,2.4F,kIvory,attachmentSummary.effectiveWeapon.displayName);
    addText(frame,845,391,1.72F,kMuted,std::string(weaponClassName(attachmentSummary.effectiveWeapon.weaponClass)));
    glass(frame,{58,546,1166,87});
    addText(frame,81,565,1.55F,kMuted,"DEPLOYING");
    addText(frame,1134,563,1.85F,kIvory,percent(progress));
    addProgress(frame,{81,603,1117,6},progress,kEdge,kLime);
    addText(frame,60,667,1.55F,kMuted,"Esc / B    Cancel");
}

#include "menu/GameOverlays.inl"

} // namespace

void fitInterfaceCanvas(novacore::render::RenderFrameInfo& frame,
    const novacore::render::RenderBackendFrameStats& backend, std::size_t firstRect,
    std::size_t firstLine, std::size_t firstText, float textScale) {
    const auto layout = makeHudLayout(backend, {});
    if (layout.scale == 1.0F && layout.originX == 0.0F && layout.originY == 0.0F && textScale == 1.0F) return;
    for (auto& rect : std::span(frame.debugRects).subspan(firstRect)) {
        rect.x = hudX(layout, rect.x);
        rect.y = hudY(layout, rect.y);
        rect.width *= layout.scale;
        rect.height *= layout.scale;
    }
    for (auto& line : std::span(frame.debugLines).subspan(firstLine)) {
        line.x0 = hudX(layout, line.x0);
        line.x1 = hudX(layout, line.x1);
        line.y0 = hudY(layout, line.y0);
        line.y1 = hudY(layout, line.y1);
    }
    for (auto& text : std::span(frame.debugTexts).subspan(firstText)) {
        text.x = hudX(layout, text.x);
        text.y = hudY(layout, text.y);
        text.scale *= layout.scale * textScale;
    }
}

void GameMenu::update(const novacore::platform::InputActionMap& actions) {
    settings::GameSettings settings;
    weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    auto loadout = weapons::defaultPrototypeLoadout();
    update(actions, settings, loadout, attachments, {});
}

void GameMenu::update(
    const novacore::platform::InputActionMap& actions,
    settings::GameSettings& settings,
    weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments) {
    update(actions, settings, loadout, attachments, {});
}

void GameMenu::update(
    const novacore::platform::InputActionMap& actions,
    settings::GameSettings& settings,
    weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments,
    MenuPointerState pointer, bool allowTrainingPause) {
    // Keep tracking the pointer while the menu is closed. Only movement on a
    // visible menu should transfer restored keyboard or controller focus.
    const bool pointerMoved = previousPointer_.available &&
        (pointer.x != previousPointer_.x || pointer.y != previousPointer_.y);
    previousPointer_ = pointer;
    if (serverList_.open) {
        updateServerList(actions,pointer);
        return;
    }
    if (!pointer.available || !pointer.primaryDown || pointer.primaryPressed || tab_!=MenuTab::Settings) activeSlider_=-1;
    if (trainingPaused()) {
        updateTrainingPause(actions, settings, loadout, attachments, pointer, pointerMoved);
        return;
    }
    const bool localRange = gameplayActive();
    if (localRange && pressed(actions, input::actions::TrainingPause)) {
        pausePage_ = PausePage::Actions;
        pauseReturnToLobby_ = allowTrainingPause;
        selectedIndex_ = 0;
        return;
    }
    if (pressed(actions, input::actions::ToggleDebug)) {
        debugOverlayEnabled_ = !debugOverlayEnabled_;
    }
    if (debugOverlayEnabled_ && pressed(actions, input::actions::DebugNextPage)) {
        cycleDebugPage();
    }

    if (screen_ == GameScreen::Loading) {
        if (pressed(actions, input::actions::MenuBack) || pressed(actions, input::actions::SelectMainMenu)) {
            setScreen(GameScreen::MainMenu);
        }
        return;
    }

    if (pressed(actions, input::actions::SelectDevRange)) {
        startLoading(GameScreen::DevRange);
        return;
    }
    if (pressed(actions, input::actions::SelectTdm)) {
        startLoading(GameScreen::TeamDeathmatch);
        return;
    }
    if (pressed(actions, input::actions::SelectControl)) {
        startLoading(GameScreen::Control);
        return;
    }

    if (screen_ != GameScreen::MainMenu) {
        if (!localRange && (pressed(actions, input::actions::MenuBack) || pressed(actions, input::actions::TrainingPause) || pressed(actions, input::actions::SelectMainMenu))) {
            setScreen(GameScreen::MainMenu);
        }
        return;
    }

    if (tab_ != MenuTab::Play && pressed(actions, input::actions::MenuBack)) {
        if (graphicsSettingsOpen_) showGraphicsSettings(false);
        else setTab(MenuTab::Play);
        return;
    }
    if (tab_ == MenuTab::Settings && pointer.wheel != 0.0F) adjustSelection(pointer.wheel > 0.0F ? -1 : 1);
    if (pressed(actions, input::actions::MenuDown)) {
        adjustSelection(1);
    }
    if (pressed(actions, input::actions::MenuUp)) {
        adjustSelection(-1);
    }

    const bool previousTab = pressed(actions, input::actions::MenuPrevTab);
    const bool nextTab = pressed(actions, input::actions::MenuNextTab);
    if (previousTab || nextTab) {
        const int direction = nextTab ? 1 : -1;
        const auto current = static_cast<int>(std::distance(kTabs.begin(), std::find(kTabs.begin(), kTabs.end(), tab_)));
        const int next = (current + direction + static_cast<int>(kTabs.size())) % static_cast<int>(kTabs.size());
        setTab(kTabs[static_cast<std::size_t>(next)]);
        return;
    }

    const bool left = pressed(actions, input::actions::MenuLeft);
    const bool right = pressed(actions, input::actions::MenuRight);
    if (left || right) {
        const int direction = right ? 1 : -1;
        if (tab_ == MenuTab::Play && selectedIndex_ == 0) {
            cyclePrototype(direction);
        } else if (tab_ == MenuTab::Settings || tab_ == MenuTab::Loadout) {
            adjustCurrentValue(direction, settings, loadout, attachments);
        } else {
            const auto current = static_cast<int>(std::distance(kTabs.begin(), std::find(kTabs.begin(), kTabs.end(), tab_)));
            const int next = (current + direction + static_cast<int>(kTabs.size())) % static_cast<int>(kTabs.size());
            setTab(kTabs[static_cast<std::size_t>(next)]);
        }
    }

    if (pressed(actions, input::actions::MenuConfirm)) {
        activateSelection(settings, loadout, attachments);
    }

    if (screen_ == GameScreen::MainMenu && pointer.available && (pointerMoved || pointer.primaryPressed) && (pointer.wheel == 0.0F || pointer.primaryPressed)) {
        updatePointer(pointer, settings, loadout, attachments);
    }
}

void GameMenu::updateFrame(double deltaSeconds, bool playableResourcesReady) {
    // Eased 90 ms focus cue. Input always uses the final hit boxes.
    constexpr float focusDuration = 0.09F;
    const auto dt = std::isfinite(deltaSeconds) ? static_cast<float>(std::clamp(deltaSeconds, 0.0, .1)) : 0.0F;
    if (previousFocus_ != selectedIndex_ || previousTab_ != tab_ || previousPause_ != pausePage_) {
        previousFocus_ = selectedIndex_;
        previousTab_ = tab_;
        previousPause_ = pausePage_;
        focusAge_ = 0;
    }
    focusAge_ = std::min(1.0F, focusAge_ + dt / focusDuration);
    tabPosition_ += (static_cast<float>(tab_) - tabPosition_) * (1.0F - std::exp(-26.0F * dt));
    uiClock_ = std::fmod(uiClock_ + static_cast<float>(std::clamp(deltaSeconds, 0.0, 0.1)), 1000.0F);
    if (screen_ != GameScreen::Loading) {
        return;
    }

    const float ceiling = loadingPlayableMap() && !playableResourcesReady ? 0.95F : 1.0F;
    loadingProgress_ = std::min(ceiling, loadingProgress_ + static_cast<float>(std::max(0.0, deltaSeconds) * 1.75));
    if (loadingProgress_ >= 1.0F) {
        setScreen(loadingTarget_);
    }
}

void GameMenu::showMainMenu(MenuTab tab) {
    setTab(tab);
    setScreen(GameScreen::MainMenu);
}

void GameMenu::showLoadingScreen(GameScreen target, float progress) {
    loadingTarget_ = target;
    loadingProgress_ = std::clamp(progress, 0.0F, 1.0F);
    setScreen(GameScreen::Loading);
}

void GameMenu::showDevRange() {
    setScreen(GameScreen::DevRange);
}

void GameMenu::selectPrototype(const dev::PrototypeMap* map) {
    aureliaSelected_ = false;
    prototypePreview_ = map ? dev::loadPrototypeWorld(*map) : dev::GreyboxWorld{};
}

void GameMenu::selectAurelia() {
    prototypePreview_ = {};
    aureliaSelected_ = true;
}

void GameMenu::setMatchWorld(const dev::GreyboxWorld& world) {
    aureliaSelected_ = world.authored && world.id == "aurelia-study";
    prototypePreview_ = world.prototype ? world : dev::GreyboxWorld{};
}

void GameMenu::cyclePrototype(int direction) {
    const int size = static_cast<int>(dev::kPrototypeMaps.size()) + 2;
    const int current = aureliaSelected_ ? size - 1 : deploymentMapIndex(prototypePreview_.prototype);
    const int next = (current + direction + size) % size;
    if (next == size - 1) selectAurelia();
    else selectPrototype(next == 0 ? nullptr : &dev::kPrototypeMaps[static_cast<std::size_t>(next - 1)]);
}

void GameMenu::showOuterFacility() {
    setScreen(GameScreen::OuterFacility);
}

void GameMenu::showTeamDeathmatch() {
    setScreen(GameScreen::TeamDeathmatch);
}

void GameMenu::showControl() {
    setScreen(GameScreen::Control);
}

void GameMenu::appendRenderCommands(
    novacore::render::RenderFrameInfo& frame,
    const nemisis::dev::DevSandboxSample& sample,
    const nemisis::dev::GreyboxWorld& greyboxWorld,
    std::string_view rendererBackend,
    std::string_view vulkanSummary,
    std::size_t queuedAssets,
    const nemisis::assets::DevAssetBindingSummary& assetSummary,
    const novacore::render::MeshResourceStats& meshStats,
    const novacore::render::RenderBackendFrameStats& backendFrameStats,
    const nemisis::dev::DevRangeRenderSceneStats& sceneStats,
    const settings::GameSettings& settings,
    const weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments,
    const weapons::AttachmentBuildSummary& attachmentSummary,
    const player::AccountStats& accountStats,
    float physicalSightWeight,
    bool navigationVisible, bool debugOnly) const {
#if defined(NOVACORE_RENDER_HAS_UI_SURFACES)
    frame.menuBackdropBlur = (trainingPaused() || (screen_ == GameScreen::MainMenu && tab_ == MenuTab::Settings)) ? 0.8F : 0.0F;
#endif
    const auto layout = makeHudLayout(backendFrameStats, settings);
    const auto drawDiagnostics = [&] {
        if (!debugOverlayEnabled_ || !gameplayActive()) return;
        auto diagnostics = layout;
        // The match HUD is composed separately and has no solo map badge.
        if (!debugOnly) {
            const float headerHeight = (greyboxWorld.authored || greyboxWorld.prototype)
                ? kMapBadgeHeight : (screen_ == GameScreen::OuterFacility ? kFacilityObjectiveHeight : kDrillHeight);
            diagnostics.safeInsetY += headerHeight + 8.F;
        }
        const auto location = greyboxWorld.authored
            ? (greyboxWorld.id == "aurelia-study" ? std::string("Aurelia") : shortId(greyboxWorld.id, 12))
            : std::string(screenName());
        renderDebugOverlay(frame, framePacing_, debugPage_, debugPageName(), location, sample, rendererBackend,
            vulkanSummary, queuedAssets, assetSummary, meshStats, backendFrameStats, sceneStats, diagnostics);
    };
    if (debugOnly) {
        drawDiagnostics();
        return;
    }
    addRect(frame, 0.0F, 0.0F, layout.screenWidth, layout.screenHeight, {0.0F, 0.0F, 0.0F, 0.05F});

    const auto firstRect = frame.debugRects.size();
    const auto firstLine = frame.debugLines.size();
    const auto firstText = frame.debugTexts.size();
    if (screen_ == GameScreen::Loading) {
        renderLoadingScreen(frame, loadingTarget_, loadingProgress_, attachmentSummary, prototypePreview(), aureliaSelected_);
    } else if (screen_ == GameScreen::MainMenu) {
        renderMainMenuShell(frame, tab_, selectedIndex_, graphicsSettingsOpen_, loadout, attachments, attachmentSummary, accountStats, prototypePreview(), aureliaSelected_, localServers_, serverList_);
        if (tab_ == MenuTab::Play && (!frame.camera3D.enabled || frame.worldMeshes.empty())) {
            addText(frame, 509, 635, 1.16F, kMuted, "PREPARING LOBBY");
            const float phase = settings.video.reducedMotion ? 0.6F : 0.35F + 0.3F * std::sin(uiClock_ * 3.0F);
            for (int i = 0; i < 5; ++i)
                addRect(frame, 630.F + i * 13.F, 638, 8, 3, {0.72F, 0.95F, 0.12F, phase});
        }
        if (!settings.video.reducedMotion) {
            const auto focused = tabRect(static_cast<std::size_t>(tab_));
            const float shimmer = 0.35F + 0.25F * std::sin(uiClock_ * 2.4F);
            addRect(frame, tabRect(0).x + tabPosition_ * 142.0F, focused.y + focused.height + 8,
                    focused.width, 3, {0.61F, 0.94F, 0.025F, shimmer + .35F});
        }
        if (tab_ == MenuTab::Gamemodes && matchError_ == MatchError::DuelServer) {
            addText(frame, 68, 468, 1.5F, palette::Warning, matchHost_=="127.0.0.1"
                ? "Local server unavailable. Start the server and join again."
                : "Server unavailable. Check the IP, port and host.");
        } else if (tab_ == MenuTab::Play && matchError_) {
            glass(frame, {56, 628, 432, 28}, kInk, kEdge, 3);
            addText(frame, 66, 636, 1.4F, palette::Warning, *matchError_ == MatchError::Geometry
                ? "GPU mesh upload failed. Check the game log."
                : *matchError_ == MatchError::AureliaLoad
                ? "Aurelia could not load. Check the game log."
                : (*matchError_ == MatchError::PrivateSpawn ? "Team spawn blocked. Check the map in Studio."
                   : "Private match failed. Check the game log."));
        }
    } else if (trainingPaused()) {
        appendTrainingPause(frame);
    } else if (gameplayActive()) {
        renderDevRangeHud(frame, sample, attachmentSummary, settings, layout, screen_ == GameScreen::OuterFacility,
                          greyboxWorld, physicalSightWeight, navigationVisible && !debugOverlayEnabled_);
    } else {
        renderPlaceholderMode(frame, screen_);
    }
    if ((screen_ == GameScreen::MainMenu && tab_ == MenuTab::Settings) || pausePage_ == PausePage::Settings) {
        renderSettingsTab(frame, selectedIndex_, settings, graphicsSettingsOpen_, vulkanGraphicsAvailable_, backendFrameStats);
    }

    if (!serverList_.open && !settings.video.reducedMotion && focusAge_ < 1.F &&
        (screen_ == GameScreen::MainMenu || trainingPaused())) {
        const auto focus = pausePage_ == PausePage::Actions
            ? UiRect{98, 287 + 64.0F * static_cast<float>(selectedIndex_), 402, 52}
            : graphicsSettingsOpen_ ? graphicsSettingRect(selectedIndex_, selectedIndex_)
            : tab_==MenuTab::Gamemodes && selectedIndex_==3+localServers_.size()
                ? kServerList : menuRowRect(tab_, selectedIndex_);
        if (focus.width > 0) {
            const float eased = 1.F - (1.F - focusAge_) * (1.F - focusAge_);
            addRect(frame, focus.x, focus.y + 2, focus.width * eased, 2, {0.7F, 1, .06F, 1 - eased});
        }
    }
    if (!gameplayActive()) {
        fitInterfaceCanvas(frame, backendFrameStats, firstRect, firstLine, firstText);
    }
    drawDiagnostics();
}

GameScreen GameMenu::screen() const {
    return screen_;
}

MenuTab GameMenu::tab() const {
    return tab_;
}

bool GameMenu::gameplayActive() const {
    return !trainingPaused() && (screen_ == GameScreen::DevRange || screen_ == GameScreen::OuterFacility);
}

bool GameMenu::loadingPlayableMap() const {
    return screen_ == GameScreen::Loading &&
        (loadingTarget_ == GameScreen::DevRange || loadingTarget_ == GameScreen::OuterFacility);
}

bool GameMenu::debugOverlayEnabled() const {
    return debugOverlayEnabled_;
}

DebugPage GameMenu::debugPage() const {
    return debugPage_;
}

float GameMenu::loadingProgress() const {
    return loadingProgress_;
}

float GameMenu::operatorPreviewYaw() const {
    return screen_ == GameScreen::MainMenu && tab_ == MenuTab::Character && selectedIndex_ < inspectionAngles.size()
        ? inspectionAngles[selectedIndex_] : 0.F;
}

std::size_t GameMenu::selectedIndex() const {
    return selectedIndex_;
}

weapons::AttachmentSlot GameMenu::selectedAttachmentSlot() const {
    if (selectedIndex_ == 0U) {
        return weapons::AttachmentSlot::Optic;
    }
    return static_cast<weapons::AttachmentSlot>(
        std::min<std::size_t>(selectedIndex_ - 1U, weapons::kAttachmentSlotCount - 1U));
}

std::string GameMenu::title() const {
    std::string title = "Nemisis - " + std::string(screenName());
    if (trainingPaused()) {
        title += pausePage_ == PausePage::Settings ? " / Pause / Settings" : " / Pause";
    }
    if (screen_ == GameScreen::MainMenu) {
        title += " / ";
        title += tabName();
    }
    if (debugOverlayEnabled_) {
        title += " [Debug: ";
        title += debugPageName();
        title += "]";
    }
    return title;
}

std::string_view GameMenu::screenName() const {
    switch (screen_) {
    case GameScreen::MainMenu:
        return "Main Menu";
    case GameScreen::Loading:
        return "Loading";
    case GameScreen::OuterFacility:
        return aureliaSelected_ ? "Aurelia" : (prototypePreview_.prototype ? prototypePreview_.prototype->title : "Outer Facility");
    case GameScreen::DevRange:
        return "Dev Range";
    case GameScreen::TeamDeathmatch:
        return "Team Deathmatch";
    case GameScreen::Control:
        return "Control";
    }
    return "Unknown";
}

std::string_view GameMenu::tabName() const {
    switch (tab_) {
    case MenuTab::Play:
        return "Play";
    case MenuTab::Gamemodes:
        return "Gamemodes";
    case MenuTab::Loadout:
        return "Loadout";
    case MenuTab::Character:
        return "Character";
    case MenuTab::Settings:
        return "Settings";
    case MenuTab::Account:
        return "Account";
    }
    return "Unknown";
}

std::string_view GameMenu::debugPageName() const {
    switch (debugPage_) {
    case DebugPage::Gameplay:
        return "Gameplay";
    case DebugPage::Network:
        return "Network";
    case DebugPage::Rendering:
        return "Rendering";
    case DebugPage::Assets:
        return "Assets";
    }
    return "Unknown";
}

std::array<float, 4> GameMenu::clearColor() const {
    switch (screen_) {
    case GameScreen::MainMenu:
        return {0.016F, 0.024F, 0.028F, 1.0F};
    case GameScreen::Loading:
        return {0.005F, 0.012F, 0.014F, 1.0F};
    case GameScreen::OuterFacility:
    case GameScreen::DevRange:
        return {0.028F, 0.040F, 0.052F, 1.0F};
    case GameScreen::TeamDeathmatch:
        return {0.035F, 0.025F, 0.022F, 1.0F};
    case GameScreen::Control:
        return {0.020F, 0.030F, 0.045F, 1.0F};
    }
    return {0.018F, 0.030F, 0.035F, 1.0F};
}

void GameMenu::activateSelection(
    settings::GameSettings& settings,
    weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments) {
    switch (tab_) {
    case MenuTab::Play:
        if (selectedIndex_ == 0U) {
            startLoading(GameScreen::OuterFacility);
        } else if (selectedIndex_ == 1U) {
            startLoading(GameScreen::DevRange);
        } else if (selectedIndex_ == 2U) {
            setTab(MenuTab::Loadout);
        } else if (selectedIndex_ == 3U) {
            if (!prototypePreview_.prototype || prototypePreview_.prototype->slug != "helion") {
                const auto nysa = std::ranges::find(dev::kPrototypeMaps, "nysa", &dev::PrototypeMap::slug);
                selectPrototype(&*nysa);
            }
            privateMatchRequested_ = true;
            startLoading(GameScreen::OuterFacility);
        } else {
            if (selectedIndex_==4) setTab(MenuTab::Settings);
            else quitRequested_ = true;
        }
        break;
    case MenuTab::Gamemodes:
        if (selectedIndex_==3+localServers_.size()) {
            matchError_.reset();
            serverList_.open=true;
            serverList_.notice.clear();
            serverList_.selected=!serverList_.input.empty();
            return;
        }
        if (selectedIndex_ == 0U || selectedIndex_ >= 3U) {
            matchHost_="127.0.0.1";
            serverRound_ = 0;
            if (selectedIndex_ >= 3U) {
                if (selectedIndex_ - 3 >= localServers_.size()) return;
                const auto& server = localServers_[selectedIndex_ - 3];
                if (!server.open()) return;
                localServerPort_ = static_cast<std::uint16_t>(server.port);
                serverRound_ = server.round;
            } else {
                localServerPort_ = 27015;
            }
            selectPrototype(nullptr);
            localDuelRequested_ = true;
            startLoading(GameScreen::OuterFacility);
        } else {
            startLoading(selectedIndex_ == 1U ? GameScreen::TeamDeathmatch : GameScreen::Control);
        }
        break;
    case MenuTab::Loadout:
    case MenuTab::Settings:
        adjustCurrentValue(1, settings, loadout, attachments);
        break;
    case MenuTab::Character:
        break;
    case MenuTab::Account:
        break;
    }
}

void GameMenu::setScreen(GameScreen screen) {
    serverList_.close();
    matchError_.reset();
    pausePage_ = PausePage::Closed;
    graphicsSettingsOpen_ = false;
    activeSlider_=-1;
    screen_ = screen;
    if (screen_ == GameScreen::MainMenu) {
        loadingProgress_ = 0.0F;
    }
}

void GameMenu::updateServerList(const novacore::platform::InputActionMap& actions, MenuPointerState pointer) {
    auto& list=serverList_;
    const auto hit=[&](UiRect rect){return pointer.primaryPressed && pointerInside(pointer,rect);};
    if (pressed(actions,input::actions::MenuBack) || hit(kBackServers)) {
        list.close();
        return;
    }
    if (hit(kRefreshServers)) { list.poll(true); return; }
    if (hit(kPaste)) { list.pasteRequested=true; return; }
    if (hit(kAddress)) { list.selected=!list.input.empty(); return; }
    if (hit(kAddServer)) { list.add(); return; }
    bool connect=hit(kConnect) || pressed(actions,input::actions::MenuConfirm);
    for (std::size_t i=0;i<list.saved.size();++i) {
        if (hit(forgetAddress(i))) { list.remove(i); return; }
        if (hit(savedAddress(i))) {
            list.input=list.saved[i];
            list.selected=true;
            list.notice.clear();
            connect=true;
            break;
        }
    }
    if (!connect || list.pasteRequested) return;
    if (const auto endpoint=list.joinTarget()) {
        matchHost_=endpoint->host();
        localServerPort_=endpoint->port;
        serverRound_=list.joinRound;
        selectPrototype(nullptr);
        localDuelRequested_=true;
        startLoading(GameScreen::OuterFacility);
    }
}

void GameMenu::refreshLocalServers(const std::filesystem::path& root) {
    if (screen_ != GameScreen::MainMenu || tab_ != MenuTab::Gamemodes) return;
    const auto now = std::chrono::steady_clock::now();
    if (serverList_.open) {
        serverList_.load(root.empty()?net::local::directory():root);
        serverList_.poll(false,now);
        return;
    }
    if (now < nextLocalPoll_) return;
    nextLocalPoll_ = now + std::chrono::milliseconds(600);
    const auto directory=root.empty()?net::local::directory():root;
    serverList_.load(directory);
    auto rows = net::local::discover(directory);
    if (selectedIndex_==3+localServers_.size()) selectedIndex_=3+rows.size();
    else if (selectedIndex_ >= 3 && selectedIndex_ - 3 < localServers_.size()) {
        const auto& id = localServers_[selectedIndex_ - 3].id;
        const auto found = std::ranges::find(rows, id, &net::local::Listing::id);
        selectedIndex_ = found == rows.end() ? 0 : 3 + static_cast<std::size_t>(found - rows.begin());
    }
    localServers_ = std::move(rows);
}

bool GameMenu::consumeLocalDuelRequest() {
    return std::exchange(localDuelRequested_, false);
}

bool GameMenu::consumePrivateMatchRequest() {
    return std::exchange(privateMatchRequested_, false);
}

void GameMenu::showAureliaLoadError() {
    selectAurelia();
    showMatchError(MatchError::AureliaLoad);
}

void GameMenu::showDuelConnectionError() {
    showMatchError(MatchError::DuelServer);
}

void GameMenu::showMatchError(MatchError error) {
    const bool duel = error == MatchError::DuelServer;
    showMainMenu(duel ? MenuTab::Gamemodes : MenuTab::Play);
    selectedIndex_ = duel || error == MatchError::AureliaLoad ? 0U : 3U;
    matchError_ = error;
}

void GameMenu::startLoading(GameScreen target) {
    showLoadingScreen(target);
}

void GameMenu::setTab(MenuTab tab) {
    serverList_.close();
    matchError_.reset();
    activeSlider_=-1;
    graphicsSettingsOpen_ = false;
    tab_ = tab;
    selectedIndex_ = 0U;
}

void GameMenu::showGraphicsSettings(bool show) {
    activeSlider_ = -1;
    graphicsSettingsOpen_ = show;
    selectedIndex_ = show ? 0 : kGraphicsPageSetting;
}

void GameMenu::adjustSelection(int delta) {
    const auto count = itemCountForTab();
    if (count == 0U) {
        selectedIndex_ = 0U;
        return;
    }

    const auto current = static_cast<int>(selectedIndex_);
    const auto next = (current + delta + static_cast<int>(count)) % static_cast<int>(count);
    selectedIndex_ = static_cast<std::size_t>(next);
}

void GameMenu::adjustCurrentValue(
    int direction,
    settings::GameSettings& settings,
    weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments) {
    if (tab_ == MenuTab::Settings) {
        if (graphicsSettingsOpen_) {
            if (!vulkanGraphicsAvailable_ || selectedIndex_ >= kGraphicsEntries.size()) return;
            const auto& entry = kGraphicsEntries[selectedIndex_];
            if (!entry.adjustable) return;

            auto& video = settings.video;
            switch (entry.setting) {
            case GraphicsSetting::Shadows:
                video.shadowMethod = cycleChoice(settings::kShadowMethods, video.shadowMethod, direction);
                break;
            case GraphicsSetting::ShadowResolution:
                video.shadowResolution = cycleChoice(settings::kShadowResolutions, video.shadowResolution, direction);
                break;
            case GraphicsSetting::AntiAliasing: {
                const auto mode = cycleChoice(std::array{0U, 1U, 2U, 3U}, aaMode(video), direction);
                video.fxaaEnabled = (mode & 1U) != 0;
                video.temporalEnabled = (mode & 2U) != 0;
                if (video.temporalEnabled && video.worldQuality == settings::WorldQuality::Standard)
                    video.worldQuality = settings::WorldQuality::Balanced;
                break;
            }
            case GraphicsSetting::ImageBudget:
                video.materialImageBudgetMiB = cycleChoice(settings::kMaterialImageBudgetsMiB, video.materialImageBudgetMiB, direction);
                break;
            case GraphicsSetting::Anisotropy:
                video.materialAnisotropy = cycleChoice(settings::kMaterialAnisotropyLevels, video.materialAnisotropy, direction);
                break;
            case GraphicsSetting::Bloom: video.bloomEnabled = !video.bloomEnabled; break;
            case GraphicsSetting::FrustumCulling: video.frustumCullingEnabled = !video.frustumCullingEnabled; break;
            case GraphicsSetting::MeshRangeCulling: video.meshRangeCullingEnabled = !video.meshRangeCullingEnabled; break;
            case GraphicsSetting::SkyReflections: video.skyReflectionsEnabled = !video.skyReflectionsEnabled; break;
            case GraphicsSetting::TrainingFog: video.trainingFogEnabled = !video.trainingFogEnabled; break;
            case GraphicsSetting::LocalIrradiance:
                video.localIrradianceEnabled = !video.localIrradianceEnabled;
                break;
            case GraphicsSetting::ShadowCascades:
                video.shadowCascades = cycleChoice(settings::kShadowCascades, video.shadowCascades, direction);
                break;
            case GraphicsSetting::SunContact:
                video.sunContactQuality = cycleChoice(settings::kSunContactLevels, video.sunContactQuality, direction);
                break;
            case GraphicsSetting::RayContact:
                video.rayContactMode = cycleChoice(settings::kRayContactModes, video.rayContactMode, direction);
                break;
            case GraphicsSetting::Detail:
                video.detailPercent = cycleChoice(settings::kDetailLevels, video.detailPercent, direction);
                break;
            case GraphicsSetting::FogLighting: video.localMistEnabled = !video.localMistEnabled; break;
            case GraphicsSetting::TrainingAtmosphere: video.atmosphericEffectsEnabled = !video.atmosphericEffectsEnabled; break;
            case GraphicsSetting::Gtao: video.gtaoEnabled = !video.gtaoEnabled; break;
            case GraphicsSetting::ScreenReflections: video.ssrEnabled = !video.ssrEnabled; break;
            case GraphicsSetting::ReduceMotion: video.reducedMotion = !video.reducedMotion; break;
            case GraphicsSetting::PipelinedUploads:
                video.pipelinedMaterialUploads = !video.pipelinedMaterialUploads;
                break;
            case GraphicsSetting::IndirectLight: video.indirectLightEnabled = !video.indirectLightEnabled; break;
            case GraphicsSetting::Preset:
                settings::applyGraphicsPreset(video,
                    cycleChoice(settings::kGraphicsPresets, settings::graphicsPreset(video), direction));
                break;
            case GraphicsSetting::HdrScale:
                video.hdrScalePercent = cycleChoice(settings::kHdrScalePercents, video.hdrScalePercent, direction);
                break;
            case GraphicsSetting::ShadowDistance:
                video.shadowDistanceMeters = cycleChoice(settings::kShadowDistances, video.shadowDistanceMeters, direction);
                break;
            case GraphicsSetting::WorldQuality:
                video.worldQuality = cycleChoice(settings::kWorldQualityLevels, video.worldQuality, direction);
                break;
            }
            return;
        }
        switch (selectedIndex_) {
        case 0:
            settings::adjustMouseSensitivity(settings, 0.05F * static_cast<float>(direction));
            break;
        case 1:
            settings::adjustControllerSensitivity(settings, 0.05F * static_cast<float>(direction));
            break;
        case 2:
            settings::adjustHudScale(settings, 0.05F * static_cast<float>(direction));
            break;
        case 4:
            settings::toggleDamageNumbers(settings);
            break;
        case 5:
            settings.gameplay.showHitMarkers = !settings.gameplay.showHitMarkers;
            break;
        case 6:
            settings.gameplay.screenShakeScale = std::clamp(
                settings.gameplay.screenShakeScale + 0.1F * static_cast<float>(direction), 0.0F, 2.0F);
            break;
        case kGraphicsPageSetting:
            showGraphicsSettings(true);
            break;
        case kHudSafeAreaSetting:
            settings.video.menuSafeArea = std::clamp(settings.video.menuSafeArea + .01F * direction, .80F, 1.F);
            break;
        default:
            break;
        }
        return;
    }

    if (tab_ != MenuTab::Loadout) {
        return;
    }

    if (selectedIndex_ == 0U) {
        auto it = std::find(kArmoryWeapons.begin(), kArmoryWeapons.end(), loadout.weaponId);
        if (it == kArmoryWeapons.end()) {
            it = kArmoryWeapons.begin();
        }
        const int index = static_cast<int>(std::distance(kArmoryWeapons.begin(), it));
        const int next = (index + direction + static_cast<int>(kArmoryWeapons.size())) % static_cast<int>(kArmoryWeapons.size());
        loadout.weaponId = std::string(kArmoryWeapons[static_cast<std::size_t>(next)]);
        return;
    }

    const auto slot = selectedAttachmentSlot();
    const auto slotAttachments = attachments.attachmentsForSlot(slot);
    if (slotAttachments.empty()) {
        return;
    }

    const auto currentId = weapons::selectedAttachmentId(loadout, slot);
    auto it = std::find_if(slotAttachments.begin(), slotAttachments.end(), [currentId](const weapons::AttachmentDefinition* attachment) {
        return attachment != nullptr && attachment->id == currentId;
    });
    if (it == slotAttachments.end()) {
        it = slotAttachments.begin();
    }

    const int index = static_cast<int>(std::distance(slotAttachments.begin(), it));
    const int next = (index + direction + static_cast<int>(slotAttachments.size())) % static_cast<int>(slotAttachments.size());
    weapons::setAttachment(loadout, slot, slotAttachments[static_cast<std::size_t>(next)]->id);
}

void GameMenu::updatePointer(
    MenuPointerState pointer,
    settings::GameSettings& settings,
    weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments) {
    for (std::size_t index = 0; !trainingPaused() && index < kTabs.size(); ++index) {
        if (!pointerInside(pointer, tabRect(index))) {
            continue;
        }
        if (pointer.primaryPressed) {
            setTab(kTabs[index]);
        }
        return;
    }

    if (tab_ == MenuTab::Play && pointer.primaryPressed && pointerInside(pointer, kPlayModes)) {
        setTab(MenuTab::Gamemodes); return;
    }
    if (tab_ == MenuTab::Play && pointer.primaryPressed && pointerInside(pointer, kPlayDuel)) {
        setTab(MenuTab::Gamemodes);
        activateSelection(settings, loadout, attachments); return;
    }
    if (tab_ == MenuTab::Play && pointer.primaryPressed && pointerInside(pointer, menuRowRect(MenuTab::Play, 0)) && pointer.x >= 1150.0F) {
        selectedIndex_ = 0;
        cyclePrototype(pointer.x < 1187.0F ? -1 : 1);
        return;
    }
    if (tab_==MenuTab::Loadout && pointer.primaryPressed) {
        for(std::size_t i=0;i<kArmoryWeapons.size();++i) if(pointerInside(pointer,armoryCard(i))) {
            loadout.weaponId=std::string(kArmoryWeapons[i]);
            selectedIndex_=0;
            return;
        }
    }
    if (tab_==MenuTab::Settings) {
        if (pointer.primaryPressed) {
            for(std::size_t i=0;i<kSettingsFirst.size();++i) if(pointerInside(pointer,categoryRect(i))) {
                showGraphicsSettings(i == 2);
                if (!graphicsSettingsOpen_) selectedIndex_ = kSettingsFirst[i];
                return;
            }
        }
        if (graphicsSettingsOpen_) {
            if (pointer.primaryPressed && pointerInside(pointer, kGraphicsBack)) {
                showGraphicsSettings(false);
                return;
            }
            if (!vulkanGraphicsAvailable_) return;
            const auto first = graphicsFirst(selectedIndex_);
            if (pointer.primaryPressed && pointerInside(pointer, kGraphicsPrevious) && first > 0) {
                selectedIndex_ = first - 1; return;
            }
            if (pointer.primaryPressed && pointerInside(pointer, kGraphicsNext) && first + kGraphicsVisible < kGraphicsEntries.size()) {
                selectedIndex_ = first + kGraphicsVisible; return;
            }
            for (std::size_t i = first; i < std::min(first + kGraphicsVisible, kGraphicsEntries.size()); ++i) {
                const auto row = graphicsSettingRect(i, selectedIndex_);
                if (!pointerInside(pointer, row)) continue;
                selectedIndex_ = i;
                if (pointer.primaryPressed) {
                    const auto previous = pointerInside(pointer, {row.x + 427, row.y + 4, 33, 29});
                    adjustCurrentValue(previous ? -1 : 1, settings, loadout, attachments);
                }
                return;
            }
            return;
        }
        if (pointer.primaryPressed) {
            for(std::size_t i=0;i<kSettingGroups.size();++i) if(isSlider(i) && pointerInside(pointer,sliderTrack(i))) {
                activeSlider_=static_cast<int>(i);
                break;
            }
        }
        if (activeSlider_>=0 && (pointer.primaryDown || pointer.primaryPressed)) {
            selectedIndex_=static_cast<std::size_t>(activeSlider_);
            const auto track=sliderTrack(selectedIndex_);
            const float t=std::clamp((pointer.x-track.x)/track.width,0.F,1.F);
            switch(selectedIndex_) {
            case 0: settings::adjustMouseSensitivity(settings,.05F+.05F*std::round(t*159)-settings.mouse.sensitivityX); break;
            case 1: settings::adjustControllerSensitivity(settings,.05F+.05F*std::round(t*159)-settings.controller.lookSensitivityX); break;
            case 2: settings::adjustHudScale(settings,.75F+.05F*std::round(t*12)-settings.video.hudScale); break;
            case 6: settings.gameplay.screenShakeScale=.1F*std::round(t*20); break;
            case kHudSafeAreaSetting: settings.video.menuSafeArea = (80.F + std::round(t * 20.F)) / 100.F; break;
            }
            return;
        }
    }
    if (tab_ == MenuTab::Gamemodes && localServers_.size() > 6 && pointer.primaryPressed &&
        pointerInside(pointer, kServerNext)) {
        const auto next = (selectedIndex_==3+localServers_.size()?0:firstServer(selectedIndex_)) + 6;
        selectedIndex_ = 3 + (next < localServers_.size() ? next : 0);
        return;
    }
    if (tab_==MenuTab::Gamemodes && pointerInside(pointer,kServerList)) {
        selectedIndex_=3+localServers_.size();
        if (pointer.primaryPressed) activateSelection(settings,loadout,attachments);
        return;
    }
    const auto itemCount = tab_==MenuTab::Gamemodes ? itemCountForTab()-1 : itemCountForTab();
    for (std::size_t index = 0; index < itemCount; ++index) {
        if (tab_ == MenuTab::Gamemodes && index >= 3 &&
            firstServer(index) != (selectedIndex_==itemCount?0:firstServer(selectedIndex_))) continue;
        if (!pointerInside(pointer, menuRowRect(tab_, index))) {
            continue;
        }
        selectedIndex_ = index;
        if (pointer.primaryPressed) {
            activateSelection(settings, loadout, attachments);
        }
        return;
    }
}

std::size_t GameMenu::itemCountForTab() const {
    switch (tab_) {
    case MenuTab::Play:
        return 6U;
    case MenuTab::Gamemodes:
        return 4U + localServers_.size();
    case MenuTab::Loadout:
        return 1U + weapons::kAttachmentSlotCount;
    case MenuTab::Character:
        return 4U;
    case MenuTab::Settings:
        if (graphicsSettingsOpen_) return vulkanGraphicsAvailable_ ? kGraphicsEntries.size() : 0U;
        return kSettingGroups.size();
    case MenuTab::Account:
        return 4U;
    }
    return 1U;
}

void GameMenu::cycleDebugPage() {
    switch (debugPage_) {
    case DebugPage::Gameplay:
        debugPage_ = DebugPage::Network;
        break;
    case DebugPage::Network:
        debugPage_ = DebugPage::Assets;
        break;
    case DebugPage::Assets:
        debugPage_ = DebugPage::Rendering;
        break;
    case DebugPage::Rendering:
        debugPage_ = DebugPage::Gameplay;
        break;
    }
}

} // namespace nemisis::ui
