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
    WorldQuality,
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
    GraphicsEntry{GraphicsSetting::AntiAliasing, "FXAA", "Extra edge smoothing before the HUD. Balanced and Quality also use temporal AA."},
#else
    GraphicsEntry{GraphicsSetting::AntiAliasing, "Antialiasing", "This renderer version has no antialiasing pass.", false},
#endif
#if defined(NOVACORE_RENDER_HAS_MATERIAL_IMAGE_BUDGET)
    GraphicsEntry{GraphicsSetting::ImageBudget, "Material image budget",
        "Applies next start. Below 1 GiB may reduce texture detail."},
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
    GraphicsEntry{GraphicsSetting::WorldQuality, "World rendering",
        "Restart for HDR, temporal AA and reflections. Balanced renders at 80%, Quality at 100%."},
};

constexpr UiRect kGraphicsBack{1004, 192, 230, 33};

constexpr UiRect graphicsSettingRect(std::size_t index) {
    // Both columns end above the help divider even with every optional effect present.
    constexpr std::size_t imageRows = 6;
    static_assert(kGraphicsEntries.size() <= imageRows * 2);
    if (index < imageRows) return {248.F, 273.F + static_cast<float>(index) * 46.F, 487.F, 40.F};
    return {749.F, 273.F + static_cast<float>(index - imageRows) * 46.F, 487.F, 40.F};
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

std::string graphicsValue(const GraphicsEntry& entry, const settings::VideoSettings& video) {
    const auto stateLabel = [](bool enabled) { return enabled ? "On" : "Off"; };
    switch (entry.setting) {
    case GraphicsSetting::Shadows: return std::string(shadowMethodLabel(video.shadowMethod));
    case GraphicsSetting::ShadowResolution:
        return video.shadowResolution ? std::to_string(video.shadowResolution) : "Map default";
    case GraphicsSetting::AntiAliasing:
        return entry.adjustable ? (video.fxaaEnabled ? "On" : "Off") : "Unavailable";
    case GraphicsSetting::ImageBudget:
        return entry.adjustable && video.materialImageBudgetMiB ? std::to_string(video.materialImageBudgetMiB) + " MiB" : "Automatic";
    case GraphicsSetting::Anisotropy:
        return entry.adjustable ? std::to_string(video.materialAnisotropy) + "x" : "Unavailable";
    case GraphicsSetting::Bloom: return stateLabel(video.bloomEnabled);
    case GraphicsSetting::FrustumCulling: return stateLabel(video.frustumCullingEnabled);
    case GraphicsSetting::MeshRangeCulling: return stateLabel(video.meshRangeCullingEnabled);
    case GraphicsSetting::SkyReflections: return stateLabel(video.skyReflectionsEnabled);
    case GraphicsSetting::TrainingFog: return stateLabel(video.trainingFogEnabled);
    case GraphicsSetting::TrainingAtmosphere: return stateLabel(video.atmosphericEffectsEnabled);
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

constexpr UiRect categoryRect(std::size_t index) { return {38,246+index*59.F,174,48}; }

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

constexpr UiRect kPlayMap{946, 450, 280, 161};

[[nodiscard]] UiRect menuRowRect(MenuTab tab, std::size_t index) {
    switch (tab) {
    case MenuTab::Play:
        return UiRect{56.0F, 216.0F + static_cast<float>(index) * 56.0F, 432.0F, 44.0F};
    case MenuTab::Gamemodes:
        return UiRect{66.0F, 222.0F + static_cast<float>(index) * 60.0F, 500.0F, 44.0F};
    case MenuTab::Loadout:
        return index == 0U
            ? UiRect{52.0F, 216.0F, 274.0F, 44.0F}
            : UiRect{52.0F, 278.0F + static_cast<float>(index - 1U) * 48.0F, 274.0F, 44.0F};
    case MenuTab::Character:
        return UiRect{370.0F, 216.0F + static_cast<float>(index) * 58.0F, 600.0F, 44.0F};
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
    std::string value) {
    addHudText(frame, layout, x, y, 0.92F, {0.48F, 0.58F, 0.64F, 1.0F}, std::move(label));
    addHudText(frame, layout, x + 94.0F, y, 0.96F, palette::TextPrimary, std::move(value));
}

[[nodiscard]] std::string fixedOne(float value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << value;
    return stream.str();
}

[[nodiscard]] std::string fixedTwo(float value) {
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

constexpr UiColor kViolet{.75F,.47F,1,1};
constexpr UiColor kLilac{.84F,.78F,.95F,1};
constexpr UiColor kIvory{.97F,.96F,1,1};
constexpr UiColor kInk{.055F,.047F,.105F,.89F};
constexpr UiColor kEdge{.40F,.34F,.53F,.92F};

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
    glass(frame,{r.x-2,r.y-2,r.width+4,r.height+4},{.44F,.14F,.85F,.17F},{.75F,.42F,1,.48F},8);
    glass(frame,r,{.24F,.078F,.405F,.96F},{.86F,.64F,1,1},6);
    for(int i=0;i<6;++i) {
        const float h=(r.height-4)/6;
        addRect(frame,r.x+6,r.y+2+i*h,r.width-12,h,{.59F,.16F,.96F,.25F-.037F*i});
    }
    addRect(frame,r.x+5,r.y+r.height-2,r.width-13,2,{.76F,.41F,1,1});
}

void addTopTabs(novacore::render::RenderFrameInfo& frame, MenuTab selectedTab) {
    constexpr std::array names{"PLAY","MODES","LOADOUT","OPERATOR","SETTINGS","ACCOUNT"};
    for (std::size_t i=0; i<kTabs.size(); ++i) {
        const auto r=tabRect(i);
        const bool active=kTabs[i]==selectedTab;
        if (active) {
            illuminated(frame,r);
            addRect(frame,r.x+4,r.y+r.height-2,r.width-12,2,kViolet);
        }
        constexpr std::array glyphs{Symbol::Deploy,Symbol::Squad,Symbol::Case,Symbol::Identity,Symbol::Settings,Symbol::Interface};
        icon(frame,glyphs[i],r.x+12,r.y+10,15,active?kIvory:kLilac);
        addText(frame,r.x+37,r.y+11,1.63F,active?kIvory:kLilac,names[i]);
    }
}

void addSelectableRow(novacore::render::RenderFrameInfo& frame, float x, float y, float width,
                      std::string title, std::string value, bool selected, UiColor = kViolet) {
    if (selected) illuminated(frame,{x,y,width,44});
    else glass(frame,{x,y,width,44},kInk,kEdge);
    if (selected) {
        addRect(frame,x+1,y+8,3,28,kViolet);
        addLine(frame,x+7,y+42,x+width-9,y+42,{.71F,.39F,1,.85F});
    }
    const float labelScale=width<300?1.52F:1.9F;
    addText(frame,x+16,y+15,labelScale,selected?kIvory:kLilac,std::move(title));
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
        const auto color = shape.kind == dev::GreyboxPrimitiveKind::WallRunPanel ? kViolet : kLilac;
        addRect(frame, x(shape.center.x - shape.halfExtents.x), y(shape.center.z + shape.halfExtents.z),
                std::max(1.2F, 2.0F * shape.halfExtents.x * scale),
                std::max(1.2F, 2.0F * shape.halfExtents.z * scale), color);
    }
    const float sx = x(world.playerSpawn.x);
    const float sy = y(world.playerSpawn.z);
    addLine(frame, sx - 4.0F, sy + 4.0F, sx, sy - 3.0F, palette::Warning);
    addLine(frame, sx, sy - 3.0F, sx + 4.0F, sy + 4.0F, palette::Warning);
    addText(frame, panel.x + 12.0F, panel.y + 10.0F, 1.2F, kViolet, range ? "RANGE" : prototype ? std::string(prototype->prototype->title) : "FREIGHT DOCK");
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
    const weapons::AttachmentBuildSummary& buildSummary, const dev::GreyboxWorld* prototype) {
    const bool range = selectedIndex == 1U;
    const bool helion = prototype && prototype->prototype->slug == "helion";
    const std::string destination = prototype ? std::string(prototype->prototype->title) : "Outer Facility";
    const std::array<std::string,6> labels{destination,"FIRING RANGE","LOADOUT","PRIVATE MATCH","SETTINGS","EXIT TO DESKTOP"};
    const auto index=deploymentMapIndex(prototype ? prototype->prototype : nullptr);
    const auto mapType = prototype ? "Solo exploration   "+std::to_string(index)+" / "+std::to_string(dev::kPrototypeMaps.size()) :
        std::string("Freight dock / Target practice");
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
            addText(frame,r.x+230,r.y+17,1.40F,kLilac,values[i]);
        }
    }
    renderDeploymentPlan(frame,range,kPlayMap,prototype);
    glass(frame,{kPlayMap.x,kPlayMap.y+kPlayMap.height+3,kPlayMap.width,27},kInk,kEdge,3);
    addText(frame,kPlayMap.x+11,kPlayMap.y+kPlayMap.height+10,1.27F,kLilac,"<    CHANGE DEPLOYMENT MAP    >");
    addText(frame,58,576,1.27F,kLilac,"EQUIPPED");
    addText(frame,58,598,2.05F,kIvory,buildSummary.effectiveWeapon.displayName);
}


void renderGamemodesTab(novacore::render::RenderFrameInfo& frame, std::size_t selectedIndex) {
    addSelectableRow(frame, 66, 222, 500, "Join local duel", "Server map", selectedIndex == 0U, palette::Accent);
    addSelectableRow(frame, 66, 282, 500, "Team Deathmatch", "Preview", selectedIndex == 1U, palette::Warning);
    addSelectableRow(frame, 66, 342, 500, "Control", "Preview", selectedIndex == 2U, palette::Warning);
    if (selectedIndex != 0U) return;
    addPanel(frame, 610, 222, 510, 190, 10, palette::Accent, true);
    addText(frame, 632, 246, 2.6F, palette::TextPrimary, "LOCAL DUEL");
    addText(frame, 632, 290, 1.8F, palette::TextSecondary, "Two operators on this computer.");
    addText(frame, 632, 330, 1.65F, palette::TextSecondary, "Start the server, then join from both game windows.");
    addText(frame, 632, 364, 1.55F, palette::Accent, "nemisis_game --match-server=27015");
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
    glass(frame,{343,216,568,353},{.055F,.052F,.10F,.84F},kEdge,10);
    addText(frame,365,236,1.25F,kViolet,std::string(weaponClassName(weapon.weaponClass)));
    addText(frame,365,259,3.55F,kIvory,weapon.displayName);
    glass(frame,{927,216,303,353});
    addText(frame,946,240,2.25F,kIvory,"Build statistics");
    const auto metric=[&](float y,std::string label,std::string value,float fraction) {
        addText(frame,946,y,1.48F,kLilac,std::move(label));
        addText(frame,1112,y,1.62F,kIvory,std::move(value));
        addProgress(frame,{946,y+23,258,4},fraction,{.20F,.17F,.26F,1},kViolet);
    };
    metric(296,"Range",fixedOne(weapon.maxRangeMeters)+" m",weapon.maxRangeMeters/120);
    metric(350,"Sight time",fixedTwo(weapon.adsTimeSeconds)+" s",1-weapon.adsTimeSeconds);
    metric(404,"Reload",fixedTwo(weapon.reloadTimeSeconds)+" s",weapon.reloadTimeSeconds/4);
    metric(458,"Magazine",std::to_string(buildSummary.effectiveMagazineSize),buildSummary.effectiveMagazineSize/64.F);
    if (selectedIndex==0) {
        addText(frame,945,515,1.45F,kLilac,"Cyclic rate");
        addText(frame,1112,515,1.62F,kIvory,std::to_string(weapon.fireRateRpm)+" RPM");
    } else {
        const auto slot=static_cast<weapons::AttachmentSlot>(selectedIndex-1);
        addText(frame,54,590,1.6F,kIvory,selectedAttachmentName(loadout,slot,attachments));
        addText(frame,54,617,1.22F,kLilac,shortId(selectedAttachmentDesc(loadout,slot,attachments),44));
    }
    constexpr std::array names{"ASSAULT RIFLE","SMG","SIDEARM","BREACH RIFLE"};
    for (std::size_t i=0;i<kArmoryWeapons.size();++i) {
        const auto r=armoryCard(i);
        if (loadout.weaponId==kArmoryWeapons[i]) illuminated(frame,r); else glass(frame,r);
        addText(frame,r.x+8,r.y+47,1.26F,kIvory,names[i]);
    }
}


void renderCharacterTab(novacore::render::RenderFrameInfo& frame, std::size_t selectedIndex) {
    glass(frame,{52,216,291,365});
    addText(frame,70,234,1.35F,kViolet,"OPERATOR PROFILE");
    addText(frame,71,545,2.4F,kIvory,"Vanguard Pilot");
    constexpr std::array labels{"Operator","Helmet","Armor","Rig"};
    constexpr std::array values{"Vanguard Pilot","Sealed field visor","Ceramic plate carrier","Field harness"};
    for (std::size_t i=0;i<labels.size();++i) {
        const auto row=menuRowRect(MenuTab::Character,i);
        addSelectableRow(frame,row.x,row.y,row.width,labels[i],values[i],selectedIndex==i);
    }
}

void renderSafeAreaPreview(novacore::render::RenderFrameInfo& frame, float safeArea) {
    constexpr UiRect viewport{45, 490, 160, 90};
    addText(frame, viewport.x, viewport.y - 22, 1.4F, kLilac, "HUD PREVIEW");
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
            addLine(frame, x, y, insideX, y, kLilac);
            addLine(frame, x, y, x, lower ? y - 6 : y + 6, kLilac);
        }
    }
    addText(frame, left + 4, bottom - 13, 1.18F, kIvory, "HP");
    addText(frame, right - 32, bottom - 13, 1.18F, kIvory, "AMMO");
}

void renderGraphicsSettings(novacore::render::RenderFrameInfo& frame, std::size_t selectedIndex,
    const settings::VideoSettings& video, bool vulkanAvailable, const novacore::render::RenderBackendFrameStats& backend) {
    glass(frame, {232,180,1022,440}, {.055F,.047F,.105F,.93F});
    addText(frame, 250, 203, 2.42F, kIvory, "GRAPHICS");
    addLine(frame, 247, 233, 1236, 233, kEdge);
    glass(frame, kGraphicsBack, kInk, kEdge, 4);
    addText(frame, kGraphicsBack.x + 14, kGraphicsBack.y + 9, 1.55F, kLilac, "Preferences    Esc / B");
    if (!vulkanAvailable) {
        addText(frame, 250, 266, 1.8F, kLilac, "Graphics options require an active Vulkan renderer.");
        return;
    }

    addText(frame, 250, 246, 1.55F, kViolet, "SHADOWS & IMAGE");
    addText(frame, 752, 246, 1.55F, kViolet, "WORLD & VISIBILITY");
    const auto active = std::min(selectedIndex, kGraphicsEntries.size() - 1);
    for (std::size_t i = 0; i < kGraphicsEntries.size(); ++i) {
        const auto row = graphicsSettingRect(i);
        const auto& entry = kGraphicsEntries[i];
        glass(frame, row, i == active ? UiColor{.15F,.075F,.24F,.95F} : kInk, i == active ? kViolet : kEdge, 4);
        const float textY = row.y + row.height * .5F - 8.F;
        addText(frame, row.x + 14, textY, 1.74F, kIvory, std::string(entry.label));
        const auto value = graphicsValue(entry, video);
        const auto valueScale = UiCanvas::fitTextScale(value, 101.0F, 1.65F);
        addText(frame, row.x + row.width - 132, textY, valueScale, kLilac, value);
        if (entry.adjustable) {
            addText(frame, row.x + row.width - 154, textY, 1.55F, kLilac, "<");
            addText(frame, row.x + row.width - 21, textY, 1.55F, kLilac, ">");
        }
    }

    const auto& entry = kGraphicsEntries[active];
    addLine(frame, 247, 550, 1236, 550, kEdge);
    addText(frame, 250, 562, 1.62F, kLilac, std::string(entry.detail));
    if (entry.setting == GraphicsSetting::WorldQuality) {
        std::string status = backend.linearHdrActive ? "Linear HDR" : "Standard";
        if (backend.worldRenderWidth && backend.worldRenderHeight)
            status += "   " + std::to_string(backend.worldRenderWidth) + " x " + std::to_string(backend.worldRenderHeight);
        if (backend.temporalResolveActive) status += "   TAA";
        if (backend.screenReflectionsActive) status += "   SSR";
        if (backend.indirectLightingActive) status += "   Indirect light";
        addText(frame, 250, 587, UiCanvas::fitTextScale(status, 740, 1.54F), kIvory, status);
    }
    if (entry.setting == GraphicsSetting::ImageBudget) {
        constexpr std::uint64_t bytesPerMiB = 1024 * 1024;
        if (backend.materialImageBudgetBytes) {
            const auto resident = "Resident " + std::to_string(backend.residentMaterialImageBytes / bytesPerMiB) +
                " / " + std::to_string(backend.materialImageBudgetBytes / bytesPerMiB) + " MiB active";
            addText(frame, 250, 587, UiCanvas::fitTextScale(resident, 300, 1.54F, 0.1F), kIvory, resident);
#if defined(NOVACORE_RENDER_HAS_MATERIAL_MIP_REDUCTION)
            const auto counts = "Reduced images " + std::to_string(backend.residentReducedMaterialImageCount) +
                "   Total rejections " + std::to_string(backend.materialImageBudgetRejectCount);
#else
            const auto counts = "Total rejections " + std::to_string(backend.materialImageBudgetRejectCount);
#endif
            addText(frame, 570, 587, UiCanvas::fitTextScale(counts, 460, 1.54F, 0.1F), kIvory, counts);
        } else {
            addText(frame, 250, 587, 1.54F, kIvory, "Waiting for image budget status");
        }
    }
#if defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
    if (entry.setting == GraphicsSetting::Anisotropy) {
        std::ostringstream status;
        if (backend.materialAnisotropySupported <= 1.F) status << "Anisotropy is unavailable on this device.";
        else status << "Active " << backend.materialAnisotropyEnabled << "x    Device limit "
                    << backend.materialAnisotropySupported << "x";
        addText(frame, 250, 587, 1.54F, kIvory, status.str());
    }
#endif
    if (entry.adjustable) addText(frame, 1050, 587, 1.55F, kLilac, "Left / Right    Adjust");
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
    constexpr std::array categories{"Controls","Interface","Graphics"};
    constexpr std::array symbols{Symbol::Controller,Symbol::Interface,Symbol::Display};
    glass(frame,{27,180,197,440});
    addText(frame,43,207,1.38F,kLilac,"PREFERENCES");
    for(std::size_t i=0;i<categories.size();++i) {
        const auto r=categoryRect(i);
        if ((graphicsPage ? 2 : kSettingGroups[active]) == i) illuminated(frame,r); else glass(frame,r);
        icon(frame,symbols[i],r.x+12,r.y+15,19,kLilac);
        addText(frame,r.x+43,r.y+15,1.78F,kIvory,categories[i]);
    }
    if (graphicsPage) {
        renderGraphicsSettings(frame, selectedIndex, settings.video, vulkanAvailable, backend);
        return;
    }
    renderSafeAreaPreview(frame, settings.video.menuSafeArea);
    glass(frame,{232,180,734,440},{.055F,.047F,.105F,.93F});
    addText(frame,250,203,2.42F,kIvory,"GAME PREFERENCES");
    addLine(frame,247,233,950,233,kEdge);
    addText(frame,251,245,1.50F,kViolet,"INPUT");
    addText(frame,626,245,1.50F,kViolet,"COMBAT INTERFACE");
    addLine(frame,247,468,583,468,kEdge);
    addText(frame,251,488,1.50F,kViolet,"CAMERA & RENDERING");
    for (std::size_t i=0; i<labels.size(); ++i) {
        const auto r=settingRect(i);
        glass(frame,r,i==active?UiColor{.15F,.075F,.24F,.95F}:kInk,i==active?kViolet:kEdge,4);
        const bool slider=isSlider(i);
        addText(frame,r.x+14,r.y+(slider?9:18),1.75F,kIvory,labels[i]);
        if (i == kAimAssistSetting) {
            addText(frame, r.x + r.width - 125, r.y + 18, 1.55F, kLilac, values[i]);
            continue;
        }
        if (i == kGraphicsPageSetting) {
            addText(frame, r.x + r.width - 61, r.y + 18, 1.55F, kLilac, "Open >");
            continue;
        }
        addText(frame,r.x+r.width-(slider?59:107),r.y+(slider?9:18),1.55F,kLilac,values[i]);
        if(slider) {
            const auto track=sliderTrack(i);
            const float ratio=std::clamp(fractions[i],0.F,1.F);
            addProgress(frame,{track.x,track.y+5,track.width,4},ratio,kEdge,kViolet);
            glass(frame,{track.x+ratio*track.width-4,track.y+1,8,12},kIvory,kViolet,2);
        } else {
            const bool enabled=fractions[i]>.5F;
            glass(frame,{r.x+r.width-54,r.y+15,38,19},enabled?UiColor{.48F,.16F,.78F,1}:kInk,kEdge,4);
            glass(frame,{r.x+r.width-(enabled?31:50),r.y+18,12,13},kIvory,kIvory,2);
        }
    }
    glass(frame,{979,180,275,440});
    icon(frame,Symbol::Interface,997,203,17,kViolet);
    addText(frame,1023,204,1.38F,kViolet,"SELECTED SETTING");
    addText(frame,998,251,2.1F,kIvory,labels[active]);
    addLine(frame,998,302,1231,302,kEdge);
    if (active == kAimAssistSetting) {
        addText(frame,998,492,1.45F,kViolet,"AVAILABILITY");
        addText(frame,998,525,2.35F,kIvory,values[active]);
    } else if (active == kGraphicsPageSetting) {
        addText(frame,998,580,1.37F,kLilac,"Enter / A     Open");
    } else {
        addText(frame,998,492,1.45F,kViolet,"CURRENT VALUE");
        addText(frame,998,525,2.85F,kIvory,values[active]);
        addText(frame,998,580,1.37F,kLilac,"Left / Right    Adjust");
    }
    const std::string desc=notes[active];
    const auto split=desc.size()>23?desc.rfind(' ',24):std::string::npos;
    addText(frame,994,325,1.4F,kLilac,desc.substr(0,split));
    if (split!=std::string::npos) addText(frame,994,347,1.4F,kLilac,desc.substr(split+1));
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
    addText(frame, 596.0F, 244.0F, 2.0F, kViolet, "BEST WEAPON");
    addMetric(frame, 596.0F, 290.0F, "NAME", accountStats.bestWeapon.displayName);
    addMetric(frame, 596.0F, 324.0F, "ELIMS", std::to_string(accountStats.bestWeapon.eliminations));
    addMetric(frame, 596.0F, 358.0F, "ACCURACY", percent(player::weaponAccuracy(accountStats.bestWeapon)));
    addText(frame, 596.0F, 410.0F, 2.0F, kLilac, "BEST OPERATOR  " + accountStats.bestOperator.displayName);
}

void renderMainMenuShell(
    novacore::render::RenderFrameInfo& frame,
    MenuTab tab,
    std::size_t selectedIndex,
    bool graphicsPage,
    const weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments,
    const weapons::AttachmentBuildSummary& attachmentSummary,
    const player::AccountStats& accountStats, const dev::GreyboxWorld* prototype) {
    addRect(frame,0,0,1280,70,{.035F,.025F,.068F,.90F});
    addLine(frame,0,70,1280,70,kEdge);
    if (tab!=MenuTab::Play) addRect(frame,0,71,1280,589,{.036F,.030F,.071F,.73F});
    addTopTabs(frame,tab);
    glass(frame,{977,20,252,36},kInk,kEdge,5);
    addText(frame,1026,31,1.45F,kIvory,shortId(accountStats.accountName,17));
    addText(frame,1160,32,1.28F,kViolet,"LV  "+std::to_string(accountStats.level));
    constexpr std::array headings{"NEMISIS","GAME MODES","WEAPON LOADOUT","OPERATOR","SETTINGS","ACCOUNT"};
    addText(frame,56,105,1.36F,kLilac,tab==MenuTab::Play?"P R O J E C T":"P R O J E C T    N E M I S I S");
    addText(frame,54,132,tab==MenuTab::Play?6.75F:4.7F,kIvory,headings[static_cast<std::size_t>(tab)]);
    if (tab==MenuTab::Play) {
        for (int i=0;i<3;++i) {
            const float x=365+i*13.F;
            for (int j=0;j<4;++j) addLine(frame,x+j,181,x+17+j,145,kViolet);
        }
    }
    addRect(frame,0,663,1280,57,{.035F,.025F,.068F,.89F});
    addLine(frame,0,663,1280,663,kEdge);
    addText(frame,56,683,1.42F,kLilac,"Q / E   or   LB / RB     Tabs");
    if (tab != MenuTab::Settings || graphicsPage || selectedIndex != kAimAssistSetting)
        addText(frame,322,683,1.42F,kLilac,"Enter / A     Select");
    addText(frame,548,683,1.42F,kLilac,"Esc / B     Back");


    switch (tab) {
    case MenuTab::Play:
        renderPlayTab(frame, selectedIndex, attachmentSummary, prototype);
        break;
    case MenuTab::Gamemodes:
        renderGamemodesTab(frame, selectedIndex);
        break;
    case MenuTab::Loadout:
        renderLoadoutTab(frame, selectedIndex, loadout, attachments, attachmentSummary);
        break;
    case MenuTab::Character:
        renderCharacterTab(frame, selectedIndex);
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
    const weapons::AttachmentBuildSummary& attachmentSummary, const dev::GreyboxWorld* prototype) {
    const auto destination = target == GameScreen::OuterFacility ? (prototype ? std::string(prototype->prototype->title) : "Outer Facility") :
        target == GameScreen::DevRange ? "Firing Range" : "Match preview";
    addRect(frame,0,0,1280,720,{.035F,.025F,.068F,.61F});
    glass(frame,{58,120,745,404},{.056F,.041F,.10F,.86F},kEdge,10);
    if (target == GameScreen::OuterFacility || target == GameScreen::DevRange)
        renderDeploymentPlan(frame,target==GameScreen::DevRange,{82,147,697,350},prototype);
    glass(frame,{819,120,405,404});
    addText(frame,845,153,1.46F,kViolet,"MISSION DEPLOYMENT");
    addText(frame,844,200,3.8F,kIvory,destination);
    addLine(frame,845,269,1195,269,kEdge);
    addText(frame,845,304,1.4F,kLilac,"EQUIPPED");
    addText(frame,844,340,2.4F,kIvory,attachmentSummary.effectiveWeapon.displayName);
    addText(frame,845,391,1.72F,kLilac,std::string(weaponClassName(attachmentSummary.effectiveWeapon.weaponClass)));
    glass(frame,{58,546,1166,87});
    addText(frame,81,565,1.55F,kLilac,"DEPLOYING");
    addText(frame,1134,563,1.85F,kIvory,percent(progress));
    addProgress(frame,{81,603,1117,6},progress,kEdge,kViolet);
    addText(frame,60,667,1.55F,kLilac,"Esc / B    Cancel");
}

void renderHitFeedback(
    novacore::render::RenderFrameInfo& frame,
    const dev::DevRangeSessionState& session,
    const settings::GameplaySettings& settings,
    const HudLayout& layout) {
    if (session.hitFeedbackSeconds <= 0.0F) {
        return;
    }

    const float remaining = std::clamp(session.hitFeedbackSeconds / dev::kHitFeedbackDurationSeconds, 0.0F, 1.0F);
    const float opacity = std::min(1.0F, remaining * 2.0F);
    const auto& hit = session.lastConfirmedHit;
    auto ink = hit.eliminated ? palette::Warning : palette::TextPrimary;
    ink[3] *= opacity;
    if (settings.showHitMarkers) {
        const float inner = settings.screenShakeScale <= 0.0F ? 8.0F : 6.0F + 3.0F * remaining;
        const float outer = inner + (hit.eliminated ? 9.0F : 5.0F);
        for (const float x : {-1.0F, 1.0F}) {
            for (const float y : {-1.0F, 1.0F}) {
                const float x0 = 640.0F + x * inner;
                const float y0 = 360.0F + y * inner;
                const float x1 = 640.0F + x * outer;
                const float y1 = 360.0F + y * outer;
                addHudLine(frame, layout, x0, y0 + 1.0F, x1, y1 + 1.0F, {0.0F, 0.0F, 0.0F, 0.85F * opacity});
                addHudLine(frame, layout, x0, y0, x1, y1, ink);
            }
        }
    }
    if (settings.showDamageNumbers) {
        addHudText(frame, layout, 665.0F, 331.0F, 1.40F, ink, "-" + fixedOne(hit.damageApplied));
    }
}

void renderDevRangeHud(
    novacore::render::RenderFrameInfo& frame,
    const dev::DevSandboxSample& sample,
    const weapons::AttachmentBuildSummary& attachmentSummary,
    const settings::GameSettings& settings,
    const HudLayout& layout,
    bool facility,
    const dev::GreyboxWorld& world,
    float physicalSightWeight,
    bool navigationVisible) {
    const float crosshairGap = 6.0F +
        (sample.fire.movementSpreadDegrees * 1.4F) -
        (std::clamp(sample.weapon.adsAlpha, 0.0F, 1.0F) * 1.6F);
    renderHitFeedback(frame, sample.rangeSession, settings.gameplay, layout);

    MatchHudState vitals;
    vitals.health = sample.playerHealth.health;
    vitals.maxHealth = sample.playerHealth.maxHealth;
    vitals.eliminated = sample.playerHealth.eliminated;
    vitals.weaponId = sample.weapon.weaponId;
    vitals.weaponName = attachmentSummary.effectiveWeapon.displayName;
    vitals.ammo = sample.weapon.ammoInMagazine;
    vitals.magazineSize = attachmentSummary.effectiveMagazineSize;
    vitals.reloading = sample.weapon.reloading;
    vitals.reloadProgress = sample.weapon.reloadProgress;
    vitals.safeArea = settings.video.menuSafeArea;
    UiCanvas combat;
    combat.beginFrame();
    drawCombatSight(combat, sample.weapon.weaponId, physicalSightWeight, std::max(4.0F, crosshairGap), 12.0F);
    drawCombatVitals(combat, vitals);
    if (navigationVisible && !vitals.eliminated && (world.prototype || facility)) {
        drawCombatMap(combat, world, sample.position, sample.view.yawDegrees, vitals.safeArea);
    }
    novacore::render::RenderFrameInfo instruments{};
    combat.appendToRenderFrame(instruments);
    for (auto& rect : instruments.debugRects) {
        rect.x = hudX(layout, rect.x);
        rect.y = hudY(layout, rect.y);
        rect.width *= layout.scale;
        rect.height *= layout.scale;
        frame.debugRects.push_back(rect);
    }
    for (auto& line : instruments.debugLines) {
        line.x0 = hudX(layout, line.x0);
        line.x1 = hudX(layout, line.x1);
        line.y0 = hudY(layout, line.y0);
        line.y1 = hudY(layout, line.y1);
        frame.debugLines.push_back(line);
    }
    for (auto& text : instruments.debugTexts) {
        text.x = hudX(layout, text.x);
        text.y = hudY(layout, text.y);
        text.scale *= layout.textScale;
        frame.debugTexts.push_back(std::move(text));
    }
    if (sample.movementMode == movement::MovementMode::Sliding) {
        addHudText(frame, layout, 604.0F, 406.0F, 1.05F, palette::Accent, "SLIDE");
    } else if (sample.movementMode == movement::MovementMode::WallRunning) {
        addHudText(frame, layout, 595.0F, 406.0F, 1.05F, palette::Accent, "WALL RUN");
    }

    if (const auto* prototype = world.prototype) {
        constexpr UiColor glass{0.065F, 0.049F, 0.105F, 0.92F};
        constexpr UiColor iris{0.76F, 0.52F, 1.0F, 1.0F};
        constexpr UiColor silver{0.85F, 0.82F, 0.91F, 1.0F};
        const float x = layout.safeInsetX, y = layout.safeInsetY;
        const auto title = std::string(prototype->title);
        const float space = layout.scale / layout.textScale;
        appendUiRect(frame, hudRect(layout, x + 4, y, 173.0F, 21.0F), glass);
        appendUiRect(frame, hudRect(layout, x, y + 4, 4.0F, 17.0F), glass);
        appendUiRect(frame, hudRect(layout, x + 179, y, 48.0F, 21.0F), glass);
        addHudLine(frame, layout, x, y + 5, x + 5, y, iris);
        addHudLine(frame, layout, x + 5, y, x + 85, y, iris);
        appendUiRect(frame, hudRect(layout, x, y + 23.0F, 227.0F, 16.0F), glass);
        addHudText(frame, layout, x + 9, y + 4, UiCanvas::fitTextScale(title, 157.0F * space, 1.5F),
                   palette::TextPrimary, title);
        addHudText(frame, layout, x + 184, y + 6, 1.0F, world.night ? iris : palette::Warning,
                   world.night ? "NIGHT" : "DAY");
        addHudText(frame, layout, x + 8, y + 26, UiCanvas::fitTextScale("T Light   P Respawn   Esc Maps", 212.0F * space, 1.0F),
                   silver, "T Light   P Respawn   Esc Maps");

        // The game subtracts a rightward mouse delta from view yaw. Map north
        // faces world +Z, so clockwise bearing runs in the opposite direction.
        constexpr std::array<const char*, 8> winds{"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
        const float bearing = std::isfinite(sample.view.yawDegrees) ? std::remainder(-sample.view.yawDegrees, 360.0F) : 0.0F;
        const int centerTick = static_cast<int>(std::round(bearing / 15.0F));
        appendUiRect(frame, hudRect(layout, 534.0F, y, 212.0F, 19.0F), glass);
        for (int tick = centerTick - 4; tick <= centerTick + 4; ++tick) {
            const float dx = (tick * 15.0F - bearing) * 1.65F;
            if (std::abs(dx) > 99.0F) continue;
            const float px = 640.0F + dx;
            const float height = tick % 3 == 0 ? 5.0F : 3.0F;
            addHudLine(frame, layout, px, y + 18.0F - height, px, y + 18.0F, silver);
            if (tick % 3 == 0) {
                const auto* label = winds[static_cast<std::size_t>((tick / 3 + 8) % 8)];
                const float halfWidth = UiCanvas::measureText(label, 1.0F).width * 0.5F / space;
                addHudText(frame, layout, px - halfWidth, y + 2.0F, 1.0F, silver, label);
            }
        }
        addHudLine(frame, layout, 636.0F, y + 22.0F, 640.0F, y + 18.0F, iris);
        addHudLine(frame, layout, 640.0F, y + 18.0F, 644.0F, y + 22.0F, iris);
        return;
    }
    if (facility) {
        const auto total = dev::totalTargetCount(sample.targetRange);
        const auto remaining = dev::aliveTargetCount(sample.targetRange);
        const float x = layout.safeInsetX;
        const float y = layout.safeInsetY;
        addHudPanel(frame, layout, x, y, 280.0F, 74.0F, 3.0F, palette::Accent, true);
        addHudText(frame, layout, x + 14, y + 9, 1.35F, palette::Accent, "HELION  /  FREIGHT DOCK");
        std::string detail = "Entering dock";
        if (total > 0 && remaining == 0) {
            detail = "P  Replay     Esc  Return";
        } else if (remaining > 0) {
            const dev::DevTargetLane* nearest = nullptr;
            float distance = std::numeric_limits<float>::max();
            for (const auto& lane : sample.targetRange.lanes) {
                if (lane.target.eliminated) continue;
                const float meters = novacore::math::length(lane.target.position - sample.position);
                if (meters < distance) {
                    nearest = &lane;
                    distance = meters;
                }
            }
            if (nearest) detail = nearest->displayName + "   " + std::to_string(std::lround(distance)) + " m";
        }
        const std::string objective = total && !remaining ? "Dock secured" :
            "Clear the dock   " + std::to_string(total - remaining) + " / " + std::to_string(total);
        addHudText(frame, layout, x + 14, y + 28, 1.9F, palette::TextPrimary, objective);
        addHudText(frame, layout, x + 14, y + 52, 1.3F, palette::TextSecondary, detail);
        return;
    }
    if (sample.rangeSession.drill.variant == dev::DevRangeDrillVariant::MovementLab) {
        const auto& drill = sample.rangeSession.drill;
        addHudPanel(frame, layout, 416, layout.safeInsetY, 508, 84, 10, palette::Success, true);
        addHudText(frame, layout, 434, layout.safeInsetY + 10, 1.15F, palette::TextSecondary,
            "MOVEMENT LAB  /  LEDGE RUN");
        addHudText(frame, layout, 434, layout.safeInsetY + 31, 1.65F, palette::TextPrimary,
            std::string(dev::devRangeCourseInstruction(drill.courseStage)));
        addHudText(frame, layout, 434, layout.safeInsetY + 61, 1.05F, palette::TextSecondary,
            fixedOne(drill.elapsedSeconds) + " s     P  Restart     V  Change drill");
        return;
    }
    addHudPanel(frame, layout, 386.0F, layout.safeInsetY, 508.0F, 84.0F, 10.0F, palette::Success, true);
    addHudText(
        frame,
        layout,
        404.0F,
        layout.safeInsetY + 12.0F,
        0.92F,
        palette::TextSecondary,
        "DRILL " + std::string(dev::devRangeDrillVariantName(sample.rangeSession.drill.variant)) +
            " " + std::string(dev::devRangeDrillStatusName(sample.rangeSession.drill.status)));
    addHudMetric(frame, layout, 404.0F, layout.safeInsetY + 33.0F, "TIME", fixedOne(sample.rangeSession.drill.timeRemainingSeconds));
    addHudMetric(frame, layout, 528.0F, layout.safeInsetY + 33.0F, "SCORE", std::to_string(sample.rangeSession.drill.score));
    addHudMetric(frame, layout, 676.0F, layout.safeInsetY + 33.0F, "TTK", secondsOrDash(sample.rangeSession.drill.latestTtkSeconds));
    addHudMetric(frame, layout, 786.0F, layout.safeInsetY + 33.0F, "CTRL", percent(sample.rangeSession.drill.recoilControlScore / 100.0F));
    addHudText(
        frame,
        layout,
        786.0F,
        layout.safeInsetY + 14.0F,
        0.70F,
        palette::TextSecondary,
        std::string(dev::devRangeDrillObjectiveLabel(sample.rangeSession.drill.variant)));
    addHudProgress(
        frame,
        layout,
        {404.0F, layout.safeInsetY + 59.0F, 470.0F, 7.0F},
        dev::devRangeDrillProgress(sample.rangeSession.drill),
        {0.04F, 0.055F, 0.055F, 0.94F},
        sample.rangeSession.drill.status == dev::DevRangeDrillStatus::Complete ? palette::Warning : palette::Success);

    const auto activeLaneIndex = sample.targetRange.lanes.empty()
        ? 0U
        : std::min(sample.targetRange.activeLaneIndex, sample.targetRange.lanes.size() - 1U);
    const auto* activeLaneScore = dev::activeDevRangeLaneScore(sample.rangeSession, activeLaneIndex);
    const auto* activeLane = dev::activeTargetLane(sample.targetRange);
    const auto laneLabel = activeLaneScore != nullptr && !activeLaneScore->laneName.empty()
        ? activeLaneScore->laneName
        : (activeLane != nullptr
            ? activeLane->displayName
            : std::string("NO LANE"));
    const float lanePressure = activeLane != nullptr ? activeLane->pressure01 : 0.0F;
    addHudText(
        frame,
        layout,
        404.0F,
        layout.safeInsetY + 68.0F,
        0.74F,
        palette::TextSecondary,
        "LANE " + laneLabel +
            "  ACC " + (activeLaneScore != nullptr ? percent(dev::devRangeLaneAccuracy(*activeLaneScore)) : "0%") +
            "  BEST " + (activeLaneScore != nullptr ? secondsOrDash(activeLaneScore->bestTtkSeconds) : "--") +
            "  PRESS " + percent(lanePressure) +
            "  LIVE " + std::to_string(dev::aliveTargetCount(sample.targetRange)) + "/" +
            std::to_string(dev::totalTargetCount(sample.targetRange)));

    if (!sample.rangeSession.eventText.empty()) {
        addHudText(frame, layout, 536.0F, 248.0F, 1.70F, palette::Accent, sample.rangeSession.eventText);
    }
    if (sample.rangeSession.targetRespawnSeconds > 0.0F) {
        addHudText(frame, layout, 530.0F, 316.0F, 1.00F, palette::Warning, "RESPAWN " + fixedOne(sample.rangeSession.targetRespawnSeconds));
    }
}

void renderPlaceholderMode(novacore::render::RenderFrameInfo& frame, GameScreen screen) {
    const bool tdm = screen == GameScreen::TeamDeathmatch;
    addHeader(frame, tdm ? "TEAM DEATHMATCH" : "CONTROL", "PLACEHOLDER MODE  -  ESC BACK");
    addPanel(frame, 76.0F, 236.0F, 640.0F, 148.0F, 10.0F, palette::Accent, true);
    addText(frame, 98.0F, 272.0F, 3.0F, palette::TextPrimary, tdm ? "MATCH FLOW NEXT" : "OBJECTIVES NEXT");
    addText(frame, 100.0F, 322.0F, 2.0F, palette::TextSecondary, "SPAWNS TEAMS SCOREBOARD SERVER AUTH");
    addText(frame, 100.0F, 352.0F, 2.0F, palette::Accent, "This screen already uses loading, tab shell, and gamepad menu navigation.");
}

void renderDebugOverlay(
    novacore::render::RenderFrameInfo& frame,
    DebugPage debugPage,
    std::string_view debugPageName,
    std::string_view screenName,
    const dev::DevSandboxSample& sample,
    std::string_view rendererBackend,
    std::string_view vulkanSummary,
    std::size_t queuedAssets,
    const assets::DevAssetBindingSummary& assetSummary,
    const novacore::render::MeshResourceStats& meshStats,
    const novacore::render::RenderBackendFrameStats& backendFrameStats,
    const dev::DevRangeRenderSceneStats& sceneStats,
    const HudLayout& layout) {
    const float x = layout.safeInsetX;
    const float y = layout.safeInsetY;
    addHudPanel(frame, layout, x, y, 364.0F, 166.0F, 10.0F, palette::Accent, true);
    addHudText(frame, layout, x + 14.0F, y + 13.0F, 1.08F, {0.72F, 0.90F, 0.95F, 1.0F}, "DEBUG " + std::string(debugPageName));
    addHudText(frame, layout, x + 256.0F, y + 13.0F, 0.78F, palette::TextSecondary, "TAB PAGE");
    addHudLine(frame, layout, x + 14.0F, y + 35.0F, x + 346.0F, y + 35.0F, {0.08F, 0.28F, 0.32F, 0.82F});

    switch (debugPage) {
    case DebugPage::Gameplay:
        addHudMetric(frame, layout, x + 14.0F, y + 48.0F, "SCREEN", std::string(screenName));
        addHudMetric(frame, layout, x + 14.0F, y + 68.0F, "MODE", std::string(movementModeName(sample.movementMode)));
        addHudMetric(frame, layout, x + 14.0F, y + 88.0F, "POS", vec3Summary(sample.position));
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 108.0F,
            "KCC",
            std::to_string(sample.collision.hitCount) + "h " +
                std::to_string(sample.collision.contacts.size()) + "c " +
                std::string(sample.collision.nearWallRunSurface
                        ? "WallRun"
                        : sample.collision.mantleCandidate
                            ? "Mantle"
                        : sample.collision.onRamp
                            ? "Ramp"
                            : sample.collision.stepped ? "Step" : yesNo(sample.collision.blocked)));
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 128.0F,
            "JUMP",
            "c " + fixedTwo(sample.coyoteTimeRemaining) +
                " b " + fixedTwo(sample.jumpBufferRemaining) +
                " dj " + fixedTwo(sample.doubleJumpBufferRemaining));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 48.0F,
            "WEAPON",
            shortId(sample.weapon.weaponId, 13));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 68.0F,
            "AMMO",
            std::to_string(sample.weapon.ammoInMagazine) + " s" + std::to_string(sample.weapon.shotIndex));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 88.0F,
            "TECH",
            shortId(std::string(movement::movementTechCueName(movement::dominantMovementTechCue(sample.movementTech))), 12));
        addHudMetric(frame, layout, x + 190.0F, y + 108.0F, "WALL", fixedTwo(sample.wallRunTimeRemaining));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 128.0F,
            "SWEEP",
            sample.collision.sweepHit
                ? shortId(sample.collision.sweepPrimitiveId, 8) + " " + fixedTwo(sample.collision.sweepFraction)
                : sample.collision.swept ? contactRoleSummary(sample.collision) : "off");
        break;
    case DebugPage::Network:
        addHudMetric(frame, layout, x + 14.0F, y + 48.0F, "CMD TX", std::to_string(sample.netBridge.sentCommandPackets));
        addHudMetric(frame, layout, x + 14.0F, y + 68.0F, "CMD RX", std::to_string(sample.netBridge.receivedCommandPackets));
        addHudMetric(frame, layout, x + 14.0F, y + 88.0F, "PENDING", std::to_string(sample.network.pendingCommandCount));
        addHudMetric(frame, layout, x + 14.0F, y + 108.0F, "ACK", std::to_string(sample.netBridge.lastAcknowledgedTick));
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 128.0F,
            "PRED",
            std::to_string(sample.prediction.storedSamples) + "/" +
                std::to_string(sample.prediction.unacknowledgedTickSpan));
        addHudMetric(frame, layout, x + 190.0F, y + 48.0F, "ACK TX", std::to_string(sample.netBridge.sentAckPackets));
        addHudMetric(frame, layout, x + 190.0F, y + 68.0F, "ACK RX", std::to_string(sample.netBridge.receivedAckPackets));
        addHudMetric(frame, layout, x + 190.0F, y + 88.0F, "SCENE", std::to_string(sceneStats.worldBoxCount) + "B " + std::to_string(sceneStats.meshInstanceCount) + "M");
        addHudMetric(frame, layout, x + 190.0F, y + 108.0F, "SKIP", std::to_string(sceneStats.skippedMeshInstanceCount));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 128.0F,
            "ERR",
            sample.prediction.hasLatestError
                ? fixedTwo(sample.prediction.latestError.positionErrorMeters) + "m"
                : "--");
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 148.0F,
            "SNAP",
            std::to_string(sample.snapshots.storedSnapshots) + " n" +
                std::to_string(sample.snapshots.newestServerTick));
        break;
    case DebugPage::Assets:
        addHudMetric(frame, layout, x + 14.0F, y + 48.0F, "RENDER", std::string(rendererBackend));
        addHudMetric(frame, layout, x + 14.0F, y + 68.0F, "VULKAN", shortId(std::string(vulkanSummary), 20));
        addHudMetric(frame, layout, x + 14.0F, y + 88.0F, "SWAP", std::to_string(backendFrameStats.swapchainWidth) + "x" + std::to_string(backendFrameStats.swapchainHeight));
        addHudMetric(frame, layout, x + 14.0F, y + 108.0F, "FRAME", std::to_string(backendFrameStats.submittedFrames));
        addHudMetric(frame, layout, x + 190.0F, y + 48.0F, "MESH CPU", std::to_string(meshStats.registeredResources) + "/" + std::to_string(assetSummary.requiredAssetCount));
        addHudMetric(frame, layout, x + 190.0F, y + 68.0F, "GPU", std::to_string(meshStats.residentResources) + "r " + std::to_string(meshStats.pendingUploadResources) + "p");
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 88.0F,
            "DRAW",
            std::to_string(backendFrameStats.lastSkyDrawCount) + "S " +
                std::to_string(backendFrameStats.lastWorldBoxCount) + "B " +
                std::to_string(backendFrameStats.lastWorldMeshCount) + "M");
        addHudMetric(frame, layout, x + 190.0F, y + 108.0F, "UI", std::to_string(backendFrameStats.lastUiRectCount) + "R " + std::to_string(backendFrameStats.lastUiTextCount) + "T");
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 128.0F,
            "MAT",
            std::to_string(sceneStats.materialFallbackProfileCount) + "f " +
                std::to_string(sceneStats.activeLanePressurePrimitiveCount) + "p");
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 128.0F,
            "QUEUE",
            std::to_string(meshStats.uploadQueueLength + queuedAssets) + " q " +
                std::to_string(meshStats.gpuUploadSuccessCount) + "/" +
                std::to_string(meshStats.gpuUploadAttemptCount) + " up");
        break;
    }
}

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
    if (!pointer.available || !pointer.primaryDown || pointer.primaryPressed || tab_!=MenuTab::Settings) activeSlider_=-1;
    if (trainingPaused()) {
        updateTrainingPause(actions, settings, loadout, attachments, pointer, pointerMoved);
        return;
    }
    const bool localRange = allowTrainingPause && screen_ == GameScreen::DevRange;
    if (localRange && pressed(actions, input::actions::TrainingPause)) {
        pausePage_ = PausePage::Actions;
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
        if (!localRange && (pressed(actions, input::actions::MenuBack) || pressed(actions, input::actions::SelectMainMenu))) {
            setScreen(GameScreen::MainMenu);
        }
        return;
    }

    if (tab_ != MenuTab::Play && pressed(actions, input::actions::MenuBack)) {
        if (graphicsSettingsOpen_) showGraphicsSettings(false);
        else setTab(MenuTab::Play);
        return;
    }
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

    if (screen_ == GameScreen::MainMenu && pointer.available && (pointerMoved || pointer.primaryPressed)) {
        updatePointer(pointer, settings, loadout, attachments);
    }
}

void GameMenu::updateFrame(double deltaSeconds, bool playableResourcesReady) {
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
    prototypePreview_ = map ? dev::loadPrototypeWorld(*map) : dev::GreyboxWorld{};
}

void GameMenu::setMatchWorld(const dev::GreyboxWorld& world) {
    prototypePreview_ = world.prototype ? world : dev::GreyboxWorld{};
}

void GameMenu::cyclePrototype(int direction) {
    const int size = static_cast<int>(dev::kPrototypeMaps.size()) + 1;
    const int current = deploymentMapIndex(prototypePreview_.prototype);
    const int next = (current + direction + size) % size;
    selectPrototype(next == 0 ? nullptr : &dev::kPrototypeMaps[static_cast<std::size_t>(next - 1)]);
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
    bool navigationVisible) const {
    const auto layout = makeHudLayout(backendFrameStats, settings);
    addRect(frame, 0.0F, 0.0F, layout.screenWidth, layout.screenHeight, {0.0F, 0.0F, 0.0F, 0.05F});

    const auto firstRect = frame.debugRects.size();
    const auto firstLine = frame.debugLines.size();
    const auto firstText = frame.debugTexts.size();
    if (screen_ == GameScreen::Loading) {
        renderLoadingScreen(frame, loadingTarget_, loadingProgress_, attachmentSummary, prototypePreview());
    } else if (screen_ == GameScreen::MainMenu) {
        renderMainMenuShell(frame, tab_, selectedIndex_, graphicsSettingsOpen_, loadout, attachments, attachmentSummary, accountStats, prototypePreview());
        if (tab_ == MenuTab::Gamemodes && matchError_ == MatchError::DuelServer) {
            addText(frame, 68, 468, 1.8F, palette::Warning, "Local server unavailable. Start the server and join again.");
        } else if (tab_ == MenuTab::Play && matchError_) {
            glass(frame, {56, 628, 432, 28}, kInk, kEdge, 3);
            addText(frame, 66, 636, 1.4F, palette::Warning, *matchError_ == MatchError::PrivateSpawn
                ? "Team spawn blocked. Check the map in Studio." : "Private match failed. Check the game log.");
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

    if (!gameplayActive()) {
        fitInterfaceCanvas(frame, backendFrameStats, firstRect, firstLine, firstText);
    }
    if (debugOverlayEnabled_ && !trainingPaused()) {
        renderDebugOverlay(
            frame,
            debugPage_,
            debugPageName(),
            screenName(),
            sample,
            rendererBackend,
            vulkanSummary,
            queuedAssets,
            assetSummary,
            meshStats,
            backendFrameStats,
            sceneStats,
            layout);
    }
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
        return prototypePreview_.prototype ? prototypePreview_.prototype->title : "Outer Facility";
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
        if (selectedIndex_ == 0U) {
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
    matchError_.reset();
    pausePage_ = PausePage::Closed;
    graphicsSettingsOpen_ = false;
    activeSlider_=-1;
    screen_ = screen;
    if (screen_ == GameScreen::MainMenu) {
        loadingProgress_ = 0.0F;
    }
}

bool GameMenu::consumeLocalDuelRequest() {
    return std::exchange(localDuelRequested_, false);
}

bool GameMenu::consumePrivateMatchRequest() {
    return std::exchange(privateMatchRequested_, false);
}

void GameMenu::showDuelConnectionError() {
    showMatchError(MatchError::DuelServer);
}

void GameMenu::showMatchError(MatchError error) {
    const bool duel = error == MatchError::DuelServer;
    showMainMenu(duel ? MenuTab::Gamemodes : MenuTab::Play);
    selectedIndex_ = duel ? 0U : 3U;
    matchError_ = error;
}

void GameMenu::startLoading(GameScreen target) {
    showLoadingScreen(target);
}

void GameMenu::setTab(MenuTab tab) {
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
            case GraphicsSetting::AntiAliasing: video.fxaaEnabled = !video.fxaaEnabled; break;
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
            case GraphicsSetting::TrainingAtmosphere: video.atmosphericEffectsEnabled = !video.atmosphericEffectsEnabled; break;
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

    if (tab_ == MenuTab::Play && pointer.primaryPressed && pointerInside(pointer, {kPlayMap.x,kPlayMap.y,kPlayMap.width,kPlayMap.height+30})) {
        selectedIndex_ = 0;
        cyclePrototype(pointer.x < kPlayMap.x+kPlayMap.width*.5F ? -1 : 1);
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
            for (std::size_t i = 0; i < kGraphicsEntries.size(); ++i) {
                const auto row = graphicsSettingRect(i);
                if (!pointerInside(pointer, row)) continue;
                selectedIndex_ = i;
                if (pointer.primaryPressed) {
                    const float leftArrowX = row.x + row.width - 154;
                    const auto previous = pointer.x >= leftArrowX - 10 && pointer.x <= leftArrowX + 14;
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
    const auto itemCount = itemCountForTab();
    for (std::size_t index = 0; index < itemCount; ++index) {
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
        return 3U;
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
        debugPage_ = DebugPage::Gameplay;
        break;
    }
}

} // namespace nemisis::ui
