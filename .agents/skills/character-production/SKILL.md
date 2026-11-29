---
name: character-production
description: Build or revise a representative original Nemisis character for its gameplay role and camera distance.
---

# character production

## Starting point

Nemisis owns character art in `assets/source/blender`, cooked outputs and metadata. Consult `docs/ASSET_IMPORT_READINESS.md`, the current body/FP contract in `game/include/nemisis/player/PlayerRigContract.hpp`, and the existing rig before creating geometry.

Get silhouette/reference rights, height in metres, rest pose, equipment and garment layering, target views, deformation set and a measured comparison character. Keep existing licensed source provenance.

## Procedure

1. Block proportions and review front, side, rear and game-height silhouettes before detailing. Model clothing thickness, joint clearances and equipment attachment in context.
2. Retopologize moving regions around shoulder, elbow, hip and knee. Inspect split vertices, UV seams, tangent normal response and material partitions on the exported mesh.
3. Drive the existing rig through deep crouch, arm lift, locomotion and equipped idle. Check intersections at the intended camera scale and derive LOD budgets from near/mid/far rendered footprint.
4. Verify the actual imported mesh and pose on a Vulkan client after offline review. Inspect an observer at two distances under both neutral and map lighting.

## Acceptance and handoff

A control rig count differs from skin palette size. Removing all zero-weight joints can break inherited animated transforms. Character mesh decimation alone leaves pose evaluation costs intact.

Require usable source, portable materials, compatible skin and stable asset ID. Report measured triangles/vertices/primitives/joints/texture bytes, visual defects and exact render workload.

Capture the same readiness JSON before and after the change. Select the intended ID in `records` and inspect its `issues`. A missing target record, missing required data or new error is a failed gate. List pre-existing errors on other IDs separately. For a standalone candidate outside the catalog, use the native mesh inspector and report its registration as pending. The scanner writes a report even when errors exist; use `--fail-on-error` for a clean full-catalog gate.

From the indicated repository root, run:

```powershell
python tools/assets/asset_readiness_check.py --repo-root . --output build/studio-character-readiness.json --quiet
ctest --test-dir build/playtest-vulkan -R 'asset_catalog|player_skeletal_animator' --no-tests=error --output-on-failure
```

Give the independent critic turnarounds, wireframe, deformation sheet and gameplay-frame evidence. Mark source-specific scan failures individually.
