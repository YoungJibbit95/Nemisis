---
name: blender-high-quality-asset-production
description: Produce a real source asset, portable glTF and multi-view review evidence using local background Blender.
---

# blender high quality asset production

## Starting point

Nemisis owns `.blend` sources, cook tooling, ID and metadata. Read `tools/blender/asset_job_template.json`, `docs/ASSET_IMPORT_READINESS.md` and `docs/recovery/ASSET_COORDINATE_CONTRACT.md`.

Start with original or licensed references, intended use, physical dimensions/pivot, design brief, target scene/camera, per-class budget and new output paths. Identify the actual local Blender binary.

## Procedure

1. Design the silhouette at gameplay distance, then block scale, stance/placement and modular interface before detailing. Save an editable source with a clean object hierarchy.
2. Model functional secondary forms, bevels and deliberate material breaks. Review normals, UV coverage, seams, density and mesh intersections. Check portable PBR channels after export in a fresh scene.
3. Use an explicit background script with `--factory-startup --disable-autoexec --python-exit-code 1`. Export only intended objects in metres. Keep cameras, lights and review geometry out of the GLB.
4. Render the reimported candidate from four directions plus a gameplay-scale and wire view, and exercise the real NovaCore loader. Pass any hand/skeleton work to the rig specialist.

## Acceptance and handoff

A successful Blender exit can mask a failed Python script without `--python-exit-code`. A beauty render of the source can hide a missing exported material.

Require matching source/export bounds, finite mesh/normals, working material slots, independent inspection and reproducible outputs. Record textures, triangles, materials, bytes and any pending in-game gates.

Capture the same readiness JSON before and after the change. Select the intended ID in `records` and inspect its `issues`. A missing target record, missing required data or new error is a failed gate. List pre-existing errors on other IDs separately. For a standalone candidate outside the catalog, use the native mesh inspector and report its registration as pending. The scanner writes a report even when errors exist; use `--fail-on-error` for a clean full-catalog gate.

From the indicated repository root, run:

```powershell
$blender = (Get-ChildItem ../recovery/tools -Filter blender.exe -Recurse | Select-Object -First 1).FullName
& $blender --version
python tools/assets/asset_readiness_check.py --repo-root . --output build/studio-art.json --quiet
```

Deliver source, authoring command, cooked GLB/metadata, import evidence, renders and critic comments. Stage scene placement only after scale and collision review.
