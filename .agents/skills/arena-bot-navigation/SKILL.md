---
name: arena-bot-navigation
description: Diagnose bot command generation, route choice or stuck behavior under authoritative match simulation.
---

# Arena Bot Navigation

Begin at Nemisis `game/src/net/LoreProfile.cpp`, `game/src/net/MatchCommandLine.cpp`, `game/src/net/FacilityMatch.cpp` and `tools/profile_match.py`. Profile runners supply a repeatable workload. Keep the recorded baseline route stable when implementing a gameplay bot.

1. Name the spawn, legal route alternatives, supported movement actions, observed snapshot sequence and goal. Replay identical tick commands on the authoritative host. A bot submits ordinary player commands and obeys ordinary collisions. Keep scoring, damage and spawns with the host.
2. Inspect the [steering reference](references/fsm-perception-steering.md) for transitions with hysteresis and bounded work. Use the [pathfinding reference](references/pathfinding.md) only for a real graph. Test heuristic assumptions against actual edge costs and movement dependencies before choosing A*. Prefer the existing route when the observed failure is a bad edge.
3. Reproduce a blocked path, unreachable target and recovery after a missed snapshot. Record command count, route completions, time stuck and host tick p99 against the same seed and player count. Run `ctest --test-dir build/playtest-vulkan -R "match_rules|hosted_match" --no-tests=error --output-on-failure`.
4. Give QA start/end coordinates, seed, input trace and server result. A scripted client reaching its goal proves that route under that input. A separate observed match supplies evidence for human-like decision quality.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/c6ca6c41c839b68319ffc08430b99ab768debc32/skills/disciplines/game-ai) · [license](../../licenses/gamedev-skills--awesome-gamedev-agent-skills/LICENSE).
