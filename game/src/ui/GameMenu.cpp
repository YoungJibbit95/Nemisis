#include "nemisis/ui/GameMenu.hpp"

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

constexpr std::array<std::string_view, 4> kWeaponCycle{
    "ar_01",
    "smg_01",
    "sidearm_01",
    "shotgun_01",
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
    constexpr float startX = 52.0F;
    constexpr float y = 142.0F;
    constexpr float tabWidth = 164.0F;
    constexpr float tabHeight = 38.0F;
    return UiRect{
        startX + static_cast<float>(index) * (tabWidth + 8.0F),
        y,
        tabWidth,
        tabHeight,
    };
}

[[nodiscard]] UiRect menuRowRect(MenuTab tab, std::size_t index) {
    switch (tab) {
    case MenuTab::Play:
        return UiRect{416.0F, 216.0F + static_cast<float>(index) * 56.0F, 700.0F, 44.0F};
    case MenuTab::Gamemodes:
        return UiRect{66.0F, 222.0F + static_cast<float>(index) * 60.0F, 500.0F, 44.0F};
    case MenuTab::Loadout:
        return index == 0U
            ? UiRect{370.0F, 216.0F, 570.0F, 44.0F}
            : UiRect{370.0F, 278.0F + static_cast<float>(index - 1U) * 48.0F, 570.0F, 44.0F};
    case MenuTab::Character:
        return UiRect{370.0F, 216.0F + static_cast<float>(index) * 58.0F, 600.0F, 44.0F};
    case MenuTab::Settings:
        return UiRect{340.0F, 216.0F + static_cast<float>(index) * 56.0F, 620.0F, 44.0F};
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

void addRoundedRect(
    novacore::render::RenderFrameInfo& frame,
    float x,
    float y,
    float width,
    float height,
    float radius,
    std::array<float, 4> color) {
    UiCanvas canvas;
    canvas.beginFrame();
    canvas.roundedRect({x, y, width, height}, radius, color);
    canvas.appendToRenderFrame(frame);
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

void addImage(
    novacore::render::RenderFrameInfo& frame,
    UiRect rect,
    std::string assetId,
    std::array<float, 4> tint = {0.12F, 0.24F, 0.28F, 0.95F}) {
    UiCanvas canvas;
    canvas.beginFrame();
    canvas.image(rect, std::move(assetId), tint);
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

void addCrosshair(
    novacore::render::RenderFrameInfo& frame,
    float centerX,
    float centerY,
    float gap,
    float length,
    std::array<float, 4> color) {
    UiCanvas canvas;
    canvas.beginFrame();
    canvas.crosshair(centerX, centerY, gap, length, color);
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

void addHudCrosshair(
    novacore::render::RenderFrameInfo& frame,
    const HudLayout& layout,
    float centerX,
    float centerY,
    float gap,
    float length,
    std::array<float, 4> color) {
    addCrosshair(
        frame,
        hudX(layout, centerX),
        hudY(layout, centerY),
        hudScale(layout, gap),
        hudScale(layout, length),
        color);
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

void addTopTabs(novacore::render::RenderFrameInfo& frame, MenuTab selectedTab) {
    constexpr float startX = 52.0F;
    constexpr float y = 142.0F;
    constexpr float tabWidth = 164.0F;
    constexpr float tabHeight = 38.0F;
    for (std::size_t index = 0; index < kTabs.size(); ++index) {
        const auto tab = kTabs[index];
        const bool selected = tab == selectedTab;
        const float x = startX + static_cast<float>(index) * (tabWidth + 8.0F);
        UiCanvas canvas;
        canvas.beginFrame();
        UiButtonStyle style{};
        style.radius = 8.0F;
        style.accent = selected ? palette::Accent : std::array<float, 4>{0.18F, 0.42F, 0.46F, 0.85F};
        style.selectedFill = palette::AccentSoft;
        canvas.button(
            {x, y, tabWidth, tabHeight},
            std::string([tab]() -> std::string_view {
            switch (tab) {
            case MenuTab::Play:
                return "PLAY";
            case MenuTab::Gamemodes:
                return "MODES";
            case MenuTab::Loadout:
                return "LOADOUT";
            case MenuTab::Character:
                return "OPERATOR";
            case MenuTab::Settings:
                return "SETTINGS";
            case MenuTab::Account:
                return "ACCOUNT";
            }
            return "TAB";
        }()),
            {},
            selected,
            style);
        canvas.appendToRenderFrame(frame);
    }
}

void addSelectableRow(
    novacore::render::RenderFrameInfo& frame,
    float x,
    float y,
    float width,
    std::string title,
    std::string value,
    bool selected,
    std::array<float, 4> accent = palette::Accent) {
    UiCanvas canvas;
    canvas.beginFrame();
    UiButtonStyle style{};
    style.accent = accent;
    style.selectedFill = {accent[0] * 0.36F, accent[1] * 0.36F, accent[2] * 0.36F, 0.95F};
    style.border = {accent[0] * 0.42F, accent[1] * 0.42F, accent[2] * 0.42F, 0.55F};
    canvas.button({x, y, width, 44.0F}, std::move(title), std::move(value), selected, style);
    canvas.appendToRenderFrame(frame);
}

void addStatBar(
    novacore::render::RenderFrameInfo& frame,
    float x,
    float y,
    std::string label,
    float value,
    std::array<float, 4> color = palette::Accent) {
    addText(frame, x, y, 1.0F, palette::TextSecondary, std::move(label));
    addProgress(frame, {x + 118.0F, y - 2.0F, 180.0F, 10.0F}, value, {0.06F, 0.08F, 0.09F, 1.0F}, color);
}

void renderDeploymentPlan(novacore::render::RenderFrameInfo& frame, bool range,
                          UiRect panel = {66.0F, 216.0F, 310.0F, 186.0F}, const dev::GreyboxWorld* prototype = nullptr) {
    static const auto facilityWorld = dev::createOuterFacilityWorld();
    static const auto rangeWorld = dev::createDevRangeGreyboxWorld();
    const auto& world = range ? rangeWorld : prototype ? *prototype : facilityWorld;
    addPanel(frame, panel.x, panel.y, panel.width, panel.height, 8.0F, palette::Accent, true);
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
        const auto color = shape.kind == dev::GreyboxPrimitiveKind::WallRunPanel ? palette::Accent : palette::TextSecondary;
        addRect(frame, x(shape.center.x - shape.halfExtents.x), y(shape.center.z + shape.halfExtents.z),
                std::max(1.2F, 2.0F * shape.halfExtents.x * scale),
                std::max(1.2F, 2.0F * shape.halfExtents.z * scale), color);
    }
    const float sx = x(world.playerSpawn.x);
    const float sy = y(world.playerSpawn.z);
    addLine(frame, sx - 4.0F, sy + 4.0F, sx, sy - 3.0F, palette::Warning);
    addLine(frame, sx, sy - 3.0F, sx + 4.0F, sy + 4.0F, palette::Warning);
    addText(frame, panel.x + 12.0F, panel.y + 10.0F, 1.2F, palette::Accent, range ? "RANGE" : prototype ? std::string(prototype->prototype->title) : "FREIGHT DOCK");
    addText(frame, panel.x + 12.0F, panel.y + panel.height - 17.0F, 1.0F, palette::Warning, "INSERTION");
}

int deploymentMapIndex(const dev::PrototypeMap* map) {
    if (!map) return 0;
    const auto& maps = dev::kPrototypeMaps;
    const auto it = std::find_if(maps.begin(), maps.end(),
        [map](const auto& candidate) { return candidate.slug == map->slug; });
    return it == maps.end() ? 0 : static_cast<int>(it - maps.begin()) + 1;
}

void renderPlayTab(
    novacore::render::RenderFrameInfo& frame,
    std::size_t selectedIndex,
    const weapons::AttachmentBuildSummary& buildSummary, const dev::GreyboxWorld* prototype) {
    renderDeploymentPlan(frame, selectedIndex == 1U, {66,216,310,186}, prototype);
    addText(frame, 68, 414, 1.25F, palette::Accent, "Left/Right or click plan   Change map");
    std::string mapDescription = prototype ? "Solo exploration" : "Freight dock / Target practice";
    if (const int index = deploymentMapIndex(prototype ? prototype->prototype : nullptr); index > 0) {
        mapDescription += "   " + std::to_string(index) + " / " + std::to_string(dev::kPrototypeMaps.size());
    }
    addSelectableRow(frame, 416.0F, 216.0F, 700.0F,
        prototype ? std::string(prototype->prototype->title) : "Outer Facility",
        mapDescription, selectedIndex == 0U);
    addSelectableRow(frame, 416.0F, 272.0F, 700.0F, "Firing Range", "Training drills", selectedIndex == 1U);
    addSelectableRow(frame, 416.0F, 328.0F, 700.0F, "Loadout", "Weapons and attachments", selectedIndex == 2U);
    const bool helion = prototype && prototype->prototype->slug == "helion";
    addSelectableRow(frame, 416, 384, 700, "Private Match with Bots",
        helion ? "Helion Station / 2 vs 2" : "Nysa-3 / 2 vs 2", selectedIndex == 3U);
    addSelectableRow(frame, 416, 440, 700, "Exit to desktop", "", selectedIndex == 4U);

    addLine(frame, 66, 502, 1116, 502, palette::Blueprint);
    addText(frame, 68, 526, 1.5F, palette::Accent, "EQUIPPED");
    addText(frame, 68, 553, 3.0F, palette::TextPrimary, buildSummary.effectiveWeapon.displayName);
    addMetric(frame, 418, 552, "MAGAZINE", std::to_string(buildSummary.effectiveMagazineSize));
    addMetric(frame, 718, 552, "RELOAD", fixedTwo(buildSummary.effectiveWeapon.reloadTimeSeconds) + " s");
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
    addImage(frame, {66.0F, 216.0F, 268.0F, 156.0F}, "assets/ui/icons/loadout.svg");
    addSelectableRow(frame, 370.0F, 216.0F, 570.0F, "Weapon", loadout.weaponId, selectedIndex == 0U, palette::Warning);

    for (std::size_t slotIndex = 0; slotIndex < weapons::kAttachmentSlotCount; ++slotIndex) {
        const auto slot = static_cast<weapons::AttachmentSlot>(slotIndex);
        const float y = 278.0F + static_cast<float>(slotIndex) * 48.0F;
        addSelectableRow(
            frame,
            370.0F,
            y,
            570.0F,
            std::string(weapons::attachmentSlotName(slot)),
            selectedAttachmentName(loadout, slot, attachments),
            selectedIndex == slotIndex + 1U,
            palette::Accent);
    }

    addPanel(frame, 66.0F, 402.0F, 268.0F, 148.0F, 10.0F, palette::Accent, true);
    const auto selectedSlot = selectedIndex == 0U
        ? weapons::AttachmentSlot::Optic
        : static_cast<weapons::AttachmentSlot>(std::min<std::size_t>(selectedIndex - 1U, weapons::kAttachmentSlotCount - 1U));
    addText(frame, 86.0F, 426.0F, 2.0F, palette::Accent, std::string(weapons::attachmentSlotName(selectedSlot)));
    addText(frame, 86.0F, 462.0F, 2.0F, palette::TextPrimary, selectedAttachmentName(loadout, selectedSlot, attachments));
    addText(frame, 86.0F, 498.0F, 1.0F, palette::TextSecondary, shortId(selectedAttachmentDesc(loadout, selectedSlot, attachments), 34));

    addPanel(frame, 970.0F, 216.0F, 230.0F, 294.0F, 10.0F, palette::Warning, true);
    addText(frame, 990.0F, 240.0F, 2.0F, palette::TextPrimary, "EFFECTIVE BUILD");
    addStatBar(frame, 990.0F, 286.0F, "Range", std::clamp(buildSummary.effectiveWeapon.maxRangeMeters / 100.0F, 0.0F, 1.0F));
    addStatBar(frame, 990.0F, 326.0F, "Control", std::clamp(1.0F - buildSummary.effectiveWeapon.recoilPitchPerShotDegrees * 4.0F, 0.0F, 1.0F), palette::Success);
    addStatBar(frame, 990.0F, 366.0F, "ADS", std::clamp(1.0F - buildSummary.effectiveWeapon.adsTimeSeconds, 0.0F, 1.0F), palette::Warning);
    addStatBar(frame, 990.0F, 406.0F, "Mobility", std::clamp(0.50F + buildSummary.mobilityModifier, 0.0F, 1.0F), palette::Accent);
    addMetric(frame, 990.0F, 456.0F, "MAG", std::to_string(buildSummary.effectiveMagazineSize));
}

void renderCharacterTab(novacore::render::RenderFrameInfo& frame, std::size_t selectedIndex) {
    addImage(frame, {72.0F, 216.0F, 260.0F, 260.0F}, "assets/ui/icons/operator.svg", {0.10F, 0.20F, 0.24F, 0.96F});
    addSelectableRow(frame, 370.0F, 216.0F, 600.0F, "Operator", "Vanguard Pilot", selectedIndex == 0U, palette::Accent);
    addSelectableRow(frame, 370.0F, 274.0F, 600.0F, "Helmet", "Pilot visor / US tactical shell", selectedIndex == 1U, palette::Accent);
    addSelectableRow(frame, 370.0F, 332.0F, 600.0F, "Armor", "Sci-fi plate carrier", selectedIndex == 2U, palette::Accent);
    addSelectableRow(frame, 370.0F, 390.0F, 600.0F, "Rig", "First-person arms socket pass", selectedIndex == 3U, palette::Accent);
    addPanel(frame, 370.0F, 466.0F, 600.0F, 76.0F, 10.0F, palette::Accent, true);
    addText(frame, 390.0F, 490.0F, 2.0F, palette::TextSecondary, "Asset worker is building the first A1 soldier/pilot hybrid blockout in parallel.");
}

void renderSettingsTab(
    novacore::render::RenderFrameInfo& frame,
    std::size_t selectedIndex,
    const settings::GameSettings& settings) {
    addImage(frame, {72.0F, 216.0F, 220.0F, 152.0F}, "assets/ui/icons/settings.svg");
    addSelectableRow(frame, 340.0F, 216.0F, 620.0F, "Mouse Sensitivity", fixedTwo(settings.mouse.sensitivityX), selectedIndex == 0U, palette::Accent);
    addSelectableRow(frame, 340.0F, 272.0F, 620.0F, "Controller Sensitivity", fixedTwo(settings.controller.lookSensitivityX), selectedIndex == 1U, palette::Accent);
    addSelectableRow(frame, 340.0F, 328.0F, 620.0F, "HUD Scale", fixedTwo(settings.video.hudScale), selectedIndex == 2U, palette::Accent);
    addSelectableRow(frame, 340.0F, 384.0F, 620.0F, "Aim Assist", std::string(yesNo(settings.controller.aimAssistEnabled)), selectedIndex == 3U, palette::Warning);
    addSelectableRow(frame, 340.0F, 440.0F, 620.0F, "Damage Numbers", std::string(yesNo(settings.gameplay.showDamageNumbers)), selectedIndex == 4U, palette::Warning);
    addSelectableRow(frame, 340.0F, 496.0F, 620.0F, "Hit Markers", std::string(yesNo(settings.gameplay.showHitMarkers)), selectedIndex == 5U, palette::Warning);
    addSelectableRow(frame, 340.0F, 552.0F, 620.0F, "Camera Motion", fixedTwo(settings.gameplay.screenShakeScale), selectedIndex == 6U, palette::Accent);
    addSelectableRow(frame, 340.0F, 608.0F, 620.0F, "Bloom", std::string(yesNo(settings.video.bloomEnabled)), selectedIndex == 7U, palette::Accent);
    addPanel(frame, 72.0F, 400.0F, 220.0F, 96.0F, 10.0F, palette::Accent, true);
    addText(frame, 90.0F, 424.0F, 2.0F, palette::TextPrimary, "LEFT/RIGHT");
    addText(frame, 90.0F, 456.0F, 1.0F, palette::TextSecondary, "Adjusts values live.");
}

void renderAccountTab(
    novacore::render::RenderFrameInfo& frame,
    std::size_t selectedIndex,
    const player::AccountStats& accountStats) {
    (void)selectedIndex;
    addPanel(frame, 72.0F, 218.0F, 460.0F, 238.0F, 10.0F, palette::Accent, true);
    addText(frame, 94.0F, 244.0F, 3.0F, palette::TextPrimary, accountStats.accountName);
    addMetric(frame, 96.0F, 304.0F, "LEVEL", std::to_string(accountStats.level));
    addMetric(frame, 96.0F, 338.0F, "K/D", fixedTwo(player::killDeathRatio(accountStats)));
    addMetric(frame, 96.0F, 372.0F, "WIN RATE", percent(player::winRate(accountStats)));
    addMetric(frame, 96.0F, 406.0F, "DAMAGE/MATCH", fixedOne(accountStats.damagePerMatch));

    addPanel(frame, 574.0F, 218.0F, 470.0F, 238.0F, 10.0F, palette::Warning, true);
    addText(frame, 596.0F, 244.0F, 2.0F, palette::Accent, "BEST WEAPON");
    addMetric(frame, 596.0F, 290.0F, "NAME", accountStats.bestWeapon.displayName);
    addMetric(frame, 596.0F, 324.0F, "ELIMS", std::to_string(accountStats.bestWeapon.eliminations));
    addMetric(frame, 596.0F, 358.0F, "ACCURACY", percent(player::weaponAccuracy(accountStats.bestWeapon)));
    addText(frame, 596.0F, 410.0F, 2.0F, palette::Warning, "BEST OPERATOR  " + accountStats.bestOperator.displayName);
}

void renderMainMenuShell(
    novacore::render::RenderFrameInfo& frame,
    MenuTab tab,
    std::size_t selectedIndex,
    const settings::GameSettings& settings,
    const weapons::WeaponLoadout& loadout,
    const weapons::AttachmentRegistry& attachments,
    const weapons::AttachmentBuildSummary& attachmentSummary,
    const player::AccountStats& accountStats, const dev::GreyboxWorld* prototype) {
    addRoundedRect(frame, 28.0F, 24.0F, 1218.0F, 650.0F, 16.0F, {0.010F, 0.017F, 0.021F, 0.76F});
    const float contentHeight = tab == MenuTab::Settings ? 464.0F : 422.0F;
    addRoundedRect(frame, 46.0F, 196.0F, 1180.0F, contentHeight, 14.0F, {0.018F, 0.030F, 0.036F, 0.82F});
    addLine(frame, 66.0F, 198.0F, 1206.0F, 198.0F, {0.05F, 0.28F, 0.34F, 0.95F});
    addHeader(frame, "NEMISIS", "Q/E or LB/RB   Tabs      Enter / A   Select      Esc / B   Back");
    addTopTabs(frame, tab);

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
        renderSettingsTab(frame, selectedIndex, settings);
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
    addRect(frame, 0.0F, 0.0F, 1280.0F, 720.0F, {0.005F, 0.012F, 0.014F, 1.0F});
    if (target == GameScreen::OuterFacility || target == GameScreen::DevRange)
        renderDeploymentPlan(frame, target == GameScreen::DevRange, {100, 92, 680, 360}, prototype);
    const auto destination = target == GameScreen::OuterFacility ? (prototype ? std::string(prototype->prototype->title) : "OUTER FACILITY") :
        target == GameScreen::DevRange ? "FIRING RANGE" : "MATCH PREVIEW";
    addText(frame, 810.0F, 128.0F, 3.0F, palette::TextPrimary, destination);
    addMetric(frame, 932.0F, 252.0F, "WEAPON", attachmentSummary.effectiveWeapon.displayName);
    addMetric(frame, 932.0F, 286.0F, "CLASS", std::string(weaponClassName(attachmentSummary.effectiveWeapon.weaponClass)));
    addMetric(frame, 932.0F, 320.0F, "MAG", std::to_string(attachmentSummary.effectiveMagazineSize));
    addProgress(frame, {120.0F, 510.0F, 990.0F, 20.0F}, progress, {0.05F, 0.07F, 0.075F, 1.0F}, palette::Accent);
    addText(frame, 120.0F, 552.0F, 2.0F, palette::TextSecondary, "ESC / B   CANCEL");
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
    float physicalSightWeight) {
    const float crosshairGap = 6.0F +
        (sample.fire.movementSpreadDegrees * 1.4F) -
        (std::clamp(sample.weapon.adsAlpha, 0.0F, 1.0F) * 1.6F);
    if (physicalSightWeight < 0.995F) {
        auto ink = palette::TextPrimary;
        ink[3] *= 1.0F - physicalSightWeight;
        addHudCrosshair(frame, layout, 640.0F, 360.0F, std::max(4.0F, crosshairGap), 12.0F, ink);
    }
    renderHitFeedback(frame, sample.rangeSession, settings.gameplay, layout);

    MatchHudState vitals;
    vitals.health = sample.playerHealth.health;
    vitals.maxHealth = sample.playerHealth.maxHealth;
    vitals.weaponName = attachmentSummary.effectiveWeapon.displayName;
    vitals.ammo = sample.weapon.ammoInMagazine;
    vitals.magazineSize = attachmentSummary.effectiveMagazineSize;
    vitals.reloading = sample.weapon.reloading;
    vitals.reloadProgress = sample.weapon.reloadProgress;
    vitals.safeArea = settings.video.menuSafeArea;
    UiCanvas combat;
    combat.beginFrame();
    drawReflexSightDot(combat, sample.weapon.weaponId, physicalSightWeight);
    drawCombatVitals(combat, vitals);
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
        const float x = layout.safeInsetX, y = layout.safeInsetY;
        addHudPanel(frame, layout, x, y, 285, 56, 3, palette::Accent, true);
        addHudText(frame, layout, x + 14, y + 9, 1.85F, palette::TextPrimary, std::string(prototype->title) + (world.night ? "  /  Night" : "  /  Day"));
        addHudText(frame, layout, x + 14, y + 34, 1.15F, palette::TextSecondary, "T  Day/Night    P  Respawn    Esc  Maps");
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
    MenuPointerState pointer) {
    // Keep tracking the pointer while the menu is closed. Only movement on a
    // visible menu should transfer restored keyboard or controller focus.
    const bool pointerMoved = previousPointer_.available &&
        (pointer.x != previousPointer_.x || pointer.y != previousPointer_.y);
    previousPointer_ = pointer;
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
        if (pressed(actions, input::actions::MenuBack) || pressed(actions, input::actions::SelectMainMenu)) {
            setScreen(GameScreen::MainMenu);
        }
        return;
    }

    if (tab_ != MenuTab::Play && pressed(actions, input::actions::MenuBack)) {
        setTab(MenuTab::Play);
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
    screen_ = GameScreen::Loading;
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
    float physicalSightWeight) const {
    const auto layout = makeHudLayout(backendFrameStats, settings);
    addRect(frame, 0.0F, 0.0F, layout.screenWidth, layout.screenHeight, {0.0F, 0.0F, 0.0F, 0.05F});

    const auto firstRect = frame.debugRects.size();
    const auto firstLine = frame.debugLines.size();
    const auto firstText = frame.debugTexts.size();
    if (screen_ == GameScreen::Loading) {
        renderLoadingScreen(frame, loadingTarget_, loadingProgress_, attachmentSummary, prototypePreview());
    } else if (screen_ == GameScreen::MainMenu) {
        renderMainMenuShell(frame, tab_, selectedIndex_, settings, loadout, attachments, attachmentSummary, accountStats, prototypePreview());
        if (tab_ == MenuTab::Gamemodes && duelConnectionError_) {
            addText(frame, 68, 468, 1.8F, palette::Warning, "Local server unavailable. Start the server and join again.");
        }
    } else if (gameplayActive()) {
        renderDevRangeHud(frame, sample, attachmentSummary, settings, layout, screen_ == GameScreen::OuterFacility, greyboxWorld, physicalSightWeight);
    } else {
        renderPlaceholderMode(frame, screen_);
    }

    if (!gameplayActive()) {
        fitInterfaceCanvas(frame, backendFrameStats, firstRect, firstLine, firstText);
    }
    if (debugOverlayEnabled_) {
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
    return screen_ == GameScreen::DevRange || screen_ == GameScreen::OuterFacility;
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
            quitRequested_ = true;
        }
        break;
    case MenuTab::Gamemodes:
        if (selectedIndex_ == 0U) {
            duelConnectionError_ = false;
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
    showMainMenu(MenuTab::Gamemodes);
    duelConnectionError_ = true;
}

void GameMenu::startLoading(GameScreen target) {
    loadingTarget_ = target;
    loadingProgress_ = 0.0F;
    screen_ = GameScreen::Loading;
}

void GameMenu::setTab(MenuTab tab) {
    tab_ = tab;
    selectedIndex_ = 0U;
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
        case 3:
            settings::toggleAimAssist(settings);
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
        case 7:
            settings.video.bloomEnabled = !settings.video.bloomEnabled;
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
        auto it = std::find(kWeaponCycle.begin(), kWeaponCycle.end(), loadout.weaponId);
        if (it == kWeaponCycle.end()) {
            it = kWeaponCycle.begin();
        }
        const int index = static_cast<int>(std::distance(kWeaponCycle.begin(), it));
        const int next = (index + direction + static_cast<int>(kWeaponCycle.size())) % static_cast<int>(kWeaponCycle.size());
        loadout.weaponId = std::string(kWeaponCycle[static_cast<std::size_t>(next)]);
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
    for (std::size_t index = 0; index < kTabs.size(); ++index) {
        if (!pointerInside(pointer, tabRect(index))) {
            continue;
        }
        if (pointer.primaryPressed) {
            setTab(kTabs[index]);
        }
        return;
    }

    if (tab_ == MenuTab::Play && pointer.primaryPressed && pointerInside(pointer, {66,216,310,214})) {
        selectedIndex_ = 0;
        cyclePrototype(pointer.x < 221 ? -1 : 1);
        return;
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
        return 5U;
    case MenuTab::Gamemodes:
        return 3U;
    case MenuTab::Loadout:
        return 1U + weapons::kAttachmentSlotCount;
    case MenuTab::Character:
        return 4U;
    case MenuTab::Settings:
        return 8U;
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
