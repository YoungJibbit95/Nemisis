# ANI-01 · A1 first-person landing

The landed movement state now selects an authored action on the A1 first-person armature. The pose compresses through both elbows, rebounds and settles. The clip uses seven keys over 250 ms. The presentation clock keeps its existing 240 ms landing cue. The 60 Hz simulation, equipped weapon state and authoritative events retain their existing ownership.

## Delivered behavior

The stable asset ID is `chr_a1_fp_arms_01`. Native import identifies three authored clips (previously two), 24 document nodes, 7 skin joints, 9 evaluated joints, 480 runtime vertices and 280 triangles. Existing aim and idle clips remain present. The added landing role previously resolved to idle. Exact asset-prefixed and plain `land` clip names are supported. Older exports retain their idle fallback.

On the A1 Dev Range path, idle hands admit the landing action. An aim, fire or reload request takes the existing upper-body presentation priority. The no-IK mount compensates for the change in firing-hand position as the elbows flex. An interruption fades that offset with the departing clip. Helion's equipped Project character uses a different rig.

## Evidence

The final cooked SHA-256 is `d4033b2acd2b447acc97473f645d9fde905e04adfab618f67da3ddadda814724`. A repeat Blender 5.1.0 export matched. The first trial placed its keys at frames 1–7, so native import ended at 291.7 ms and nine end-hold samples failed. Frames 0–6 give a 250 ms native clip with 21 channels. The skeletal runtime measured 70.4 mm maximum blended firing-hand travel before mount compensation. The fixture checks both the camera anchor and hand separation, sustained end hold, old-cook fallback, recovery and ADS interruption near maximum compression.

The [pose sheet](landing-poses.png) shows the reimported near mesh at 0, 83, 125, 208 and 250 ms. The first row uses its eye socket and a 74° vertical field of view. The second row uses a fixed side camera. Compression and recovery read clearly from the side. The A1 sleeves and gloves remain blockout geometry, with low hand coverage in the eye view. The Blender sheet isolates the arms. The equipped game captures below show the resulting assembly.

Six Release checks passed before the change and again after the contact correction, using the game checkout based on `e1d8801` and the dirty sibling engine based on `fbbbfb3`. The integration lead owns final combined build and device acceptance. Relevant skills were `fps-viewmodel-animation`, `character-skeleton-rigging`, `nemisis-asset-cooking`, `blender-animation`, `animation-state-patterns`, `game-feel-design` and `fps-camera-diagnostics`.

```powershell
# From Nemisis
cmake --build build/playtest-vulkan --target nemisis_player_skeletal_animator_tests
ctest --test-dir build/playtest-vulkan -R '(player_first_person_rig|player_hand_constraints|project_hand_constraints|player_skeletal_animator|player_camera_rig|player_animation)_tests' --no-tests=error --output-on-failure
$asset = 'assets/export/gltf/characters/chr_a1_fp_arms_01.glb'
$blender = (Get-ChildItem ../recovery/tools/blender-5.1.0-portable -Filter blender.exe -Recurse | Select-Object -First 1).FullName
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python tools/blender/render_a1_landing.py -- --glb $asset --frames build/ani-01-frames
python tools/blender/render_a1_landing.py --frames build/ani-01-frames --sheet build/ani-01-poses.png
```

## ANI-02 · Equipped Vulkan capture

Two 200-tick runs produced identical pose, socket and field-of-view traces at 1280 × 720. The native range input jumps twice and aims during the second landing. In the original assembly the landing clip starts at tick 59, reaches the middle of its cue at 66 and returns to idle before the recovery sample at 82. The second landing gives way to aim at tick 147. The gameplay field of view changes from 74° at rest to 60.8° in settled ADS. Each screenshot uses the presented frame corresponding to its simulation tick. [Seven sampled states and executable hash](equipped/summary.json) · [Raw SDK capture log](equipped/capture.log) · [Plain route log](equipped/route.log)

The implementer and independent reviewer rejected the original equipped assembly. At rest the right and left A1 hand origins were respectively 215 and 286 mm from the normalized M4 grip origins. At full landing weight the gaps were 217 and 284 mm. In ADS two large sleeve ends filled the lower center, leaving the sight barely recognizable. Both socket distance and silhouette fail before the landing starts. [Ready](equipped/ready.png) · [Compression](equipped/compression.png) · [ADS interruption](equipped/ads-interrupt.png) · [Settled ADS](equipped/ads-settled.png)

Reproduce the equipped route from the Nemisis checkout using a new output directory. The script requires Pillow and the Vulkan SDK screenshot layer.

```powershell
python -B tools/check_a1_landing.py build/playtest-vulkan/nemisis_game.exe build/a1-equipped-review
```

## ANI-03 · A1 rifle mount

The native A1 bind socket coordinates are (−0.122, −0.420, 0.810) m for the right hand and (+0.122, −0.424, 0.690) m for the left. The normalized rifle has its firing grip at its origin and its support grip at (0, 0.0583, 0.3386) m. A shared translation of the two hands cannot match those distinct relative positions. The Release Dev Range now places this rifle by its firing grip and solves both A1 hands against its cooked targets. The sampled landing moves the weapon before the two-bone solve. The authored skeleton, blockout source and other equipped rigs retain their existing data.

The glTF contains ten weighted primitives. The source and metadata identify two as an alignment bar and an alternate blockout LOD. An exact-name filter missed both because the actual cooked names include the asset ID. The corrected binding draws all eight anatomical primitives (432 vertices) and retains all ten in the source. The binding test now walks every original primitive and verifies inclusion or exclusion by its node identity.

The wide dark rectangle crossing the range in every capture is the static arena mesh `env_test_wall_back_01`. Its cooked, world-space bounds are x ±4 m, y 0.5–1.5 m and z −8.08 to −7.92 m. The captured eye at tick 22 is (0, 1.65, −12) m, with zero pitch/yaw/roll and a vertical FOV of 74°. Its near face projects to x 152.5–1127.5 and y 378.3–500.2 at 1280 × 720, matching the visible rectangle. [Arena placement](../../../../game/src/dev/DevRangeRenderScene.cpp) · [Cooked arena](../../../../assets/export/gltf/environments/env_test_arena_kit_01.glb)

In the first corrected build, all 200 presented frames remained within 0.001 mm of both target origins. The newly visible receiver dips on landing and returns to ready. The independent reviewer accepted the attachment and Land-to-Aim interruption, and flagged the right sleeve entering the sightline in ADS. [First corrected frame set and recorded maxima](equipped-corrected/summary.json) · [ADS showing raised right elbow](equipped-corrected/ads-settled.png)

The final build uses a downward, outward elbow direction for this A1/rifle pairing. It exposes the target immediately right of the sight in settled ADS. In the matched 1280 × 720 frames, pixel (716, 371) previously showed the sleeve and now shows the blue-green range target. The center target and sight remain aligned. The stock and receiver dip on compression, while both wrists follow the weapon through ADS interruption. Across both 200-frame runs, the largest right and left grip-origin errors were 0.000623 mm and 0.000240 mm. The capture regression requires every sample to stay under the solver's 1 mm threshold. [Final ready](equipped-final/ready.png) · [Compression](equipped-final/compression.png) · [ADS interruption](equipped-final/ads-interrupt.png) · [Settled ADS](equipped-final/ads-settled.png) · [Per-state report and executable hash](equipped-final/summary.json) · [Frame/tick log](equipped-final/capture.log)

The A1 hand surfaces are cuboids with no finger geometry. Its rifle markers are provisional contact origins. This capture validates the optional Dev Range assembly with hand IK enabled at 60 Hz, with a level camera. Finger wrap and finished silhouette require authored anatomy and palm frames. Extreme pitch, other presentation cadences and the separate Helion operator require their own evidence.

All nine focused Release tests passed on the final build, including the separate Project rig check.

```powershell
ctest --test-dir build/playtest-vulkan -C Release -R '(dev_range_render_scene|dev_asset_bindings|player_camera_rig|player_view|player_skeletal_animator|player_first_person_rig|player_hand_constraints|project_hand_constraints|movement_replay)_tests$' --no-tests=error --output-on-failure
```
