# Nysa sample laboratory air curtain

The final Vulkan approach used the same game executable and level data in both runs, substituting the near-only portal for the three-tier asset in the control. Across 384 native submissions, the two entrances accounted for discrete savings of 34,932, 62,718 or 69,864 world indices. The 360p approach reached the highest tier at each door and the 200p approach crossed the far/medium boundary. Both time-of-day inspections were performed at 720p. [Per-station device result](device-tiers.json) · [Full-resolution matched views](playable.json)

The normal Blender map opener also imported one 13,230-triangle mesh and shared it between two collection instances at the expected opposite headings. [Editor instance check](../../../../../../recovery/studio-round-2/world/editable-map.json)

The northwest laboratory now has a pressure-rated doorway module with an overhead air knife, a removable return filter on the left and a badge reader on the right. The printed enamel and field-station mark use the existing Nysa cryobank palette. The architecture has a floor-centred pivot, a +Z outward face and a clear 4.00 × 3.00 m opening. The existing jambs and lintel supply collision. Level design approved this envelope before artwork began. The integration lead independently accepted the reimported appearance and native import before promotion. [Level and movement evidence](LEVEL.md) · [Editable source](../../../../../assets/source/blender/environments/env_nysa_lab_portal_01.blend)

![Reimported module, eye-height view, access reader, repeated assembly and wire mesh](portal-art.jpg)

Blender 5.1.0 retains 112 editable parts with surface bevels, UVs and three packed 1024² images. Paint, gasket, brushed metal and printed marks share one PBR material with colour, normal and metallic/roughness inputs. A clean cook from the saved scene and a second build from the geometry recipe produced the same 3,162,432-byte GLB. The canonical source and reimport have identical measured extrema. In game coordinates these are X ±2.70 m, Y 0–3.88 m, and Z +0.190 to +0.418 m. All triangles from all three tiers remain outside the aperture. [Cooked GLB](../../../../../assets/generated/studio/env_nysa_lab_portal_01.glb) · [Reimport and bounds](../../../../../../recovery/studio-round-2/world/portal-art/reimport.json) · [Triangle audit](../../../../../../recovery/studio-round-2/world/portal-art/mesh.json)

| Local artifact | SHA-256 |
| --- | --- |
| Blender scene | `5bee4f87eb71e2784c907f1911c8dfd6f7ce7a7b2438146c2fdd11de17a3ce54` |
| Near mesh before index tier attachment | `eae1a56578f3cf7397ea5e7a1f5ae0d31cee63dd9830010a27279279687bf02e` |
| Source-bound index recipe | `6156aa67e683eab6553d476ec95ebc054ae612dfc0db2c1f648a39fb30237fcf` |
| Three-tier game mesh | `0bf8e1bf5a9cafb37be6cd6d0c40272dfb2f8143d6f12734d043565ebd5f424e` |
| Game metadata | `2864cc758b853fe41fb1bcecda97bf51f80dbbf86832acfe2e659c0ed0c9ccac` |

The NovaCore mesh inspector read a single indexed primitive with 34,581 vertices and 39,690 / 11,904 / 4,758 indices. The index tiers share original positions, normals, tangents, UVs and images. The minimum silhouette intersection over union across eight directions measured 0.994934 at 165 px and 0.990285 at 80 px. The identification plate, jamb colours and open doorway remain visible in the matched Blender images. The audit counted zero geometric triangles below 10⁻¹² m² at all tiers. UV triangles below 10⁻¹² UV² numbered zero, 47 and 48 respectively. The readiness scan reported `game_ready` and zero issues for this catalog ID. [Loader output](../../../../../../recovery/studio-round-2/world/portal-art/import.log) · [Index tier evidence](../../../../../../recovery/studio-round-2/world/portal-art/lod-validation.json) · [Catalog scan](../../../../../../recovery/studio-round-2/world/portal-art/readiness.json)

![Near compared with the genuine medium and far index tiers at their projected heights](portal-lod.jpg)

## Repeat from Nemisis

The original packed scene supports direct recooking. Art edits require regenerating its source-bound index recipe and reviewing both transitions. These measurements used Nemisis base `e1d8801bb249bacb3afd0c8377d1bc08f4be481c` and NovaCore base `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56` with local changes. [Source-bound index cook](../../../../../tools/assets/static_prop_lods.py) · [Atlas recipe](../../../../../tools/blender/nysa_portal_surfaces.py) · [Model recipe](../../../../../tools/blender/make_nysa_lab_portal.py)

~~~powershell
$blender = '../recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/blender.exe'
$source = 'assets/source/blender/environments/env_nysa_lab_portal_01.blend'
$cooked = 'assets/generated/studio/env_nysa_lab_portal_01.glb'
$flags = @('-b','-t','2','--factory-startup','--disable-autoexec','--python-exit-code','1')
& $blender @flags --python tools/blender/make_nysa_lab_portal.py -- --source-blend $source --output-root build/portal-repeat
& $blender @flags --python tools/blender/review_nysa_lab_portal.py -- $cooked build/portal-review --source $source
& ../Novacore-Engine/build/windows-vs2022-no-deps-ci/Debug/novacore_asset_inspect.exe $cooked
~~~

The offline review uses original material lighting and simple wall proxies. The two placed exterior approaches use live Nysa terrain, architectural trim, canopy and day/night lighting. The lead owns their final device captures and acceptance.
