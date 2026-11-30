#include "nemisis/ui/UiCanvas.hpp"

#include <algorithm>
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

void testCanvasRecordsAndFlushesCommands() {
    nemisis::ui::UiCanvas canvas;
    canvas.beginFrame(nemisis::ui::UiFrameDesc{1920.0F, 1080.0F, 1.0F});
    canvas.roundedRect({10.0F, 20.0F, 200.0F, 80.0F}, 8.0F, nemisis::ui::palette::Panel);
    canvas.text(24.0F, 40.0F, 2.0F, nemisis::ui::palette::TextPrimary, "NEMISIS");
    canvas.progressBar(
        {24.0F, 72.0F, 120.0F, 12.0F},
        0.5F,
        nemisis::ui::palette::PanelRaised,
        nemisis::ui::palette::Accent);
    canvas.image({180.0F, 72.0F, 64.0F, 32.0F}, "assets/ui/icons/loadout.svg", nemisis::ui::palette::Blueprint);
    canvas.crosshair(640.0F, 360.0F, 6.0F, 12.0F, nemisis::ui::palette::TextPrimary);

    expect(canvas.commandCount() == 5, "canvas records semantic commands");
    expect(canvas.frameDesc().width == 1920.0F, "canvas stores frame width");

    novacore::render::RenderFrameInfo frame{};
    canvas.appendToRenderFrame(frame);
    expect(frame.debugRects.size() == 7, "rounded rect segments, image placeholder, and progress bar flush to debug rects");
    expect(frame.debugTexts.size() == 2, "text and image asset label flush to debug text");
    expect(frame.debugLines.size() == 4, "crosshair flushes to four lines");
}

void testImmediateHelpersAppendToFrame() {
    novacore::render::RenderFrameInfo frame{};
    nemisis::ui::appendUiRect(frame, {1.0F, 2.0F, 3.0F, 4.0F}, nemisis::ui::palette::Accent);
    nemisis::ui::appendUiLine(frame, 0.0F, 0.0F, 10.0F, 10.0F, nemisis::ui::palette::Warning);
    nemisis::ui::appendUiText(frame, 8.0F, 9.0F, 2.0F, nemisis::ui::palette::TextSecondary, "HUD");

    expect(frame.debugRects.size() == 1, "appendUiRect writes one rect");
    expect(frame.debugLines.size() == 1, "appendUiLine writes one line");
    expect(frame.debugTexts.size() == 1, "appendUiText writes one text");
}

void testMatchHudUsesMatchState() {
    using namespace nemisis::ui;
    MatchHudState state{};
    state.ownScore = 3;
    state.enemyScore = 7;
    state.scoreLimit = 12;
    state.secondsRemaining = 65;
    state.health = 45;
    state.maxHealth = 100;
    state.weaponName = "M4 SERVICE RIFLE";
    state.magazineSize = 30;
    state.ammo = 4;
    state.hitRemaining = 1;
    UiCanvas canvas;
    const auto render = [&] {
        canvas.beginFrame();
        drawMatchHud(canvas, state);
    };
    const auto hasText = [&](std::string_view text) {
        return std::any_of(canvas.commands().begin(), canvas.commands().end(), [&](const auto& command) {
            return command.kind == UiCommandKind::Text && command.text == text;
        });
    };
    const auto markerLines = [&] {
        return std::count_if(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
            return command.kind == UiCommandKind::Line && command.color[0] == 1.0F &&
                command.x0 > 600.0F && command.x0 < 680.0F;
        });
    };
    render();
    expect(hasText("3") && hasText("7") && hasText("1:05"), "score and clock use live match values");
    expect(hasText("YOU") && hasText("OPPONENT") && hasText("FIRST TO 12"), "duel identifies the score owners and objective");
    state.teamMode = true;
    state.teamSize = 6;
    render();
    expect(hasText("6V6") && hasText("YOUR TEAM") && hasText("RIVALS") && !hasText("DUEL"),
           "squad scoreboard uses the negotiated team size");
    expect(hasText("45") && hasText("4") && hasText("/ 30") && hasText("LOW AMMO"),
        "health and magazine values remain visible at low ammo");
    expect(markerLines() == 4, "a confirmed hit shows four marker arms");
    state.physicalSightWeight = 1.0F;
    render();
    expect(std::none_of(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
        return command.kind == UiCommandKind::Crosshair;
    }) && markerLines() == 4, "physical sights replace the reticle but retain hit confirmation");
    const auto hasReflexDot = [&] {
        return std::any_of(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
            return command.kind == UiCommandKind::Rect && command.rect.x == 639.0F && command.rect.y == 359.0F;
        });
    };
    expect(!hasReflexDot(), "an iron sight has no illuminated optic dot");
    state.weaponId = "smg_01";
    render();
    expect(hasReflexDot(), "aligned reflex optic provides a small aiming reference");
    state.physicalSightWeight = 0.0F;
    render();
    expect(!hasReflexDot(), "optic dot disappears when the eye leaves the sight");
    state.reducedMotion = true;
    state.hitRemaining = 0.5F;
    render();
    const auto hitLine = std::find_if(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
        return command.kind == UiCommandKind::Line && command.color[0] == 1.0F &&
            command.x0 > 600.0F && command.x0 < 680.0F;
    });
    expect(hitLine != canvas.commands().end() && hitLine->x0 == 632.0F,
        "reduced motion keeps the hit marker in a fixed position");
    state.safeArea = 0.8F;
    render();
    const auto healthPanel = std::find_if(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
        return command.kind == UiCommandKind::Rect && command.rect.width == 220.0F;
    });
    expect(healthPanel != canvas.commands().end() && healthPanel->rect.x > 140.0F,
        "safe area moves the health panel away from the edge");
    state.showHitMarkers = false;
    state.eliminationRemaining = 1.0F;
    render();
    expect(markerLines() == 0 && !hasText("ELIMINATION"), "marker setting hides confirmed hit and elimination feedback");
    state.showHitMarkers = true;
    render();
    expect(hasText("ELIMINATION"), "confirmed local score has readable feedback with reduced motion");
    state.eliminationRemaining = 0.0F;
    render();
    expect(!hasText("ELIMINATION"), "ordinary hit and expired elimination omit the elimination label");
    state.reloading = true;
    state.reloadProgress = 0.45F;
    render();
    expect(hasText("RELOADING") && !hasText("LOW AMMO"), "reload state supersedes low-ammo status");
    expect(std::any_of(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
        return command.kind == UiCommandKind::ProgressBar && command.value > 0.49F && command.value < 0.51F;
    }), "segmented reload bar follows actual progress");
    state.movement = "WALL RUN";
    render();
    expect(hasText("WALL RUN"), "active wall running is readable");
    state.eliminated = true;
    state.eliminationRemaining = 1.0F;
    state.respawnSeconds = 3;
    render();
    expect(hasText("REDEPLOY  3") && !hasText("WALL RUN") && !hasText("ELIMINATION") && markerLines() == 0,
        "death interrupts hit confirmation and movement cue");
    state.finished = true;
    state.interrupted = true;
    render();
    expect(hasText("MATCH INTERRUPTED") && !hasText("REDEPLOY  3"), "interruption supersedes respawn");
    state.waiting = true;
    render();
    expect(hasText("WAITING FOR OPERATORS") && !hasText("MATCH INTERRUPTED") && !hasText("45"),
        "waiting state clears prior round indicators");
}

void testCanvasBackbonePrimitives() {
    nemisis::ui::UiCanvas canvas;
    canvas.beginFrame();
    canvas.panel(
        {16.0F, 20.0F, 320.0F, 160.0F},
        nemisis::ui::UiPanelStyle{
            nemisis::ui::palette::Panel,
            {0.16F, 0.32F, 0.36F, 0.80F},
            nemisis::ui::palette::Accent,
            10.0F,
            2.0F,
            true,
            true,
        });
    canvas.button({32.0F, 42.0F, 280.0F, 44.0F}, "Firing Range", "Ready", true);
    canvas.pill({32.0F, 104.0F, 108.0F, 24.0F}, "VULKAN", nemisis::ui::palette::AccentSoft, nemisis::ui::palette::TextPrimary);
    canvas.outlinedText(32.0F, 142.0F, 2.0F, nemisis::ui::palette::TextPrimary, "READABLE");

    const auto metrics = nemisis::ui::UiCanvas::measureText("READABLE", 2.0F);
    expect(metrics.width > 80.0F, "text metrics measure bitmap text width");
    expect(nemisis::ui::UiCanvas::fitTextScale("VERY LONG LOADOUT ROW LABEL", 80.0F, 2.0F) < 2.0F, "fitTextScale reduces oversized labels");

    novacore::render::RenderFrameInfo frame{};
    canvas.appendToRenderFrame(frame);
    expect(frame.debugRects.size() >= 6, "panel/button/pill backbone emits reusable rect primitives");
    expect(frame.debugLines.size() >= 5, "panel/button backbone emits border line primitives");
    expect(frame.debugTexts.size() >= 8, "shadowed and outlined text emit layered text primitives");
}

} // namespace

int main() {
    testCanvasRecordsAndFlushesCommands();
    testImmediateHelpersAppendToFrame();
    testCanvasBackbonePrimitives();
    testMatchHudUsesMatchState();

    if (failures > 0) {
        std::cerr << failures << " UI canvas test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis UI canvas tests passed\n";
    return EXIT_SUCCESS;
}
