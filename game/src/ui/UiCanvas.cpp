#include "nemisis/ui/UiCanvas.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

namespace nemisis::ui {

void drawCombatVitals(UiCanvas& canvas, const MatchHudState& state) {
    constexpr UiColor ink{0.93F, 0.97F, 0.98F, 1.0F};
    constexpr UiColor secondary{0.57F, 0.70F, 0.73F, 1.0F};
    constexpr UiColor cyan{0.12F, 0.87F, 0.92F, 1.0F};
    constexpr UiColor orange{1.0F, 0.62F, 0.30F, 1.0F};
    constexpr UiColor background{0.015F, 0.035F, 0.044F, 0.88F};
    constexpr UiColor rail{0.11F, 0.20F, 0.22F, 0.95F};
    const float safe = std::clamp(state.safeArea, 0.80F, 1.0F);
    const float insetX = 18.0F + (1.0F - safe) * 640.0F;
    const float insetY = 16.0F + (1.0F - safe) * 360.0F;
    const float y = 720.0F - insetY - 86.0F;
    const float x = insetX;
    const float hp = state.maxHealth > 0.0F ? std::clamp(state.health / state.maxHealth, 0.0F, 1.0F) : 0.0F;
    const UiColor hpColor = hp <= 0.30F ? palette::Danger : hp <= 0.62F ? orange : cyan;
    canvas.rect({x, y + 12.0F, 220.0F, 62.0F}, background);
    canvas.line(x, y + 12.0F, x + 12.0F, y, hpColor);
    canvas.line(x + 12.0F, y, x + 72.0F, y, hpColor);
    canvas.line(x, y + 12.0F, x, y + 74.0F, hpColor);
    canvas.text(x + 14.0F, y + 10.0F, 1.05F, secondary, "OPERATOR");
    canvas.shadowedText(x + 14.0F, y + 28.0F, 2.35F, ink,
                        std::to_string(static_cast<unsigned>(std::ceil(std::max(0.0F, state.health)))));
    canvas.text(x + 90.0F, y + 39.0F, 1.1F, secondary,
                "/ " + std::to_string(static_cast<unsigned>(std::ceil(std::max(0.0F, state.maxHealth)))));
    for (int segment = 0; segment < 10; ++segment) {
        canvas.progressBar({x + 14.0F + segment * 19.5F, y + 62.0F, 16.0F, 5.0F},
                           std::clamp(hp * 10.0F - segment, 0.0F, 1.0F), rail, hpColor);
    }

    const float right = 1280.0F - insetX - 244.0F;
    canvas.rect({right, y + 12.0F, 244.0F, 62.0F}, background);
    canvas.line(right + 244.0F, y + 12.0F, right + 232.0F, y, cyan);
    canvas.line(right + 232.0F, y, right + 172.0F, y, cyan);
    canvas.line(right + 244.0F, y + 12.0F, right + 244.0F, y + 74.0F, cyan);
    const auto weapon = state.weaponName.empty() ? std::string("WEAPON") : state.weaponName;
    canvas.text(right + 14.0F, y + 10.0F, UiCanvas::fitTextScale(weapon, 210.0F, 1.05F), secondary, weapon);
    canvas.shadowedText(right + 14.0F, y + 28.0F, 2.35F, ink, std::to_string(state.ammo));
    if (state.magazineSize > 0) {
        canvas.text(right + 93.0F, y + 40.0F, 1.1F, secondary, "/ " + std::to_string(state.magazineSize));
    }
    const float rounds = state.magazineSize ? std::clamp(static_cast<float>(state.ammo) / state.magazineSize, 0.0F, 1.0F) : 0.0F;
    const bool low = state.magazineSize && rounds <= 0.25F;
    if (state.reloading || low) {
        canvas.text(right + 130.0F, y + 39.0F, 1.05F, orange,
                    state.reloading ? "RELOADING" : state.ammo == 0 ? "EMPTY" : "LOW AMMO");
    }
    const float progress = state.reloading ? state.reloadProgress : rounds;
    for (int segment = 0; segment < 10; ++segment) {
        canvas.progressBar({right + 14.0F + segment * 21.5F, y + 62.0F, 18.0F, 5.0F},
                           std::clamp(progress * 10.0F - segment, 0.0F, 1.0F),
                           rail, state.reloading || low ? orange : cyan);
    }

}

void drawReflexSightDot(UiCanvas& canvas, std::string_view weaponId, float sightWeight) {
    if ((weaponId != "smg_01" && weaponId != "shotgun_01") || sightWeight <= 0.98F) return;
    // The collimated dot comes into view after the eye enters the optic's aperture.
    const float intensity = std::clamp((sightWeight - 0.98F) * 50.0F, 0.0F, 1.0F);
    canvas.rect({638.0F, 358.0F, 4.0F, 4.0F}, {1.0F, 0.20F, 0.045F, 0.22F * intensity});
    canvas.rect({639.0F, 359.0F, 2.0F, 2.0F}, {1.0F, 0.42F, 0.12F, intensity});
}

void drawMatchHud(UiCanvas& canvas, const MatchHudState& state) {
    constexpr UiColor ink{0.93F, 0.97F, 0.98F, 1.0F};
    constexpr UiColor secondary{0.57F, 0.70F, 0.73F, 1.0F};
    constexpr UiColor cyan{0.12F, 0.87F, 0.92F, 1.0F};
    constexpr UiColor orange{1.0F, 0.62F, 0.30F, 1.0F};
    constexpr UiColor background{0.015F, 0.035F, 0.044F, 0.88F};
    constexpr UiColor rail{0.11F, 0.20F, 0.22F, 0.95F};
    const float safe = std::clamp(state.safeArea, 0.80F, 1.0F);
    const float insetY = 16.0F + (1.0F - safe) * 360.0F;
    const auto centered = [&](float x, float y, float size, UiColor color, const std::string& text) {
        canvas.shadowedText(x - UiCanvas::measureText(text, size).width * 0.5F, y, size, color, text);
    };
    const float top = insetY;
    canvas.roundedRect({461.0F, top, 358.0F, 54.0F}, 3.0F, background);
    if (state.waiting) {
        canvas.rect({463.0F, top, 354.0F, 2.0F}, rail);
        centered(640.0F, top + 22.0F, 1.65F, ink, "WAITING FOR OPERATORS");
        return;
    }

    const auto drawSide = [&](float left, bool local) {
        const unsigned score = local ? state.ownScore : state.enemyScore;
        const auto accent = local ? cyan : orange;
        const auto label = local ? (state.teamMode ? "YOUR TEAM" : "YOU") :
                                   (state.teamMode ? "RIVALS" : "OPPONENT");
        centered(left + 56.0F, top + 6.0F, 1.0F, accent, label);
        centered(left + 56.0F, top + 19.0F, 2.55F, ink, std::to_string(score));
        if (state.scoreLimit) {
            canvas.progressBar({left + 8.0F, top + 46.0F, 96.0F, 3.0F},
                               std::min(1.0F, static_cast<float>(score) / state.scoreLimit), rail, accent);
        }
    };
    drawSide(461.0F, true);
    drawSide(707.0F, false);
    canvas.line(575.0F, top + 8.0F, 575.0F, top + 46.0F, rail);
    canvas.line(705.0F, top + 8.0F, 705.0F, top + 46.0F, rail);
    const auto mode = state.teamMode ? std::to_string(state.teamSize) + "V" + std::to_string(state.teamSize) : "DUEL";
    centered(640.0F, top + 5.0F, 1.0F, secondary, mode);
    const unsigned minutes = state.secondsRemaining / 60;
    const unsigned seconds = state.secondsRemaining % 60;
    const auto clock = std::to_string(minutes) + (seconds < 10 ? ":0" : ":") + std::to_string(seconds);
    centered(640.0F, top + 18.0F, 1.85F, state.secondsRemaining <= 15 ? orange : ink, clock);
    if (state.scoreLimit) {
        centered(640.0F, top + 38.0F, 1.0F, secondary, "FIRST TO " + std::to_string(state.scoreLimit));
    }

    drawCombatVitals(canvas, state);

    if (state.finished) {
        const std::string result = state.interrupted ? "MATCH INTERRUPTED" :
            state.ownScore == state.enemyScore ? "DRAW" : state.ownScore > state.enemyScore ? "VICTORY" : "DEFEAT";
        centered(640.0F, 290.0F, 3.2F, orange, result);
    } else if (state.eliminated) {
        centered(640.0F, 290.0F, 2.4F, orange, "REDEPLOY  " + std::to_string(state.respawnSeconds));
    } else {
        auto crosshair = ink;
        crosshair[3] *= 1.0F - std::clamp(state.physicalSightWeight, 0.0F, 1.0F);
        if (crosshair[3] > 0.005F) {
            canvas.crosshair(640.0F, 360.0F, 4.0F, 7.0F, crosshair);
        }
        drawReflexSightDot(canvas, state.weaponId, state.physicalSightWeight);
        if (!state.movement.empty()) {
            centered(640.0F, 406.0F, 1.05F, cyan, state.movement);
        }
        if (state.showHitMarkers && state.hitRemaining > 0.0F) {
            const float remaining = std::clamp(state.hitRemaining, 0.0F, 1.0F);
            auto hit = orange;
            hit[3] *= std::min(remaining * 3.0F, 1.0F);
            const float inner = state.reducedMotion ? 8.0F : 7.0F + 3.0F * remaining;
            for (const float sx : {-1.0F, 1.0F}) {
                for (const float sy : {-1.0F, 1.0F}) {
                    canvas.line(640.0F + sx * inner, 360.0F + sy * inner,
                                640.0F + sx * (inner + 6.0F), 360.0F + sy * (inner + 6.0F), hit);
                }
            }
        }
        if (state.showHitMarkers && state.eliminationRemaining > 0.0F) {
            const float opacity = std::clamp(4.0F * state.eliminationRemaining, 0.0F, 1.0F);
            constexpr float left = 583.0F, topEdge = 381.0F;
            canvas.rect({left, topEdge, 114.0F, 17.0F}, {background[0], background[1], background[2], 0.90F * opacity});
            canvas.rect({left, topEdge, 2.0F, 17.0F}, {orange[0], orange[1], orange[2], opacity});
            constexpr float textScale = 1.35F;
            const auto width = UiCanvas::measureText("ELIMINATION", textScale).width;
            canvas.text(640.0F - width * 0.5F, topEdge + 3.0F, textScale, {ink[0], ink[1], ink[2], opacity}, "ELIMINATION");
        }
    }
}

namespace {

[[nodiscard]] float clampedProgress(float value) {
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] UiColor faded(UiColor color, float alphaScale) {
    color[3] = std::clamp(color[3] * alphaScale, 0.0F, 1.0F);
    return color;
}

[[nodiscard]] UiRect inset(UiRect rect, float amount) {
    return UiRect{
        rect.x + amount,
        rect.y + amount,
        std::max(0.0F, rect.width - (amount * 2.0F)),
        std::max(0.0F, rect.height - (amount * 2.0F)),
    };
}

[[nodiscard]] float textWidth(std::string_view text, float scale) {
    float longest = 0.0F;
    float current = 0.0F;
    for (const char c : text) {
        if (c == '\n') {
            longest = std::max(longest, current);
            current = 0.0F;
            continue;
        }
        current += std::max(1.0F, scale) * 6.0F;
    }
    return std::max(longest, current);
}

[[nodiscard]] float textLineCount(std::string_view text) {
    float lines = 1.0F;
    for (const char c : text) {
        if (c == '\n') {
            lines += 1.0F;
        }
    }
    return lines;
}

void appendRectPrimitive(novacore::render::RenderFrameInfo& frame, UiRect rect, UiColor color) {
    if (rect.width <= 0.0F || rect.height <= 0.0F || color[3] <= 0.0F) {
        return;
    }

    frame.debugRects.push_back(novacore::render::DebugRect{
        rect.x,
        rect.y,
        rect.width,
        rect.height,
        color,
    });
}

void appendRoundedRectPrimitive(novacore::render::RenderFrameInfo& frame, UiRect rect, float radius, UiColor color) {
    const float maxRadius = std::min(rect.width, rect.height) * 0.5F;
    radius = std::clamp(radius, 0.0F, maxRadius);
    if (radius <= 0.5F) {
        appendRectPrimitive(frame, rect, color);
        return;
    }

    appendRectPrimitive(
        frame,
        UiRect{rect.x + radius, rect.y, std::max(0.0F, rect.width - (radius * 2.0F)), rect.height},
        color);
    appendRectPrimitive(
        frame,
        UiRect{rect.x, rect.y + radius, radius, std::max(0.0F, rect.height - (radius * 2.0F))},
        color);
    appendRectPrimitive(
        frame,
        UiRect{rect.x + rect.width - radius, rect.y + radius, radius, std::max(0.0F, rect.height - (radius * 2.0F))},
        color);
}

void appendCommandToFrame(const UiCommand& command, novacore::render::RenderFrameInfo& frame) {
    switch (command.kind) {
    case UiCommandKind::Rect:
        appendUiRect(frame, command.rect, command.color);
        break;
    case UiCommandKind::RoundedRect:
        appendRoundedRectPrimitive(frame, command.rect, command.radius, command.color);
        break;
    case UiCommandKind::Line:
        appendUiLine(frame, command.x0, command.y0, command.x1, command.y1, command.color);
        break;
    case UiCommandKind::Text:
        appendUiText(frame, command.x0, command.y0, command.scale, command.color, command.text);
        break;
    case UiCommandKind::ProgressBar:
        appendUiRect(frame, command.rect, command.secondaryColor);
        appendUiRect(
            frame,
            UiRect{
                command.rect.x,
                command.rect.y,
                command.rect.width * clampedProgress(command.value),
                command.rect.height,
            },
            command.color);
        break;
    case UiCommandKind::Crosshair: {
        const float cx = command.x0;
        const float cy = command.y0;
        const float gap = command.radius;
        const float length = command.value;
        appendUiLine(frame, cx - gap - length, cy, cx - gap, cy, command.color);
        appendUiLine(frame, cx + gap, cy, cx + gap + length, cy, command.color);
        appendUiLine(frame, cx, cy - gap - length, cx, cy - gap, command.color);
        appendUiLine(frame, cx, cy + gap, cx, cy + gap + length, command.color);
        break;
    }
    case UiCommandKind::Image:
        appendUiRect(frame, command.rect, command.secondaryColor);
        appendUiRect(
            frame,
            UiRect{
                command.rect.x + 2.0F,
                command.rect.y + 2.0F,
                std::max(0.0F, command.rect.width - 4.0F),
                std::max(0.0F, command.rect.height - 4.0F),
            },
            command.color);
        appendUiText(
            frame,
            command.rect.x + 8.0F,
            command.rect.y + std::max(18.0F, command.rect.height - 18.0F),
            1.0F,
            palette::TextPrimary,
            command.assetId);
        break;
    }
}

} // namespace

void UiCanvas::beginFrame(UiFrameDesc desc) {
    frame_ = desc;
    clear();
}

void UiCanvas::clear() {
    commands_.clear();
}

void UiCanvas::rect(UiRect rect, UiColor color) {
    UiCommand command{};
    command.kind = UiCommandKind::Rect;
    command.rect = rect;
    command.color = color;
    commands_.push_back(std::move(command));
}

void UiCanvas::roundedRect(UiRect rect, float radius, UiColor color) {
    UiCommand command{};
    command.kind = UiCommandKind::RoundedRect;
    command.rect = rect;
    command.radius = std::max(0.0F, radius);
    command.color = color;
    commands_.push_back(std::move(command));
}

void UiCanvas::line(float x0, float y0, float x1, float y1, UiColor color) {
    UiCommand command{};
    command.kind = UiCommandKind::Line;
    command.x0 = x0;
    command.y0 = y0;
    command.x1 = x1;
    command.y1 = y1;
    command.color = color;
    commands_.push_back(std::move(command));
}

void UiCanvas::text(float x, float y, float scale, UiColor color, std::string text) {
    UiCommand command{};
    command.kind = UiCommandKind::Text;
    command.x0 = x;
    command.y0 = y;
    command.scale = std::max(0.1F, scale);
    command.color = color;
    command.text = std::move(text);
    commands_.push_back(std::move(command));
}

void UiCanvas::progressBar(UiRect rect, float value, UiColor background, UiColor foreground) {
    UiCommand command{};
    command.kind = UiCommandKind::ProgressBar;
    command.rect = rect;
    command.value = clampedProgress(value);
    command.secondaryColor = background;
    command.color = foreground;
    commands_.push_back(std::move(command));
}

void UiCanvas::crosshair(float centerX, float centerY, float gap, float length, UiColor color) {
    UiCommand command{};
    command.kind = UiCommandKind::Crosshair;
    command.x0 = centerX;
    command.y0 = centerY;
    command.radius = std::max(0.0F, gap);
    command.value = std::max(0.0F, length);
    command.color = color;
    commands_.push_back(std::move(command));
}

void UiCanvas::image(UiRect rect, std::string assetId, UiColor tint) {
    UiCommand command{};
    command.kind = UiCommandKind::Image;
    command.rect = rect;
    command.assetId = std::move(assetId);
    command.color = tint;
    command.secondaryColor = palette::Blueprint;
    commands_.push_back(std::move(command));
}

void UiCanvas::shadowedText(
    float x,
    float y,
    float scale,
    UiColor color,
    std::string textValue,
    UiColor shadow,
    float offset) {
    const float safeOffset = std::max(0.0F, offset);
    text(x + safeOffset, y + safeOffset, scale, shadow, textValue);
    text(x, y, scale, color, std::move(textValue));
}

void UiCanvas::outlinedText(float x, float y, float scale, UiColor color, std::string textValue, UiColor outline) {
    const float offset = std::max(1.0F, scale * 0.45F);
    text(x - offset, y, scale, outline, textValue);
    text(x + offset, y, scale, outline, textValue);
    text(x, y - offset, scale, outline, textValue);
    text(x, y + offset, scale, outline, textValue);
    text(x, y, scale, color, std::move(textValue));
}

void UiCanvas::panel(UiRect rect, UiPanelStyle style) {
    const float radius = std::max(0.0F, style.radius);
    roundedRect(rect, radius, style.fill);
    if (style.showBorder && style.borderWidth > 0.0F) {
        const float width = std::max(1.0F, style.borderWidth);
        const auto topLeft = inset(rect, width * 0.5F);
        line(topLeft.x + radius, topLeft.y, topLeft.x + topLeft.width - radius, topLeft.y, style.border);
        line(topLeft.x + radius, topLeft.y + topLeft.height, topLeft.x + topLeft.width - radius, topLeft.y + topLeft.height, style.border);
        line(topLeft.x, topLeft.y + radius, topLeft.x, topLeft.y + topLeft.height - radius, style.border);
        line(topLeft.x + topLeft.width, topLeft.y + radius, topLeft.x + topLeft.width, topLeft.y + topLeft.height - radius, style.border);
    }
    if (style.showAccent) {
        roundedRect(
            UiRect{rect.x, rect.y + style.radius, 4.0F, std::max(0.0F, rect.height - (style.radius * 2.0F))},
            2.0F,
            style.accent);
    }
}

void UiCanvas::button(UiRect rect, std::string label, std::string value, bool selected, UiButtonStyle style) {
    UiPanelStyle panelStyle{};
    panelStyle.fill = selected ? style.selectedFill : style.fill;
    panelStyle.border = selected ? style.accent : style.border;
    panelStyle.accent = style.accent;
    panelStyle.radius = style.radius;
    panelStyle.borderWidth = selected ? 2.0F : 1.0F;
    panelStyle.showAccent = selected;
    panel(rect, panelStyle);

    const float labelScale = fitTextScale(label, std::max(80.0F, rect.width * 0.52F), 2.0F, 1.0F);
    shadowedText(
        rect.x + 18.0F,
        rect.y + std::max(8.0F, (rect.height - (labelScale * 7.0F)) * 0.5F),
        labelScale,
        selected ? style.text : style.mutedText,
        std::move(label),
        {0.0F, 0.0F, 0.0F, selected ? 0.78F : 0.55F},
        selected ? 2.0F : 1.0F);

    if (!value.empty()) {
        const float valueScale = fitTextScale(value, std::max(72.0F, rect.width * 0.36F), 2.0F, 0.85F);
        const auto metrics = measureText(value, valueScale);
        shadowedText(
            rect.x + rect.width - metrics.width - 18.0F,
            rect.y + std::max(8.0F, (rect.height - metrics.height) * 0.5F),
            valueScale,
            style.text,
            std::move(value),
            {0.0F, 0.0F, 0.0F, 0.65F},
            1.0F);
    }
}

void UiCanvas::pill(UiRect rect, std::string label, UiColor fill, UiColor textColor) {
    UiPanelStyle style{};
    style.fill = fill;
    style.border = faded(textColor, 0.35F);
    style.radius = rect.height * 0.5F;
    style.borderWidth = 1.0F;
    panel(rect, style);
    const float scale = fitTextScale(label, rect.width - 18.0F, 1.0F, 0.65F);
    const auto metrics = measureText(label, scale);
    text(
        rect.x + ((rect.width - metrics.width) * 0.5F),
        rect.y + ((rect.height - metrics.height) * 0.5F),
        scale,
        textColor,
        std::move(label));
}

void UiCanvas::divider(float x0, float y0, float x1, float y1, UiColor color) {
    line(x0, y0, x1, y1, color);
}

void UiCanvas::appendToRenderFrame(novacore::render::RenderFrameInfo& frame) const {
    for (const auto& command : commands_) {
        appendCommandToFrame(command, frame);
    }
}

const std::vector<UiCommand>& UiCanvas::commands() const {
    return commands_;
}

std::size_t UiCanvas::commandCount() const {
    return commands_.size();
}

UiFrameDesc UiCanvas::frameDesc() const {
    return frame_;
}

UiTextMetrics UiCanvas::measureText(std::string_view textValue, float scale) {
    const float safeScale = std::max(0.1F, scale);
    return UiTextMetrics{
        textWidth(textValue, safeScale),
        textLineCount(textValue) * safeScale * 7.0F,
        safeScale * 8.0F,
    };
}

float UiCanvas::fitTextScale(std::string_view textValue, float maxWidth, float preferredScale, float minScale) {
    const float safePreferred = std::max(0.1F, preferredScale);
    const float width = measureText(textValue, safePreferred).width;
    if (width <= std::max(1.0F, maxWidth)) {
        return safePreferred;
    }
    const float scaled = safePreferred * (std::max(1.0F, maxWidth) / std::max(1.0F, width));
    return std::clamp(scaled, std::max(0.1F, minScale), safePreferred);
}

void appendUiRect(novacore::render::RenderFrameInfo& frame, UiRect rect, UiColor color) {
    appendRectPrimitive(frame, rect, color);
}

void appendUiLine(
    novacore::render::RenderFrameInfo& frame,
    float x0,
    float y0,
    float x1,
    float y1,
    UiColor color) {
    frame.debugLines.push_back(novacore::render::DebugLine{x0, y0, x1, y1, color});
}

void appendUiText(
    novacore::render::RenderFrameInfo& frame,
    float x,
    float y,
    float scale,
    UiColor color,
    std::string text) {
    frame.debugTexts.push_back(novacore::render::DebugText{x, y, scale, color, std::move(text)});
}

} // namespace nemisis::ui
