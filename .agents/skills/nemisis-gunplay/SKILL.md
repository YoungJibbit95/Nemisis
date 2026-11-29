---
name: nemisis-gunplay
description: Develop fictional Nemisis weapon state, deterministic game balance and host-confirmed combat feedback.
---

# Nemisis gunplay

## Starting point

Use `configs/weapons/core_trio.json`, `game/src/weapons/WeaponSimulation.cpp`, `WeaponMetrics.cpp`, and the authoritative facility match. Camera/pose, audio and hit confirmation consume gameplay events.

Bring game weapon ID, tick rate, command stream, initial ammo and the two actors' state. Record spread seed or deterministic replay inputs used by this implementation.

## Procedure

1. Trace a shot, trigger release and reload through the existing state transitions. Check exact accepted shot ticks and ammo changes with fixed inputs.
2. Exercise empty magazine, held trigger, interrupted reload/equip, and delayed host confirmation. Verify visual and audio feedback consumes each confirmed event once.
3. Use the existing in-game simulation fixtures and hosted match. Capture local and observer presentation for changed visual behavior.

## Acceptance and handoff

Local predicted feedback becoming authoritative damage, or animation clips awarding ammo, introduces disagreements under latency.

Require identical shot sequence on replay, agreement on terminal health/ammo/score, and measured feedback timing for a presentation change.

From the indicated repository root, run:

```powershell
ctest --test-dir build/playtest-vulkan -R 'weapon_simulation|weapon_shot|weapon_metrics|game_audio|hosted_match' --no-tests=error --output-on-failure
```

Hand off the tick sequence, before/after game balance values and observed host, local and remote outcomes.
