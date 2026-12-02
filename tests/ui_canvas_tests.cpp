#include "nemisis/ui/UiCanvas.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"

#include <algorithm>
#include <cmath>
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
    canvas.beginFrame();
    drawMatchHud(canvas, state, 1.35F);
    const auto clock = std::find_if(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
        return command.text == "1:05" && command.color[0] > 0.9F;
    });
    expect(clock != canvas.commands().end() &&
           std::abs(clock->x0 + 0.5F * UiCanvas::measureText(clock->text, clock->scale).width * 1.35F - 640.0F) < 0.01F,
        "magnified match clock remains centered over the reticle");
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
    const auto operatorX = [&] {
        const auto label = std::find_if(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
            return command.kind == UiCommandKind::Text && command.text == "OPERATOR";
        });
        return label != canvas.commands().end() ? label->x0 : -1.0F;
    };
    const float defaultX = operatorX();
    state.safeArea = 0.8F;
    render();
    expect(defaultX > 0.0F && operatorX() > defaultX + 90.0F, "safe area moves health in from the edge");
    state.health = 24.0F;
    render();
    expect(hasText("CRITICAL") && hasText("24"), "low health is signalled by text and its exact value");
    state.health = 45.0F;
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
        return command.kind == UiCommandKind::ProgressBar && command.value == 0.45F;
    }), "reload timer shows the live progress");
    const auto loadedNotches = [&] {
        return std::count_if(canvas.commands().begin(), canvas.commands().end(), [](const auto& command) {
            return command.kind == UiCommandKind::Rect && command.rect.x > 800.0F &&
                (command.rect.height == 6.0F || command.rect.height == 9.0F) && command.color[0] > 0.9F;
        });
    };
    expect(loadedNotches() == 4, "four live rounds stay visible while the reload timer fills");
    state.reloading = false;
    state.ammo = 0;
    render();
    expect(loadedNotches() == 0 && hasText("EMPTY") && !hasText("RELOADING"), "interrupted reload returns to the empty magazine");
    state.ammo = state.magazineSize;
    render();
    expect(loadedNotches() == 30 && !hasText("EMPTY") && !hasText("LOW AMMO"), "resupply restores all thirty magazine notches");
    state.movement = "WALL RUN";
    render();
    expect(hasText("WALL RUN"), "active wall running is readable");
    state.eliminated = true;
    state.reloading = true;
    state.ammo = 0;
    state.eliminationRemaining = 1.0F;
    state.respawnSeconds = 3;
    render();
    expect(hasText("REDEPLOY  3") && !hasText("WALL RUN") && !hasText("ELIMINATION") && markerLines() == 0,
        "death interrupts hit confirmation and movement cue");
    expect(!hasText("RELOADING") && !hasText("EMPTY"), "respawn suppresses stale ammo warnings and reload progress");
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

void testCombatMapPositionAndYaw() {
    using namespace nemisis;
    dev::GreyboxWorld world;
    world.boundsHalfExtents = {100,5,50};
    world.primitives.push_back({.kind=dev::GreyboxPrimitiveKind::Wall,
                                .center={-25,1,25}, .halfExtents={10,1,4}, .blocksMovement=true});
    ui::UiCanvas canvas;
    const std::array<novacore::math::Vec3,1> teammates{{{-50,0,0}}};
    const auto draw = [&](novacore::math::Vec3 feet, float angle) {
        canvas.beginFrame();
        ui::drawCombatMap(canvas,world,feet,angle,1.0F,teammates);
        const auto tip = std::find_if(canvas.commands().begin(),canvas.commands().end(),[](const auto& c) {
            return c.kind == ui::UiCommandKind::Line && c.color[0] > .95F;
        });
        return tip != canvas.commands().end() ? std::array{tip->x0,tip->y0} : std::array{-1.F,-1.F};
    };
    const auto north = draw({0,0,0},0);
    const auto east = draw({0,0,0},-90);
    expect(std::abs(north[0]-1199.F)<.01F && std::abs(north[1]-66.F)<.01F &&
           std::abs(east[0]-1204.F)<.01F && std::abs(east[1]-71.F)<.01F,
           "north-up map arrow follows the camera when turning right");
    const auto corner = draw({100,0,50},0);
    const auto outside = draw({180,0,65},360);
    expect(std::abs(corner[0]-1145.F)<.01F && std::abs(corner[1]-39.F)<.01F &&
           std::abs(outside[0]-corner[0])<.01F && std::abs(outside[1]-corner[1])<.01F,
           "marker stays inside the map plate at the boundary and wraps yaw");
    expect(std::any_of(canvas.commands().begin(),canvas.commands().end(),[](const auto& c) {
        return c.kind == ui::UiCommandKind::Rect && std::abs(c.rect.x-1224.5F)<.01F &&
               std::abs(c.rect.y-69.5F)<.01F && c.rect.width == 3.F;
    }), "teammate marker uses the same world projection as the local arrow");
}

} // namespace

int main() {
    testCanvasRecordsAndFlushesCommands();
    testImmediateHelpersAppendToFrame();
    testCanvasBackbonePrimitives();
    testMatchHudUsesMatchState();
    testCombatMapPositionAndYaw();

    if (failures > 0) {
        std::cerr << failures << " UI canvas test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis UI canvas tests passed\n";
    return EXIT_SUCCESS;
}
