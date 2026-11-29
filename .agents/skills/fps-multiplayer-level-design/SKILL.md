---
name: fps-multiplayer-level-design
description: Author or revise a competitive map layout, route graph, spawn visibility or playable greybox in Nemisis.
---

# FPS multiplayer level design

## Starting point

The designer owns `configs/maps/duel`, `assets/maps/multiplayer`, gameplay collision and route metrics. The environment artist dresses approved geometry. Read `docs/recovery/OUTER_FACILITY.md` and the current map atlas under `docs/map_concepts`.

Supply supported team sizes/mode, player capsule and movement config, current spawn set, metre-scaled top-down plan and scenario. Read `tools/assets/validate_lore_duels.py` before selecting metrics.

## Procedure

1. Draw start, first-choice and reconnection nodes for both teams. Mark traversal requirements, long/short sightlines, cover, vertical routes, and what happens when one exit is blocked.
2. Build the smallest playable greybox. Measure routes from both team spawns, time to first encounter and supported/blocked eye rays. Run the controller through mandatory links at walking and intended traversal speeds.
3. For Helion/Nysa, compare source design with cooked `.match`. Run the existing duel validator without `--cook` first. After design approval, use its explicit cook and revalidate the descriptor.

## Acceptance and handoff

The walk grid only models standing accessibility. A connected grid cannot establish wallrun feasibility or fun. A decoration placed in an opening may change readability before it changes collision.

Accept when every mandatory route has actual controller evidence, opposite spawns meet the map's occlusion policy, and mode capacity/route-length constraints pass. Hand an approved collision footprint to art.

From the indicated repository root, run:

```powershell
python tools/assets/validate_lore_duels.py helion nysa
ctest --test-dir build/playtest-vulkan -R 'greybox_collision|outer_facility|local_facility_duel' --no-tests=error --output-on-failure
```

Deliver the map plan, route lengths/times, sampled sightlines, per-side results, lighting cues, art keep-clear volumes and remaining observed imbalance.
