# Vesper field cell on Nysa-3

The candidate retains the original Vesper field loadout and V8 gloves. The detachable cell and receiver are separate rigid meshes in one GLB. The working file contains the individual reservoir, end shoe, indicator and spine objects parented to an animated cell control. The receiver has a recessed opening. First-person rendering uses the two parts. The assembled object remains available for remote operators.

## Authoring and attachment

The Blender action `vesper_field_cell_exchange` carries one cell from the installed position to a lowered and rolled working position, then back into the receiver. The GLB contains 101 normalized samples of its translation and rotation. The left glove leaves the support saddle, follows the moving cell's own contact through extraction and seating, and returns to the saddle. The right glove follows the receiver throughout. The active game's reload progress drives the pose. Weapon selection, ammunition and host timing continue to come from the existing weapon state.

The final portable Blender 5.1 source has SHA-256 `a40921e09bcc2e4b0d0890da02dcb341e720e21b021b6c1f92686d39f51c5595`. Independent recooks produced GLB SHA-256 `b19c2de40e6d3bcaa1c05fbad7c016cd5d5899201890d3f107d677a3b0a9f9b7`. The native camera used glove SHA-256 `5dbd9b1d949b72cbf060e004d4e3046e01d66f4ea849daf0ea82def09d6f1dac`. Near, medium and far use 8,104/4,052/2,754 receiver triangles and 1,332/770/600 cell triangles. Three upward rays through the receiver opening reach its closed back when the cell is clear. [Geometry and source identity](../../../../../recovery/studio-round-4/cell/cup-geometry.json)

## Reproduction

From the Nemisis integration checkout, the following commands use the isolated portable cook and run the native importer on its result. The stage at `../recovery/studio-round-4/cell/cup-runtime` contains the candidate and its measured dependencies. The private desktop runner keeps tests off the user desktop.

```powershell
$cellRoot = (Resolve-Path ../recovery/studio-round-4/cell).Path
$blender = (Resolve-Path ../recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/blender.exe).Path
& $blender --factory-startup -b -t 1 --python-exit-code 1 -P "$cellRoot/../vesper-public/tools/blender/cook_vesper_cell.py" -- --source-blend "$cellRoot/../vesper-public/assets/source/blender/weapons/wpn_a1_vesper_field_01.blend" --output-root "$cellRoot/reproduce"
$asset = "$cellRoot/reproduce/assets/generated/studio/wpn_a1_vesper_field_01.glb"
py -3 -B tools/assets/check_vesper_cell.py $asset
& ./build/playtest-vulkan/nemisis_dev_range_render_scene_tests.exe --vesper-cell $asset
```

## Native review

A continuous 1920×1080, 60 fps recording contains 270 submitted ticks. The extraction reaches 164.8 mm and the seated frame restores the identity local transform. Holster interruptions during entry, withdrawal and return all complete with zero outstanding cell displacement. All 52 adjacent sprint pairs change in the recording. The four states show the amber handheld cell clear of the receiver, the open sight and the sprint motion crossing to the left. The broad rear section of the receiver remains prominent in the ready pose. [Four states](../../../../../recovery/studio-round-4/cell/cup-film/four-states.jpg) · [Continuous recording](../../../../../recovery/studio-round-4/cell/cup-film/handling.mp4) · [Interruption cases](../../../../../recovery/studio-round-4/cell-interrupt/final-cup/summary.json)

Across ten submitted poses the former 12.76 mm left middle proximal intrusion at the saddle and 4.94 mm left ring middle-segment crossing at the cell both clear. The detached left fingertips have gaps of about 0.28, 0.17, 2.15, 1.51 and 0.96 mm from thumb to little finger. The ring tip retains approximately 0.73 mm intrusion near seating. The right index and middle tips still enter the field backing and grip by up to 3.46 and 2.41 mm. The geometric audit includes all thirty phalanges, and independent per-component solid tests distinguish a real intersection from an unrelated nearby outward-facing surface. [All fingers and wrists](../../../../../recovery/studio-round-4/cell/cup-phalanges.json) · [Per-part solids](../../../../../recovery/studio-round-4/cell/cup-solid.json) · [Sleeve twist](../../../../../recovery/studio-round-4/cell/cup-wrists.json)

The release branch `art/r4-vesper-detachable-cell` at `ee80d6c71d32d99096b0c1a2d2024646e25ad0c3` contains only the editable/cooked prop, source-bound LOD streams, tools and compact art evidence. The runtime behind the footage is the local integration executable `012ecc6202f3fca1fa0b33f4865e7a6e27171e5a4425e9685c19831baf8760a0`. Public activation depends on the local two-part rendering and pose integration. Review and publication are owned by the integration lead.
