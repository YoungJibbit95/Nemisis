# WORLD-02 · Sample storage in the Nysa laboratory

One cryobank occupies the existing northwest sample-freezer cover at world position `(-37.1, 0, 46.8)`. It appears through the normal Nysa map and resource loader. The layout, cooked asset and mesh submission use the same floor-centred pivot. The original 1.90 × 2.50 × 1.00 m collision volume serves both the visual module and the authoritative controller. Source and offline review are recorded in [ART-01](../art-01/HANDOFF.md).

![Day and night comparison from the same Nysa game camera](comparison.png)

At 1.65 m eye height the new daylight view shows three separately outlined sample drawers, their latches, the recessed instrument strip and a vented side panel. The lower camera angle keeps the base on the floor with no visible gap or wall intersection. At night the light drawer faces and dark outlines still identify the cabinet. The small labels and display are difficult to read at approach distance. They carry no gameplay instructions. Compare the full-resolution [day approach](after-day-781.png), [day close view](after-day-846.png) and [night close view](after-night-846.png).

## Runtime and route evidence

| Gate | Result |
| --- | --- |
| Reimport and residency | Vulkan on the RTX 3070 Ti reported the actual asset ID with one primitive, 44,347 vertices and 51,744 indices. Fractional screen coverage and lighting differ from the offline studio views. The GLSL world material and Nysa map lights produced the frames above. |
| Resource cost | In the same final daylight survey frame, resident material images increased from 61 to 64 and the renderer's reported texture residency from 210,128,384 to 224,115,200 bytes. The graphical comparison covers one placement. |
| Registration and cook | Only one new model line was added to the map. The core mesh lost 212 triangles, all within the old freezer envelope; no triangles were added to that mesh. All 46 encoded images, core materials and samplers remained identical. The separate model uses the asset registry ID `env_nysa_sample_vault_01`. |
| Repeatability | A second isolated core cook produced byte-identical GLB, metadata, map and updated registry. The core GLB SHA-256 is `9d09103ebe1be36ab0d82353c46409aa03dd403aaad30b2209d80b2c724a6bab`. |
| Movement | The Release collision test walks a standing capsule for 52 fixed 60 Hz ticks toward the cabinet and down its adjacent aisle. The frontal path stops within 2.5 cm of the expected collision contact. The side path reaches past the unit. All three focused CTests passed. |
| Layout | The geometry validator reached 294,150 positions and passed five door-to-door routes, including both entrances to the northwest sample lab. The duel validator preserved four shielded opposing spawn pairs with maximum paired route differences of 0.60 m and 0.22 m. Both light cues passed. |
| Camera | The existing five-station 165 Hz survey is unchanged. An appended ninth station on the separate Nysa colony route supplies two fixed eye-height viewpoints. Four runs of one Release executable produced eight 1280 × 720 Vulkan frames at presentation indices 781 and 846. [Capture identities](captures.json) |

Game base `e1d8801bb249bacb3afd0c8377d1bc08f4be481c`, engine base `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`, both with local changes. The measured client SHA-256 was `882339db248ebde33b75f7f4896344472683ff616446b055d9f188c26e952421`. The original layout, manifest, core mesh, source snapshots, client, cook comparison, raw PPMs and device logs are preserved in the workspace under `recovery/studio-source-audit-20261127/world-02`. Both comparison sides used the measured client, its capture route and the same scene settings. The comparison swapped only the baseline runtime data required to display the former cabinet. Clip and performance acceptance use their own workloads.

## Reproduce

Run from Nemisis. The map cook updates the requested core layer, its metadata, Nysa placement descriptor and corresponding registry byte count.

```powershell
python -B tools/assets/cook_lore_maps.py nysa --layer core
python -B tools/assets/validate_lore_maps.py nysa
python -B tools/assets/validate_lore_duels.py nysa
cmake --build build/playtest-vulkan --parallel 4 --target nemisis_game nemisis_greybox_world_tests nemisis_greybox_collision_tests
ctest --test-dir build/playtest-vulkan --no-tests=error -R 'greybox_collision|greybox_world|dev_asset_bindings' --output-on-failure
Push-Location build/playtest-vulkan
try {
    .\nemisis_game.exe --map=nysa --time=day --map-reference-run=colony --survey-frame=849 --profile-size=1280x720
} finally { Pop-Location }
```

For night use `--time=night`. The capture script in the local evidence directory sets the Vulkan SDK screenshot layer for its child process and requests presentation indices 781 and 846. A normal playable visit starts with `nemisis_game.exe --map=nysa` from the staged runtime directory.
