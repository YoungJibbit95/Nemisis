---
name: nemisis-fps-movement
description: Tune or repair Nemisis traversal input retention, jumping, sliding, wallrun, mantle or view transitions.
---

# Nemisis FPS movement

## Starting point

Inspect `configs/movement/player_movement.json`, `game/src/movement/MovementSystem.cpp`, `FacilityMotor.cpp`, and `game/src/input/GameplayInputBuffer.cpp`. Generic KCC queries belong to NovaCore.

Collect map, start transform, input edges, tick rate and target sequence. Inspect current config and actual defaults for the exercised movement path.

## Procedure

1. Replay the same inputs while varying render-frame grouping across fixed ticks. Check that short press/release edges are delivered once.
2. Exercise the transition on the actual Outer Facility or Dev Range course. Record entry/exit speed, grounding/collision status and tick; include a just-missed contact or rejected mantle.
3. Repeat on authoritative host and predicted client. Apply view bob, roll or landing response only to the existing camera presentation.

## Acceptance and handoff

Rebuilding jump presses from held state, or driving movement by render delta, breaks determinism under irregular frames.

Require matching replay endpoints, preserved momentum bounds and a successful two-sided entry/exit or cancellation test.

From the indicated repository root, run:

```powershell
ctest --test-dir build/playtest-vulkan -R 'input_command|movement_replay|greybox_collision|player_camera_rig|outer_facility' --no-tests=error --output-on-failure
```

Give the traversal reviewer the input sequence, before/after metrics, camera clip and any KCC dependency.
