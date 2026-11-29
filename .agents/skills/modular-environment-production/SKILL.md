---
name: modular-environment-production
description: Create a snap-compatible Nemisis environment piece and validate its silhouette, seams, material cost and collision footprint.
---

# modular environment production

## Starting point

Nemisis map art lives in `assets/generated/lore_maps`, `assets/maps` and `tools/assets/lore_maps`. Use `tools/assets/validate_lore_maps.py` and the designer's approved topology before placing new art.

Supply the approved map/module location, grid size, pivot, approach views, door and traversal clearances, neighboring module dimensions, palette and measured draw/triangle budget.

## Procedure

1. Create one representative module with form and material hierarchy. Tile it twice at the declared snap interval and inspect the joint, light response and silhouette from a normal player camera.
2. Keep collision intent explicit: use the existing map collider or a documented proxy for a collidable object. Preserve gameplay openings and light cues.
3. Compare the near view with a lower-detail or instanced candidate. Inspect normals, UV scale, seams and texture/material reuse in reimported pieces; perform a native runtime import.
4. Run the relevant map checks and travel both approaches at game speed. Review before placing instances elsewhere.

### Static batched prop LODs

For a rigid Blender export with one indexed triangle primitive, a single mesh node,
normals, UV0 and at most 65,536 near vertices, use the shared index-only cook.
The input hash binds each recipe to its reviewed near mesh. Create a recipe using
the local meshoptimizer library after changing the source, then recook using the
same command without `--generate-with`. Both commands validate the produced GLB.

```powershell
python tools/assets/static_prop_lods.py $near $candidate --recipe $recipe --evidence $evidence --generate-with $meshoptimizer
```

The two appended index streams use the original positions, normals, UVs, images
and material. Review the eight-yaw masks at 165 and 80 pixels of projected height
and inspect textured oblique/front views in the actual importer. Set the instance's
geometry LOD height to its measured world height in metres. Record native index
counts and visible surfaces at the transition. Deforming meshes require pose-aware
validation and a separate cook.

## Acceptance and handoff

Dressing a doorway can invalidate a traversal route without changing its logical connectivity. Separate material partitions multiply draw work.

Require measured snap error/clearance, readable scale in the intended view and passing collision/spawn checks; retain clear stage labels for an unplaced asset.

From the indicated repository root, run:

```powershell
python tools/assets/validate_lore_maps.py nysa
python tools/assets/validate_lore_duels.py nysa
ctest --test-dir build/playtest-vulkan -R 'greybox_collision|dev_asset_bindings' --no-tests=error --output-on-failure
```

Give level design an asset footprint/pivot, approved views, runtime counts and changed map IDs. Keep blockout metrics with the art handoff.
