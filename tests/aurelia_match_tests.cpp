#include "AureliaTravelReplay.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/net/LoreProfile.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <array>
#include <iostream>

namespace {
bool checkProfile(const nemisis::net::MatchArena& arena) {
    using namespace nemisis;
    using namespace net;
    MatchFrame frame;
    frame.rules.map = MatchMap::Aurelia;
    frame.rules.durationTicks = frame.remaining = 600;
    arena.startRoster(frame);
    requireLoreProfile(frame.rules, false);
    if (loreProfileInput(frame, 0).move.lengthSquared() != 0) return false;
    frame.phase = MatchPhase::Playing;
    MatchFrame view = frame, previous = frame;
    unsigned mutual = 0;
    std::array<float, 2> distance{};
    for (unsigned tick = 1; tick <= 600; ++tick) {
        // A delayed network view exercises the same steering as the game.
        if (tick % 2) {
            view = previous;
            previous = frame;
        }
        frame.tick = tick;
        bool both = true;
        for (unsigned slot : {0U, 1U}) {
            auto& actor = frame.players[slot];
            const auto start = actor.movement.position;
            auto input = loreProfileInput(view, slot);
            if (input.fireHeld) return false;
            input.tick = tick;
            arena.simulate(actor, input);
            if (tick < 120 || tick >= 480) continue;
            const auto feet = actor.movement.position;
            if (feet.z < -5.8F || feet.z > -1.5F || (slot ? feet.x <= 6 || feet.x > 9.8F : feet.x >= 5))
                return false;
            const auto step = novacore::math::length(feet - start);
            distance[slot] += step;
            both &= step >= 1.0F / 60;
        }
        if (tick < 120 || tick >= 480 || !both) continue;
        for (unsigned slot : {0U, 1U}) {
            const auto& actor = frame.players[slot];
            const auto& m = actor.movement;
            weapons::ShotTraceResult ray{};
            ray.origin = player::gameplayEyePosition(m.position, m.mode, m.crouchFraction);
            const auto delta = frame.players[1 - slot].movement.position + novacore::math::Vec3{0, 1.25F, 0} - ray.origin;
            ray.rangeMeters = novacore::math::length(delta);
            ray.direction = delta * (1.F / ray.rangeMeters);
            const auto look = player::viewVectors(actor.view).forward;
            const auto facing = look.x * ray.direction.x + look.y * ray.direction.y + look.z * ray.direction.z;
            both &= facing >= .8660254F && arena.obstructionDistance(ray) >= ray.rangeMeters - .001F;
        }
        mutual += both;
    }
    std::cout << "Aurelia profile ticks 120..479: both moving in mutual view " << mutual
              << "/360, travelled " << distance[0] << " / " << distance[1] << " m\n";
    return mutual >= 240 && distance[0] > 15 && distance[1] > 15;
}

bool checkAurelia() {
    using namespace nemisis;
    using namespace net;
    const auto map = parseMatchMap("aurelia");
    if (map != MatchMap::Aurelia || matchPrototype(*map) || !matchUsesLayoutFingerprint(*map))
        return false;
    MatchRules duel;
    duel.map = *map;
    MatchRules teams = duel;
    teams.mode = MatchMode::TeamDeathmatch;
    teams.teamSize = 2;
    auto invalid = teams;
    invalid.teamSize = 3;
    MatchArena arena(*map);
    if (!arena.supports(duel) || !arena.supports(teams) || arena.supports(invalid) ||
        arena.world().id != "aurelia-study" || !arena.world().authored || !arena.layoutFingerprint())
        return false;

    // The control study shares the same world ID. Check actual reference content.
    if (!std::ranges::any_of(arena.world().authoredMeshes.instances,
            [](const auto& mesh) { return mesh.id == "ref-viale-chioma"; })) {
        std::cerr << "Aurelia match loaded the control study instead of the reference world\n";
        return false;
    }
    std::cout << "Aurelia match layout=" << arena.layoutFingerprint()
              << " meshes=" << arena.world().authoredMeshes.instances.size() << '\n';
    const auto collision = dev::buildGreyboxPhysicsWorld(arena.world());
    if (collision.implicitBoundaryCollision() || collision.colliderCount() < 100)
        return false;
    std::array<novacore::math::Vec3, 4> poses{};
    for (unsigned slot = 0; slot < poses.size(); ++slot) {
        Duelist actor;
        arena.spawn(actor, slot);
        poses[slot] = actor.movement.position;
        novacore::physics::CharacterQuery query;
        query.position = poses[slot];
        query.radius = dev::kPlayerCapsuleRadius;
        query.height = dev::kPlayerStandingHeight;
        query.enableStepUp = false;
        query.enableGroundSnap = false;
        const auto contact = collision.resolveCharacter(query);
        if (!contact.grounded || contact.groundColliderId.empty() ||
            (contact.position - query.position).lengthSquared() > .000004F)
            return false;
        for (unsigned earlier = 0; earlier < slot; ++earlier) {
            constexpr float diameter = 2 * dev::kPlayerCapsuleRadius;
            if ((poses[slot] - poses[earlier]).lengthSquared() < diameter * diameter)
                return false;
        }
    }

    MatchFrame squad;
    squad.rules = teams;
    squad.rules.teamSize = 6;
    if (!arena.supports(squad.rules)) return false;
    arena.startRoster(squad);
    for (unsigned i = 0; i < 12; ++i) {
        const auto start = squad.players[i].movement.position;
        for (unsigned j = i + 1; j < 12; ++j) {
            const auto delta = squad.players[j].movement.position - start;
            if (delta.lengthSquared() < 9.F) return false;
            if ((i ^ j) & 1U) {
                weapons::ShotTraceResult ray{};
                ray.origin = start + novacore::math::Vec3{0,1.65F,0};
                ray.rangeMeters = novacore::math::length(delta);
                ray.direction = delta * (1.F / ray.rangeMeters);
                if (arena.obstructionDistance(ray) >= ray.rangeMeters - .02F) return false;
            }
        }
        auto actor = squad.players[i];
        player::PlayerInputCommand command;
        command.move.y = 1.F;
        command.sprintHeld = true;
        for (unsigned tick = 0; tick < 36; ++tick) {
            command.tick = tick;
            arena.simulate(actor, command);
        }
        if (novacore::math::length(actor.movement.position - start) < 2.F) return false;
    }
    // The full authored city has explicit ground; a downward shot must reach
    // it at the same height as the movement controller.
    weapons::ShotTraceResult downward;
    downward.origin = poses[0] + novacore::math::Vec3{0, 1, 0};
    downward.direction = {0, -1, 0};
    downward.rangeMeters = 4;
    const auto distance = arena.obstructionDistance(downward);
    return distance > .99F && distance < 1.01F && checkProfile(arena) && aurelia_travel::run(arena, collision);
}
} // namespace

int main() {
    if (checkAurelia()) return 0;
    std::cerr << "Aurelia match roster, fingerprint, map collision or profile route failed\n";
    return 1;
}
