---
name: visual-quality-review
description: Independently evaluate actual Blender renders and Vulkan frames for a Nemisis asset, animation, environment or interface.
---

# visual quality review

## Starting point

The critic reviews the producer's deliverables against the game art direction and intended screen coverage. Use `docs/recovery/ART_PLAYTEST_2026-11-22.md`, `docs/map_concepts` and the relevant asset/pose/map contract as comparison material.

Obtain asset/build identity, original brief, metres/target camera distance, uncropped evidence and where practical initially unlabeled baseline/candidate views. Use an independent reviewer.

## Procedure

1. Open the actual images. First assess silhouette, proportions, construction, readable materials and purpose at gameplay size, then inspect normals, seams, texture stretch, intersections and excessive repeats at close range.
2. For rigs, examine extreme poses and contacts across frames. For kits, examine joins and repeat patterns in adjacent modules. For maps/interfaces, assess routes/focus against both busy and low-light backgrounds.
3. Inspect reimported or in-engine captures for the same state. When using matched lore camera runs, verify map/time, route, FOV, resolution and frame numbers. Record the observed defect with view and position.

## Acceptance and handoff

A metadata validator and a source beauty render cannot establish runtime shading. Numerically low grip residuals can coexist with visibly wrong fingers.

Issue separate decisions for offline art, import and in-game acceptance. Specify accept/revise/blocked, concrete defects and the exact shot required to close each gap.

From the indicated repository root, run:

```powershell
# From Nemisis, for matching lore capture directories that already exist
# Assign the directories produced by the matching profile_lore.py --images runs.
python tools/compare_lore_captures.py $baselineCapture $candidateCapture
```

Return the reviewed images, critic identity, evidence for each decision and a bounded revision or next validation task.
