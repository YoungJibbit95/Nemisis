#include "nemisis/ui/UiCanvas.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string_view>
#include <utility>

namespace nemisis::ui {

namespace {

constexpr UiColor hudInk{0.97F, 0.98F, 0.95F, 1.0F};
constexpr UiColor hudCaption{0.78F, 0.82F, 0.81F, 1.0F};
constexpr UiColor hudIris{0.76F, 0.98F, 0.12F, 1.0F};
constexpr UiColor hudEdge{0.50F, 0.59F, 0.56F, 0.92F};
constexpr UiColor hudAmber{1.00F, 0.47F, 0.24F, 1.0F};
constexpr UiColor hudCritical{1.00F, 0.31F, 0.25F, 1.0F};
constexpr UiColor hudWell{0.038F, 0.050F, 0.053F, 0.90F};
constexpr UiColor hudTrack{0.22F, 0.26F, 0.26F, 0.98F};

// The gameplay overlay batches native rectangles and lines. Build the two cut
// corners from disjoint bands so the translucent face has a uniform opacity.
void drawClippedPlate(UiCanvas& canvas, UiRect plate, UiColor trim) {
    constexpr float cut = 6.0F;
    const float x = plate.x, y = plate.y, right = x + plate.width, bottom = y + plate.height;
    canvas.rect({x, y + cut, plate.width, plate.height - 2.0F * cut}, hudWell);
    for (int band = 0; band < 3; ++band) {
        const float stair = 2.0F * band;
        canvas.rect({x + cut - stair, y + stair, plate.width - cut + stair, 2.0F}, hudWell);
        canvas.rect({x, bottom - cut + stair, plate.width - stair - 2.0F, 2.0F}, hudWell);
    }
    canvas.line(x, y + cut, x + cut, y, trim);
    canvas.line(x + cut, y, right, y, trim);
    canvas.line(right, bottom - cut, right - cut, bottom, trim);
    canvas.line(right - cut, bottom, x, bottom, trim);
    canvas.rect({x + cut, y, std::min(plate.width * .32F, 56.0F), 2}, trim);
}

void drawOperatorEmblem(UiCanvas& canvas, float x, float y, UiColor trim) {
    const auto stroke = [&](float ax, float ay, float bx, float by) {
        canvas.line(x + ax, y + ay, x + bx, y + by, trim);
    };
    // Helmet shell, inset visor and split cheek plates.
    stroke(5, 6, 11, 1); stroke(11, 1, 21, 1); stroke(21, 1, 27, 6);
    stroke(27, 6, 26, 19); stroke(26, 19, 19, 26); stroke(19, 26, 12, 26);
    stroke(12, 26, 5, 19); stroke(5, 19, 5, 6);
    canvas.rect({x + 9, y + 9, 14, 3}, trim);
    stroke(8, 15, 13, 19); stroke(24, 15, 19, 19);
    canvas.rect({x + 13, y + 21, 6, 2}, trim);
}

void drawWeaponGlyph(UiCanvas& canvas, float x, float y, std::string_view id) {
    if (id == "ar_01" || id == "smg_01" || id == "shotgun_01") {
        const float nose = id == "smg_01" ? 9.0F : 13.0F;
        canvas.rect({x, y + 4, nose, 2}, hudCaption);
        canvas.rect({x + nose - 1, y + 2, 13, 5}, hudInk);
        canvas.rect({x + nose + 3, y, 4, 2}, hudCaption);
        canvas.rect({x + nose + 12, y + 4, 6, 3}, hudCaption);
        canvas.line(x + nose + 2, y + 7, x + nose + 4, y + 10, hudInk);
        canvas.line(x + nose + 7, y + 7, x + nose + 9, y + 10, hudInk);
    } else if (id == "sidearm_01") {
        canvas.rect({x + 5, y + 2, 17, 4}, hudInk);
        canvas.rect({x + 17, y + 6, 4, 5}, hudCaption);
    } else {
        for (int i = 0; i < 3; ++i) {
            canvas.rect({x + 4.0F * i + 8.0F, y + 2.0F, 2.0F, 8.0F}, hudCaption);
        }
    }
}

enum class MagazineCue { None, Low, Empty, Reload };

MagazineCue magazineCue(const MatchHudState& state) {
    if (state.waiting || state.finished || state.interrupted || state.eliminated) return MagazineCue::None;
    if (state.reloading) return MagazineCue::Reload;
    if (!state.magazineSize || state.ammo > state.magazineSize / 4) return MagazineCue::None;
    return state.ammo ? MagazineCue::Low : MagazineCue::Empty;
}

bool activeCue(float remaining) {
    // Both match clocks are normalized. A future timestamp is not a new confirmation.
    return remaining > 0.F && remaining <= 1.F;
}

bool showElimination(const MatchHudState& state) {
    return state.showHitMarkers && activeCue(state.eliminationRemaining);
}

// One quiet status slot between the lower sight post and movement text.
// The full count stays in the weapon plate even when a score cue owns this slot.
void drawMagazineCue(UiCanvas& canvas, MagazineCue cue, unsigned rounds, float progress) {
    if (cue == MagazineCue::None) return;
    if (cue == MagazineCue::Reload) {
        canvas.rect({618, 387, 44, 6}, hudWell);
        canvas.progressBar({620, 389, 40, 2}, progress, hudTrack, hudIris);
        canvas.rect({617, 386, 2, 8}, hudInk);
        canvas.rect({661, 386, 2, 8}, hudInk);
    } else if (cue == MagazineCue::Empty) {
        // Split rail with inward stops, distinct from a reload at zero progress.
        canvas.rect({626, 386, 28, 8}, hudWell);
        canvas.rect({628, 389, 9, 2}, hudCritical);
        canvas.rect({643, 389, 9, 2}, hudCritical);
        canvas.rect({635, 387, 2, 6}, hudCritical);
        canvas.rect({643, 387, 2, 6}, hudCritical);
    } else if (rounds <= 10) {
        // Exact remaining rounds only. Never truncate a larger magazine to ten.
        const float left = 640.F - (4.F * rounds - 2.F) * .5F;
        canvas.rect({left - 2, 386, 4.F * rounds + 2.F, 8}, hudWell);
        for (unsigned i = 0; i < rounds; ++i) {
            canvas.rect({left + 4.F * i, 388, 2, 4}, hudAmber);
        }
    }
}

void drawMagazine(UiCanvas& canvas, float x, float bottom, const MatchHudState& state, UiColor ink) {
    if (state.magazineSize == 0) return;

    // One notch per round on the shipped loadouts. Bound the geometry for larger capacities.
    const unsigned cells = std::min(state.magazineSize, 40U);
    const float groupGap = 2.0F;
    const float pitch = (134.0F - groupGap * ((cells - 1) / 5)) / cells;
    const float filled = static_cast<float>(std::min(state.ammo, state.magazineSize)) * cells / state.magazineSize;
    for (unsigned i = 0; i < cells; ++i) {
        const float h = (i % 5 == 0) ? 9.0F : 6.0F;
        const float left = x + i * pitch + (i / 5) * groupGap;
        const UiRect cell{left, bottom - h, pitch - 1.0F, h};
        if (filled >= i + 1U || filled <= i) {
            canvas.rect(cell, filled > i ? ink : hudTrack);
        } else {
            canvas.progressBar(cell, filled - i, hudTrack, ink);
        }
    }
}

} // namespace

void drawCombatMap(UiCanvas& canvas, const dev::GreyboxWorld& world, novacore::math::Vec3 feet,
                   float yawDegrees, float safeArea, std::span<const novacore::math::Vec3> teammates) {
    const auto bounds = world.boundsHalfExtents;
    if (!(bounds.x > 0.0F && bounds.z > 0.0F) || world.primitives.empty()) return;
    const float safe = 1.0F - std::clamp(safeArea, 0.8F, 1.0F);
    const float right = 1262.0F - safe * 640.0F, top = 16.0F + safe * 360.0F;
    constexpr float width = 126.0F, height = 98.0F;
    const float cx = right - width * .5F, cy = top + 55.0F;
    const float scale = std::min(54.0F / bounds.x, 33.0F / bounds.z);
    // At zero yaw the player looks along +Z and the camera's right axis is -X.
    const auto mapX = [&](float x) { return cx - std::clamp(x,-bounds.x,bounds.x) * scale; };
    const auto mapY = [&](float z) { return cy - std::clamp(z,-bounds.z,bounds.z) * scale; };
    drawClippedPlate(canvas,{right-width,top,width,height},hudEdge);
    canvas.text(cx - 3.0F,top + 3.0F,1.0F,hudIris,"N");
    const float west = mapX(bounds.x), east = mapX(-bounds.x);
    const float north = mapY(bounds.z), south = mapY(-bounds.z);
    canvas.rect({west,north,east-west,south-north},{.098F,.122F,.122F,1.F});
    unsigned drawn = 0;
    for (const auto& shape : world.primitives) {
        if (!shape.blocksMovement || shape.kind == dev::GreyboxPrimitiveKind::Floor) continue;
        const float left = mapX(shape.center.x + shape.halfExtents.x);
        const float upper = mapY(shape.center.z + shape.halfExtents.z);
        const float w = mapX(shape.center.x - shape.halfExtents.x) - left;
        const float h = mapY(shape.center.z - shape.halfExtents.z) - upper;
        // Individual stair treads project below two pixels and would read as a
        // solid block. Keep narrow walls because they still separate routes.
        if (w <= 0 || h <= 0 || std::max(w,h) < 1.8F ||
            (shape.kind == dev::GreyboxPrimitiveKind::Ledge && std::min(w,h) < 1.6F)) continue;
        const bool major = shape.kind == dev::GreyboxPrimitiveKind::Wall || shape.kind == dev::GreyboxPrimitiveKind::WallRunPanel;
        canvas.rect({left,upper,std::max(.75F,w),std::max(.75F,h)},major ? hudEdge : hudTrack);
        if (++drawn == 96) break;
    }
    for (const auto& mate : teammates) {
        const float x = mapX(mate.x), y = mapY(mate.z);
        canvas.rect({x-2.5F,y-2.5F,5,5},{.06F,.05F,.1F,1});
        canvas.rect({x-1.5F,y-1.5F,3,3},{.45F,.89F,.96F,1});
    }
    const float yaw = yawDegrees * std::numbers::pi_v<float> / 180.0F;
    const float dx = -std::sin(yaw), dy = -std::cos(yaw);
    const float x = mapX(feet.x), y = mapY(feet.z);
    const float noseX = x + 5.0F*dx, noseY = y + 5.0F*dy;
    const float rearX = x - 3.0F*dx, rearY = y - 3.0F*dy;
    for (const float side : {-1.0F,1.0F}) {
        const float wingX = rearX + side*3.4F*dy, wingY = rearY - side*3.4F*dx;
        canvas.line(noseX,noseY,wingX,wingY,hudInk);
        canvas.line(wingX,wingY,x,y,hudIris);
    }
}

void drawCombatVitals(UiCanvas& canvas, const MatchHudState& state) {
    const float safe = std::clamp(state.safeArea, 0.80F, 1.0F);
    const float inset = 18.0F + (1.0F - safe) * 640.0F;
    const float bottom = 704.0F - (1.0F - safe) * 360.0F;
    const float hp = state.maxHealth > 0.0F ? std::clamp(state.health / state.maxHealth, 0.0F, 1.0F) : 0.0F;
    const bool critical = state.health > 0.0F && hp <= 0.30F;
    const auto vitality = critical ? hudCritical : hudIris;
    const float y = bottom - 49.0F;
    drawClippedPlate(canvas, {inset, y - 3.0F, 41.0F, 51.0F}, vitality);
    drawOperatorEmblem(canvas, inset + 4.0F, y + 6.0F, vitality);
    drawClippedPlate(canvas, {inset + 43.0F, y, 137.0F, 48.0F}, hudEdge);
    canvas.text(inset + 51.0F, y + 4.0F, 1.08F, critical ? hudCritical : hudCaption,
                critical ? "CRITICAL" : "OPERATOR");
    canvas.text(inset + 51.0F, y + 15.0F, 2.05F, hudInk,
                std::to_string(static_cast<unsigned>(std::ceil(std::max(0.0F, state.health)))));
    canvas.text(inset + 111.0F, y + 22.0F, 1.12F, hudCaption,
                "/ " + std::to_string(static_cast<unsigned>(std::ceil(std::max(0.0F, state.maxHealth)))));
    for (int i = 0; i < 5; ++i) {
        canvas.progressBar({inset + 49.0F + i * 25.0F, bottom - 8.0F, 23.0F, 3.0F},
                           hp * 5.0F - i, hudTrack, vitality);
    }

    const float left = 1280.0F - inset - 234.0F;
    const float ammoTop = bottom - 48.0F;
    const auto cue = magazineCue(state);
    const bool reloading = cue == MagazineCue::Reload;
    const bool low = cue == MagazineCue::Low || cue == MagazineCue::Empty;
    const auto roundsInk = cue == MagazineCue::Empty ? hudCritical : (low ? hudAmber : hudInk);
    const float progress = std::isfinite(state.reloadProgress) ? std::clamp(state.reloadProgress, 0.F, 1.F) : 0.F;
    if (!showElimination(state)) drawMagazineCue(canvas, cue, state.ammo, progress);
    drawClippedPlate(canvas, {left, ammoTop + 1.0F, 151.0F, 46.0F}, hudEdge);
    drawClippedPlate(canvas, {left + 153.0F, ammoTop - 4.0F, 81.0F, 51.0F}, low ? roundsInk : hudIris);
    drawWeaponGlyph(canvas, left + 6.0F, ammoTop + 7.0F, state.weaponId);
    const auto weapon = state.weaponName.empty() ? std::string_view("WEAPON") : std::string_view(state.weaponName);
    // Reserve room for the largest selectable text scale.
    canvas.text(left + 42.0F, ammoTop + 6.0F, UiCanvas::fitTextScale(weapon, 78.0F, 1.15F), hudInk, std::string(weapon));
    if (reloading || low) {
        canvas.text(left + 8.0F, ammoTop + 21.0F, 1.0F, reloading ? hudIris : hudInk,
                    reloading ? "RELOADING" : (cue == MagazineCue::Empty ? "EMPTY" : "LOW AMMO"));
    }
    if (reloading) {
        canvas.progressBar({left + 94.0F, ammoTop + 24.0F, 48.0F, 3.0F}, progress, hudTrack, hudIris);
    }
    drawMagazine(canvas, left + 8.0F, bottom - 4.0F, state, roundsInk);
    // Keep the units digit in its column. Reserve space for proportional
    // numerals at 1.35x, with warning color on the trim and magazine notches.
    const auto rounds = std::to_string(state.ammo);
    const float countScale = std::min(2.75F, 7.2F / static_cast<float>(rounds.size()));
    const float countX = left + (rounds.size() == 1 ? 184.F : 160.F);
    canvas.text(countX, ammoTop, countScale, hudInk, rounds);
    if (state.magazineSize > 0) {
        canvas.text(left + 161.0F, ammoTop + 31.5F, 1.F, hudCaption, "/ " + std::to_string(state.magazineSize));
    }
}

void drawCombatSight(UiCanvas& canvas, std::string_view weaponId, float sightWeight, float gap, float length) {
    sightWeight = std::isfinite(sightWeight) ? std::clamp(sightWeight, 0.0F, 1.0F) : 0.F;
    const float alpha = 1.0F - sightWeight;
    if (alpha > 0.005F) {
        canvas.crosshair(641.0F, 361.0F, gap, length, {0.01F, 0.02F, 0.02F, 0.86F * alpha});
        canvas.crosshair(640.0F, 360.0F, gap, length, {hudInk[0], hudInk[1], hudInk[2], alpha});
    }
    if ((weaponId != "smg_01" && weaponId != "shotgun_01") || sightWeight <= 0.98F) return;
    // The collimated dot comes into view after the eye enters the optic's aperture.
    const float intensity = std::clamp((sightWeight - 0.98F) * 50.0F, 0.0F, 1.0F);
    canvas.rect({638.0F, 358.0F, 4.0F, 4.0F}, {1.0F, 0.20F, 0.045F, 0.22F * intensity});
    canvas.rect({639.0F, 359.0F, 2.0F, 2.0F}, {1.0F, 0.42F, 0.12F, intensity});
}

void drawConfirmedImpact(UiCanvas& canvas, ConfirmedImpact kind, float remaining, bool reducedMotion) {
    if (!activeCue(remaining)) return;
    // Sample the supplied clock directly. Re-rendering a snapshot cannot advance
    // or restart the cue. Ease inward over the first third, fade over the last.
    const float settle = std::clamp(3.F * remaining - 2.F, 0.F, 1.F);
    const float fade = std::min(3.F * remaining, 1.F);
    const float opacity = fade * fade * (3.F - 2.F * fade);
    const float inner = reducedMotion ? 8.F : 7.F + 4.F * settle * settle;
    const bool decisive = kind == ConfirmedImpact::Elimination;
    const float outer = inner + (decisive ? 7.F : 5.F);
    const UiColor ink = decisive ? UiColor{hudAmber[0], hudAmber[1], hudAmber[2], opacity}
                                 : UiColor{1.F, .99F, .94F, opacity};
    const UiColor shadow{.01F, .02F, .02F, .92F * opacity};
    for (const float sx : {-1.F, 1.F}) {
        for (const float sy : {-1.F, 1.F}) {
            const float x = 640.F + sx * outer, y = 360.F + sy * outer;
            const auto stroke = [&](float dx, float dy) {
                const float startX = 640.F + sx * dx, startY = 360.F + sy * dy;
                if (dx == outer) canvas.line(startX + 1.F, startY, x + 1.F, y, shadow);
                else canvas.line(startX, startY + 1.F, x, y + 1.F, shadow);
                canvas.line(startX, startY, x, y, ink);
            };
            stroke(inner, inner);
            if (decisive) {
                // Corner fins distinguish an elimination even in grayscale.
                stroke(outer - 5.F, outer);
                stroke(outer, outer - 5.F);
            }
        }
    }
}

void drawMatchHud(UiCanvas& canvas, const MatchHudState& state, float textMagnification) {
    const float safe = std::clamp(state.safeArea, 0.80F, 1.0F);
    const float top = 16.0F + (1.0F - safe) * 360.0F;
    const auto centered = [&](float x, float y, float size, UiColor color, const std::string& text) {
        const float width = UiCanvas::measureText(text, size).width * textMagnification;
        canvas.shadowedText(x - width * 0.5F, y, size, color, text);
    };
    const auto seriesText = [&](float y, float size, UiColor color, const std::string& text) {
        const auto scale = UiCanvas::fitTextScale(text, 468.F / std::max(1.F, textMagnification), size);
        centered(640, y, scale, color, text);
    };
    if (!state.seriesRound.empty() && !state.finished && (state.waiting || state.secondsRemaining <= 15)) {
        const float y = top + 26.F + 50.F * std::max(1.F, textMagnification);
        drawClippedPlate(canvas, {394, y, 492, 28}, hudEdge);
        seriesText(y + 8, 1.18F, hudInk, state.waiting ? state.seriesRound : "NEXT   " + state.nextMatch);
    }
    if (state.waiting) {
        drawClippedPlate(canvas, {521.0F, top, 238.0F, 32.0F}, hudIris);
        centered(640.0F, top + 8.0F, 1.55F, hudInk, "WAITING FOR OPERATORS");
        return;
    }

    const auto drawSide = [&](bool local) {
        const unsigned score = local ? state.ownScore : state.enemyScore;
        const float wing = 100.0F + std::max(0.0F, textMagnification - 1.0F) * 90.0F;
        const float left = local ? 590.0F - wing : 690.0F;
        const auto accent = local ? hudIris : hudAmber;
        const auto label = local ? (state.teamMode ? "YOUR TEAM" : "YOU") :
                                   (state.teamMode ? "RIVALS" : "OPPONENT");
        drawClippedPlate(canvas, {left, top + 3.0F, wing, 26.0F}, hudEdge);
        const float labelOffset = (wing - 34.0F) * 0.5F;
        centered(left + (local ? labelOffset : wing - labelOffset), top + 11.0F, 1.0F, accent, label);
        centered(left + (local ? wing - 19.0F : 19.0F), top + 8.0F, 1.64F, hudInk, std::to_string(score));
        if (state.scoreLimit) {
            const float ratio = std::clamp(static_cast<float>(score) / state.scoreLimit, 0.0F, 1.0F);
            const float track = wing - 8.0F;
            const float width = track * ratio;
            canvas.rect({left + 4.0F, top + 30.0F, track, 2.0F}, hudTrack);
            canvas.rect({left + 4.0F + (local ? track - width : 0.0F), top + 30.0F, width, 2.0F}, accent);
        }
    };
    drawSide(true);
    drawSide(false);

    const float clockRow = 13.0F * std::max(1.0F, textMagnification);
    const float goalRow = clockRow + 19.0F * std::max(1.0F, textMagnification);
    drawClippedPlate(canvas, {592.0F, top, 96.0F, goalRow + 15.0F}, hudEdge);
    const auto mode = state.teamMode ? std::to_string(state.teamSize) + "V" + std::to_string(state.teamSize) : "DUEL";
    centered(640.0F, top + 3.0F, 1.0F, hudCaption, mode);
    const unsigned minutes = state.secondsRemaining / 60;
    const unsigned seconds = state.secondsRemaining % 60;
    const auto clock = std::to_string(minutes) + (seconds < 10 ? ":0" : ":") + std::to_string(seconds);
    centered(640.0F, top + clockRow, 1.85F, state.secondsRemaining <= 15 ? hudAmber : hudInk, clock);
    if (state.scoreLimit) {
        centered(640.0F, top + goalRow, 1.0F, hudCaption, "FIRST TO " + std::to_string(state.scoreLimit));
    }

    if (!state.finished || !state.rematch) drawCombatVitals(canvas, state);

    if (state.finished) {
        const std::string result = state.interrupted ? "MATCH INTERRUPTED" :
            state.ownScore == state.enemyScore ? "DRAW" : state.ownScore > state.enemyScore ? "VICTORY" : "DEFEAT";
        if (!state.rematch) {
            centered(640.0F, 290.0F, 3.2F, hudAmber, result);
            return;
        }
        if (!state.seriesRound.empty()) {
            const bool room = state.participants <= state.nextCapacity;
            const auto votes = [&](unsigned count) {
                return "     " + std::to_string(count) + " / " + std::to_string(state.participants);
            };
            drawClippedPlate(canvas, {382, 168, 516, 380}, hudEdge);
            seriesText(190, 1.28F, hudCaption, state.seriesRound);
            seriesText(218, 2.45F, hudInk, result);
            seriesText(256, 2.25F, hudInk,
                       std::to_string(state.ownScore) + "  -  " + std::to_string(state.enemyScore));
            canvas.rect({414, 294, 452, 2}, hudTrack);
            seriesText(314, 1.44F, hudAmber, "NEXT   " + state.nextMatch);
            if (state.nextReady || state.rematchReady)
                canvas.rect({408, state.nextReady ? 345.F : 390.F, 464, 38}, hudTrack);
            if (!room && !state.nextReady) {
                seriesText(357, 1.35F, hudAmber, "NEXT MATCH LIMITED TO " +
                           std::to_string(state.nextCapacity) + " PLAYERS");
            } else {
                seriesText(357, 1.55F, state.nextReady ? hudIris : hudInk,
                           (state.nextReady ? "SPACE / A   CANCEL NEXT" : "SPACE / A   NEXT MATCH") +
                           votes(state.nextVotes));
            }
            seriesText(402, 1.55F, state.rematchReady ? hudIris : hudInk,
                       (state.rematchReady ? "R / X   CANCEL REPLAY" : "R / X   REPLAY THIS MAP") +
                       votes(state.replayVotes));
            seriesText(453, 1.22F, hudCaption, room ? "ALL PLAYERS MUST CHOOSE THE SAME OPTION" :
                       "REPLAY OR LEAVE A SEAT FREE FOR THE NEXT MATCH");
            seriesText(502, 1.2F, hudCaption, "ESC   MENU / LEAVE");
            return;
        }
        const auto accent = state.rematchReady ? hudIris : hudAmber;
        drawClippedPlate(canvas, {408, 222, 464, 256}, accent);
        centered(640, 245, 2.45F, hudInk, result);
        centered(640, 285, 2.2F, hudInk,
                 std::to_string(state.ownScore) + "  -  " + std::to_string(state.enemyScore));
        canvas.rect({448, 324, 384, 2}, hudTrack);
        if (state.participants) {
            canvas.rect({448, 324, 384.0F * state.consents / state.participants, 2}, hudIris);
            std::string count = std::to_string(state.consents) + " / " +
                std::to_string(state.participants) + " READY";
            if (state.bots) count += "    " + std::to_string(state.bots) + (state.bots == 1 ? " BOT" : " BOTS");
            centered(640, 346, 1.45F, hudCaption, count);
        } else {
            centered(640, 346, 1.45F, hudCaption, "SYNCING PLAYERS");
        }
        centered(640, 389, 1.65F, accent,
                 state.rematchReady ? "R / X   CANCEL READY" : "R / X   PLAY AGAIN");
        centered(640, 439, 1.2F, hudCaption, "ESC   MENU / LEAVE");
    } else if (state.eliminated) {
        centered(640.0F, 290.0F, 2.4F, hudAmber, "REDEPLOY  " + std::to_string(state.respawnSeconds));
    } else {
        drawCombatSight(canvas, state.weaponId, state.physicalSightWeight, 4.0F, 7.0F);
        if (!state.movement.empty()) {
            centered(640.0F, 406.0F, 1.05F, hudIris, state.movement);
        }
        if (state.interrupted || !state.showHitMarkers) return;
        // GameAppMatch binds a 14-tick hit and a 42-tick score label. Compare
        // their ages on the same timeline so a later hit never inherits a kill.
        constexpr float impactTicks = 14.F, labelTicks = 42.F;
        const float kill = showElimination(state)
            ? (state.eliminationRemaining * labelTicks - (labelTicks - impactTicks)) / impactTicks : 0.F;
        const float hit = activeCue(state.hitRemaining) ? state.hitRemaining : 0.F;
        const bool decisive = kill > 0.F && kill + .0001F >= hit;
        drawConfirmedImpact(canvas, decisive ? ConfirmedImpact::Elimination : ConfirmedImpact::Hit,
                            decisive ? kill : hit, state.reducedMotion);
        if (showElimination(state)) {
            const float opacity = std::clamp(4.0F * state.eliminationRemaining, 0.0F, 1.0F);
            constexpr float topEdge = 381.0F, textScale = 1.35F;
            const auto width = UiCanvas::measureText("ELIMINATION", textScale).width * textMagnification;
            const float plateWidth = std::max(114.0F, width + 24.0F);
            const float left = 640.0F - plateWidth * 0.5F;
            const float height = std::max(17.0F, 12.0F * textMagnification + 5.0F);
            canvas.rect({left, topEdge, plateWidth, height}, {hudWell[0], hudWell[1], hudWell[2], 0.90F * opacity});
            canvas.rect({left, topEdge, 2.0F, height}, {hudAmber[0], hudAmber[1], hudAmber[2], opacity});
            canvas.text(640.0F - width * 0.5F, topEdge + 3.0F, textScale, {hudInk[0], hudInk[1], hudInk[2], opacity}, "ELIMINATION");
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
