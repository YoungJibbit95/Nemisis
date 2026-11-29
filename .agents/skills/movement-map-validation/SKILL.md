---
name: movement-map-validation
description: Prove traversal routes and geometry clearance against actual Nemisis controller behavior.
---

# movement map validation

## Starting point

Coordinate `tools/assets/validate_lore_maps.py`, `game/src/dev/GreyboxCollision.cpp`, `game/src/movement/FacilityMotor.cpp`, and the actual movement config. Route topology belongs to the designer; camera framing belongs to presentation.

Start with the map descriptor and an ordered route with feet positions, wall normals, ability and target landing. Identify the matching collision mesh or proxy and configured player dimensions.

## Procedure

1. Compute candidate head clearance, gap width, approach distance and landing area from the authored geometry. Compare the static walk graph with the supported standing point.
2. Replay a successful course with the real fixed-step solver. Re-run a low-speed approach, a marginal angle and a blocked exit. Record contacts, tick and final support.
3. Check the dressed scene on the same route for misleading cues, visual/collider mismatch or a camera-only obstruction.

## Acceptance and handoff

AABB/spawn overlap alone misses clearance during the arc. A scripted camera arriving on the roof proves no traversal.

Accept when intended successes and deliberate failures reproduce and player ends supported without clipping. Distinguish Python geometry checks from C++ movement replay.

From the indicated repository root, run:

```powershell
python tools/assets/validate_lore_maps.py nysa
ctest --test-dir build/playtest-vulkan -R 'movement_replay|greybox_collision|outer_facility' --no-tests=error --output-on-failure
```

Give level design the start state, route metrics, exact inputs, collision ID and a gameplay-scale capture.
