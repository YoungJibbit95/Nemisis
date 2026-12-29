#include "../game/src/net/MatchSimulation.hpp"
#include "nemisis/net/AureliaDuel.hpp"

#include <array>
#include <cmath>
#include <iostream>

namespace {
using namespace nemisis::net;

bool run(MatchArena& arena, bool delayOpponent = false) {
    MatchFrame frame;
    frame.rules.map = MatchMap::Aurelia;
    frame.phase = MatchPhase::Playing;
    arena.clearRewindHistory();
    arena.startRoster(frame);
    std::array<AureliaDuel, 2> routes{};
    const auto ammo = frame.players[0].weapon.ammoInMagazine;
    const float hp = frame.players[1].health.health;
    unsigned shots = 0, heldTicks = 0;
    bool market = false, bridge = false, cover = false, turned = false;
    for (unsigned tick = 1; tick <= 3600; ++tick) {
        std::array<MatchInput, 2> inputs{};
        for (unsigned seat : {0U, 1U}) {
            // Hold the opponent on the opposite bank so they arrive after the shooter.
            const auto feet = frame.players[seat].movement.position;
            if (delayOpponent && seat == 1 && feet.x > -95 && feet.z < -42.7F && heldTicks < 300)
                ++heldTicks;
            else
                inputs[seat].command = routes[seat].next(frame, seat, frame.players[seat]);
            inputs[seat].command.tick = tick;
            inputs[seat].observedTick = frame.tick;
        }
        const auto events = advanceMatch(arena, frame, inputs);
        const auto& self = frame.players[0];
        const auto& other = frame.players[1];
        const auto pos = self.movement.position;
        const auto near = [&](float x, float z) { return std::hypot(pos.x - x, pos.z - z) < .6F; };
        market |= near(-20, 11) && inputs[0].command.sprintHeld;
        bridge |= market && near(-97, -29) && pos.y > .2F;
        cover |= bridge && near(-94.1F, -38.8F) && self.movement.velocity.lengthSquared() < .01F;
        if (events.fired[0]) {
            std::cout << "shot tick=" << tick << " index=" << self.weapon.shotIndex
                      << " hits=" << self.hits << " target hp=" << other.health.health << '\n';
            if (!cover || !inputs[0].command.adsHeld || self.weapon.adsAlpha < .98F || other.weapon.adsAlpha < .98F ||
                std::abs(std::remainder(other.view.yawDegrees + 8.F, 360.F)) > 4.F ||
                ++shots > 2 || events.hits[0] != shots - 1 || self.hits != shots - 1 ||
                (shots == 1 ? other.health.health != hp : other.health.health >= hp)) return false;
            // From the opposite bank the planter hides the waist, but the
            // standing player's upper body and raised weapon must clear it.
            const auto visible = [&](float height) {
                nemisis::weapons::ShotTraceResult ray{};
                ray.origin = other.movement.position + novacore::math::Vec3{0, 1.66F, 0};
                const auto delta = pos + novacore::math::Vec3{0, height, 0} - ray.origin;
                ray.rangeMeters = novacore::math::length(delta);
                ray.direction = delta * (1.F / ray.rangeMeters);
                return arena.obstructionDistance(ray) >= ray.rangeMeters - .01F;
            };
            if (visible(.9F) || !visible(1.38F)) return false;
        }
        turned |= self.hits == 1 && near(-94.1F, -38.8F) && std::abs(self.view.yawDegrees - 27.3F) < 1;
        if (routes[0].finished() && routes[1].finished()) {
            std::cout << "water tick=" << tick << " pos=" << pos.x << ',' << pos.y << ',' << pos.z
                      << " shots=" << shots << " turned=" << turned << '\n';
            return (!delayOpponent || heldTicks == 300) && turned && near(-127.95F, -37.82F) &&
                   pos.y > .3F && self.hits == 1 && other.hits == 1 &&
                   shots == 2 && self.weapon.ammoInMagazine + 2 == ammo;
        }
    }
    for (unsigned seat : {0U, 1U}) {
        const auto p = frame.players[seat].movement.position;
        std::cerr << "Duel timeout seat=" << seat << " position=" << p.x << ',' << p.y << ',' << p.z
                  << " hits=" << frame.players[seat].hits << '\n';
    }
    return false;
}
} // namespace

int main() {
    MatchArena arena(MatchMap::Aurelia);
    return run(arena) && run(arena) && run(arena, true) ? 0 : 1;
}
