#pragma once

#include "BotCombatReplay.hpp"
#include "../game/src/net/BotRoute.hpp"

namespace nemisis::bot_replay {

inline void elevationReplay() {
    using namespace net::elevation;
    using movement::MovementMode;
    MatchArena helion(MatchMap::Helion), range(MatchMap::DevRange);
    constexpr Vec3 foot{-5, 0, -10}, roof{-14, 3.2F, 0}, room{-14, 0, 0};
    SurfaceGraph graph(helion.world(), {});
    Planner planner(graph);
    Plan plan;
    check(planner.route(foot, roof, plan), "Missing customs stairway");
    unsigned steps = 0;
    Leg blocked;
    for (unsigned i = 0; i < plan.count; ++i)
        if (plan.legs[i].action == Travel::Step && ++steps == 5) blocked = plan.legs[i];
    check(steps == 13 && planner.route(foot, roof, plan, blocked.source, blocked.destination),
          "No alternate stair lane");
    for (unsigned i = 0; i < plan.count; ++i)
        check(plan.legs[i].source != blocked.source || plan.legs[i].destination != blocked.destination,
              "Planner immediately reused the failed approach");
    check(!planner.route(foot, {-7, 1.3F, 1}, plan) && !plan.count && !plan.reached,
          "Route through a solid wall");
    // Close both access routes in a copy of the real collision layout.
    auto sealed = helion.world();
    for (auto& p : sealed.primitives)
        if (p.id.starts_with("customs_access_") || p.id == "roof_link") p.blocksMovement = false;
    SurfaceGraph isolated(sealed, {});
    check(isolated.nearest(roof) >= 0 && !Planner(isolated).route(foot, roof, plan) && !plan.count,
          "Isolated roof was treated as a reachable floor");

    const auto run = [&](MatchArena& arena, Vec3 from, Vec3 goal, bool climb = false) {
        auto frame = start(arena, &arena == &helion ? MatchMap::Helion : MatchMap::DevRange);
        auto& self = frame.players[0];
        self.movement.position = from;
        self.view.yawDegrees = 0;
        // The vacant seat is a static patrol marker. Only the match motor
        // changes the bot's position after this point.
        frame.players[1].movement.position = goal;
        frame.players[1].health.eliminated = true;
        frame.players[1].health.health = 0;
        MatchBots bots(arena, frame, BotDifficulty::Normal, 37);
        const auto bytes = bots.navigationBytes();
        unsigned jumps = 0, idle = 0;
        bool mantled = false;
        while (frame.tick < 500) {
            const auto before = self.movement.position;
            std::array<MatchInput, 2> inputs{};
            bots.fillInputs(inputs, 0b10);
            jumps += inputs[0].command.jumpPressed;
            advanceMatch(arena, frame, inputs);
            mantled |= self.movement.mode == MovementMode::Mantling;
            const auto p = self.movement.position;
            const float stride = novacore::math::length(p - before);
            idle = stride < .003F ? idle + 1 : 0;
            check(stride < .46F && idle < 60 && !self.health.eliminated, "Warp or stalled traversal");
            if (self.movement.mode != MovementMode::Grounded || std::abs(p.y - goal.y) >= .2F ||
                novacore::math::length(p - goal) >= .85F) continue;
            check(mantled == climb && jumps == unsigned(climb), "Unexpected jump or missing mantle");
            check(bytes == bots.navigationBytes(), "Navigation allocations grew during play");
            return frame.tick;
        }
        throw std::runtime_error("Missed floor or wrong landing");
    };
    const unsigned up = run(helion, room, roof);
    check(up == run(helion, room, roof), "Stair replay diverged");
    const unsigned down = run(helion, roof, room);
    run(helion, foot, roof);
    run(helion, foot, room);
    run(helion, roof, foot);
    run(range, {-13.5F, 0, -8}, {-13.5F, .79F, 2});
    run(range, {3.5F, 0, -11}, {3.5F, 1.3F, -6.5F}, true);
    run(range, {3.5F, 1.3F, -6.5F}, {3.5F, 0, -11});

    // Neither the upper target nor the retreat start is a patrol marker.
    // Acquire the actor in sight and engage while changing floors.
    for (bool retreat : {false, true}) {
        auto frame = start(helion, MatchMap::Helion);
        auto& self = frame.players[0];
        auto& opponent = frame.players[1];
        self.movement.position = foot;
        MatchBots bots(helion, frame, BotDifficulty::Normal, 37);
        constexpr Vec3 landing{-5, 3.2F, 2};
        self.movement.position = retreat ? landing : foot;
        self.view.yawDegrees = retreat ? 180.F : 0.F;
        opponent.movement.position = retreat ? foot : landing;
        if (retreat) self.health.health = 35.F;
        bool reached = false, hit = false;
        for (unsigned tick = 0; tick < 240; ++tick) {
            std::array<MatchInput, 2> inputs{};
            bots.fillInputs(inputs, 0b10);
            hit |= advanceMatch(helion, frame, inputs).hits[0];
            player::resetHealth(opponent.health);
            opponent.respawn = 0;
            const auto& m = self.movement;
            reached |= m.mode == MovementMode::Grounded && (retreat ? m.position.y < .2F : m.position.y > 2.7F);
        }
        check(reached && hit, "Lost combat awareness on the stairs");
    }
    std::cout << "ELEVATION steps=" << steps << " room_to_roof=" << up << " roof_to_room=" << down << '\n';
}
} // namespace nemisis::bot_replay
