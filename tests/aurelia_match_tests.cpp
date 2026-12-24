#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/net/MatchRules.hpp"

#include <array>
#include <iostream>

namespace {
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
    invalid.teamSize = 6;
    const MatchArena arena(*map);
    if (!arena.supports(duel) || !arena.supports(teams) || arena.supports(invalid) ||
        arena.world().id != "aurelia-study" || !arena.world().authored || !arena.layoutFingerprint())
        return false;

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

    // The full authored city has explicit ground; a downward shot must reach
    // it at the same height as the movement controller.
    weapons::ShotTraceResult downward;
    downward.origin = poses[0] + novacore::math::Vec3{0, 1, 0};
    downward.direction = {0, -1, 0};
    downward.rangeMeters = 4;
    const auto distance = arena.obstructionDistance(downward);
    return distance > .99F && distance < 1.01F;
}
} // namespace

int main() {
    if (checkAurelia()) return 0;
    std::cerr << "Aurelia match roster, fingerprint, or map collision contract failed\n";
    return 1;
}
