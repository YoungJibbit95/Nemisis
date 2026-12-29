#include "../game/src/net/MatchSimulation.hpp"
#include "../game/src/net/PrivateMatch.hpp"
#include "nemisis/player/PlayerHealth.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "BotCombatReplay.hpp"
#include "BotElevationReplay.hpp"
#include "BotTeamReplay.hpp"
#include "BotTraversalReplay.hpp"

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

bool sameIntent(const player::PlayerInputCommand& a, const player::PlayerInputCommand& b) {
    return a.look.x == b.look.x && a.look.y == b.look.y && a.move.x == b.move.x &&
        a.move.y == b.move.y && a.adsHeld == b.adsHeld && a.fireHeld == b.fireHeld &&
        a.jumpPressed == b.jumpPressed && a.slidePressed == b.slidePressed && a.sprintHeld == b.sprintHeld &&
        a.slideHeld == b.slideHeld && a.jumpHeld == b.jumpHeld &&
        a.reloadPressed == b.reloadPressed && a.reloadHeld == b.reloadHeld;
}

void perception() {
    MatchArena arena(MatchMap::OuterFacility);
    for (auto difficulty : {BotDifficulty::Easy, BotDifficulty::Normal, BotDifficulty::Hard}) {
        auto glimpse = begin(arena, {});
        auto blind = glimpse;
        MatchBots a(arena, glimpse, difficulty), b(arena, blind, difficulty);
        const auto reaction = difficulty == BotDifficulty::Easy ? 32U : difficulty == BotDifficulty::Normal ? 22U : 14U;
        blind.players[1].movement.position = {0, 0, -29};
        for (unsigned tick = 0; tick < 105; ++tick) {
            glimpse.tick = blind.tick = tick;
            glimpse.players[1].movement.position = tick < reaction - 1 ? Vec3{2, 0, -16} :
                blind.players[1].movement.position;
            require(sameIntent(a.botInput(0), b.botInput(0)), "brief glimpse changed aim, search or movement");
        }
    }

    auto left = begin(arena, {}), right = left;
    for (auto* f : {&left, &right}) {
        f->players[0].movement.position = {-12, 0, 1};
        f->players[0].view.yawDegrees = -159.F;
        f->players[1].movement.position = {-17, 0, -12};
    }
    MatchBots a(arena, left), b(arena, right);
    bool acquired = false;
    for (unsigned tick = 0; tick < 180; ++tick) {
        left.tick = right.tick = tick;
        if (tick >= 48) {
            left.players[1].movement.position = {-22, 0, -9};
            right.players[1].movement.position = {-22, 0, -8};
        }
        const auto one = a.botInput(0), two = b.botInput(0);
        require(sameIntent(one, two), "unseen movement changed search or aim through cover");
        if (tick < 48) acquired |= one.adsHeld;
        else require(!one.adsHeld && !one.fireHeld, "must stop firing when target enters cover");
    }
    require(acquired, "the doorway must allow acquisition before the target disappears");
}

void aureliaPerception() {
    MatchArena arena(MatchMap::Aurelia);
    for (auto level : {BotDifficulty::Easy, BotDifficulty::Normal, BotDifficulty::Hard}) {
        auto left = begin(arena, {MatchMap::Aurelia});
        left.players[0].movement.position = {0, 0, -13};
        left.players[0].view.yawDegrees = 0;
        left.players[1].movement.position = {0, 0, -5};
        auto right = left;
        MatchBots a(arena, left, level, 37), b(arena, right, level, 37);
        bool acquired = false;
        for (unsigned tick = 0; tick < 200; ++tick) {
            left.tick = right.tick = tick;
            if (tick >= 72) {
                const float offset = .35F * std::sin((tick - 72) * .05F);
                left.players[1].movement.position = {offset, 0, 5};
                right.players[1].movement.position = {-offset, 0, 6};
                for (auto* f : {&left, &right})
                    require(!bot_replay::visible(arena, {0, 1.65F, -13},
                                f->players[1].movement.position + Vec3{0, 1.27F, 0}), "Missing Aurelia occluder");
            }
            const auto one = a.botInput(0), two = b.botInput(0);
            require(sameIntent(one, two), "Aurelia search followed hidden movement");
            if (tick < 72) acquired |= one.adsHeld;
            else require(!one.fireHeld, "Aurelia shot at hidden target");
            player::applyLook(left.players[0].view, one.look);
            player::applyLook(right.players[0].view, two.look);
        }
        require(acquired, "Aurelia target never acquired");
    }
}

void searchAndPressure(MatchMap map) {
    MatchArena arena(map);
    const Vec3 feet{0, 0, map == MatchMap::Aurelia ? -17.F : -25.F};
    const Vec3 screen{map == MatchMap::Aurelia ? 0.F : 14.F, 0, 5};
    for (auto level : {BotDifficulty::Easy, BotDifficulty::Normal, BotDifficulty::Hard}) {
        const unsigned memory = level == BotDifficulty::Easy ? 33 : level == BotDifficulty::Normal ? 54 : 78;
        const unsigned scan = level == BotDifficulty::Easy ? 9 : level == BotDifficulty::Normal ? 6 : 4;
        auto frame = begin(arena, {map});
        frame.players[0].movement.position = feet;
        frame.players[0].view.yawDegrees = 0;
        auto other = frame, reverse = frame;
        MatchBots a(arena, frame, level, 37), b(arena, other, level, 37), c(arena, reverse, level, 37);
        // Hold the view level to measure the requested sweep. Only C sees a
        // different trajectory before contact is lost. B respawns out of sight.
        constexpr unsigned loss = 72;
        bool acquired = false;
        for (unsigned tick = 0; tick <= loss + memory + 40; ++tick) {
            frame.tick = other.tick = reverse.tick = tick;
            if (tick <= loss) {
                const float offset = (float(tick) - loss) * .045F;
                frame.players[1].movement.position = other.players[1].movement.position = feet + Vec3{offset, 0, 13};
                reverse.players[1].movement.position = feet + Vec3{-offset, 0, 13};
            } else {
                const float offset = .35F * std::sin((tick - loss) * .46F);
                frame.players[1].movement.position = reverse.players[1].movement.position = screen + Vec3{offset, 0, 0};
                other.players[1].movement.position = screen - Vec3{offset, 0, 0};
                other.players[1].spawnTick = loss + 1;
                for (auto* f : {&frame, &other})
                    require(!bot_replay::visible(arena, feet + Vec3{0, 1.65F, 0},
                                f->players[1].movement.position + Vec3{0, 1.27F, 0}), "Missing screen for search");
            }
            const auto one = a.botInput(0), two = b.botInput(0), opposite = c.botInput(0);
            require(sameIntent(one, two), "Hidden movement or a hidden change of life leaked into decisions");
            if (tick <= loss) acquired |= one.adsHeld;
            else require(!one.adsHeld && !one.fireHeld, "Kept engaging an unseen enemy");
            if (tick == loss + memory / 3) require(one.look.x < opposite.look.x, "Search missed observed motion");
            if (tick == loss + 3 * memory / 4) require(one.look.x > opposite.look.x, "Missing return sweep");
            if (tick >= loss + memory) require(one.look.y == 0.F, "Search outlived its memory");
            if (tick == loss + memory + 40) require(sameIntent(one, opposite), "Did not return to patrol");
        }
        require(acquired, "Missing initial contact");

        frame.tick = 0;
        frame.players[1].movement.position = feet + Vec3{0, 0, 13};
        auto hurt = frame;
        MatchBots calm(arena, frame, level, 37), pressured(arena, hurt, level, 37);
        unsigned hit = 0, resumed = 0;
        for (unsigned tick = 1; tick <= 240 && !resumed; ++tick) {
            frame.tick = hurt.tick = tick;
            const auto normal = calm.botInput(0);
            if (!hit && normal.fireHeld) {
                hit = tick;
                hurt.players[0].health.health -= 12;
            }
            const auto reaction = pressured.botInput(0);
            if (reaction.fireHeld) resumed = tick;
            player::applyLook(frame.players[0].view, normal.look);
            player::applyLook(hurt.players[0].view, reaction.look);
        }
        require(hit && resumed >= hit + scan, "Incoming damage must interrupt fire, then allow recovery");
    }
}

void recentImpact(MatchMap map) {
    MatchArena arena(map);
    auto frame = begin(arena, {map});
    const auto home = frame.players[0].movement.position;
    frame.tick = 60;
    frame.players[0].health.health = 1;
    auto& enemy = frame.players[1];
    enemy.movement.position = home + Vec3{2.5F, 0, 0};
    weapons::ShotTraceResult shot{};
    shot.origin = enemy.movement.position + Vec3{0, 1.65F, 0};
    const auto delta = home + Vec3{0, 1.22F, 0} - shot.origin;
    shot.direction = delta * (1.F / novacore::math::length(delta));
    shot.rangeMeters = 80.F;
    arena.record(frame);
    arena.resolveShot(frame, 1, shot, frame.tick);
    require(frame.players[0].health.eliminated, "Expected a confirmed hit at the home position");
    // Remove every other reason to displace the seat. A fresh round on
    // the same arena must be as safe as waiting for the impact to expire.
    enemy.health.eliminated = true;
    frame.tick += frame.players[0].respawn;
    const auto displacement = [&](MatchFrame sample) {
        require(arena.respawn(sample, 0), "Recent damage blocked respawn");
        return novacore::math::length(sample.players[0].movement.position - home);
    };
    require(displacement(frame) >= 2.F, "Repeated a recent death location");
    auto expired = frame;
    expired.tick += 150;
    require(displacement(expired) < .001F, "Expired impact still affected spawn");
    arena.clearRewindHistory();
    require(displacement(frame) < .001F, "Impact survived round reset");
}

void crossingSpawn() {
    MatchArena arena(MatchMap::OuterFacility);
    auto frame = begin(arena, {MatchMap::OuterFacility, MatchMode::TeamDeathmatch, 2});
    const auto home = frame.players[0].movement.position;
    frame.players[0].health.eliminated = true;
    frame.players[1].health.eliminated = frame.players[3].health.eliminated = true;
    frame.players[2].movement.position = home + Vec3{0, 0, -1.7F};
    frame.players[2].movement.velocity = {0, 0, 9.5F};
    require(arena.respawn(frame, 0), "there must be a reserve outside the crossing path");
    require(novacore::math::length(home - frame.players[0].movement.position) > 1.F,
            "do not respawn in front of a teammate in motion");
}

struct Tactics {
    std::vector<unsigned> triggers;
    std::vector<int> steps;
    std::vector<std::uint8_t> respawn;
    bool operator==(const Tactics&) const = default;
};

Tactics sampleTactics(MatchMap map, unsigned seed) {
    MatchArena arena(map);
    auto frame = begin(arena, {map});
    frame.players[1].movement.position = frame.players[0].movement.position + Vec3{0, 0, 10};
    MatchBots bots(arena, frame, BotDifficulty::Normal, seed);
    Tactics result;
    bool firing = false;
    int side = 0;
    // The test lane fixes both feet, so route turns or target motion cannot
    // be mistaken for a strafe or an intentional break between bursts.
    for (frame.tick = 0; frame.tick < 2400; ++frame.tick) {
        const auto cmd = bots.botInput(0);
        auto& view = frame.players[0].view;
        player::applyLook(view, cmd.look);
        if (cmd.fireHeld && !firing) result.triggers.push_back(frame.tick);
        firing = cmd.fireHeld;
        const auto x = player::commandRelativeToView(cmd, view).move.x;
        const int sign = x < -.14F ? -1 : x > .14F ? 1 : 0;
        if (sign && !side) result.steps.push_back(sign);
        side = sign;
    }
    const auto& turns = result.steps;
    require(std::ranges::find(turns, -1) != turns.end() && std::ranges::find(turns, 1) != turns.end() &&
            std::adjacent_find(turns.begin(), turns.end()) != turns.end(),
            "need both dodge directions and repeated same-side choices");
    std::vector<unsigned> spacing;
    for (std::size_t i = 1; i < result.triggers.size(); ++i)
        spacing.push_back(result.triggers[i] - result.triggers[i - 1]);
    require(spacing.size() > 5 && std::ranges::min(spacing) != std::ranges::max(spacing),
            "expected variable fire intervals");
    frame.players[0].health.eliminated = true;
    frame.players[0].respawn = 1;
    frame.players[1].movement.position = frame.players[0].movement.position + Vec3{0,0,2.5F};
    require(advanceMatch(arena, frame, std::array<MatchInput,2>{}).respawned[0], "seeded respawn");
    checkSeats(arena, frame);
    result.respawn = encodeMatch(frame, 0, 41);
    require(!bots.botInput(0).fireHeld, "no burst carried into a new life");
    std::cout << matchMapName(map) << " seed=" << seed << " triggers=" << result.triggers.size()
              << " strafe windows=" << turns.size() << '\n';
    return result;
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
        mapRoster(MatchMap::Aurelia, 6);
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
        perception();
        aureliaPerception();
        searchAndPressure(MatchMap::Aurelia);
        searchAndPressure(MatchMap::Helion);
        bot_replay::friendlyLane();
        bot_replay::teamTactics();
        bot_replay::reloadBehindDoor();
        bot_replay::crossingOrder(MatchMap::OuterFacility);
        bot_replay::crossingOrder(MatchMap::Aurelia);
        bot_replay::crossingOrder(MatchMap::Helion);
        recentImpact(MatchMap::Aurelia);
        recentImpact(MatchMap::Helion);
        crossingSpawn();
        for (const auto map : {MatchMap::OuterFacility, MatchMap::DevRange}) {
            const auto first = sampleTactics(map, 37);
            require(first == sampleTactics(map, 37), "same seed must replay fire, dodge and respawn");
            require(first.triggers != sampleTactics(map, 53).triggers, "distinct seeds need distinct timing");
        }
        traversal(false);
        traversal(true);
        checkBotTraversalReplay();
        bot_replay::elevationReplay();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
