# A1 Vesper field prop

The Dev Range's existing A1 equipment display now presents the Vesper, an original Nysa field-system prop. A warm ring sequence reads through the open ceramic frame. The offset shoulder yoke, glazed loop, field cell and identification plate distinguish the silhouette from either side. The original display had 184 source vertices and fifteen separate meshes, including its visible alternate blockout. The staged artwork passed independent reimport and native camera review. [Original and replacement](vesper-review.jpg) · [Independent decision](../REVIEW.md) · [Native display](../../../../../../recovery/studio-round-2/showcase/both-trial/a1_equipment_side.png)

The packed Blender source retains 96 editable components across four assembly collections. The cooked prop uses one material with embedded color, roughness/metallic and normal images. Its extent is 0.182 m wide, 1.452 m long and 0.601 m high. All 21 legacy semantic nodes match the previous hierarchy and transforms exactly after batching. Blender's source scan recovered all five sockets and the expected −Y forward direction. Catalog readiness returned `game_ready` with zero issues. [Editable source](../../../../../assets/source/blender/weapons/wpn_a1_modern_rifle_01.blend) · [Cook](../../../../../assets/export/gltf/weapons/wpn_a1_modern_rifle_01.glb) · [Identities](identity.json)

| Index tier | Triangles | Native indices | Lowest eight-yaw silhouette IoU |
| --- | ---: | ---: | ---: |
| Near | 8,284 | 24,852 | Reference |
| Medium at 165 px | 4,142 | 12,426 | 0.999538 |
| Far at 80 px | 2,816 | 8,448 | 0.995685 |

The original static-prop recipe's 30% and 12% targets lost the profile at oblique views. The accepted 50% and 34% targets retain the two large openings and the field collars, with relative-error caps of 0.002 and 0.003. The native importer read one primitive, 20,792 split vertices and all three index tiers. [Measured silhouette masks](lod-validation.json) · [Native inspector](native-import.txt)

## Reproduction

Use Blender 5.1.0 and the project checkout. From Nemisis, assign the local Blender executable to `$blender`. The public pack exporter copies the packed editable source and produces the exact accepted GLB in the chosen output root.

```powershell
& $blender -b -t 2 --factory-startup --disable-autoexec --python-exit-code 1 -P tools/blender/make_a1_prototype_pack.py -- --only modern_rifle --output-root build/vesper-replay
```

For regeneration from procedural source, create a fresh atlas and use the same artist-selected recipe settings as the approved cook. The following generates the source blend, recipe and cooked GLB. The reviewed clean regeneration, packed-source cook and public pack export produced the same 2,483,248 bytes. [Generator](../../../../../tools/blender/make_a1_vesper.py) · [Trim artwork](../../../../../tools/blender/a1_vesper_surfaces.py) · [Original attachment references](../../../../../tools/blender/a1_vesper_anchors.json)

```powershell
$scratch = 'build/vesper-authoring'
$lib = 'build/windows-ninja-vcpkg-debug/vcpkg_installed/x64-windows/bin/meshoptimizer.dll'
py -3 -B tools/blender/a1_vesper_surfaces.py "$scratch/textures"
& $blender -b -t 2 --factory-startup --disable-autoexec --python-exit-code 1 -P tools/blender/make_a1_vesper.py -- --textures "$scratch/textures" --output-root "$scratch/asset" --recipe "$scratch/field.indices.zlib" --generate-with $lib
```

## Gameplay regression

The Vesper occupies the static display. Equip, firing and host authority were exercised on the existing playable loadout separately. The simulation used the actual `core_trio.json` definitions on 470 fixed ticks at 60 Hz. The primary fired on ticks 0 to 174 at six-tick intervals, with full ADS by tick 15. Dry fire occurred at 180, 190, 200 and 210. Reload started at 218, the player switched to the sidearm at 224, fired it once at 230 and re-equipped the primary at 245. The restored primary finished reloading at 354. The final magazines held 24 and 14. Two runs produced bit-identical CSVs. Four focused weapon/audio CTests passed. [Replay](weapon-replay.csv) · [Definitions and replay hashes](identity.json)

The staged Release GLB has the accepted cook digest. Both catalog and asset-binding tests passed against that stage. The graphical match probes exercise local and remote combat feedback under host authority. The impaired duel produced one confirmed elimination cue at host tick 442, a respawn at 532 and matching end states at 600. [Native match record](../../../../../../recovery/studio-round-2/combat/playback-view-impaired/summary.json)
