---
name: character-skeleton-rigging
description: Inspect or change Nemisis deform hierarchy, skin weights, sockets or retarget mapping.
---

# character skeleton rigging

## Starting point

Read `docs/recovery/ASSET_COORDINATE_CONTRACT.md`, `tools/blender/rigging_helpers.py`, `game/include/nemisis/player/PlayerRigContract.hpp` and NovaCore's `GltfAnimationBridge.hpp`. Distinguish Project, A1 body and FP arms.

Bring the source armature plus exported GLB; enumerate document nodes, selected skin joints, weighted joints, parent closure, inverse binds, animated channel targets and socket ancestry.

## Procedure

1. Check bind/rest agreement and attachment frames numerically after export/reimport. Identify negative or nonuniform scale and aliases that map one semantic joint to multiple candidates.
2. Select extreme poses for shoulders/upper arms, wrist pronation, hips and bent knees. Inspect GPU/CPU posed geometry and retain control-to-deform mappings when baking.
3. For reduction, trace every weighted, socket or animated descendant and its required ancestors. Run the reference pose set against the untouched baseline before proposing hierarchy edits.

## Acceptance and handoff

The Project source's 706 skin entries and the larger evaluated hierarchy measure different things. A low joint count cannot substitute for preserved deformation or attachments.

Accept only with expected semantic coverage, no lost socket transforms or disjointed skin, and stable attachments at rest and under extreme motion.

Capture the same readiness JSON before and after the change. Select the intended ID in `records` and inspect its `issues`. A missing target record, missing required data or new error is a failed gate. List pre-existing errors on other IDs separately. For a standalone candidate outside the catalog, use the native mesh inspector and report its registration as pending. The scanner writes a report even when errors exist; use `--fail-on-error` for a clean full-catalog gate.

From the indicated repository root, run:

```powershell
ctest --test-dir build/playtest-vulkan -R 'player_first_person_rig|player_skeletal_animator|project_hand_constraints' --no-tests=error --output-on-failure
python tools/assets/asset_readiness_check.py --repo-root . --output build/studio-rig.json --quiet
```

Deliver a joint/weight/parent census, changed mapping, maximum transform error and independently reviewed extreme-pose images.
