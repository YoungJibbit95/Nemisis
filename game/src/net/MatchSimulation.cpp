#include "MatchSimulation.hpp"
#include <algorithm>

namespace nemisis::net {
MatchStepEvents advanceMatch(MatchArena& arena, MatchFrame& frame, std::span<const MatchInput> inputs,
                             dev::GreyboxCollisionResult* localSweep) {
    MatchStepEvents events{};
    if (frame.phase != MatchPhase::Playing || inputs.size() != frame.rules.teamSize * 2)
        return events;
    ++frame.tick;
    --frame.remaining;
    std::array<std::optional<weapons::ShotTraceResult>, maxMatchPlayers> shots{};
    for (unsigned i = 0; i < inputs.size(); ++i) {
        auto& actor = frame.players[i];
        if (actor.respawn && --actor.respawn == 0) {
            arena.spawn(actor, i);
            actor.spawnTick = frame.tick;
            events.respawned[i] = true;
        }
        if (inputs[i].command.tick)
            actor.acknowledged = inputs[i].command.tick;
        shots[i] = arena.simulate(actor, inputs[i].command, i == 0 ? localSweep : nullptr);
    }
    arena.record(frame);
    for (unsigned i = 0; i < inputs.size(); ++i) {
        if (!shots[i])
            continue;
        const auto hits = frame.players[i].hits, score = frame.players[i].score;
        arena.resolveShot(frame, i, *shots[i], inputs[i].observedTick);
        events.fired[i] = true;
        events.hits[i] = frame.players[i].hits - hits;
        events.scored[i] = frame.players[i].score != score;
    }
    if (!frame.remaining || std::ranges::max(frame.teamScores) >= frame.rules.scoreLimit)
        frame.phase = MatchPhase::Finished;
    return events;
}
} // namespace nemisis::net
