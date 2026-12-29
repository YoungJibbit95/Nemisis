#pragma once

#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/player/PlayerView.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numbers>
#include <sstream>
#include <string_view>

namespace nemisis::net::audit {

// Local opt-in for --match-test-server and --match-probe only. No wire
// changes, player identifiers, tokens or endpoints in the state trace.
enum class Mode { Off, Trace, ColdStart, Crossing };
inline Mode mode() {
    static const auto trace = [] {
        const auto* value = std::getenv("NEMISIS_MATCH_AUDIT");
        if (value && std::string_view(value) == "cold") return Mode::ColdStart;
        if (value && std::string_view(value) == "crossing") return Mode::Crossing;
        return value && std::string_view(value) == "1" ? Mode::Trace : Mode::Off;
    }();
    return trace;
}

inline bool enabled() { return mode() == Mode::Trace || mode() == Mode::ColdStart; }

inline bool crossingRules(const MatchRules& rules) {
    return rules.map == MatchMap::Aurelia && rules.mode == MatchMode::Duel && rules.teamSize == 1 &&
           rules.scoreLimit == 100 && (rules.durationTicks == 240 || rules.durationTicks == 360);
}

// Only the loopback probe installs a sink. Observe every reconcile, including
// consecutive copies that the usual once-per-tick state trace cannot see.
struct CrossingTrace {
    inline static thread_local std::ostringstream* sink = nullptr;
    explicit CrossingTrace(std::ostringstream* out) { sink = out; }
    ~CrossingTrace() { sink = nullptr; }
};

inline void startCrossing(MatchFrame& frame) {
    frame.players[0].movement.position = {-94.1F, 0.F, -38.8F};
    frame.players[0].view = {173.F, 0.F};
    frame.players[1].movement.position = {-93.F, 0.F, -48.F};
    frame.players[1].view = {0.F, 0.F};
}

inline void steerAcross(const MatchFrame& frame, player::PlayerInputCommand& command) {
    const float goal = (frame.tick / 50) % 2 ? -94.F : -92.F;
    // At yaw zero the bot's right is world -X. Keep the bot's command clock.
    const auto tick = command.tick;
    command = {};
    command.tick = tick;
    command.move.x = std::clamp(frame.players[1].movement.position.x - goal, -.65F, .65F);
}

inline player::PlayerInputCommand crossingInput(const FacilityMatchClient& client, std::ostringstream& trace) {
    const auto& frame = client.authoritative();
    const auto& self = client.predicted();
    const auto next = frame.players[0].acknowledged + client.pendingInputs() + 1;
    const auto d = frame.players[1].movement.position - self.movement.position;
    constexpr float deg = 180.F / std::numbers::pi_v<float>;
    player::PlayerInputCommand input{};
    input.adsHeld = true;
    input.look.x = std::remainder(self.view.yawDegrees - std::atan2(d.x, d.z) * deg, 360.F);
    // Aim above the silhouette for the first shot, then at the observed chest.
    const float pitch = next <= 60 ? 12.F : std::atan2(d.y - .46F, std::hypot(d.x, d.z)) * deg;
    input.look.y = pitch - self.view.pitchDegrees;
    input.fireHeld = next == 60 || next == 150;
    if (input.fireHeld) trace << "MATCH_AIM " << next << ' ' << frame.tick << '\n';
    return input;
}

// Keep short audits in memory until results have been delivered. Cap the
// buffer for long diagnostic rounds so a slow log reader cannot grow it.
inline void flush(std::ostringstream& out) {
    if (out.view().empty()) return;
    std::cout << out.view();
    out.str("");
}

inline void state(std::ostringstream& out, const MatchFrame& frame, const FacilityMatchClient* client = nullptr) {
    if (out.view().size() >= 1024 * 1024) flush(out);
    out.precision(std::numeric_limits<float>::max_digits10);
    for (unsigned i = 0; i < frame.rules.teamSize * 2; ++i) {
        const auto& p = frame.players[i];
        const auto& m = p.movement;
        out << "MATCH_STATE " << frame.tick << ' ' << frame.remaining << ' ' << unsigned(frame.phase)
            << ' ' << frame.teamScores[0] << ' ' << frame.teamScores[1] << ' ' << i
            << ' ' << p.acknowledged << ' ' << p.spawnTick << ' ' << p.respawn
            << ' ' << p.health.eliminated << ' ' << p.health.health << ' ' << p.score << ' ' << p.hits
            << ' ' << p.weapon.weaponId << ' ' << p.weapon.ammoInMagazine << ' ' << p.holstered.ammoInMagazine
            << ' ' << m.position.x << ' ' << m.position.y << ' ' << m.position.z
            << ' ' << m.velocity.x << ' ' << m.velocity.y << ' ' << m.velocity.z
            << ' ' << unsigned(m.mode) << ' ' << p.view.yawDegrees << ' ' << p.view.pitchDegrees << '\n';
    }
    if (!client) return;
    const auto& p = client->predicted();
    out << "MATCH_FORECAST " << frame.tick << ' ' << client->pendingInputs()
        << ' ' << p.movement.position.x << ' ' << p.movement.position.y << ' ' << p.movement.position.z
        << ' ' << p.weapon.ammoInMagazine << ' ' << p.health.health << ' ' << p.score << '\n';
}

// Exercise the market approach through ordinary client commands. The first
// pair exchanges fire down the aisle, the second pair approaches on a flank.
inline player::PlayerInputCommand marketInput(const FacilityMatchClient& client) {
    const auto& frame = client.authoritative();
    const unsigned slot = client.slot();
    const auto& self = client.predicted();
    const auto& opponent = frame.players[slot ^ 1U];
    const auto feet = self.movement.position;
    const auto d = opponent.movement.position - feet;
    player::PlayerInputCommand input{};
    constexpr float deg = 180.F / std::numbers::pi_v<float>;
    const float yaw = std::atan2(d.x, d.z) * deg;
    const float pitch = std::atan2(d.y - .38F, std::hypot(d.x, d.z)) * deg;
    input.look.x = std::clamp(std::remainder(self.view.yawDegrees - yaw, 360.F), -6.F, 6.F);
    input.look.y = std::clamp(pitch - self.view.pitchDegrees, -3.F, 3.F);
    auto view = self.view;
    player::applyLook(view, input.look);
    const auto basis = player::viewVectors(view);
    const bool east = slot % 2;
    const float x = east ? 8.6F : 2.7F;
    const float z = slot == 1 && feet.x > 9.8F ? -6.1F : slot < 2 ? -4.1F : -7.5F;
    const float dx = x - feet.x, dz = z - feet.z;
    const float scale = 1.F / std::max(1.F, std::hypot(dx, dz));
    input.move = {(dx * basis.horizontalRight.x + dz * basis.horizontalRight.z) * scale,
                  (dx * basis.horizontalForward.x + dz * basis.horizontalForward.z) * scale};
    input.adsHeld = frame.tick > 100;
    input.fireHeld = input.adsHeld && !opponent.health.eliminated && (!east || frame.tick > 155);
    input.reloadPressed = !self.weapon.ammoInMagazine;
    return input;
}
} // namespace nemisis::net::audit
