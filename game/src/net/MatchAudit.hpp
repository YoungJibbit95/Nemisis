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
enum class Mode { Off, Trace, ColdStart };
inline Mode mode() {
    static const auto trace = [] {
        const auto* value = std::getenv("NEMISIS_MATCH_AUDIT");
        if (value && std::string_view(value) == "cold") return Mode::ColdStart;
        return value && std::string_view(value) == "1" ? Mode::Trace : Mode::Off;
    }();
    return trace;
}

inline bool enabled() { return mode() != Mode::Off; }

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
