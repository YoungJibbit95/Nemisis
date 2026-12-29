#pragma once

#include "../game/src/net/MatchSimulation.hpp"
#include "../game/src/net/PrivateMatch.hpp"
#include "nemisis/player/PlayerView.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <vector>

inline void checkBotTraversalReplay() {
    using namespace nemisis;
    using namespace nemisis::net;
    using movement::MovementMode;
    using novacore::math::Vec3;
    struct Replay {
        std::vector<std::vector<std::uint8_t>> frames;
        unsigned jumps{}, walls{}, slides{}, mantles{};
        float z{}, gain{}, top{};
        bool operator==(const Replay&) const = default;
    };
    const auto drive = [](MatchArena& arena, MatchFrame& frame, player::PlayerInputCommand command) {
        command.tick = frame.tick + 1;
        std::array<MatchInput, 2> inputs{};
        inputs[0] = {command, frame.tick};
        advanceMatch(arena, frame, inputs);
    };
    const auto run = [&](float x, float start, float goal, unsigned ticks) {
        MatchArena arena(MatchMap::OuterFacility), lane(MatchMap::OuterFacility);
        MatchFrame frame{}, control{};
        frame.phase = MatchPhase::Playing;
        frame.layoutFingerprint = arena.layoutFingerprint();
        arena.startRoster(frame);
        auto& motion = frame.players[0].movement;
        motion.position = {x, 0, start};
        // Seat 1 supplies the static route endpoint only. No live target.
        frame.players[1].movement.position = {x, 0, goal};
        frame.players[1].health.eliminated = true;
        frame.players[1].health.health = 0;
        MatchBots bots(arena, frame, BotDifficulty::Normal, 0);
        Replay replay;
        for (unsigned i = 0; i < ticks; ++i) {
            const auto command = bots.botInput(0);
            if ((i < 24 && command.sprintHeld) || (i < 48 && command.slidePressed))
                throw std::runtime_error("spawn orientation skipped");
            // Fork at the actual takeoff. The control goes straight toward
            // the same +Z goal at full sprint with no jump, mantle or slide.
            if ((command.jumpPressed || command.slidePressed) && control.phase == MatchPhase::Waiting)
                control = frame;
            if (control.phase == MatchPhase::Playing) {
                player::PlayerInputCommand sprint{};
                const auto basis = player::viewVectors(control.players[0].view);
                sprint.move = {basis.horizontalRight.z, basis.horizontalForward.z};
                sprint.sprintHeld = true;
                drive(lane, control, sprint);
            }
            drive(arena, frame, command);
            replay.frames.push_back(encodeMatch(frame, 0, 1));
            replay.jumps += command.jumpPressed;
            replay.walls += motion.mode == MovementMode::WallRunning;
            replay.slides += motion.mode == MovementMode::Sliding;
            replay.mantles += motion.mode == MovementMode::Mantling;
            replay.top = std::max(replay.top, motion.position.y);
        }
        replay.z = motion.position.z;
        if (control.phase == MatchPhase::Playing) replay.gain = replay.z - control.players[0].movement.position.z;
        return replay;
    };
    const auto repeat = [&](const char* name, float x, float start, float goal, unsigned ticks) {
        const auto result = run(x, start, goal, ticks);
        if (result != run(x, start, goal, ticks)) throw std::runtime_error("bot route replay diverged");
        std::cout << name << " ticks=" << ticks << " jumps=" << result.jumps << " slide=" << result.slides
                  << " wall=" << result.walls << " mantle=" << result.mantles << " top=" << result.top
                  << " z=" << result.z << " gain=" << result.gain << '\n';
        return result;
    };
    const auto slide = repeat("open lane", 0, -26, -9, 66);
    if (slide.jumps || slide.slides < 15 || slide.gain <= .05F)
        throw std::runtime_error("open lane needs a useful slide burst");
    const auto wall = repeat("west_left", -21.68F, -6, 10, 100);
    if (wall.jumps != 1 || wall.walls < 50 || wall.gain <= .35F)
        throw std::runtime_error("long panel needs one sustained wall run");
    const auto console = repeat("west_console", -18, -5, 9, 110);
    if (console.jumps != 1 || console.top < .9F || console.z <= 3.5F || console.gain <= 2.F)
        throw std::runtime_error("jump must clear the far edge of the console");
    const auto cover = repeat("north_west_cover", -8, 15, 31, 155);
    if (cover.jumps != 1 || !cover.mantles || cover.top < 1.29F || cover.z <= 23.2F || cover.gain <= 2.F)
        throw std::runtime_error("low cover must be climbed and crossed");
    const auto tall = repeat("west_front_left", -18, -14, -3, 100);
    const auto end = repeat("panel end", -21.68F, 8.5F, 17, 64);
    const auto close = repeat("short lane", 0, -26, -19, 62);
    if (tall.jumps || tall.slides || end.jumps || end.walls || close.slides || close.jumps)
        throw std::runtime_error("blocked route, short panel or close goal triggered a wasted maneuver");
}
