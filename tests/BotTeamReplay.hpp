#pragma once
#include "BotCombatReplay.hpp"
#include <algorithm>

namespace nemisis::bot_replay {

// One lane, two live guns. Only the stationary target's health is reset.
struct TeamReplay {
    std::array<std::array<float, 8>, 210> samples{};
    unsigned separated = 0, paired = 0;
    float angleSum = 0;
    bool operator==(const TeamReplay&) const = default;
};

inline MatchFrame teamLane(MatchArena& arena, MatchMap map) {
    auto frame = start(arena, map);
    frame.rules = {map, MatchMode::TeamDeathmatch, 2};
    arena.startRoster(frame);
    const Vec3 origin{0, 0, map == MatchMap::Aurelia ? -17.F : -25.F};
    frame.players[0].movement.position = origin + Vec3{-.85F, 0, 0};
    frame.players[2].movement.position = origin + Vec3{.85F, 0, 0};
    frame.players[1].movement.position = origin + Vec3{0, 0, 13};
    frame.players[0].view.yawDegrees = frame.players[2].view.yawDegrees = 0;
    frame.players[3].health.eliminated = true;
    return frame;
}

inline MatchStepEvents teamTick(MatchArena& arena, MatchFrame& frame, MatchBots& bots, bool reverse) {
    std::array<MatchInput, 4> commands{};
    if (!reverse) {
        commands[1].observedTick = 7;
        commands[1].command.tick = 123;
        bots.fillInputs(commands, 0b1010);
        check(commands[1].observedTick == 7 && commands[1].command.tick == 123 && !commands[3].command.tick,
              "Bot overwrote an occupied player seat");
    } else {
        for (auto slot : {2U, 0U}) {
            auto input = bots.botInput(slot, 0b1010);
            sanitizeMatchCommand(input);
            input.tick = frame.tick + 1;
            commands[slot] = {input, frame.tick};
        }
    }
    const auto events = advanceMatch(arena, frame, commands);
    player::resetHealth(frame.players[1].health);
    frame.players[1].respawn = 0;
    return events;
}

inline TeamReplay crossfire(MatchArena& arena, MatchMap map, unsigned seed, bool reverse) {
    auto frame = teamLane(arena, map);
    MatchBots ai(arena, frame, BotDifficulty::Normal, seed);
    TeamReplay result{};
    std::array<Vec3, 2> shot{};
    std::array<unsigned, 2> fired{};
    for (auto& sample : result.samples) {
        const auto e = teamTick(arena, frame, ai, reverse);
        const auto a = frame.players[0].movement.position, b = frame.players[2].movement.position;
        const auto target = frame.players[1].movement.position;
        sample = {a.x, a.z, b.x, b.z, float(e.fired[0]), float(e.fired[2]), float(e.hits[0]), float(e.hits[2])};
        check(novacore::math::length(a - b) >= 1.F, "Teammates converged on the same position");
        if (frame.tick <= 90) continue;
        for (unsigned index : {0U, 1U}) {
            if (!e.fired[index * 2]) continue;
            shot[index] = frame.players[index * 2].movement.position - target;
            fired[index] = frame.tick;
            if (frame.tick - fired[1 - index] > 18) continue;
            // Use each shooter's position at its actual firing tick.
            const auto u = shot[0], v = shot[1];
            const float angle = std::abs(std::atan2(u.x * v.z - u.z * v.x, u.x * v.x + u.z * v.z)) *
                                180.F / std::numbers::pi_v<float>;
            result.angleSum += angle;
            ++result.paired;
            result.separated += angle >= 20.F && novacore::math::length(u - v) >= 4.F;
        }
    }
    return result;
}

inline void supportDirection(MatchArena& arena, MatchMap map) {
    // A human holds the lane. Track the wing's actual path through the
    // motor, including the time it takes to brake after a change of plan.
    enum class Support { Forward, Up, Back, Turn, TurnAndLose, EmptyAndLose, Lost };
    const auto run = [&](Support support) {
        auto frame = teamLane(arena, map);
        auto& human = frame.players[0];
        auto& target = frame.players[1];
        const bool loseTarget = support == Support::TurnAndLose || support == Support::EmptyAndLose ||
                                support == Support::Lost;
        if (support == Support::Up) human.view.pitchDegrees = 80;
        if (support == Support::Back) human.view.yawDegrees = 180;
        MatchBots ai(arena, frame, BotDifficulty::Normal, 37);
        std::array<Vec3, 96> path{};
        for (auto& sample : path) {
            if (frame.tick == 39) {
                if (support == Support::Turn || support == Support::TurnAndLose)
                    human.view.yawDegrees = 180;
                if (support == Support::EmptyAndLose) human.weapon.ammoInMagazine = 0;
                if (loseTarget) {
                    target.health.eliminated = true;
                    target.respawn = 90;
                }
            }
            std::array<MatchInput, 4> commands{};
            ai.fillInputs(commands, 0b1011);
            advanceMatch(arena, frame, commands);
            if (!loseTarget || frame.tick <= 39) {
                player::resetHealth(target.health);
                target.respawn = 0;
            }
            sample = frame.players[2].movement.position;
        }
        return path;
    };
    const auto forward = run(Support::Forward), up = run(Support::Up), back = run(Support::Back);
    const auto turn = run(Support::Turn), lost = run(Support::Lost), both = run(Support::TurnAndLose);
    const auto empty = run(Support::EmptyAndLose);
    std::cout << "SUPPORT map=" << matchMapName(map) << " x95_forward=" << forward[95].x
              << " up=" << up[95].x << " back=" << back[95].x << " x77_turn=" << turn[77].x
              << " lost=" << lost[77].x << " both=" << both[77].x << " empty=" << empty[77].x << std::endl;
    check(forward[95].x > back[95].x + 2.F && (up[95] - back[95]).lengthSquared() < .0001F,
          "A partner looking up cannot cover a flank");
    check((turn[38] - forward[38]).lengthSquared() < .0001F &&
          (both[38] - forward[38]).lengthSquared() < .0001F &&
          (turn[51] - forward[51]).lengthSquared() > .000001F &&
          (both[51] - lost[51]).lengthSquared() > .000001F &&
          both[77].x + .75F < lost[77].x, "Flank continued after support turned away");
    check(empty[77].x + .75F < lost[77].x, "Flank continued after supporting gun ran dry");
}

inline void teamTactics() {
    for (auto map : {MatchMap::Aurelia, MatchMap::Helion}) {
        MatchArena arena(map);
        supportDirection(arena, map);
        for (unsigned seed : {37U, 53U}) {
            const auto first = crossfire(arena, map, seed, false);
            check(first == crossfire(arena, map, seed, true), "Team routes depend on command order");
            check(first.separated >= 4 && first.angleSum > 23.F * first.paired, "Missing team crossfire");
            std::cout << "WING map=" << matchMapName(map) << " seed=" << seed << " separated="
                      << first.separated << '/' << first.paired << " degrees=" << first.angleSum / first.paired << '\n';
        }
    }

    MatchArena arena(MatchMap::OuterFacility);
    auto frame = teamLane(arena, MatchMap::OuterFacility);
    auto& bot = frame.players[0];
    bot.movement.position = {-14, 0, -11};
    bot.weapon.ammoInMagazine = 9;
    frame.players[2].movement.position = {-16, 0, -11};
    frame.players[1].movement.position = {-14, 0, 2};
    MatchBots ai(arena, frame, BotDifficulty::Normal, 37);
    unsigned protectedTicks = 0, support = 0, returned = 0;
    for (unsigned i = 0; i < 390; ++i) {
        const auto events = teamTick(arena, frame, ai, false);
        if (bot.weapon.reloading) {
            check(!visible(arena, frame.players[1].movement.position + Vec3{0, 1.65F, 0},
                           bot.movement.position + Vec3{0, 1.27F, 0}), "Exposed team reload");
            ++protectedTicks;
            support += events.fired[2];
        } else if (protectedTicks) returned += events.fired[0];
    }
    check(protectedTicks > 90 && support && returned, "Missing cover fire or return from cover");
    std::cout << "TEAM_RELOAD hidden=" << protectedTicks << " support=" << support << " return=" << returned << '\n';
}
} // namespace nemisis::bot_replay
