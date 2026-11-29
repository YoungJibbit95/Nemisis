---
name: nemisis-gameplay-engineering
description: Modify a Nemisis match rule, gameplay state transition or simulation-to-presentation boundary.
---

# Nemisis gameplay engineering

## Starting point

Use `game/src/net/FacilityMatch*.cpp`, `game/src/net/MatchRules.cpp` and `game/src/GameApp.cpp`. Read `docs/HOSTING.md` and `docs/recovery/ROADMAP.md`. GameApp composes the game; the server owns damage, score and respawn.

Bring one actual user action, current mode and a tick-by-tick reproduction with expected host, local and observer outcomes.

## Procedure

1. Trace input through the existing command builder, fixed tick, match outcome and presentation. Locate the single owner of the state change.
2. Make the smallest change at that owner. Preserve listen/dedicated and prediction paths, including interruptions and late or duplicate input.
3. Exercise the behavior in the normal menu-to-match path and the existing automated hosted fixture. Check a second actor or peer departure when it changes the transition.

## Acceptance and handoff

Dev Range drill state leaking into match rules can pass a range smoke and fail on a dedicated server.

Require deterministic replay, host/client agreement and a playable check for any visible change. Name the actual matched fields.

From the indicated repository root, run:

```powershell
ctest --test-dir build/playtest-vulkan -R 'input_command|match_rules|match_codec|local_facility_duel|hosted_match' --no-tests=error --output-on-failure
```

Hand the reviewer ordered commands, host/client outcome and the changed public dependency, if any.
