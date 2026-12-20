# AUR10 · Logge

The Galleria has four double-sided clocks. Fourteen iron drains with broken stone surrounds follow the twelve alley routes. Window boxes face both streets at each of the ten accessible houses. Upstairs, look for a painting in progress at the Teatro, a strapped case at the Locanda and a mandolin at the Viola. Eight roses wrap the existing pergola posts. Eighteen patches of iris and bulrush follow the pond edge away from the bridge.

These 89 additions are ordinary Studio meshes. The 6,040-object public scene uses its existing walkable geometry and collider set. The eight catalog entries are under Props/Street, Props/Interiors, Environment/Park Props and Environment/Vegetation. Search for `env_aur_logge_`. The checked-in map contains only the shared placements.

## Art sources

The original geometry and material generators are in `tools/assets/aurelia/logge*.py`. Run `python -B tools/assets/aurelia/logge.py --output-root <empty-folder>` with the Aurelia cooker dependencies. Review the GLBs and `logge.json` there before updating cooked outputs or catalog entries. The repeated cook reproduced all eight GLBs, sidecar files and the catalog fragment byte for byte.

One copy of each mesh totals 25,570 triangles and 6,841,056 bytes of GLB data. Each has one opaque material using a shared design for the 512 px color atlas, 256 px normal and 256 px metallic-roughness textures. The RGBA8 cost including mip chains is 16,777,184 bytes if all eight copies are uploaded separately. This calculation excludes driver allocations. These small props have one geometry level each. The experimental shrub LODs are a separate measurement.

The following are CPU previews of the cooked geometry and base colors.

![Clock, easel, mandolin and travelling case](visual/aurelia-logge.jpg)

![Geranium trough, climbing rose, water iris and drain](visual/aurelia-giardino-logge.jpg)

## Verification

- `python -B tools/assets/aurelia/verify.py` checks the kit fingerprints, vertex attributes, material payloads, dimensions and support positions. The supports use the mesh pivot, the sloping street-facing brackets and the cushion surface above the collision box.
- `python -B tools/assets/aurelia/test_logge.py` exercises misplaced, missing and oversized props. The placement checks cover the authored kit IDs. Additional editor placements can reuse any catalog model under new IDs.
- Run the existing `nemisis_aurelia_walk` CTest and `nemisis_game --map configs/maps/aurelia-study.world.json --check-map` in the project root. NovaCore WorldJson read and write retained the 89 new meshes with positions, rotations and scales within 0.0001 of the originals.
- Treat the park frame-time target of 6.061 ms at 1920 × 1080 as open. For a comparison use an idle GPU, matching scene, route, warmup and graphics settings. Check individual frames as well as the p99. See [AUR09](AUR09.md) for the prior regression.
