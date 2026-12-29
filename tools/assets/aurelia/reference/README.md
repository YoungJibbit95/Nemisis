# Aurelia reference route

The Aurelia match loads `configs/maps/aurelia-reference.world.json` through `kAureliaMatchMapPath`. The original `aurelia-study.world.json` remains the control. Both documents retain the ID `aurelia-study` for the match, sky, grass, lamps and survey consumers. The layout fingerprints differ. Every participant including the server must load the same layout.

From the Nemisis root, check the installed reference variant without writing any files.

```powershell
$kit = "tools/assets/aurelia/reference"
python -B -S "$kit/scene.py"
python -B -S "$kit/test_reference.py"
ctest --test-dir build/playtest-vulkan --no-tests=error --output-on-failure -R "nemisis_aurelia_walk|nemisis_aurelia_match_tests"
& ./build/playtest-vulkan/nemisis_game.exe --map configs/maps/aurelia-reference.world.json --check-map
```

Open `configs/maps/aurelia-reference.world.json` in Studio or pass that file to the game's `--map` option. The study file remains the control. Use `route.json` for both passes. Coordinates are eye positions in metres, 1.66 m above each walkable surface. Angles are degrees, zero yaw looks along positive Z and positive pitch looks up. Keep yaw continuous through the bridge turn. The game route sampler interpolates positions linearly and eases the angles between stations.

## PonteNord cover

Follow the 47 stations from Mercato toward Lago. Compare Mercato, Viale and Ponte at the same camera settings in both worlds. For the playable detour after PonteNord, use foot positions in metres. Leave the bridge at `(-97, 0, -38.8)` and stop at `(-94.1, 0, -38.8)`. The pale stone trough and its sage sit below the standing sightline to the opponent at `(-93, 0, -48)`. Aim from 1.66 m at chest height (1.20 m), then turn to yaw +27.3° and pitch −3° toward the azaleas and cork oak. Return to `(-97, 0, -38.8)` and continue to Lungolago. The camera comparison uses the unchanged route without the detour.

The walk checks both duel starts, the detour and the opponent's approach in both directions. It tests capsule contact, low and standing shots, and imported mesh triangles. The study retains the tall grass at Osteria where the original walk detected `box-240` at lateral offset −0.9 m.

## Editing and regeneration

Keep a separate copy of hand edits before recooking. Only `python -B -S tools/assets/aurelia/reference/scene.py --write` replaces the reference document. The study file and catalog are inputs. The recipe is specific to the current installed study, including its individually placed meadow mats. Avoid distributing the reference map separately from the matching source and catalog.

* Each of the two new stalls follows its original timber dimensions. The plinth and posts are solid, with the canopy, apron, oil bottles and loose stock fitted around them.
* Balcony, wall clock, geraniums, sign and fabric use the exterior faces of Serra and Rosa. The iron park barriers and tree trunks use schema 4 mesh collision overrides with individually linked Studio boxes. Move each mesh together with its `.collider.1` body.
* The shorter grass at crossings keeps its authored footprint. Seven individual plants move to the adjoining verges. All original object IDs are retained.
* Keep `ref-riparo-ponte` and `ref-riparo-ponte.collider.1` together. The mesh origin lies 6.4 cm toward positive Z from its scaled stone core. The cropped mat `aur-erba-sen-52-32` stays under the paving. The reference uses 8,191 of 8,192 object slots.

## Standalone visibility data

```powershell
python -B -S "$kit/instances.py" --out "$env:TEMP/aurelia-instances"
python -B "$kit/measure.py" "$env:TEMP/aurelia-instances"
```

The first command requires only Python. Each binary is a complete array of 32-byte little-endian records, one unsigned asset index followed by seven float32 values for XYZ, yaw in degrees and XYZ scale. The manifest contains the zero-based asset table, cooked content hashes, primitive-local bounds and triangle counts per index stream. Asset-local material indices stay scoped to their asset. Every larger dataset starts with the smaller one byte for byte.

The first records are the reference map's explicit mesh instances in document order. Boxes, terrain primitives represented by textured boxes and the spawn marker are excluded. The remaining records add six species on quarter-metre cells within the existing grass patches. No extra gameplay documents, asset imports, colliders or changes to the playable limit are needed.

The second command requires NumPy. It writes the first-frame counts for all 47 stations at 1920 × 1080 with a 74° vertical field of view, 0.03–120 m depth and the near / medium / far index streams. A primitive counts when its oriented bounds intersect the frustum. This is a conservative input to visibility testing. The result excludes occlusion, shadow and reflection passes, temporal LOD history and grass motion. Cooked bytes count each referenced GLB once. They do not measure texture residency or VRAM.
