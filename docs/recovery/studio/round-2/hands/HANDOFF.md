# R2-HANDS | A1 field gloves

The studio lead accepted the offline candidate and reviewed its 1280 × 720 Vulkan output before promotion. The promoted asset is `chr_a1_fp_arms_01`. It is the constrained A1 Dev Range rifle presentation. The default Helion/Project full-body actor uses a separate rig.

[Matched Round 1 / Round 2 camera crops](before-after.jpg) · [Full native eye frames](native.jpg) · [Both equipped grips](contacts.jpg) · [Bind and finger deformation](deformation.jpg)

## Asset and fit

The new pair has a shaped palm on each side, four fingers and an opposed thumb, a cut-and-sewn dorsal panel, flex pads, wrist binding and a continuous sleeve. The two hands follow different grip patterns. The right index extends along the receiver and the left fingers curl around the rail. A packed 96 × 96 tangent normal supplies the twill. The asset uses the original project armature and project-authored geometry. The existing normalized rifle is a review fixture.

The original two grip frames shared a half-turn in their bind orientation. Earlier candidates left the firing wrist folded even with a small position residual. The new grip frames use each forearm's fitted orientation at the real rifle hip mount. Both original grip origins and hand parents survive. The seven legacy bone rest matrices and inverse binds compare exactly. Thirty new deform bones provide three phalanges per digit. Every new bone has positive weights. Exported vertices use at most two influences and the maximum weight-sum error is 2.99 × 10⁻⁸. [Joint indices, parents, positive influences and all five socket matrices](joint-map.json)

All original translation and rotation samples in aim, idle and land compare exactly. Blender omitted seven constant identity scale channels from each clip. All 30 digit chains use their authored grip pose during these three clips. The extreme-pose sheet rotates their 30 local X axes by 18° on a reimported duplicate. It is a deformation test. [Blender reference grip residuals](fixture.json)

## Cook and native evidence

| File | Identity |
|---|---|
| Prior GLB | `d4033b2acd2b447acc97473f645d9fde905e04adfab618f67da3ddadda814724` |
| Promoted Blender source | `8dd9231559a63e7a789d5bfa7dfccb708421db6e566fb1f8d54c38b507daba28` |
| Promoted GLB | `d0bdc838e5a9ff2440b4fdde3389a68845101d474960bf6d6b4fa155d7d22110`, 745,692 bytes |
| Trial native client | `501bcc381e8500e2fda849c5307dc8ac22026d23ee019069fbb93cce662a2146` |

Two independent Blender 5.1.0 factory-start exports and a third through the staging CLI produced identical GLB bytes. The native importer reports 37 skin joints, 10 primitives, 11,868 vertices and 52,200 indices. The game removes two authored guide meshes. Vulkan submitted eight primitives, 11,820 vertices and 52,128 indices. The game animator counted 39 hierarchy nodes including ancestors. [Importer census](import.txt)

The isolated candidate runtime replaced only the A1 GLB. The actual client completed two identical 200-tick traces including landing, recovery, interrupted landing and settled ADS. Maximum wrist-to-grip errors were 0.000586 mm right and 0.000246 mm left. The independent reviewer accepted the native silhouette and contacts for this scoped rifle view. The rifle masks most support digits from the player eye. Fine stitching is clearest in the offline close views. Separate grip poses for other weapon silhouettes and the default full-game operator remain outside this acceptance. [Native frames, FOV, clip and residuals](native.json)

## Reviewed procedure

The character-skeleton-rigging and rigging-skinning-pipeline procedures guided the pre-edit census of actual joint parents, inverse bind accessors, weights, socket world matrices and equipment transforms. The Blender character-rigging and character production procedures guided the lofts, phalanx weights, cuffs and extreme articulation. The high-quality asset and visual review procedures were applied to the reimported neutral and equipped camera trials before native promotion. Blender CPU rendering and the device proof ran in separate machine windows.

The scoped game-profile rig check passed with zero unweighted, over-budget or non-normalized vertices. Its mirror-roll warning reflects the asymmetric two-hand grip. Blender 5.1 rejects the packaged checker's stepped RNA vertex slice. A task-local copy converted that collection to a list before sampling and ran with the same thresholds. The generic stress helper mapped the upper arms but did not recognize this rig's lower_arm names. The task-specific review exercised both lower-arm chains in the fitted pose and every digit joint separately. [Rig check](rig-check-compatible.json) · [Generic stress fixture](skill-stress.json)

From the Nemisis checkout, these commands reproduce the staged cook, offline frames and the independent checks. Set `$blender` to the portable executable under `../recovery/tools/blender-5.1.0-portable/`. The staged runtime for the recorded native proof is under `build/r2-hand-candidates/native-v7`.

~~~powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python tools/blender/make_a1_prototype_pack.py -- --only arms --output-root build/r2-hand-replay
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python tools/blender/review_a1_field_gloves.py -- build/r2-hand-replay/assets/export/gltf/characters/chr_a1_fp_arms_01.glb build/r2-hand-replay/views
python tools/check_a1_landing.py build/r2-hand-candidates/native-v7/nemisis_game.exe build/r2-hand-replay/native
ctest --test-dir build/playtest-vulkan -R 'dev_asset_bindings|player_first_person_rig|player_camera_rig|player_skeletal_animator|project_hand_constraints|player_hand_constraints' --no-tests=error --output-on-failure
python tools/assets/asset_readiness_check.py --repo-root . --output build/r2-hand-replay/readiness.json --quiet
~~~

Six focused native tests passed after canonical promotion. The catalog checker returned game_ready for this asset. Its full catalog also reports four existing manual cases. [Readiness extract](readiness.json)
