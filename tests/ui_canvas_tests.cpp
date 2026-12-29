#include "nemisis/ui/UiCanvas.hpp"
#include "nemisis/ui/MatchLoading.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

void testMatchDeploymentDisplay() {
    using namespace nemisis::ui;
    const auto check = [](std::string_view map, std::size_t queue, unsigned ready,
                          std::string_view heading, std::string_view detail) {
        for (const float scale : {.8F, 1.F, 1.3F}) {
            UiCanvas canvas;
            canvas.beginFrame();
            drawMatchLoading(canvas, map, queue, ready, 11, scale);
            unsigned matches = 0;
            float edges[2]{};
            for (const auto& cmd : canvas.commands()) {
                if (cmd.text.empty()) continue;
                const auto row = cmd.y0 == 320 || cmd.y0 == 520 ? 0 : 1;
                const auto end = cmd.x0 + UiCanvas::measureText(cmd.text, cmd.scale).width * scale;
                expect(end <= 844 && cmd.x0 >= 436 && cmd.x0 >= edges[row], "loading labels fit panel");
                edges[row] = end;
                matches += cmd.text == heading || cmd.text == detail;
            }
            expect(matches == 2, "loading stage reflects the live connection");
        }
    };
    check("", 3, 0, "CONNECTING", "SERVER");
    check("outer-facility", 8192, 0, "LOADING WORLD", "OUTER FACILITY   /   8192 QUEUED");
    check("aurelia", 0, 3, "PREPARING OPERATORS", "AURELIA   /   3 OF 11");
    check("aurelia", 0, 11, "FINISHING LOAD", "AURELIA   /   11 OF 11");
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
    state.interrupted = false;
    state.rematch = true;
    state.participants = 2;
    state.consents = 1;
    render();
    expect(hasText("DEFEAT") && hasText("3  -  7") && hasText("1 / 2 READY") &&
        hasText("R / X   PLAY AGAIN") && hasText("ESC   MENU / LEAVE"),
        "result stays visible while waiting for the local decision");
    state.rematchReady = true;
    state.participants = 1;
    state.bots = 1;
    render();
    expect(hasText("R / X   CANCEL READY") && hasText("1 / 1 READY    1 BOT") && hasText("3  -  7"),
        "a replacement bot never needs to vote");
    state.interrupted = true;
    canvas.beginFrame();
    drawMatchHud(canvas, state, 1.35F);
    for (const auto& cmd : canvas.commands()) {
        if (cmd.kind != UiCommandKind::Text || cmd.y0 < 222 || cmd.y0 >= 478) continue;
        const auto text = UiCanvas::measureText(cmd.text, cmd.scale);
        expect(cmd.x0 >= 408 && cmd.x0 + text.width * 1.35F <= 872 && cmd.y0 + text.height * 1.35F <= 478,
               "magnified rematch fields stay inside the result panel");
    }
    state.seriesRound = "SERIES 1 / 2   AURELIA";
    state.nextMatch = "NYSA-3   TDM 2V2   11 PTS   5 SEC";
    state.participants = 2;
    state.nextCapacity = 4;
    state.nextVotes = state.replayVotes = 1;
    render();
    expect(hasText("NEXT   NYSA-3   TDM 2V2   11 PTS   5 SEC") && hasText("R / X   CANCEL REPLAY     1 / 2") &&
           hasText("SPACE / A   NEXT MATCH     1 / 2") && hasText("3  -  7"), "split series votes and score");
    state.rematchReady = false;
    state.nextReady = true;
    state.nextMatch = "OUTER FACILITY   TDM 6V6   10000 PTS   3600 SEC";
    canvas.beginFrame();
    drawMatchHud(canvas, state, 1.35F);
    expect(hasText("SPACE / A   CANCEL NEXT     1 / 2") && hasText("R / X   REPLAY THIS MAP     1 / 2"),
           "next round and same map have different actions");
    for (const auto& cmd : canvas.commands()) {
        if (cmd.kind != UiCommandKind::Text || cmd.y0 < 168 || cmd.y0 >= 548) continue;
        const auto text = UiCanvas::measureText(cmd.text, cmd.scale);
        expect(cmd.x0 >= 382 && cmd.x0 + text.width * 1.35F <= 898, "series result fits at maximum HUD scale");
    }
    state.nextReady = false;
    state.participants = 5;
    render();
    expect(hasText("NEXT MATCH LIMITED TO 4 PLAYERS"), "do not offer to drop players on smaller maps");
    state.waiting = true;
    state.finished = false;
    render();
    expect(hasText(state.seriesRound) && hasText("WAITING FOR OPERATORS") && !hasText("MATCH INTERRUPTED") && !hasText("45") &&
        !hasText("R / X   CANCEL READY") && !hasText("3  -  7"),
        "waiting state clears prior round indicators");
}

void testConfirmedImpactTimeline() {
    using namespace nemisis::ui;
    UiCanvas canvas;
    MatchHudState state{};
    state.physicalSightWeight = 1.F;
    state.weaponId = "smg_01";
    state.ownScore = 7;
    state.enemyScore = 3;
    state.ammo = 0;
    state.magazineSize = 30;
    state.movement = "SLIDE";
    const auto strokes = [&] {
        canvas.beginFrame();
        drawMatchHud(canvas, state, 1.35F);
        std::vector<std::array<float, 8>> result;
        for (const auto& cmd : canvas.commands()) {
            if (cmd.kind != UiCommandKind::Line || std::abs(cmd.x0 - 640.F) > 24 ||
                std::abs(cmd.y0 - 360.F) > 24) continue;
            result.push_back({cmd.x0, cmd.y0, cmd.x1, cmd.y1,
                              cmd.color[0], cmd.color[1], cmd.color[2], cmd.color[3]});
        }
        return result;
    };
    const auto hasLabel = [&] {
        return std::ranges::any_of(canvas.commands(), [](const auto& c) { return c.text == "ELIMINATION"; });
    };
    expect(strokes().empty() && !hasLabel(), "a score, firing state or empty magazine never confirms a hit");
    state.hitRemaining = 1.F;
    const auto first = strokes();
    expect(first.size() == 8 && first == strokes(), "repeat snapshot draws one outlined hit without replay");
    state.hitRemaining = 9.F / 14.F;
    const auto settled = strokes();
    state.hitRemaining = 1.F / 14.F;
    const auto fading = strokes();
    expect(!first.empty() && !settled.empty() && !fading.empty() &&
           first.front()[0] < settled.front()[0] && settled.front()[0] == fading.front()[0] &&
           first.front()[7] == settled.front()[7] && fading.front()[7] > 0 && fading.front()[7] < .2F,
           "impact settles before fading without moving the sight");

    // Both counters advance on a kill. One shape wins until the first later hit.
    for (int tick = 0; tick <= 42; ++tick) {
        state.hitRemaining = std::max(0, 14 - tick) / 14.F;
        state.eliminationRemaining = (42 - tick) / 42.F;
        const auto shape = strokes();
        expect(shape.size() == (tick < 14 ? 24U : 0U) && hasLabel() == (tick < 42),
               "one finned impact for fourteen ticks, then only the longer score label");
        expect(strokes() == shape, "a repeated snapshot preserves positions, opacity and line count");
        for (const auto& line : shape) {
            const auto dx = line[0] - 640.F, dy = line[1] - 360.F;
            const auto ex = line[2] - 640.F, ey = line[3] - 360.F;
            expect(dx * ex > 0 && dy * ey > 0 && std::abs(dx) >= 6 && std::abs(dy) >= 6 &&
                   std::abs(ex) <= 19 && std::abs(ey) <= 19 && line[7] > 0 && line[7] <= 1,
                   "all strokes clear the ADS dot, damage number and elimination plate");
        }
        if (tick == 0) {
            expect(std::ranges::count_if(shape, [](const auto& l) { return l[0] == l[2]; }) == 8 &&
                   std::ranges::count_if(shape, [](const auto& l) { return l[1] == l[3]; }) == 8,
                   "elimination corners remain distinguishable without color");
        }
    }
    state.hitRemaining = 1.F;
    state.eliminationRemaining = 41.F / 42.F;
    expect(strokes() == first && hasLabel(), "a fresh nonlethal hit cannot inherit an older kill");
    state.hitRemaining = 0.F;
    state.eliminationRemaining = 1.F;
    expect(strokes().size() == 24, "a confirmed elimination can arrive without a hit pulse");
    state.reducedMotion = true;
    const auto fixed = strokes();
    state.eliminationRemaining = 30.F / 42.F;
    const auto tail = strokes();
    expect(!fixed.empty() && fixed.size() == tail.size() && fixed.front()[7] > tail.front()[7] &&
           std::ranges::equal(fixed, tail, [](const auto& a, const auto& b) {
               return std::equal(a.begin(), a.begin() + 4, b.begin());
           }), "reduced motion fades the entire kill shape at fixed coordinates");
    state.interrupted = true;
    expect(strokes().empty() && !hasLabel(), "interrupted play suppresses stale confirmation");
    state.interrupted = false;
    state.eliminationRemaining = std::numeric_limits<float>::infinity();
    state.hitRemaining = std::numeric_limits<float>::quiet_NaN();
    expect(strokes().empty() && !hasLabel(), "nonfinite clocks cannot produce feedback");

    state = MatchHudState{};
    state.weaponId = "ar_01";
    state.magazineSize = 30;
    state.ammo = 30;
    expect(strokes().empty(), "a fresh magazine has no impact");
    state.ammo = 29;
    expect(strokes().empty(), "a miss does not generate an impact");
    state.ammo = 28;
    state.physicalSightWeight = .5F;
    expect(strokes().empty(), "a predicted shot during ADS waits for confirmation");
    state.hitRemaining = 1.F;
    const auto delayed = strokes();
    expect(delayed.size() == 8 && delayed == strokes() && std::ranges::any_of(canvas.commands(), [](const auto& c) {
        return c.kind == UiCommandKind::Crosshair && c.color[3] == .5F;
    }), "one delayed hit coexists with the fading reticle on repeated frames");
    state.physicalSightWeight = 1.F;
    expect(strokes() == delayed && std::ranges::none_of(canvas.commands(), [](const auto& c) {
        return c.kind == UiCommandKind::Crosshair;
    }), "aligned iron sights replace the reticle and leave the confirmed hit intact");
    state.eliminated = true;
    expect(strokes().empty(), "death suppresses a pending hit");
    state.eliminated = false;
    state.hitRemaining = 0.F;
    state.ammo = 30;
    expect(strokes().empty(), "a reset clock after respawn has no residual hit");

    state.hitRemaining = 15.F / 14.F;
    expect(strokes().empty(), "a future hit cannot start a pulse");
    state.eliminationRemaining = 1.F;
    expect(strokes().size() == 24 && hasLabel(), "a future hit cannot mask a valid elimination");
    state.hitRemaining = 1.F;
    state.eliminationRemaining = 43.F / 42.F;
    expect(strokes() == delayed && !hasLabel(), "a future elimination cannot promote a valid hit");

    canvas.beginFrame();
    drawCombatSight(canvas, "smg_01", std::numeric_limits<float>::quiet_NaN(), 4.F, 7.F);
    expect(canvas.commandCount() == 2 && std::ranges::all_of(canvas.commands(), [](const auto& c) {
        return c.kind == UiCommandKind::Crosshair && c.color[3] > .8F;
    }), "invalid ADS falls back to the outlined reticle without a nonfinite reflex dot");
}

void testMagazineCuePriority() {
    using namespace nemisis::ui;
    UiCanvas canvas;
    MatchHudState state{};
    state.safeArea = .8F;
    state.magazineSize = 30;
    state.ammo = 8;
    const auto center = [&] {
        canvas.beginFrame();
        drawMatchHud(canvas, state, 1.35F);
        std::vector<UiCommand> slot;
        for (const auto& cmd : canvas.commands()) {
            if (cmd.rect.x < 610 || cmd.rect.x > 670 || cmd.rect.y < 386 || cmd.rect.y >= 400) continue;
            slot.push_back(cmd);
            expect(cmd.rect.y + cmd.rect.height < 406 && cmd.rect.x + cmd.rect.width <= 670,
                   "magazine cue stays clear of traversal text at maximum HUD scale");
        }
        return slot;
    };
    expect(center().empty(), "above a quarter magazine the aim area stays clear");
    for (unsigned rounds : {7U, 4U, 1U}) {
        state.ammo = rounds;
        const auto low = center();
        expect(low.size() == rounds + 1 && low.front().rect.x + low.front().rect.width / 2 == 640 &&
               std::ranges::count_if(low, [](const auto& c) { return c.rect.width == 2 && c.rect.height == 4; })
                   == rounds, "low strip is centered and counts actual rounds");
    }
    state.ammo = 0;
    const auto empty = center();
    expect(empty.size() == 5 && std::ranges::all_of(empty, [](const auto& c) {
        return c.kind == UiCommandKind::Rect;
    }), "empty magazine uses stops without showing reload progress");
    state.reloading = true;
    for (float progress : {0.F, .25F, .75F, 1.F, 1.5F, -1.F, std::numeric_limits<float>::quiet_NaN()}) {
        state.reloadProgress = progress;
        const auto reload = center();
        const float expected = std::isfinite(progress) ? std::clamp(progress, 0.F, 1.F) : 0.F;
        expect(reload.size() == 4 && std::ranges::count_if(reload, [&](const auto& c) {
            return c.kind == UiCommandKind::ProgressBar && c.value == expected;
        }) == 1, "one live reload rail replaces the empty cue and clamps invalid progress");
    }
    state.eliminationRemaining = 1.F;
    expect(center().empty() && std::ranges::any_of(canvas.commands(), [](const auto& c) {
        return c.text == "RELOADING";
    }), "score owns the secondary slot without hiding weapon status");
    state.showHitMarkers = false;
    expect(center().size() == 4, "disabled score cues do not reserve invisible space");
    state.showHitMarkers = true;
    state.eliminationRemaining = 43.F / 42.F;
    expect(center().size() == 4, "an invalid score clock cannot displace reload progress");
    state.eliminationRemaining = 0.F;
    state.eliminated = true;
    expect(center().empty(), "no reload rail on respawn");
    state.eliminated = false;
    state.reloading = false;
    expect(center().size() == empty.size(), "reload cancellation returns to empty in the same frame");
    state.magazineSize = 0;
    expect(center().empty(), "unknown capacity is never announced as empty");
    state.magazineSize = 60;
    state.ammo = 15;
    expect(center().empty(), "large capacities never display a truncated round count");
}

void testMagnifiedAmmunition() {
    using namespace nemisis::ui;
    UiCanvas canvas;
    MatchHudState state{};
    state.safeArea = 1.F;
    state.weaponId = "ar_01";
    constexpr float zoom = 1.35F;
    float fullX = 0.F;
    for (unsigned rounds : {30U, 9U, 4U, 0U, 100U}) {
        state.magazineSize = std::max(30U, rounds);
        state.ammo = rounds;
        canvas.beginFrame();
        drawMatchHud(canvas, state, zoom);
        const auto text = [&](std::string_view value) {
            return std::ranges::find_if(canvas.commands(), [&](const auto& c) {
                return c.kind == UiCommandKind::Text && c.x0 > 1000 && c.text == value;
            });
        };
        const auto count = text(std::to_string(rounds));
        expect(count != canvas.commands().end(), "the live round count stays on the weapon plate");
        if (count == canvas.commands().end()) continue;
        // Space Grotesk Bold has proportional numerals. Allow 7 logical pixels
        // per digit at unit scale, with a four-pixel inset from the right edge.
        expect(count->x0 + count->text.size() * 7.F * count->scale * zoom <= 1258.F,
               "three digits fit inside the magnified plate");
        const auto capacity = text("/ " + std::to_string(state.magazineSize));
        // InterfaceFont uses 36px Space Grotesk Bold. Numerals extend up to
        // 27px from the cap line, the slash descender reaches 34px.
        constexpr float glyphScale = 10.5F / 36.F * zoom;
        constexpr float trimBottom = 654.F, plateBottom = 703.F;
        expect(count->y0 >= trimBottom + 2.F, "the round count clears the upper trim");
        expect(capacity != canvas.commands().end() &&
               count->y0 + 27.F * glyphScale * count->scale + 2.F <= capacity->y0 &&
               capacity->y0 + 34.F * glyphScale * capacity->scale <= plateBottom - 2.F,
               "capacity clears the count and its slash stays above the bottom border");
        if (rounds == 30) fullX = count->x0;
        if (rounds == 9) expect(count->x0 > fullX + 16.F, "the last digit stays in the units column");
        if (rounds > 4) continue;
        const auto status = text(rounds ? "LOW AMMO" : "EMPTY");
        expect(status != canvas.commands().end() && status->color[1] > .9F && count->color[1] > .9F,
               "warning text and digits retain bright ink against sunlit scenery");
        expect(status != canvas.commands().end() && status->y0 + 8.F * status->scale * zoom <= 688.F,
               "warning caps leave three pixels before the tallest magazine notches");
    }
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
    testMatchDeploymentDisplay();
    testCanvasRecordsAndFlushesCommands();
    testImmediateHelpersAppendToFrame();
    testCanvasBackbonePrimitives();
    testMatchHudUsesMatchState();
    testConfirmedImpactTimeline();
    testMagazineCuePriority();
    testMagnifiedAmmunition();
    testCombatMapPositionAndYaw();

    if (failures > 0) {
        std::cerr << failures << " UI canvas test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis UI canvas tests passed\n";
    return EXIT_SUCCESS;
}
