---
name: blender-art-stage-review
description: Independently judge one modeled, UV, rig or animation stage against current rendered evidence.
---

# Blender Art Stage Review

Work from the brief and raw artifacts. Ask the artist for the source path/hash, cook ID, scale, desired silhouette, target camera and stage. Read Nemisis `tools/blender/CODEX_ASSET_AGENT.md` and `docs/recovery/ASSET_COORDINATE_CONTRACT.md`. An independent critic receives those inputs and images before the artist's conclusions.

* Model/material: inspect a front, side, rear and three-quarter image alongside the silhouette at intended gameplay size. Mark the exact part and image for each finding. Inspect a wireframe, UV chart and neutral-light render for topology, seams and material response when those are in scope.
* Rig/animation: inspect wrist, shoulder, hip and knee extremes, contact sheet at authored timestamps, seam between loop endpoints and an interrupted transition. Obtain hand/sight measurements from the shared game pose when applicable.
* Verify that renders and game frames identify the same source/cooked revision. Use `Get-FileHash <asset.glb> -Algorithm SHA256` and compare capture metadata. Re-open the submitted image; a file listing cannot show an inverted normal or a broken silhouette.
* From Nemisis run `python -B tools/assets/asset_readiness_check.py --repo-root . --output build/studio-art-review.json --quiet` and inspect the named asset's record and issues. Compare any errors with its captured baseline. Run the applicable real asset import/binding tests and inspect a Vulkan frame at the matching FOV, aspect and action.

For a side-by-side sheet, use the bundled MIT `scripts/sheet.py` (Python with Pillow). From Nemisis run `python -B .agents/skills/blender-art-stage-review/scripts/sheet.py <new-sheet.png> <front.png> <side.png> <back.png> --cols 3 --width 480`. Choose a fresh output path. Retain the original images for full-resolution inspection.

Return a verdict for each of offline form, actual import and in-game appearance. Include evidence path, frame/region, expected versus observed, smallest corrective action and repeat condition. A missing screenshot leaves that view unassessed. Re-render after model or material edits. The integration lead receives the original independent verdict and the reproduction path.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/phytrisha/blender-unity-game-studio/tree/b910bbecacda74b6d27e49d4637fce83652a3d5b/.claude/skills/art-review) · [license](../../licenses/phytrisha--blender-unity-game-studio/LICENSE).
