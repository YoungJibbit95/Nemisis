#include "../game/src/net/MatchSimulation.hpp"
#include "../game/src/net/PrivateMatch.hpp"
#include "nemisis/player/PlayerHealth.hpp"
#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace nemisis;
using namespace net;
using novacore::math::Vec3;
using movement::MovementMode;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

MatchFrame begin(MatchArena& arena, MatchRules rules) {
    MatchFrame frame;
    frame.rules = rules;
    frame.remaining = rules.durationTicks;
    frame.phase = MatchPhase::Playing;
    frame.layoutFingerprint = arena.layoutFingerprint();
    arena.startRoster(frame);
    return frame;
}

void checkSeats(const MatchArena& arena, const MatchFrame& frame) {
    const auto collision = dev::buildGreyboxPhysicsWorld(arena.world());
    for (unsigned i = 0; i < frame.rules.teamSize * 2; ++i) {
        const auto& actor = frame.players[i];
        require(!actor.health.eliminated && !actor.respawn, "all seats must be live");
        dev::GreyboxCollisionQuery q;
        q.position = q.previousPosition = actor.movement.position;
        q.enableGroundSnap = q.enableStepUp = false;
        const auto hit = dev::resolveGreyboxPlayerCollision(arena.world(), collision, q);
        require(hit.grounded && !hit.ceilingHit && (q.position - hit.position).lengthSquared() < .000004F,
                "standing capsule without snap or step must fit");
        for (unsigned j = 0; j < i; ++j) {
            const auto separation = actor.movement.position - frame.players[j].movement.position;
            require(std::hypot(separation.x, separation.z) > 2 * dev::kPlayerCapsuleRadius,
                    "simultaneous seats must not overlap");
        }
    }
}

void mapRoster(MatchMap map, unsigned teamSize) {
    MatchArena arena(map);
    auto frame = begin(arena, {map, MatchMode::TeamDeathmatch, teamSize});
    const auto start = frame;
    checkSeats(arena, frame);
    if (map == MatchMap::OuterFacility)
        require(frame.players[1].movement.position.z > 20, "opposite team needs its own end of Facility");
    for (unsigned i = 0; i < 2 * teamSize; ++i) {
        auto& actor = frame.players[i];
        actor.respawn = 1;
        actor.health.eliminated = true;
        actor.health.health = 0;
        actor.score = 3;
        actor.weapon.ammoInMagazine = 0;
    }
    const std::array<MatchInput, maxMatchPlayers> commands{};
    const auto result = advanceMatch(arena, frame, std::span(commands).first(teamSize * 2));
    checkSeats(arena, frame);
    for (unsigned i = 0; i < 2 * teamSize; ++i) {
        const auto& actor = frame.players[i];
        require(result.respawned[i] && actor.spawnTick == frame.tick && actor.score == 3 &&
                actor.weapon.ammoInMagazine > 0, "life reset must preserve scores and assign a fresh tick");
        const auto own = start.players[i % 2].movement.position;
        const auto opposing = start.players[1 - i % 2].movement.position;
        require((actor.movement.position - own).lengthSquared() < (actor.movement.position - opposing).lengthSquared(),
                "respawn must stay on the correct side");
    }
    const auto bytes = encodeMatch(frame, 0, 7);
    const auto received = decodeMatch(bytes);
    require(received && bytes.size() <= 1200, "respawn frame must fit the normal packet");
    for (unsigned i = 0; i < 2 * teamSize; ++i) {
        const auto& remote = received->frame.players[i];
        require(remote.spawnTick == frame.tick &&
                (remote.movement.position - frame.players[i].movement.position).lengthSquared() < .0001F,
                "client sees authoritative spawn");
    }
    std::cout << matchMapName(map) << " seats=" << 2 * teamSize << " snapshot=" << bytes.size() << '\n';
}

void contestedSpawn() {
    MatchArena arena(MatchMap::OuterFacility);
    auto frame = begin(arena, {});
    auto& victim = frame.players[0];
    const auto original = victim.movement.position;
    require(novacore::math::length(original - frame.players[1].movement.position) >= 16.F,
            "Facility duel should start outside the old ten-metre lane");
    frame.players[1].movement.position = original + Vec3{0, 0, 2.5F};
    victim.health.eliminated = true;
    victim.health.health = 0;
    victim.respawn = 2;
    std::array<MatchInput, 2> commands{};
    require(!advanceMatch(arena, frame, commands).respawned[0], "no early revival");
    require(advanceMatch(arena, frame, commands).respawned[0], "respawn timer");
    require(novacore::math::length(victim.movement.position - frame.players[1].movement.position) >= 6.F,
            "avoid a nearby opponent when there is room behind the team");
    checkSeats(arena, frame);

    frame = begin(arena, {MatchMap::OuterFacility, MatchMode::TeamDeathmatch, 2});
    const auto anchor = frame.players[0].movement.position;
    const auto teammate = frame.players[2].movement.position;
    frame.players[2].movement.position = anchor;
    frame.players[1].movement.position = teammate;
    frame.players[0].health.eliminated = true;
    require(arena.respawn(frame, 0), "both team anchors occupied, use a reachable reserve");
    checkSeats(arena, frame);

    frame = begin(arena, {MatchMap::OuterFacility, MatchMode::TeamDeathmatch, 2});
    // Through the west door, the first seat is exposed. The teammate's
    // seat around the outside corner is at almost the same range but screened.
    frame.players[0].health.eliminated = frame.players[3].health.eliminated = true;
    frame.players[2].movement.position = {0, 0, -20};
    frame.players[1].movement.position = {-12, 0, 1};
    const auto visible = [&](Vec3 feet) {
        weapons::ShotTraceResult ray{};
        ray.origin = frame.players[1].movement.position + Vec3{0, 1.65F, 0};
        const auto offset = feet + Vec3{0, 1.35F, 0} - ray.origin;
        ray.rangeMeters = novacore::math::length(offset);
        ray.direction = offset * (1.F / ray.rangeMeters);
        return arena.obstructionDistance(ray) + .02F >= ray.rangeMeters;
    };
    require(visible(anchor) && !visible(teammate), "door and wall fixture");
    require(arena.respawn(frame, 0) && !visible(frame.players[0].movement.position),
            "prefer an occluded team seat to the exposed one");
}

void launcherJoin() {
    std::string host;
    std::uint16_t port = 0;
    const auto parse = [&](std::string value) {
        std::string name = "nemisis_game";
        char* argv[]{name.data(), value.data()};
        port = 0;
        return runMatchCommandLine(2, argv, false, host, port);
    };
    require(!parse("--join=192.0.2.17:28614") && host == "192.0.2.17" && port == 28614,
            "the launcher sends one join argument");
    require(!parse("--join-local=27015") && host == "127.0.0.1" && port == 27015,
            "the local shortcut is preserved");
    for (const auto* invalid : {"--join=0.1.2.3:1234", "--join=224.0.0.1:1234",
                               "--join=127.0.0.1:65536", "--bot-difficulty=easy"})
        require(parse(invalid) == 2, "reject non-unicast destinations and host-only options");
}

struct Drill {
    unsigned first = 0, shots = 0, hits = 0, pauses = 0;
    bool operator==(const Drill&) const = default;
};

Drill firingLane(BotDifficulty difficulty) {
    MatchArena arena(MatchMap::OuterFacility);
    auto frame = begin(arena, {});
    frame.players[1].movement.position.z = -12;
    MatchBots bots(arena, frame, difficulty);
    Drill drill;
    Vec3 previous{};
    bool firing = false;
    int lastSide = 0;
    unsigned lastChange = 0, reversals = 0, stationary = 0;
    for (unsigned i = 1; i <= 1200; ++i) {
        auto input = bots.botInput(0);
        const auto& actor = frame.players[0];
        auto view = actor.view;
        player::applyLook(view, input.look);
        const auto world = player::commandRelativeToView(input, view).move;
        const Vec3 wish{world.x, 0, world.y};
        require(novacore::math::length(wish - previous) < .056F && std::abs(input.look.x) <= 3.76F,
                "stick and view changes are bounded");
        previous = wish;
        if (i > 45) {
            const int side = wish.x > .15F ? 1 : wish.x < -.15F ? -1 : 0;
            if (side && side != lastSide) {
                if (lastSide) {
                    require(i - lastChange >= 45, "rapid strafe reversal");
                    ++reversals;
                }
                lastChange = i;
                lastSide = side;
            }
            stationary += wish.lengthSquared() < .001F;
        }
        if (firing && !input.fireHeld) ++drill.pauses;
        firing = input.fireHeld;
        input.tick = i;
        std::array<MatchInput, 2> commands{};
        commands[0] = {input, frame.tick};
        const auto event = advanceMatch(arena, frame, commands);
        if (event.fired[0]) {
            if (!drill.first) drill.first = i;
            ++drill.shots;
            drill.hits += event.hits[0];
        }
        // Keep a standing target for the entire sample, including the reload.
        player::resetHealth(frame.players[1].health);
    }
    std::cout << "difficulty=" << static_cast<int>(difficulty) << " first=" << drill.first
              << " shots=" << drill.shots << " hits=" << drill.hits << " pauses=" << drill.pauses << '\n';
    require(reversals > 2 && stationary > 100, "lateral movement must include pauses");
    require(drill.shots > 30 && drill.hits && drill.hits < drill.shots && drill.pauses > 8,
            "must use normal reload, miss shots and pause between bursts");
    return drill;
}

void sight() {
    MatchArena arena(MatchMap::OuterFacility);
    auto frame = begin(arena, {});
    MatchBots bots(arena, frame);
    frame.players[1].movement.position = {0, 0, -29};
    for (frame.tick = 0; frame.tick < 60; ++frame.tick) {
        const auto input = bots.botInput(0);
        require(!input.fireHeld && !input.adsHeld, "no proximity detection behind the player");
    }
    frame.players[1].movement.position = {0, 0, -16};
    for (; frame.tick < 120; ++frame.tick) {
        if (bots.botInput(0).fireHeld) break;
    }
    require(frame.tick < 120, "visible target should be engaged");
    ++frame.tick;
    frame.players[1].movement.position = {-18, 0, 0};
    require(!bots.botInput(0).fireHeld, "cover must veto an in-progress burst between scans");
    frame.players[1].movement.position = {0, 0, -16};
    frame.players[1].spawnTick = frame.tick;
    for (unsigned i = 0; i < 20; ++i) {
        ++frame.tick;
        require(!bots.botInput(0).fireHeld, "new life needs a new reaction window");
    }
}

void traversal(bool wall) {
    MatchArena arena(MatchMap::OuterFacility);
    auto frame = begin(arena, {});
    auto& actor = frame.players[0];
    if (wall) {
        // Real outer face of west_left. The destination lies along the wall.
        actor.movement.position = {-21.68F, 0, -6};
        frame.players[1].movement.position = {-21.68F, 0, 10};
    }
    frame.players[1].health.eliminated = true;
    frame.players[1].health.health = 0;
    MatchBots bots(arena, frame);
    unsigned jumps = 0, walls = 0, slides = 0, airborne = 0;
    for (unsigned i = 0; i < 100; ++i) {
        auto input = bots.botInput(0);
        jumps += input.jumpPressed;
        input.tick = frame.tick + 1;
        std::array<MatchInput, 2> commands{};
        commands[0] = {input, frame.tick};
        advanceMatch(arena, frame, commands);
        walls += actor.movement.mode == MovementMode::WallRunning;
        slides += actor.movement.mode == MovementMode::Sliding;
        airborne += actor.movement.mode == MovementMode::Airborne;
    }
    std::cout << "traversals wall=" << walls << " jumps=" << jumps << " air=" << airborne
              << " slide=" << slides << '\n';
    if (wall) require(jumps == 1 && airborne && walls >= 6, "jump into a runnable wall through the normal motor");
    else require(slides >= 6 && !jumps && !walls, "a clear sprint can slide without spamming jump");
}
} // namespace

int main() {
    try {
        launcherJoin();
        mapRoster(MatchMap::OuterFacility, 6);
        mapRoster(MatchMap::DevRange, 6);
        mapRoster(MatchMap::Nysa, 2);
        mapRoster(MatchMap::Helion, 6);
        mapRoster(MatchMap::Aurelia, 2);
        contestedSpawn();
        const auto easy = firingLane(BotDifficulty::Easy);
        const auto normal = firingLane(BotDifficulty::Normal);
        const auto hard = firingLane(BotDifficulty::Hard);
        require(normal == firingLane(BotDifficulty::Normal), "replay must be deterministic");
        require(easy.first > normal.first && normal.first > hard.first && hard.first > 13 &&
                easy.hits * normal.shots < normal.hits * easy.shots &&
                normal.hits * hard.shots < hard.hits * normal.shots &&
                normal.hits * 4 < normal.shots * 3, "reaction and accuracy order");
        sight();
        traversal(false);
        traversal(true);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
