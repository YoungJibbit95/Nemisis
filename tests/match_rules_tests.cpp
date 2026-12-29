#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/net/LoreMatchLayout.hpp"
#include "nemisis/net/LoreProfile.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/weapons/WeaponSimulation.hpp"
#include "nemisis/weapons/WeaponSystem.hpp"
#include "novacore/core/FixedStep.hpp"
#include "../game/src/net/MatchSimulation.hpp"
#include "BufferedCombatRoute.hpp"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace {
using namespace nemisis::net;

int failures = 0;
void expect(bool condition, std::string_view description) {
    if (!condition) {
        std::cerr << "[fail] " << description << '\n';
        ++failures;
    }
}

nemisis::weapons::ShotTraceResult shotFrom(float x, float y, float z) {
    nemisis::weapons::ShotTraceResult shot{};
    shot.origin = {x, y, z};
    shot.direction = {0, 0, 1};
    shot.rangeMeters = 60;
    return shot;
}

void testFacadeWallRun() {
    using namespace nemisis;
    constexpr float dt = 1.F / 60.F;
    const movement::MovementSystem motor;
    for (const bool facade : {true, false}) {
        dev::GreyboxWorld world{};
        world.authored = true;
        world.primitives = {
            {"pavement", dev::GreyboxPrimitiveKind::Floor, {0, -.5F, 0}, {24, .5F, 30}, {}, true},
            {"obstacle", dev::GreyboxPrimitiveKind::Wall, {.6F, 2, 0}, {.1F, 2, facade ? 3.5F : .45F}, {}, true},
        };
        const auto collision = dev::buildGreyboxPhysicsWorld(world);
        movement::PlayerMovementState state{};
        state.position.z = -3.2F;
        int runTicks = 0;
        bool sawSide = false;
        bool detached = false;
        bool landed = false;
        for (int tick = 0; tick < 160; ++tick) {
            player::PlayerInputCommand command{};
            command.tick = tick;
            command.move.y = detached ? 0.F : 1.F;
            command.sprintHeld = !detached;
            const bool wallJump = runTicks == 6 && !detached;
            command.jumpPressed = command.doubleJumpPressed = (tick == 20 || wallJump);
            const auto contact = movement::stepFacilityMotor(state, motor, world, collision, command, {0, 0, 1}, dt);
            const bool side = contact.wallPrimitiveId == "obstacle" && contact.wallNormal.x < -.9F;
            sawSide |= side && state.position.y >= motor.tuning().wallRunMinHeight;
            if (state.mode == movement::MovementMode::WallRunning) {
                expect(side && contact.wallKind == dev::GreyboxPrimitiveKind::Wall &&
                       state.velocity.z >= motor.tuning().wallRunEntryMinSpeed && !contact.grounded,
                       "running along the house retains the ordinary wall contact and forward speed");
                ++runTicks;
            }
            if (wallJump) {
                detached = true;
                expect(state.mode == movement::MovementMode::Airborne && state.tech.wallJumpDetachTriggered &&
                       state.velocity.x < 0 && state.velocity.y > 0, "a second jump pushes away from the facade");
            }
            landed |= detached && state.landedThisTick && contact.groundPrimitiveId == "pavement";
        }
        expect(sawSide, "the jump passes within reach of the vertical face");
        if (facade)
            expect(runTicks == 6 && detached && landed, "sprint and jump along a seven-metre facade, kick off and land");
        else
            expect(runTicks == 0, "a narrow post cannot sustain a wallrun");
    }
}

void testSweptHoloStep() {
    using namespace nemisis;
    constexpr float dt = 1.0F / 60.0F;
    const movement::MovementSystem motor;
    dev::GreyboxWorld world{};
    world.authored = true;
    const auto empty = dev::buildGreyboxPhysicsWorld(world);
    movement::PlayerMovementState start{};
    start.mode = movement::MovementMode::Airborne;
    start.position.y = 2.0F;
    start.velocity = {0, -3, 7};
    start.groundJumpAvailable = false;
    start.airborneTimeSeconds = 0.3F;
    auto free = start;
    auto replay = start;
    player::PlayerInputCommand command{};
    for (int tick = 1; tick <= 5; ++tick) {
        command.doubleJumpPressed = tick == 1;
        replay = motor.simulate(replay, command, dt);
        movement::stepFacilityMotor(free, motor, world, empty, command, {0,0,1}, dt);
        expect((free.position - replay.position).lengthSquared() == 0 &&
               free.velocity.y == replay.velocity.y && free.holoStep.active == (tick < 4) &&
               !free.hasDoubleJump && free.tech.energyPlatformSeconds == replay.tech.energyPlatformSeconds,
            "an unobstructed sweep matches standalone flight, launch and charge on every tick");
    }

    // Put the projectile directly above the boots on the crossing tick.
    // The unsupported replay would grant lift in every case below.
    start.hasDoubleJump = false;
    start.holoStep = {{0, 2.1F, 0}, {0, -23, 0}, 0.05F, true};
    start.tech.energyPlatformInFlight = true;
    start.tech.energyPlatformSeconds = 0.2F;
    for (const float radius : {0.5F, 0.501F}) {
        auto edge = start;
        edge.velocity.z = 0;
        edge.holoStep.position.x = radius;
        movement::stepFacilityMotor(edge, motor, world, empty, {}, {0,0,1}, dt);
        expect(!edge.holoStep.active && !edge.hasDoubleJump &&
               (edge.velocity.y == motor.tuning().doubleJumpImpulse) == (radius == 0.5F),
            "only a crossing on or inside the boot footprint grants lift");
    }
    auto expired = start;
    expired.holoStep.position.y = 4;
    expired.holoStep.ageSeconds = 0.2F - dt;
    movement::stepFacilityMotor(expired, motor, world, empty, {}, {0,0,1}, dt);
    expect(!expired.holoStep.active && expired.tech.energyPlatformSeconds == 0 &&
           expired.velocity.y < 0 && !expired.hasDoubleJump,
        "without a crossing the platform expires at the flight limit");
    const auto collide = [&](movement::PlayerMovementState& state, dev::GreyboxPrimitive obstacle,
                             player::PlayerInputCommand input = {}) {
        world.primitives = {obstacle};
        const auto collision = dev::buildGreyboxPhysicsWorld(world);
        const auto hit = movement::stepFacilityMotor(state, motor, world, collision, input, {0,0,1}, dt);
        expect(!state.holoStep.active && !state.tech.energyPlatformInFlight &&
               state.tech.energyPlatformSeconds == 0.0F,
            "an interrupted flight leaves no deployed platform cue");
        return hit;
    };
    auto wall = start;
    const auto side = collide(wall, {"wall", dev::GreyboxPrimitiveKind::Wall,
        {0, 2, 0.53F}, {3, 2, 0.05F}, {}, true});
    expect(side.sweepHit && wall.velocity.y < 0 && !wall.hasDoubleJump,
        "wall impact cancels lift and never refunds a charge");
    auto ceiling = start;
    ceiling.velocity.y = 5.0F;
    const auto overhead = collide(ceiling, {"roof", dev::GreyboxPrimitiveKind::Wall,
        {0, 3.89F, 0}, {3, 0.05F, 3}, {}, true});
    expect(overhead.ceilingHit && ceiling.velocity.y == 0 && !ceiling.hasDoubleJump,
        "a ceiling stops ascent without leaving a successful launch cue");
    auto floor = start;
    const auto support = collide(floor, {"deck", dev::GreyboxPrimitiveKind::Floor,
        {0, 1.85F, 0}, {3, 0.1F, 3}, {}, true});
    expect(support.grounded && floor.landedThisTick && floor.velocity.y == 0 && floor.hasDoubleJump,
        "authored support confirms landing and refreshes the charge instead of launching");
    auto run = start;
    const auto panel = collide(run, {"panel", dev::GreyboxPrimitiveKind::WallRunPanel,
        {0.54F, 2, 0}, {0.05F, 2, 3}, {}, true});
    expect(!panel.sweepHit && run.mode == movement::MovementMode::WallRunning && run.hasDoubleJump,
        "a wallrun transfer supersedes flight even without a blocking hit");
    auto climb = start;
    player::PlayerInputCommand reach{};
    reach.mantleHeld = true;
    const auto ledge = collide(climb, {"ledge", dev::GreyboxPrimitiveKind::Ledge,
        {0, 1.4F, 1.7F}, {3, 1.4F, 1}, {}, true}, reach);
    expect(ledge.mantleCandidate && climb.mode == movement::MovementMode::Mantling &&
           climb.velocity.y == 0 && climb.hasDoubleJump,
        "a valid mantle wins over the platform crossing and refreshes traversal");
}

void testRoster() {
    MatchRules rules;
    expect(validMatchRules(rules), "default duel is valid");
    rules.teamSize = 2;
    expect(!validMatchRules(rules), "duel requires exactly one per team");
    rules.mode = MatchMode::TeamDeathmatch;
    for (const auto map : {MatchMap::DevRange, MatchMap::OuterFacility}) {
        rules.map = map;
        MatchArena arena(map);
        rules.teamSize = 6;
        expect(validMatchRules(rules), "both maps host six per side");
        std::set<std::array<float, 3>> positions;
        for (unsigned i = 0; i < maxMatchPlayers; ++i) {
            Duelist actor;
            arena.spawn(actor, i);
            const auto p = actor.movement.position;
            positions.insert({p.x, p.y, p.z});
            arena.simulate(actor, {});
            expect((actor.movement.position - p).lengthSquared() < 0.01F, "spawn clears map collision");
        }
        expect(positions.size() == maxMatchPlayers, "all spawns distinct");
    }
    rules.teamSize = 7;
    expect(!validMatchRules(rules), "oversized roster rejected");
    rules.teamSize = 1;
    rules.map = static_cast<MatchMap>(42);
    expect(!validMatchRules(rules), "unknown map rejected");
}

// One real collision course with snapshots arriving in batches, as when several
// local Vulkan clients contend for frames. Prediction still advances every input.
void testHelionSquadProfileUnderDelayedSnapshots() {
    MatchArena arena(MatchMap::Helion);
    MatchFrame frame;
    frame.rules.map = MatchMap::Helion;
    frame.rules.mode = MatchMode::TeamDeathmatch;
    frame.rules.teamSize = 6;
    frame.phase = MatchPhase::Playing;
    for (unsigned slot = 0; slot < maxMatchPlayers; ++slot) arena.spawn(frame.players[slot], slot);
    MatchFrame delayed = frame;
    delayed.tick = 224; // Slot zero's normal firing window.
    auto& receivedSelf = delayed.players[0];
    receivedSelf.movement.position = {-14, 0, 24.2F};
    receivedSelf.view.yawDegrees = 90.0F;
    const novacore::math::Vec3 shownTarget{17, 0, 24.2F};
    delayed.players[1].movement.position = shownTarget;
    auto predicted = receivedSelf;
    predicted.movement.position.z = 23.8F;
    const auto inside = loreCombatViewInput(delayed, 0, predicted, shownTarget);
    expect(inside.tacticalSprintHeld && !inside.adsHeld && !inside.fireHeld,
           "an older outdoor snapshot cannot fire for a predicted player still at the doorway");
    std::swap(receivedSelf.movement.position, predicted.movement.position);
    const auto outside = loreCombatViewInput(delayed, 0, predicted, shownTarget);
    expect(!outside.tacticalSprintHeld && outside.adsHeld && outside.fireHeld,
           "the predicted player can engage after crossing before its acknowledgement arrives");
    const auto hidden = loreCombatViewInput(delayed, 0, predicted, {17, 0, 23.8F});
    expect(!hidden.fireHeld, "a displayed partner still inside cannot trigger the squad burst");

    MatchFrame received = frame;
    std::array<bool, maxMatchPlayers> cleared{}, fired{};
    for (unsigned tick = 1; tick < 480; ++tick) {
        frame.tick = tick;
        if (tick % 12 == 0) received = frame;
        for (unsigned slot = 0; slot < maxMatchPlayers; ++slot) {
            auto& self = frame.players[slot];
            auto target = received.players[slot ^ 1U].movement.position;
            auto command = loreCombatViewInput(received, slot, self, target);
            if (command.fireHeld)
                expect(self.movement.position.z >= 24.0F && target.z >= 24.0F, "both actors clear their doors before firing");
            auto shot = arena.simulate(self, command);
            cleared[slot] = cleared[slot] || self.movement.position.z >= 24.0F;
            fired[slot] = fired[slot] || (shot && tick >= 120);
        }
    }
    for (unsigned slot = 0; slot < maxMatchPlayers; ++slot)
        expect(cleared[slot] && fired[slot], "all squad slots reach the apron and fire within the original measurement window");
}

void testRewindAndLife() {
    MatchArena arena(MatchMap::OuterFacility);
    MatchFrame frame;
    arena.spawn(frame.players[0], 0);
    auto& target = frame.players[1];
    arena.spawn(target, 1);
    const auto shot = shotFrom(0, 1.12F, -26);
    frame.tick = 100;
    arena.record(frame);
    target.movement.position.x += 2;
    frame.tick += maxRewindTicks;
    arena.record(frame);
    arena.resolveShot(frame, 0, shot, frame.tick);
    expect(frame.players[0].hits == 0, "present pose misses");
    arena.resolveShot(frame, 0, shot, 100);
    expect(frame.players[0].hits == 1 && target.health.health < target.health.maxHealth,
           "moving opponent hit at exact rewind limit");
    arena.resolveShot(frame, 0, shot, 99);
    arena.resolveShot(frame, 0, shot, frame.tick + 1);
    expect(frame.players[0].hits == 1, "too-old and future view resolve at present");
    ++target.spawnTick;
    arena.resolveShot(frame, 0, shot, 100);
    expect(frame.players[0].hits == 1, "old body cannot damage a new life");

    // Same ring index as 100, with a new stamp and an off-ray pose.
    ++frame.tick;
    arena.record(frame);
    arena.resolveShot(frame, 0, shot, 100);
    expect(frame.players[0].hits == 1, "expired ring entry cannot score");
    target.movement.position.x = 0;
    arena.record(frame);
    arena.clearRewindHistory();
    arena.resolveShot(frame, 0, shot, frame.tick);
    expect(frame.players[0].hits == 1, "a new round cannot hit a pose from the previous round");
}

void testLoreMatchSpawns() {
    for (const auto map : {MatchMap::Helion, MatchMap::Nysa}) {
        MatchRules rules;
        rules.map = map;
        expect(validMatchRules(rules), "lore map hosts a 1v1 duel");
        rules.teamSize = 2;
        expect(!validMatchRules(rules), "duel rejects two per team");
        rules.mode = MatchMode::TeamDeathmatch;
        expect(validMatchRules(rules), "lore map hosts 2v2 team deathmatch");
        rules.teamSize = 3;
        expect(!validMatchRules(rules), "lore map rejects three per team");
        rules.teamSize = 2;
        const auto* prototype = matchPrototype(map);
        expect(prototype != nullptr, "lore map selects its authored world");
        if (!prototype) continue;

        const auto layout = loadLoreMatchLayout(*prototype);
        const unsigned capacity = map == MatchMap::Helion ? 6U : 2U;
        expect(layout.duelTeamSize == 1 && layout.tdmTeamSize == capacity && layout.spawns.size() == 2 * capacity,
            "export has a distinct authored spawn for every supported player");
        const auto& spawns = layout.spawns;
        const auto world = nemisis::dev::loadPrototypeWorld(*prototype);
        const auto collision = nemisis::dev::buildGreyboxPhysicsWorld(world);
        MatchArena arena(map);
        auto full = rules;
        full.teamSize = 6;
        expect(arena.supports(full) == (map == MatchMap::Helion), "only Helion's full roster supports 6v6 TDM");
        MatchFrame frame;
        frame.rules = rules;
        frame.tick = 1;
        for (unsigned slot = 0; slot < spawns.size(); ++slot) {
            auto& actor = frame.players[slot];
            arena.spawn(actor, slot);
            expect((actor.movement.position - spawns[slot].position).lengthSquared() < 0.000001F &&
                   actor.view.yawDegrees == spawns[slot].yawDegrees, "spawn matches authored feet and yaw");
            nemisis::dev::GreyboxCollisionQuery query{};
            query.position = query.previousPosition = actor.movement.position;
            const auto contact = nemisis::dev::resolveGreyboxPlayerCollision(world, collision, query);
            expect(contact.grounded && (contact.position - query.position).lengthSquared() < 0.0001F,
                   "standing capsule starts on walkable ground without penetration");
            arena.simulate(actor, {});
            expect((actor.movement.position - query.position).lengthSquared() < 0.0001F,
                   "first authoritative tick keeps the spawn on its floor");
        }
        arena.record(frame);
        for (unsigned west : {0U, 2U}) {
            for (unsigned east : {1U, 3U}) {
                const auto start = spawns[west].position;
                const auto offset = spawns[east].position - start;
                const float distance = novacore::math::length(offset);
                auto shot = shotFrom(start.x, start.y + 1.35F, start.z);
                shot.direction = offset * (1.0F / distance);
                shot.rangeMeters = distance + 2.0F;
                const auto obstruction = nemisis::dev::traceDevRangeShot({}, shot, world.primitives);
                expect(obstruction.distanceMeters < distance - nemisis::dev::kPlayerCapsuleRadius,
                       "authored cover occludes the opposing spawn");
                arena.resolveShot(frame, west, shot, frame.tick);
                expect(frame.players[west].hits == 0 && frame.players[east].health.health == frame.players[east].health.maxHealth,
                       "authoritative shot cannot damage the protected opposing spawn");
            }
        }
    }
}

void testDevRangeMantleClearance() {
    using namespace nemisis;
    constexpr float dt = 1.0F / 60.0F;
    const MatchArena arena(MatchMap::DevRange);
    const auto& world = arena.world();
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    const auto* ledge = dev::findPrimitive(world, "ledge_training_mid");
    expect(ledge != nullptr, "Dev Range has its authored training ledge");
    if (!ledge) return;
    const float top = ledge->center.y + ledge->halfExtents.y;
    const float face = ledge->center.z - ledge->halfExtents.z;
    Duelist start{};
    arena.spawn(start, 0);
    start.view = {};
    start.movement.position = {ledge->center.x, 0, face - 2.1F};
    int referenceEntry = -1, referenceExit = -1;
    novacore::math::Vec3 referenceEnd{};
    for (const int frameHz : {30, 60, 144}) {
        auto host = start;
        auto predicted = start.movement;
        int entry = -1, exit = -1;
        novacore::core::FixedStepAccumulator clock({60.0, 0.25});
        while (clock.consumedSteps() < 70) {
            clock.advance(1.0 / frameHz);
            while (clock.shouldStep() && clock.consumedSteps() < 70) {
                player::PlayerInputCommand command;
                command.tick = clock.consumedSteps();
                command.move.y = entry < 0 ? 1.0F : 0.0F;
                command.sprintHeld = true;
                command.jumpPressed = command.tick == 6;
                command.jumpHeld = command.tick >= 6 && entry < 0;
                const auto hit = movement::stepFacilityMotor(predicted, motor, world, collision,
                    command, {0, 0, 1}, dt);
                arena.simulate(host, command);
                expect((host.movement.position-predicted.position).lengthSquared() < 1e-8F &&
                    host.movement.mode == predicted.mode, "host and prediction agree through the mantle");
                if (predicted.tech.mantleClimbTriggered) {
                    expect(hit.mantlePrimitiveId == ledge->id, "climb starts from the actual ledge contact");
                    entry = static_cast<int>(command.tick);
                }
                if (predicted.mode == movement::MovementMode::Mantling && predicted.position.y < top - 0.003F) {
                    expect(predicted.position.z + dev::kPlayerCapsuleRadius <= face + 0.003F,
                        "player lifts clear of the vertical face before moving over it");
                }
                if (entry >= 0 && exit < 0 && predicted.mode == movement::MovementMode::Grounded) {
                    exit = static_cast<int>(command.tick);
                    expect(hit.groundPrimitiveId == ledge->id, "mantle exits onto the authored support");
                }
                clock.consumeStep();
            }
        }
        expect(entry > 6 && exit > entry && std::abs(predicted.position.y-top) < 0.004F,
            "sprint and jump reach a supported mantle landing");
        if (frameHz == 30) {
            referenceEntry = entry;
            referenceExit = exit;
            referenceEnd = predicted.position;
            std::cout << "DEV_RANGE_MANTLE entry=" << entry << " supported=" << exit
                      << " feet_y=" << predicted.position.y << " feet_z=" << predicted.position.z << '\n';
        } else {
            expect(referenceEntry == entry && referenceExit == exit &&
                (predicted.position-referenceEnd).lengthSquared() == 0,
                "30/60/144 Hz produce identical mantle entry, landing and final position");
        }
    }

    // The top itself is clear. Only the vertical pull-up beside the face is obstructed.
    auto obstructed = world;
    auto cap = *ledge;
    cap.id = "test-approach-overhang";
    cap.center = {ledge->center.x, top + dev::kPlayerStandingHeight - 0.12F, face - 0.68F};
    cap.halfExtents = {1, 0.04F, 0.07F};
    obstructed.primitives.push_back(cap);
    const auto blockedCollision = dev::buildGreyboxPhysicsWorld(obstructed);
    auto approach = start.movement;
    approach.mode = movement::MovementMode::Airborne;
    approach.position = {ledge->center.x, 0.70F, face - 0.55F};
    auto state = approach;
    player::PlayerInputCommand reach;
    reach.mantleHeld = true;
    const auto hit = movement::stepFacilityMotor(state, motor, obstructed, blockedCollision, reach, {0,0,1}, dt);
    expect(hit.mantleCandidate && hit.mantlePrimitiveId == ledge->id, "overhang leaves the landing probe clear");
    expect(state.mode == movement::MovementMode::Airborne && !state.tech.mantleClimbTriggered,
        "blocked pull-up keeps the player outside and emits no climb event");

    state = approach;
    movement::stepFacilityMotor(state, motor, world, collision, reach, {0, 0, 1}, dt);
    expect(state.mode == movement::MovementMode::Mantling, "unobstructed approach starts the pull-up");
    for (int tick = 0; tick < 30 && state.mode == movement::MovementMode::Mantling; ++tick) {
        movement::stepFacilityMotor(state, motor, obstructed, blockedCollision, {}, {0, 0, 1}, dt);
    }
    expect(state.mode == movement::MovementMode::Airborne && state.mantleTimeRemaining == 0.0F &&
        state.position.y + dev::kPlayerStandingHeight <= cap.center.y - cap.halfExtents.y + 0.004F,
        "a new obstruction interrupts the pull-up before the head penetrates the ceiling");

    approach.velocity.z = motor.tuning().wallRunSpeed;
    reach.move.y = 1.0F;
    const auto wallRun = motor.applyWallRunContact(approach, reach, {true, {1, 0, 0}, {0, 0, 1}}, dt);
    expect(wallRun.mode == movement::MovementMode::WallRunning, "approach carries an active wallrun");
    state = wallRun;
    movement::stepFacilityMotor(state, motor, world, collision, reach, {0, 0, 1}, dt);
    expect(state.mode == movement::MovementMode::Mantling && state.tech.mantleClimbTriggered &&
        !state.hasWallRunContact, "held reach transfers from the wallrun to the clear ledge");
    state = wallRun;
    reach.jumpPressed = true;
    movement::stepFacilityMotor(state, motor, world, collision, reach, {0, 0, 1}, dt);
    expect(state.mode == movement::MovementMode::Airborne && state.tech.wallJumpDetachTriggered &&
        !state.tech.mantleClimbTriggered, "a fresh wall jump detaches even within reach of the ledge");
    auto lowImpulse = motor.tuning();
    lowImpulse.doubleJumpImpulse = 2.0F;
    state = wallRun;
    movement::stepFacilityMotor(state, movement::MovementSystem{lowImpulse}, world, collision, reach, {0, 0, 1}, dt);
    expect(state.mode == movement::MovementMode::Airborne && state.tech.wallJumpDetachTriggered &&
        !state.tech.mantleClimbTriggered, "wall jump priority is independent of the configured upward impulse");
}

void testNysaSampleLabPassage() {
    using namespace nemisis;
    const auto map = matchPrototype(MatchMap::Nysa);
    if (!map) return; // Covered by the map contract above.
    const auto world = dev::loadPrototypeWorld(*map);
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    MatchArena arena(MatchMap::Nysa);
    for (int direction : {-1, 1}) {
        const float entry = direction > 0 ? 35.0F : 49.0F;
        const float exit = direction > 0 ? 49.0F : 35.0F;
        for (const auto [startX, yawOffset, sprint, blocked] : {
                std::tuple{-44.0F, 0.0F, false, false},
                std::tuple{-44.0F, 3.0F, true, false},
                std::tuple{-45.52F, 0.0F, true, false},
                std::tuple{-46.04F, 0.0F, true, true}}) {
            Duelist actor{};
            arena.spawn(actor, 0);
            actor.movement.position = {startX, 0, entry - 2.0F * direction};
            actor.view = {direction > 0 ? yawOffset : -180.0F + yawOffset, 0};
            auto predicted = actor.movement;
            player::PlayerInputCommand input{};
            input.move.y = 1.0F;
            input.sprintHeld = sprint;
            unsigned enterTick = 0, leaveTick = 0, contactTick = 0;
            float enterSpeed = 0, leaveSpeed = 0;
            novacore::math::Vec3 hitNormal{};
            std::string contactId;
            bool supported = true;
            std::vector<novacore::math::Vec3> path;
            for (unsigned tick = 1; tick <= (blocked ? 100U : 250U); ++tick) {
                input.tick = tick;
                const auto sample = movement::stepFacilityMotor(predicted, motor, world, collision,
                    player::commandRelativeToView(input, actor.view), player::viewVectors(actor.view).forward,
                    1.0F / 60.0F);
                supported &= sample.grounded && predicted.mode == movement::MovementMode::Grounded;
                path.push_back(predicted.position);
                if (!contactTick && sample.sweepHit) {
                    contactTick = tick;
                    hitNormal = sample.sweepNormal;
                    contactId = sample.sweepPrimitiveId;
                }
                const auto speed = std::hypot(predicted.velocity.x, predicted.velocity.z);
                if (!enterTick && (predicted.position.z - entry) * direction >= 0) {
                    enterTick = tick;
                    enterSpeed = speed;
                }
                if ((predicted.position.z - exit) * direction >= 1.0F) {
                    leaveTick = tick;
                    leaveSpeed = speed;
                    break;
                }
            }
            bool matched = true;
            for (const auto frameHz : {30, 144}) {
                auto replay = actor;
                novacore::core::FixedStepAccumulator clock({60.0, 0.25});
                std::size_t tick = 0;
                while (tick < path.size()) {
                    clock.advance(1.0 / frameHz);
                    while (clock.shouldStep() && tick < path.size()) {
                        input.tick = tick + 1;
                        arena.simulate(replay, input);
                        matched &= (replay.movement.position - path[tick]).lengthSquared() < 0.000001F;
                        ++tick;
                        clock.consumeStep();
                    }
                }
            }
            expect(supported && matched, "Nysa portal replay stays grounded and matches each host tick at 30/144 Hz");
            if (blocked) {
                expect(!enterTick && contactTick && contactId.starts_with("nw_sample_lab_face") &&
                    hitNormal.z * direction < -0.99F && std::abs(predicted.velocity.z) < 0.01F,
                    "a sprint into the jamb stops outside the door with an opposing wall contact");
            } else {
                const float target = sprint ? motor.tuning().sprintSpeed : motor.tuning().walkSpeed;
                expect(enterTick && leaveTick > enterTick && !contactTick &&
                    std::abs(target - enterSpeed) < 0.05F && std::abs(target - leaveSpeed) < 0.05F,
                    "center, angled and near-edge courses clear both portals without losing speed");
            }
            std::cout << "NYSA_PORTAL dir=" << direction << " x=" << startX << " yaw_offset=" << yawOffset
                      << " sprint=" << sprint << " entry=" << enterTick << " exit_clear=" << leaveTick
                      << " speed=" << enterSpeed << '/' << leaveSpeed << " contact_tick=" << contactTick
                      << " collider=" << contactId << " normal_z=" << hitNormal.z << " end_z=" << predicted.position.z
                      << " grounded=" << supported << " matched=" << matched << '\n';
        }
    }
}

void testNysaBufferedSlideOnContact() {
    using namespace nemisis;
    MatchArena arena(MatchMap::Nysa);
    const movement::MovementSystem motor;
    const auto collision = dev::buildGreyboxPhysicsWorld(arena.world());
    Duelist start{};
    arena.spawn(start, 0);
    start.movement.position = {0, 4.5F, -23}; // 1.5 m above the raised deck.
    start.movement.mode = movement::MovementMode::Airborne;
    start.movement.velocity.z = 6.0F;

    auto drop = start;
    int contactTick = 0;
    for (int tick = 1; tick <= 60; ++tick) {
        arena.simulate(drop, {});
        if (drop.movement.landedThisTick) {
            contactTick = tick;
            break;
        }
    }
    expect(contactTick > 10 && std::abs(drop.movement.position.y - 3.0F) < 0.002F,
        "reference fall lands on the raised Nysa deck");
    if (contactTick <= 10) return;

    // At 60 Hz a 160 ms buffer is still valid after nine ticks and expired after ten.
    for (const int leadTicks : {9, 10}) {
        auto actor = start;
        auto local = start.movement;
        bool enteredSlide = false;
        for (int tick = 1; tick <= contactTick + 1; ++tick) {
            player::PlayerInputCommand command{};
            command.tick = tick;
            command.slidePressed = tick == contactTick - leadTicks;
            arena.simulate(actor, command);
            const auto& motion = actor.movement;
            movement::stepFacilityMotor(local, motor, arena.world(), collision, command,
                player::viewVectors(start.view).forward, 1.0F / 60.0F);
            expect(local.mode == motion.mode && (local.velocity - motion.velocity).lengthSquared() < 1e-8F &&
                (local.position - motion.position).lengthSquared() < 1e-8F,
                "local and authoritative movement agree throughout the landing and slide");
            enteredSlide |= motion.mode == movement::MovementMode::Sliding;
            if (tick < contactTick) {
                expect(!enteredSlide, "a buffered slide waits for deck support");
            } else if (tick == contactTick && leadTicks == 9) {
                expect(motion.landedThisTick && enteredSlide && motion.slideBufferRemaining == 0.0F,
                    "the last valid slide buffer is consumed on the support tick");
                expect(motion.velocity.z > drop.movement.velocity.z + 2.0F,
                    "the slide carries incoming momentum onto the deck");
                std::cout << "NYSA_SLIDE contact=" << tick << " incoming=" << drop.movement.velocity.z
                          << " outgoing=" << motion.velocity.z << " remaining=" << motion.slideBufferRemaining << '\n';
            }
        }
        if (leadTicks == 10) expect(!enteredSlide, "an expired slide tap cannot trigger on the deck");
    }
}

void testNysaColliderLanding() {
    using namespace nemisis;
    MatchArena arena(MatchMap::Nysa);
    for (const auto feet : {novacore::math::Vec3{-44,0,32}, novacore::math::Vec3{0,3,-23}}) {
        for (const float drop : {0.75F, 3.0F}) {
            for (const auto frameHz : {30, 144}) {
                Duelist actor{};
                arena.spawn(actor, 0);
                auto& motion = actor.movement;
                motion.position = feet + novacore::math::Vec3{0,drop,0};
                motion.mode = movement::MovementMode::Airborne;
                unsigned landTick = 0, pulses = 0;
                float impact = 0, recovery = 0, firstAccelerationSpeed = 0;
                novacore::core::FixedStepAccumulator clock({60.0, 0.25});
                while (clock.consumedSteps() < 48) {
                    clock.advance(1.0 / frameHz);
                    while (clock.shouldStep() && clock.consumedSteps() < 48) {
                        const auto tick = static_cast<unsigned>(clock.consumedSteps() + 1);
                        player::PlayerInputCommand input{};
                        input.tick = tick;
                        if (landTick) input.move.y = 1.0F;
                        arena.simulate(actor, input);
                        pulses += motion.landedThisTick;
                        if (!landTick && motion.mode == movement::MovementMode::Grounded) {
                            landTick = tick;
                            impact = motion.lastLandingSpeed;
                            recovery = motion.landingRecoveryRemaining;
                            expect(std::abs(motion.position.y - feet.y) < 0.002F && motion.landedThisTick,
                                "first collision-backed support emits the landing on the supported surface");
                        }
                        if (landTick && tick == landTick + 1)
                            firstAccelerationSpeed = std::hypot(motion.velocity.x, motion.velocity.z);
                        clock.consumeStep();
                    }
                }
                const movement::MovementTuning tuning;
                const bool hard = drop > 1;
                expect(landTick > 0 && pulses == 1 && impact > 0 && (recovery > 0) == hard,
                    "soft and hard falls each emit one impact and only a hard impact starts recovery");
                const float expectedSpeed = tuning.groundAcceleration / 60.0F *
                    (hard ? tuning.hardLandingControlScale : 1.0F);
                expect(std::abs(firstAccelerationSpeed - expectedSpeed) < 0.001F,
                    "first post-impact input gets the configured landing acceleration response");
                std::cout << "NYSA_LANDING base=" << feet.y << " drop=" << drop << " hz=" << frameHz
                          << " grounded_tick=" << landTick << " pulses=" << pulses << " impact=" << impact
                          << " recovery=" << recovery << " first_speed=" << firstAccelerationSpeed << '\n';
            }
        }
    }
}

void testLoreSpawnContract() {
    const auto* map = matchPrototype(MatchMap::Helion);
    if (!map) return; // testLoreMatchSpawns reports a missing prototype.
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto sandbox = std::filesystem::temp_directory_path() / ("nemisis-duel-spawns-" + std::to_string(stamp));
    if (!std::filesystem::create_directory(sandbox)) throw std::runtime_error("Cannot create duel test directory");
    struct RestoreDirectory {
        std::filesystem::path original;
        std::filesystem::path sandbox;
        ~RestoreDirectory() {
            std::error_code error;
            std::filesystem::current_path(original, error);
            std::filesystem::remove_all(sandbox, error);
        }
    } restore{std::filesystem::current_path(), sandbox};
    std::filesystem::create_directories(sandbox / "assets/maps/multiplayer");
    std::filesystem::current_path(sandbox);

    const std::string modes = "mode duel 1\nmode tdm 2\n";
    // Deliberately neither team order nor network order.
    const std::string firstThree = "spawn 1 1 40 0 0 -40\nspawn 0 0 10 0 0 10\nspawn 1 0 20 0 0 -20\n";
    const std::string last = "spawn 0 1 30 0 0 30\n";
    const auto writeRows = [&](const std::string& rows) {
        std::ofstream file("assets/maps/multiplayer/helion.match");
        file.exceptions(std::ios::badbit | std::ios::failbit);
        file << rows;
    };
    const auto rejectRows = [&](const std::string& rows, std::string_view description) {
        writeRows(rows);
        try {
            (void)loadLoreMatchLayout(*map);
            expect(false, description);
        } catch (const std::runtime_error&) {
        }
    };

    const auto base = modes + firstThree;
    writeRows(base + last);
    const auto layout = loadLoreMatchLayout(*map);
    for (unsigned i = 0; i < layout.spawns.size(); ++i) {
        const float x = static_cast<float>((i + 1) * 10);
        expect(layout.spawns[i].position.x == x && layout.spawns[i].yawDegrees == (i % 2 ? -x : x),
               "team plus twice the seat selects the network slot independently of row order");
    }
    rejectRows(base, "missing spawn rejected");
    rejectRows(base + last + last, "duplicate spawn rejected");
    rejectRows(base + "spawn 2 1 30 0 0 30\n", "out-of-range team rejected");
    rejectRows(base + "spawn 0 2 30 0 0 30\n", "out-of-range team index rejected");
    rejectRows(base + "spawn 0 1 30 0 0\n", "missing yaw rejected");
    rejectRows(base + "spawn 0 1 30 0 0 nan\n", "non-finite yaw rejected");
    rejectRows(base + "spawn 0 1 30 0 0 181\n", "yaw outside the export contract rejected");
    rejectRows(base + "spawn 0 1 30 1e99 0 30\n", "overflowing position rejected");
    rejectRows(base + "spawn 0 1 10.5 0 0 30\n", "overlapping capsules rejected");
    rejectRows(base + "spawn 0 1 30 0 0 30 extra\n", "trailing token rejected");
    rejectRows(firstThree + last + "mode duel 1\n", "missing team deathmatch declaration rejected");
    rejectRows(base + last + "mode duel 1\n", "duplicate mode rejected");
    rejectRows(firstThree + last + "mode duel 1\nmode tdm 3\n", "unsupported team size rejected");
    rejectRows(base + last + "effect lights\n", "unknown directive rejected");
}

void testHelionProfileRoute() {
    MatchArena arena(MatchMap::Helion);
    MatchFrame frame;
    frame.rules.map = MatchMap::Helion;
    frame.phase = MatchPhase::Playing;
    arena.spawn(frame.players[0], 0);
    arena.spawn(frame.players[1], 1);
    MatchFrame view = frame;
    MatchFrame nextView = frame;
    unsigned movingTogetherInView = 0;
    std::array<float, 2> distance{};
    for (unsigned tick = 1; tick <= 480; ++tick) {
        // Loopback also supplies authoritative snapshots every second host tick.
        // Keep the preceding snapshot to exercise the controller's delayed feedback.
        if (tick % 2) {
            view = nextView;
            nextView = frame;
        }
        frame.tick = tick;
        auto previous0 = frame.players[0].movement.position;
        auto previous1 = frame.players[1].movement.position;
        for (unsigned slot = 0; slot < 2; ++slot)
            arena.simulate(frame.players[slot], loreProfileInput(view, slot));
        if (tick < 120 || tick >= 480) continue;
        const auto& p0 = frame.players[0];
        const auto& p1 = frame.players[1];
        const float step0 = novacore::math::length(p0.movement.position - previous0);
        const float step1 = novacore::math::length(p1.movement.position - previous1);
        distance[0] += step0;
        distance[1] += step1;
        if (step0 < 1.0F / 60 || step1 < 1.0F / 60) continue;
        const auto delta = p1.movement.position - p0.movement.position;
        auto ray = shotFrom(p0.movement.position.x, p0.movement.position.y + 1.45F, p0.movement.position.z);
        ray.rangeMeters = novacore::math::length(delta);
        if (ray.rangeMeters < 0.01F) continue;
        ray.direction = delta * (1.0F / ray.rangeMeters);
        const auto a = nemisis::player::viewVectors(p0.view).forward;
        const auto b = nemisis::player::viewVectors(p1.view).forward;
        const auto facing = [&](auto v) { return v.x * ray.direction.x + v.y * ray.direction.y + v.z * ray.direction.z; };
        if (facing(a) > 0.866F && facing(b) < -0.866F &&
            nemisis::dev::traceDevRangeShot({}, ray, arena.world().primitives).distanceMeters >= ray.rangeMeters - 0.001F)
            ++movingTogetherInView;
    }
    std::cout << "Helion profile ticks 120..479: both moving in mutual view " << movingTogetherInView
              << "/360, travelled " << distance[0] << " / " << distance[1] << " m\n";
    expect(movingTogetherInView >= 240, "both duelists move in mutual view for at least two thirds of the window");
    expect(distance[0] > 15 && distance[1] > 15, "both routes cover real ground during profiling");
}

void testTeamsAndCover() {
    MatchArena arena(MatchMap::OuterFacility);
    MatchFrame frame;
    frame.rules.mode = MatchMode::TeamDeathmatch;
    frame.rules.teamSize = 2;
    for (unsigned i = 0; i < 4; ++i) arena.spawn(frame.players[i], i);
    auto& teammate = frame.players[2];
    auto& nearestEnemy = frame.players[3];
    teammate.movement.position = {0, 0, -23};
    nearestEnemy.movement.position = {0, 0, -20};
    nearestEnemy.health.health = 1;
    frame.tick = 1;
    arena.record(frame);
    auto shot = shotFrom(0, 1.12F, -26);
    arena.resolveShot(frame, 0, shot, 1);
    expect(frame.players[0].hits == 0 && teammate.health.health == teammate.health.maxHealth,
           "teammate blocks a shot without friendly damage");
    teammate.movement.position.x = 2;
    arena.record(frame);
    arena.resolveShot(frame, 0, shot, 1);
    expect(nearestEnemy.health.eliminated && nearestEnemy.respawn == 90, "closest enemy eliminated");
    expect(frame.players[0].score == 1 && frame.teamScores[0] == 1 && frame.teamScores[1] == 0,
           "kill credited to player and team once");
    arena.resolveShot(frame, 0, shot, 1);
    expect(frame.players[0].score == 1, "dead targets yield no duplicate score");
    // West building front wall spans x=-21..-16 at z=-8.
    frame.players[1].movement.position = {-18, 0, -6};
    ++frame.tick;
    arena.record(frame);
    arena.resolveShot(frame, 0, shotFrom(-18, 1.12F, -11), frame.tick);
    expect(frame.players[0].hits == 1, "static wall before target stops hit");
}

void testCoverShotAcrossPresentationRates() {
    using namespace nemisis;
    MatchArena arena(MatchMap::DevRange);
    weapons::WeaponSystem registry;
    registry.registerPrototypeLoadout();
    const auto& rifle = *registry.findWeapon("ar_01");
    // At exact contact a solid face wins. Include a ray going over the
    // near edge but crossing the top before the far edge of the low box.
    for (const float height : {1.59F, 1.60F, 1.61F}) {
        const auto shot = shotFrom(8.F, height, 2.F);
        const auto hit = dev::traceDevRangeShot({}, shot, arena.world().primitives);
        expect(height <= 1.60F ? hit.distanceMeters == 1.F : hit.distanceMeters > 3.F,
               "a horizontal shot grazing the mid cover edge is blocked");
    }
    auto sloping = shotFrom(0.F, 1.18F, 5.5F);
    sloping.direction = player::viewVectors({0.F, -7.F}).forward;
    const auto top = dev::traceDevRangeShot({}, sloping, arena.world().primitives);
    expect(top.distanceMeters > 1.2F && top.distanceMeters < 2.8F,
           "a downward shot can strike the top even when the front edge is clear");

    struct Case { float x, z, targetX, pitch; bool crouch, jump, open; };
    for (const auto scenario : {Case{8.F, 2.F, 8.F, -.4F, false, false, true},
                                Case{-8.F, 2.F, -8.F, 0.F, true, false, false},
                                Case{8.F, 2.F, 8.F, -7.5F, false, true, true},
                                // Aim through the centre of one leg behind the low box.
                                Case{0.F, 5.5F, .12F, -8.F, true, false, false},
                                Case{0.F, 5.5F, .12F, -3.F, true, false, true}}) {
        weapons::ShotTraceResult reference{};
        for (const int hz : {60, 120, 165, 240, 0}) {
            arena.clearRewindHistory();
            MatchFrame frame;
            frame.rules.map = MatchMap::DevRange;
            frame.phase = MatchPhase::Playing;
            auto& shooter = frame.players[0];
            auto& target = frame.players[1];
            arena.spawn(shooter, 0);
            arena.spawn(target, 1);
            shooter.movement.position = {scenario.x, 0, scenario.z};
            shooter.view = {0, scenario.pitch};
            target.movement.position = {scenario.targetX, 0, scenario.z + 5.F};
            target.view = {};
            dev::DevTargetRangeState range;
            auto& mannequin = range.lanes.emplace_back().target;
            mannequin.position = target.movement.position + novacore::math::Vec3{0, 1.65F, 0};
            mannequin.humanoidHitZones = true;
            auto trainingWeapon = shooter.weapon;
            constexpr std::array intervals{.004, .011, .038, .006, .015};
            novacore::core::FixedStepAccumulator clock({60.0, .25});
            unsigned presents = 0;
            while (frame.tick < 24 && presents < 200) {
                clock.advance(hz ? 1.0 / hz : intervals[presents % intervals.size()]);
                ++presents;
                while (clock.shouldStep() && frame.tick < 24) {
                    const auto tick = frame.tick + 1U;
                    std::array<MatchInput, 2> inputs{};
                    auto& cmd = inputs[0].command;
                    cmd.tick = tick;
                    cmd.crouchHeld = scenario.crouch;
                    cmd.jumpPressed = scenario.jump && tick == 16;
                    cmd.adsHeld = true;
                    cmd.fireHeld = tick == 20;
                    inputs[0].observedTick = tick - 1;
                    auto predicted = shooter;
                    const auto predictedShot = arena.simulate(predicted, cmd);
                    const auto events = advanceMatch(arena, frame, inputs);
                    clock.consumeStep();
                    const auto& motion = shooter.movement;
                    const bool air = motion.mode == movement::MovementMode::Airborne;
                    const auto fire = weapons::simulateWeaponTick(rifle, trainingWeapon,
                        {cmd.fireHeld, false, true, air, false, 0.F, 1.F / 60.F});
                    expect(events.fired[0] == cmd.fireHeld && fire.fired == cmd.fireHeld &&
                           predictedShot.has_value() == cmd.fireHeld, "all paths fire once on the requested command");
                    if (!predictedShot) continue;
                    const auto shot = weapons::buildShotTrace(rifle, {
                        player::gameplayEyePosition(motion.position, motion.mode, motion.crouchFraction),
                        player::viewVectors(shooter.view).forward, tick, fire.shotIndex, 0.F, fire.adsAlpha,
                        fire.recoilPitchOffsetDegrees, fire.recoilYawOffsetDegrees, true, air, false});
                    if (hz == 60) reference = shot;
                    expect(air == scenario.jump && shot.seed == predictedShot->seed && shot.shotIndex == 1 &&
                           (shot.origin - predictedShot->origin).lengthSquared() < 1.e-10F &&
                           (shot.direction - predictedShot->direction).lengthSquared() < 1.e-10F &&
                           (shot.origin - reference.origin).lengthSquared() < 1.e-10F &&
                           (shot.direction - reference.direction).lengthSquared() < 1.e-10F,
                           "fixed-step prediction and training agree on origin, spread and recoil");
                    const auto contact = dev::traceDevRangeShot(range, shot, arena.world().primitives);
                    expect(dev::traceShotToDebugTarget(mannequin, shot).hit &&
                           contact.targetLane.has_value() == scenario.open && events.hits[0] == unsigned(scenario.open),
                           "only the visible target receives the same shot in training and on the server");
                }
            }
            expect(frame.tick == 24 && shooter.hits == unsigned(scenario.open) &&
                   (target.health.health < target.health.maxHealth) == scenario.open &&
                   shooter.weapon.shotIndex == 1 && shooter.weapon.ammoInMagazine + 1 == rifle.magazineSize,
                   "one round spent and only a confirmed hit changes health");
        }
    }
}

void testNysaOpticsClearance() {
    using namespace nemisis;
    const auto world = dev::loadPrototypeWorld(*matchPrototype(MatchMap::Nysa));
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    MatchArena arena(MatchMap::Nysa);
    // The third path takes the clear aisle east of the stool and its adjacent chair.
    for (const auto [x, z, yaw, blocked] : {std::tuple{-51.95F, 44.94F, -180.0F, true},
                                             std::tuple{-51.95F, 42.10F, 0.0F, true},
                                             std::tuple{-48.50F, 44.94F, -180.0F, false}}) {
        Duelist start{};
        arena.spawn(start, 0);
        start.movement.position = {x, 0, z};
        start.view = {yaw, 0};
        auto predicted = start.movement;
        player::PlayerInputCommand input{};
        input.move.y = 1.0F;
        std::array<novacore::math::Vec3, 45> path{};
        std::string firstContact;
        for (std::size_t i = 0; i < path.size(); ++i) {
            input.tick = i + 1;
            const auto hit = movement::stepFacilityMotor(predicted, motor, world, collision,
                player::commandRelativeToView(input, start.view), player::viewVectors(start.view).forward, 1.0F / 60.0F);
            if (hit.sweepHit && firstContact.empty()) firstContact = hit.sweepPrimitiveId;
            expect(hit.grounded, "optics route retains floor support");
            path[i] = predicted.position;
        }
        if (blocked) {
            const float surface = yaw == 0.0F ? 42.71F : 44.37F;
            expect(firstContact == "nw_sample_lab_stock" && std::abs(path.back().z - surface) < .03F,
                   "capsule stops on the front and back of the original optics cover");
        } else {
            expect(firstContact.empty() && path.back().z < 42.0F, "capsule clears the instrument and stool");
        }
        for (const auto hz : {30, 144}) {
            auto replay = start;
            novacore::core::FixedStepAccumulator clock({60.0, .25});
            std::size_t i = 0;
            unsigned interpolatedSteps = 0;
            while (i < path.size()) {
                clock.advance(1.0 / hz);
                while (clock.shouldStep() && i < path.size()) {
                    input.tick = i + 1;
                    const auto previousFeet = replay.movement.position;
                    const float previousCrouch = replay.movement.crouchFraction;
                    dev::GreyboxCollisionResult sweep{};
                    arena.simulate(replay, input, &sweep);
                    const auto travel = player::confirmedCameraTravel(sweep, previousFeet, replay.movement, previousCrouch);
                    if (travel.lengthSquared() > 0.0F) {
                        ++interpolatedSteps;
                        const auto midway = replay.movement.position + player::cameraTravelRenderOffset(travel, .5);
                        expect((midway - (previousFeet + replay.movement.position) * .5F).lengthSquared() < 1e-8F,
                               "network eye and equipment interpolate inside the same swept segment");
                    }
                    if (sweep.sweepHit) expect(travel.lengthSquared() == 0.0F, "cover contact uses the current network pose");
                    expect((replay.movement.position - path[i]).lengthSquared() < 1e-6F,
                           "authoritative optics approach matches local movement at each tick");
                    clock.consumeStep();
                    ++i;
                }
            }
            expect(interpolatedSteps > 0, "predicted ground movement supplies intermediate render positions");
        }
        std::cout << "NYSA_OPTICS x=" << x << " start_z=" << z << " end_z=" << path.back().z
                  << " contact=" << firstContact << '\n';
    }
}
}

int main() {
    expect(nemisis::buffered_tests::checkBufferedCombatRoute(),
           "buffered combat must agree across input, training, prediction, repeated packets and authoritative ticks");
    testCoverShotAcrossPresentationRates();
    testFacadeWallRun();
    testSweptHoloStep();
    testRoster();
    testDevRangeMantleClearance();
    testLoreMatchSpawns();
    testNysaSampleLabPassage();
    testNysaOpticsClearance();
    testNysaColliderLanding();
    testNysaBufferedSlideOnContact();
    testLoreSpawnContract();
    testHelionProfileRoute();
    testHelionSquadProfileUnderDelayedSnapshots();
    testRewindAndLife();
    testTeamsAndCover();
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
