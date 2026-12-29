#pragma once

#include "../game/src/net/MatchSimulation.hpp"
#include "../game/src/net/PrivateMatch.hpp"
#include "nemisis/player/PlayerHealth.hpp"
#include "nemisis/player/PlayerView.hpp"

#include <array>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace nemisis::bot_replay {
using namespace net;
using Vec3 = novacore::math::Vec3;

inline void check(bool result, const char* message) {
    if (!result) throw std::runtime_error(message);
}

inline MatchFrame start(MatchArena& arena, MatchMap map) {
    MatchFrame frame{};
    frame.rules.map = map;
    frame.remaining = frame.rules.durationTicks;
    frame.phase = MatchPhase::Playing;
    frame.layoutFingerprint = arena.layoutFingerprint();
    arena.clearRewindHistory();
    arena.startRoster(frame);
    return frame;
}

inline bool visible(const MatchArena& arena, Vec3 from, Vec3 to) {
    weapons::ShotTraceResult ray{};
    ray.origin = from;
    ray.rangeMeters = novacore::math::length(to - from);
    ray.direction = (to - from) * (1.F / ray.rangeMeters);
    return arena.obstructionDistance(ray) + .02F >= ray.rangeMeters;
}

struct Crossing {
    unsigned acquire{}, shots{}, hits{}, reversalShots{}, reversalMisses{}, samples{};
    double error{};
    std::vector<std::array<float, 10>> trace;
    bool operator==(const Crossing&) const = default;
};

inline Crossing crossing(MatchArena& arena, MatchMap map, BotDifficulty difficulty, unsigned seed) {
    auto frame = start(arena, map);
    auto& bot = frame.players[0];
    auto& runner = frame.players[1];
    // Two open 13 m lanes. Move the runner through the motor, never teleport
    // it at a reversal. Match the turn points and inputs on both maps.
    bot.movement.position = {0, 0, map == MatchMap::Aurelia ? -17.F : -25.F};
    runner.movement.position = bot.movement.position + Vec3{0, 0, 13};
    bot.view.yawDegrees = 0;
    runner.view.yawDegrees = 180;
    MatchBots ai(arena, frame, difficulty, seed);
    Crossing result;
    float stick = 1, previousSpeed = 0;
    unsigned reversal = 0;
    for (unsigned tick = 1; tick <= 1200; ++tick) {
        std::array<MatchInput, 2> commands{};
        auto& input = commands[0].command;
        input = ai.botInput(0);
        if (runner.movement.position.x * stick > 2.65F) stick = -stick;
        commands[1].command.move.x = stick * .86F;
        for (auto& command : commands) {
            sanitizeMatchCommand(command.command);
            command.command.tick = tick;
            command.observedTick = frame.tick;
        }
        const auto events = advanceMatch(arena, frame, commands);
        if (input.adsHeld && !result.acquire) result.acquire = tick;
        const float speed = runner.movement.velocity.x;
        if (speed * previousSpeed < 0) reversal = tick;
        if (speed) previousSpeed = speed;
        const auto offset = runner.movement.position - bot.movement.position;
        const float angle = std::atan2(offset.x, offset.z) * 180.F / std::numbers::pi_v<float>;
        if (input.adsHeld && tick > 75 && !bot.weapon.reloading) {
            result.error += std::abs(std::remainder(angle - bot.view.yawDegrees, 360.F));
            ++result.samples;
        }
        if (events.fired[0]) {
            ++result.shots;
            result.hits += events.hits[0];
            if (reversal && tick - reversal < 22) {
                ++result.reversalShots;
                result.reversalMisses += !events.hits[0];
            }
        }
        result.trace.push_back({bot.movement.position.x, bot.movement.position.z, runner.movement.position.x,
            bot.view.yawDegrees, bot.view.pitchDegrees, input.move.x, input.move.y,
            float(input.fireHeld), float(events.hits[0]), float(bot.weapon.ammoInMagazine)});
        // Keep the crossing path identical across skill levels after each hit.
        player::resetHealth(runner.health);
        runner.respawn = 0;
    }
    check(result.samples > 120 && result.shots > 20 && result.acquire, "Insufficient tracking sample");
    result.error /= result.samples;
    std::cout << "CROSSING map=" << matchMapName(map) << " seed=" << seed << " level=" << int(difficulty)
              << " acquire=" << result.acquire << " yaw_error=" << result.error << " hits=" << result.hits
              << '/' << result.shots << " reversal_misses=" << result.reversalMisses << '/'
              << result.reversalShots << '\n';
    return result;
}

inline void crossingOrder(MatchMap map) {
    MatchArena arena(map);
    for (unsigned seed : {37U, 53U}) {
        const auto easy = crossing(arena, map, BotDifficulty::Easy, seed);
        const auto normal = crossing(arena, map, BotDifficulty::Normal, seed);
        const auto hard = crossing(arena, map, BotDifficulty::Hard, seed);
        check(easy.acquire > normal.acquire && normal.acquire > hard.acquire &&
              easy.error > normal.error && normal.error > hard.error, "Acquisition and tracking order");
        check(easy.hits * normal.shots < normal.hits * easy.shots &&
              normal.hits * hard.shots < hard.hits * normal.shots, "Moving-target accuracy order");
        check(hard.reversalShots >= 3 && hard.reversalMisses > 0, "Infallible after direction changes");
        check(hard == crossing(arena, map, BotDifficulty::Hard, seed), "Seeded crossing diverged");
    }
}

inline void reloadBehindDoor() {
    MatchArena arena(MatchMap::OuterFacility);
    auto frame = start(arena, MatchMap::OuterFacility);
    auto& bot = frame.players[0];
    auto& target = frame.players[1];
    bot.movement.position = {-14, 0, -11};
    bot.view.yawDegrees = 0;
    bot.weapon.ammoInMagazine = 9;
    target.movement.position = {-14, 0, 2};
    MatchBots ai(arena, frame, BotDifficulty::Normal, 37);
    unsigned shots = 0, protectedTicks = 0, returned = 0;
    Vec3 shelter{};
    for (unsigned tick = 1; tick <= 390; ++tick) {
        std::array<MatchInput, 2> commands{};
        commands[0] = {ai.botInput(0), frame.tick};
        sanitizeMatchCommand(commands[0].command);
        commands[0].command.tick = tick;
        const auto events = advanceMatch(arena, frame, commands);
        const auto feet = bot.movement.position;
        if (bot.weapon.reloading) {
            const auto eye = target.movement.position + Vec3{0, 1.65F, 0};
            check(!events.fired[0] && !visible(arena, eye, feet + Vec3{0, 1.65F, 0}) &&
                  !visible(arena, eye, feet + Vec3{0, 1.2F, 0}), "Exposed while reloading");
            shelter = feet;
            ++protectedTicks;
        } else if (events.fired[0]) {
            if (!protectedTicks) ++shots;
            else if (events.hits[0] && std::abs(feet.x - shelter.x) > 1.F) ++returned;
        }
        player::resetHealth(target.health);
        target.respawn = 0;
    }
    check(shots >= 4 && protectedTicks > 90 && shelter.x > -12 && returned,
          "Expected a retreat, a protected magazine change and a new firing angle");
    std::cout << "DOOR protected_ticks=" << protectedTicks << " return_hits=" << returned << '\n';
}

inline void friendlyLane() {
    MatchArena arena(MatchMap::OuterFacility);
    auto frame = start(arena, MatchMap::OuterFacility);
    frame.rules = {MatchMap::OuterFacility, MatchMode::TeamDeathmatch, 2};
    arena.startRoster(frame);
    auto& bot = frame.players[0];
    bot.movement.position = {0, 0, -25};
    bot.view.yawDegrees = 0;
    frame.players[1].movement.position = {0, 0, -12};
    frame.players[2].movement.position = {0, 0, -22};
    frame.players[3].health.eliminated = true;
    MatchBots ai(arena, frame, BotDifficulty::Normal, 37);
    bool sidestep = false, resumed = false;
    // Pin feet to keep the teammate in the line of fire until tick 80.
    for (; frame.tick < 150; ++frame.tick) {
        if (frame.tick == 80) frame.players[2].movement.position.x = 4;
        const auto cmd = ai.botInput(0);
        player::applyLook(bot.view, cmd.look);
        if (frame.tick < 80) {
            check(!cmd.fireHeld, "Bot fired through teammate");
            sidestep |= std::abs(player::commandRelativeToView(cmd, bot.view).move.x) > .55F;
        } else resumed |= cmd.fireHeld;
    }
    check(sidestep && resumed, "Bot did not flank and resume firing after teammate moved");
    // A human temporarily controls the slot. The next bot must react again
    // even if neither actor's spawnTick changed during the handover.
    frame.tick += 8;
    for (unsigned i = 0; i < 22; ++i, ++frame.tick) {
        const auto cmd = ai.botInput(0);
        check(!cmd.adsHeld && !cmd.fireHeld, "Backfill reused a stale target");
    }
}

} // namespace nemisis::bot_replay
