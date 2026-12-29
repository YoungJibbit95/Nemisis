# Aurelia reference route

The extra map is a study variant for the same Aurelia game mode. Choose it by path. Both documents retain the ID `aurelia-study` for the match, sky, grass, lamps and survey consumers. The layout fingerprints differ. For a match, every participant including the server must load the same layout. The default Aurelia match still loads the study file.

From the Nemisis root, check the installed reference variant without writing any files.

```powershell
$kit = "tools/assets/aurelia/reference"
python -B -S "$kit/scene.py"
python -B -S "$kit/test_reference.py"
& ./build/playtest-vulkan/nemisis_game.exe --map configs/maps/aurelia-reference.world.json --check-map
```

Open `configs/maps/aurelia-reference.world.json` in Studio or pass that file to the game's `--map` option. The study file remains the control. Use `route.json` for both passes. Coordinates are eye positions in metres, 1.66 m above each walkable surface. Angles are degrees, zero yaw looks along positive Z and positive pitch looks up. Keep yaw continuous through the bridge turn. The game route sampler interpolates positions linearly and eases the angles between stations.

## Editing and regeneration

Keep a separate copy of hand edits before recooking. Only `python -B -S tools/assets/aurelia/reference/scene.py --write` replaces the reference document. The study file and catalog are inputs. The recipe is specific to the current installed study, including its individually placed meadow mats. Avoid distributing the reference map separately from the matching source and catalog.

* Each of the two new stalls follows its original timber dimensions. The plinth and posts are solid, with the canopy, apron, oil bottles and loose stock fitted around them.
* Balcony, wall clock, geraniums, sign and fabric use the exterior faces of Serra and Rosa. The iron park barriers and tree trunks use schema 4 mesh collision overrides with individually linked Studio boxes. Move each mesh together with its `.collider.1` body.
* The shorter grass at crossings keeps its authored footprint. Seven individual plants move to the adjoining verges. All original object IDs are retained.
* The 47 route positions include the pavilion, bridge and both steps of the lakeside landing. Run the existing full Aurelia walk in a separate fixture with the candidate staged at the match's expected relative study path. Never replace the original map in the checkout to run that test.

## Standalone visibility data

```powershell
python -B -S "$kit/instances.py" --out "$env:TEMP/aurelia-instances"
python -B "$kit/measure.py" "$env:TEMP/aurelia-instances"
```

The first command requires only Python. Each binary is a complete array of 32-byte little-endian records, one unsigned asset index followed by seven float32 values for XYZ, yaw in degrees and XYZ scale. The manifest contains the zero-based asset table, cooked content hashes, primitive-local bounds and triangle counts per index stream. Asset-local material indices stay scoped to their asset. Every larger dataset starts with the smaller one byte for byte.

The first records are the reference map's explicit mesh instances in document order. Boxes, terrain primitives represented by textured boxes and the spawn marker are excluded. The remaining records add six species on quarter-metre cells within the existing grass patches. No extra gameplay documents, asset imports, colliders or changes to the playable limit are needed.

The second command requires NumPy. It writes the first-frame counts for all 47 stations at 1920 × 1080 with a 74° vertical field of view, 0.03–120 m depth and the near / medium / far index streams. A primitive counts when its oriented bounds intersect the frustum. This is a conservative input to visibility testing. The result excludes occlusion, shadow and reflection passes, temporal LOD history and grass motion. Cooked bytes count each referenced GLB once. They do not measure texture residency or VRAM.
