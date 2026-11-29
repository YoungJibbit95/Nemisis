# Nysa northwest laboratory · STRATA core-analysis station

The optical bench replaces one shelf of identical jars in the playable northwest sample laboratory. The moving-head instrument has a ceramic cantilever, a dual-rail objective carriage, an isolated core holder, drawer latches, an instrument display, a replaceable filter and a rear service hatch. The uninterrupted cabinet back preserves the room's cover silhouette. The field-marked drawers and mineral core connect the station to the existing cryogenic storage bay.

## Site and gameplay

The environment artist proposed the existing 2.50 × 2.24 × 0.82 m `nw_sample_lab_stock` collider. The level-design and integration lead approved its floor pivot at (−51.95, 0, 43.54) m and its north-facing active side before modeling. The portals, gallery, spawns, neighboring workbenches and original stock collision all keep their coordinates. The final map checker reached 294,150 standing positions and the duel verifier found cover on all four opposing spawn lines. The two central approaches keep their previous maximum team distance differences of 0.60 and 0.22 m. [Round 2 entrance envelope](../round-2/world/LEVEL.md) · [Door and elevation checks](../../../../../recovery/studio-round-3/lab/validate-map-final.log) · [Duel and spawn checks](../../../../../recovery/studio-round-3/lab/validate-duels-final.log)

The final descriptor adds the instrument and its examination light. It preserves all 405 original lines in order, including 363 collision boxes. The map's core and detail layers shed the old shelf graphics. The Blender map importer reads the same asset, floor position and heading. [Map identity and row comparison](../../../../../recovery/studio-round-3/lab/final-map.json) · [Editable map check](../../../../../recovery/studio-round-3/lab/editor-check.json) · [Original source scene](../../../../assets/source/blender/environments/env_nysa_spectrometer_01.blend)

## Modeling, materials and cook

The Blender scene retains 157 editable parts in five functional assemblies. The 2.50 m snap width measured zero error between adjacent modules. Source and clean reimport both measure 2.50 × 2.2395 × 0.82 m. One UV atlas and material bind four embedded textures for base colour, normal, roughness/metal and the optical display/strip emission. The core's wrap combines warped mineral bands, quartz seams, iron staining and a roughness/normal surface, with two distinct external restraints. All authored images are packed into the scene.

![Offline instrument, core detail, modular assembly and service hatch](lab-art.jpg)

The first art review rejected the specimen's alternating paint bands and cropped base. The geological revision and the wider eye-height camera passed independent inspection. A numerical topology check then found 26 zero-area triangles in the bevel on a 4 mm objective lens. Limiting this bevel by the actual cap thickness removed the zero-area triangles on all three index levels. The far and medium meshes reuse the original vertex streams. Regular recooking of the packed Blender source with its source-bound recipe reproduced the independently generated candidate GLB. [Geometry recipe](../../../../tools/blender/make_nysa_spectrometer.py) · [Atlas recipe](../../../../tools/blender/nysa_spectrometer_surfaces.py) · [Source and reimport bounds](../../../../../recovery/studio-round-3/lab/review-v3/reimport.json) · [Native importer](../../../../../recovery/studio-round-3/lab/native-import-v3.log) · [Eight-yaw LOD checks](../../../../../recovery/studio-round-3/lab/tiers-v3/lod-validation.json)

| Deliverable | SHA-256 |
| --- | --- |
| Editable Blender scene | `8a0aee8f1ce2ba05129de3c1d7f173c0fe4ac70b91160f6e301be5e21dc35336` |
| Near-only Blender export | `81ab9f630bbc8081a4796dbef2787331ff847faa6be9e03caf8e15431f7fded2` |
| Three-tier runtime GLB | `2c54cb54424b72eadbb8ba3046b95884e88a0ac041e6a171d8c853520dfa2e59` |
| Source-bound index recipe | `dc75b3c7634f2436bcae4549c378187c86d8e9adc7eb62d6937e2e58efa291f9` |
| Playable Nysa map | `bb55ba0e2e02156e242db8746d93b2241326a384636833ab3efb55cca6ab7c2a` |

The actual importer reads one primitive, 57,815 vertices and 22,168 / 6,650 / 2,660 triangles. At native 1080p both interior stations used full detail. At 320 × 200 the distant station submitted 58,524 fewer world indices in all 96 frames. The walking approach submitted 58,524 fewer in 42 frames and 46,554 fewer in 54 frames. The controls use the identical executable, map, routes and textures with the near-only index stream. All three index levels have positive geometric area. The remaining very small UV triangles total less than 0.00000009 m² on the near asset, 0.0462 m² on medium and 0.383 m² on far across the measured surfaces. The catalog marked the final model game-ready with zero issues. [Mesh audit](../../../../../recovery/studio-round-3/lab/mesh-v3.json) · [Catalog](../../../../../recovery/studio-round-3/lab/readiness-final.json)

## Playable material and lighting review

![Round 2 compared with the final optical station in the same day and night cameras](lab-native.jpg)

The first placement review showed an illuminated display and strip above a difficult-to-read sample at night. A local practical now sits five centimetres underneath the authored diffuser. It has 1.40 m reach, a neutral-warm tint and intensity 1.8. The renderer selected eight point lights in the final instrument view. A fixed 54 × 15-pixel patch on the specimen rose from 25.72 to 82.27 in display luma at night. A distant wall patch stayed at 28.40. During the day the same specimen patch rose from 75.93 to 87.04 and the distant wall stayed at 82.29. The independent reviewer accepted the visible mineral strata, optical head and guides after inspecting the paired native 1080p frames. [Light off](../../../../../recovery/studio-round-3/lab/lit-v3/night-off/1235.png) · [Light on](../../../../../recovery/studio-round-3/lab/lit-v3/night-on/1235.png) · [Tight matched view](../../../../../recovery/studio-round-3/lab/lit-v3/pool.jpg)

The initial shelf replacement added two median indexed world draws and one resident instance at the station. The median world pass went from 0.627 to 0.722 ms by day and 0.628 to 0.723 ms at night on the RTX 3070 Ti. On the final clean-lens model, the separate task-light A/B retained the same geometry and draw counts (day 75, night 77). Median world time went from 0.718 to 0.728 ms by day and from 0.724 to 0.716 ms at night. Each variant produced 96 submissions and 94 completed GPU timestamps at that station. Each condition has one timed run. These samples characterize the local art cost on this device. [Original shelf/bench controls](../../../../../recovery/studio-round-3/lab/vulkan/results.json) · [Final light, index selection and GPU controls](../../../../../recovery/studio-round-3/lab/lit-v3/results.json)

## Review and reproduction

The baseline was dirty Nemisis `e1d8801bb249bacb3afd0c8377d1bc08f4be481c` and dirty NovaCore `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`. The artist applied modular environment production, Blender high-quality asset production, reusable PBR surfaces and static prop LOD optimization. The integration lead independently reviewed the site envelope and the actual offline images. The native A/B program used SHA-256 `6f89d9658c666fce4eded7a53b329a20e36ecd597919b9910a79b2b43db38b66` for both sides. The control contains the previously preserved Round 2 map and assets. The additional opt-in colony station occupies ticks 1152–1247. [Game camera](../../../../game/include/nemisis/dev/LoreCameraSurvey.hpp) · [Matched capture and GPU procedure](../../../../../recovery/studio-round-3/lab/measure.py)

From the Nemisis checkout:

~~~powershell
$blender = '../recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/blender.exe'
$source = 'assets/source/blender/environments/env_nysa_spectrometer_01.blend'
$glb = 'assets/generated/studio/env_nysa_spectrometer_01.glb'
$flags = @('-b','-t','2','--factory-startup','--disable-autoexec','--python-exit-code','1')
& $blender @flags --python tools/blender/make_nysa_spectrometer.py -- --source-blend $source --output-root build/strata-repeat
& $blender @flags --python tools/blender/review_nysa_spectrometer.py -- $glb $source build/strata-inspection
py -3 -B tools/assets/validate_lore_maps.py nysa
py -3 -B tools/assets/validate_lore_duels.py nysa
~~~
