---
name: nemisis-asset-cooking
description: Cook, reimport, validate and stage a Nemisis GLB or metadata change through the existing asset registry.
---

# Nemisis asset cooking

## Starting point

Use `configs/assets/nemisis_assets.json`, `game/src/assets/GameAssetCatalog.cpp`, `DevAssetBindings.cpp`, the owning cook in `tools/assets` or `tools/blender`, and the engine's `GltfDocument.hpp`/`AssetRegistry.hpp`.

Collect stable ID, source and candidate output paths, source licence, canonical transform, socket and collision requirements, previous artifact hashes and the exact engine used for loading.

## Procedure

1. Render or measure the current runtime asset first. Export to a separate candidate directory and rerun the same command into a second clean output. Compare GLB digest and semantic source/metadata fields.
2. Check required nodes and actual skin/material data in the exported GLB. Validate that manifest paths resolve from the staged executable's working directory. Use the actual engine import path on the candidate.
3. If the asset is to ship, add it through its owning map or manifest and stage dependencies. Exercise malformed/missing required data and capture an actual game scene using the new ID.

## Acceptance and handoff

The `.blend` file may differ bytewise across saves. Verify its scene semantically. A catalog entry pointing to a source file, or a smoke test loading a fallback, does not prove a successful cook.

Require the intended stable ID and GLB, expected transforms/materials/sockets, a successful real import and repeatable candidate export.

Capture the same readiness JSON before and after the change. Select the intended ID in `records` and inspect its `issues`. A missing target record, missing required data or new error is a failed gate. List pre-existing errors on other IDs separately. For a standalone candidate outside the catalog, use the native mesh inspector and report its registration as pending. The scanner writes a report even when errors exist; use `--fail-on-error` for a clean full-catalog gate.

From the indicated repository root, run:

```powershell
python tools/assets/asset_readiness_check.py --repo-root . --output build/studio-cook.json --quiet
& ../Novacore-Engine/build/windows-vs2022-no-deps-ci/Debug/novacore_asset_inspect.exe $candidateGlb
ctest --test-dir build/playtest-vulkan -R 'asset_catalog|dev_asset_bindings' --no-tests=error --output-on-failure
```

Report source/cook hashes, tool versions, asset-specific results and a reproducible loader command. Separate candidate import from live game activation.
