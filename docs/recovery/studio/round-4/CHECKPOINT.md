# Release checkpoint, 27 November 2026

## Final wrist and finger correction

The user's final priority supersedes the original M4 investigation below. The current playable source is `studio/local-round4-wrist-release`, **`903c8e80c1b3ae40170169a5458b101acd17dc08`**, paired with engine `43424c114f455a9610f84817a19a0eb904872fd5`. The rebuilt executable SHA-256 is `a84648a1a4d63ee21bd4443f3b20ad36cfabbbecf8c5701e508cb601d2b6c49a`. [Published Blender source, native views and runtime patch #61](https://github.com/YoungJibbit95/Nemisis/pull/61).

The M4 now shares roll between the two weighted forearm segments and resolves the palm after affine skinning. Its small finger bends over three joints. The chest-relative exchange keeps the hand with the depicted magazine while the player looks around. Maximum axial wrist roll in the four sampled poses dropped from 179.91° to 10.29°. The production input fixture measured a maximum contact error of 0.996 mm across 386 ticks. Right wrist flexion reached 55.7° in hip carry and the left sleeve keeps a visible fold. The hip silhouette and clearance at screen centre remain open. [Native comparison and measurements](../../../../../recovery/studio-round-4/wrist-camera/project_pose_audit.json) · [M4 rig after correction](../../../../../recovery/studio-round-4/wrist-camera/final/m4/145.jpg).

The A1 forearm now crosses the half-turn continuously and retains at most 14.33° of distal roll over 270 ticks. The thumb and fingers have revised local flexion. The right index and middle fingertips clear the equipment interior in all ten contact samples. Some surface triangles cross, with residual proximal right index and left thumb contacts of 1.38 and 1.11 mm. The left ring tip reaches 0.50 mm at seating. All three equipment interruptions returned to 0 mm at tick 270. The existing 15.05 mm sprint sleeve intersection and fast return remain. The independent critic accepted the bounded wrist correction and kept visual parity open. [Hand surface comparison](../../../art/a1-field-glove/native-reload-surfaces.jpg) · [Interruption results](../../../../../recovery/studio-round-4/cell-interrupt/wrist-a1/summary.json).

The original hand package recooks to `8e20b1ad974c5ac9a5715840cf203c22a19e8094565f3bf776973023d426efec`. The public PR includes a tested source patch for the paired development checkout. The public main branch was last advanced by the [engine pin #58](https://github.com/YoungJibbit95/Nemisis/pull/58) and [native validation #60](https://github.com/YoungJibbit95/Nemisis/pull/60), each with six successful checks. [Public game main at checkpoint](https://github.com/YoungJibbit95/Nemisis/commit/69a37ab9535069a6004428c73efad88aa4ab18d1). The merged engine has passed both main workflows, and its exact pinned game consumer passed all 38 tests again after the merge.

For continuation, load these final identities first. Prioritize the remaining M4 hip silhouette, centre clearance, wrist flexion and sleeve surface before new features. Compare the same mounted poses, preserve submillimetre palm contacts, and resolve the original art PR's public-consumer compatibility before merging. Then resume the host and console dependency work below.

## Playing the integration

Launch `build/playtest-vulkan/nemisis_game.exe` in the integrated Nemisis checkout. Choose **Play → Private Match with Bots**. Nysa is the default. Selecting Helion in the map preview makes it the private map. The local host runs a 2v2 with one human and three bots. Shared navigation, staggered visibility checks, finite turn rates, target reacquisition, bursts and the player's damage and respawn rules drive the bots. Each remote player has its own posed mesh. Escape returns to the menu.

Click **Dev console** or press **F2**. Use the mouse, or the arrow keys and Enter. The open panel releases the mouse and neutralizes gameplay input. Escape closes the panel before it leaves the game. It displays host head, torso and leg volumes in a private match and the practice range's target geometry. Lit, World normals and Base colour select actual shader output. Material textures, directional shadow maps (scene, off, 512, 1024, 2048), local lights, height fog and bloom can be overridden independently. GPU pass times report the device's timing measurements. Restore scene settings clears all overrides.

Play the optional Vesper on Nysa with `pwsh -File tools/play_lore_map.ps1 -Map nysa -A1FieldKit`. The full exchange and interrupted cases, source identities and remaining contact errors are in the [art record](cell.md). [Four original FP camera targets](https://github.com/YoungJibbit95/Nemisis/pull/51) · [Native handling film and Blender package](https://github.com/YoungJibbit95/Nemisis/blob/ee80d6c71d32d99096b0c1a2d2024646e25ad0c3/docs/art/vesper-field-cell.md).

## Revisions and artifacts

| Component | Exact identity |
| --- | --- |
| Integrated game source, local branch `studio/local-round4-integration` | `24859e89411ff88bcfafa4aa2f5e0a6fd8433abe`, parent `e1d8801bb249bacb3afd0c8377d1bc08f4be481c` |
| Integrated engine source, local branch `studio/private-render-debug-views` | `43424c114f455a9610f84817a19a0eb904872fd5`, checkout base `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56` |
| Integrated Release game / dedicated server SHA-256 | `2ce69724382fe5cc3d5c8d812709db90ed165af06c4e0345afd17b25ddad0a14` / `9cab8c3a14130e827f0c708e39fec61b559b310170c0e0a38e22e80ff5138574` |
| Pre-run Release | Shared workspace `recovery/studio-round-4/pre-run-runtime`, 413 files, game SHA-256 `7de26a51565f339ce3a12d53857349890af4e753f910b8763ef7fbcbb1f19cc5` |

The local input snapshot includes working game code, tests, configs, cookers and assets. It contains historical development inputs as well as the new features. It is retained locally for reproduction. Both original dirty checkouts and the Round 2 fallback remain available.

## Validation

| Test | Observation |
| --- | --- |
| Integrated Release suite | 61/62, including all seven GPU tests. The failing test is `nemisis_project_rifle_ready_tests`. Its production input path recorded a 138.9 mm maximum mismatch. It also contains an old assumption about the support-hand path during reload. Its tolerances were preserved. [Full log](../../../../../recovery/continuous/integration-final.log) |
| Published renderer | 11/11 engine tests. The pinned game and merged engine passed 38/38. Seven native surface inspections measured 11,031 expected normal and base-colour pixels and identical lit images after restoration. [Vulkan evidence](https://github.com/YoungJibbit95/Novacore-Engine/pull/36) |
| Integrated engine and native console | The final integrated engine passed 11/11. The final Nysa private match yielded 91 native images at 1920×1080. The compact panel cleared the ammunition readout. Host tick 960 recorded 38 hits and three visibly posed remote operators over the test. Escape released all handles and the session. All 179 desktop checks were clean. [Engine log](../../../../../recovery/continuous/last-engine-tests.log) · [Release panel](../../../../../recovery/studio-round-4/private-console/release-1080/console-settings.jpg) · [Final measurement PR #60](https://github.com/YoungJibbit95/Nemisis/pull/60) |
| Private bots | Nysa and Helion four-player simulation p99 of 0.184 ms and 0.073 ms respectively over separate 45-second routes. Three bots travelled 132–203 m on Nysa, 164–227 m on Helion. A human input fixture confirmed six hits and an elimination. [Actual native match](https://github.com/YoungJibbit95/Nemisis/pull/55) |
| Nysa Vesper at 1920×1080 | RTX 3070 Ti, mailbox, daylight, moving route, 360 simulation ticks, no image recording. 4,608 measured application frame intervals, p50 1.33 ms, p95 1.85 ms, p99 2.21 ms, maximum 22.36 ms. Three exceeded the 6.06 ms budget. GPU world-pass p99 0.705 ms. The prior monitor-output sample had a p99 of 18.18 ms. Stable 165 Hz display output remains open. [Current distribution](../../../../../recovery/studio-round-3/performance/r4-release-field/summary.json) · [Earlier on-screen and capture measurements](../round-3/performance.md) |
| Helion 6v6, direct and impaired | Six separate 1920×1080 Vulkan clients plus six UDP bot seats in each run. All peers matched 122 terminal fields. Private desktop audits sampled 455 and 461 times with zero focus violations. [Direct](../../../../../recovery/studio-round-4/network/six-direct/summary.json) · [Impaired](../../../../../recovery/studio-round-4/network/six-impaired/summary.json) |

## Publication

Engine governance, swapchain synchronization and native inspection landed through [#34](https://github.com/YoungJibbit95/Novacore-Engine/pull/34), [#35](https://github.com/YoungJibbit95/Novacore-Engine/pull/35) and [#36](https://github.com/YoungJibbit95/Novacore-Engine/pull/36). [Engine main at release](https://github.com/YoungJibbit95/Novacore-Engine/commit/f2b49ed87e0ddf6f321c423513287577784d9edc).

On the game, [camera references #51](https://github.com/YoungJibbit95/Nemisis/pull/51), [delivery rules #52](https://github.com/YoungJibbit95/Nemisis/pull/52), [fixed-tick input #53](https://github.com/YoungJibbit95/Nemisis/pull/53), [synchronization pin #54](https://github.com/YoungJibbit95/Nemisis/pull/54), [native UI evidence #55](https://github.com/YoungJibbit95/Nemisis/pull/55) and [original Vesper art #57](https://github.com/YoungJibbit95/Nemisis/pull/57) landed with all six head checks passing. The mouse fixture reproduced 24° at each of 30, 60, 144 and 240 FPS.

The public [bot PR #56](https://github.com/YoungJibbit95/Nemisis/pull/56) uses Outer Facility. [Console PR #59](https://github.com/YoungJibbit95/Nemisis/pull/59) stacks on it and uses O on its older engine. Both require [hosted game #50](https://github.com/YoungJibbit95/Nemisis/pull/50) and [engine transport #33](https://github.com/YoungJibbit95/Novacore-Engine/pull/33). The public console exposes hit volumes, material textures, shadow map size, contact shadows and reset. The integrated build above has the full F2 panel, both maps and the current assets.

## Continuation prompt

Read the studio board, roster and this checkpoint. Query the official usage windows before starting production. Preserve the local paired source branches and the pre-run Release. First reproduce the M4 production-input reload at steep camera pitch, separate real hand/contact drift from obsolete test reconstruction, correct the actual deformation and review a native sequence before updating assertions. Then qualify the hosted-game and engine-transport prerequisites and port the complete F2 renderer panel and Nysa/Helion map selection onto their reachable merged revisions. Re-run the integrated suite, the private 2v2 and six-client direct/impaired checks on a private desktop. Profile warm and cold 1080p routes and measure actual 165 Hz display output before declaring the frame-time target met.

## Shutdown receipt

Weekly allowance was 29% at the first check and 6% at 18:26 CET. The account service returned only a weekly window, resetting on 4 December 2026 at 10:15 CET. All three specialists handed off. The six checks on the final head of [#61](https://github.com/YoungJibbit95/Nemisis/commit/6cddf4667cb291f06c79c8451ad38d16aa89376a) were running at the final check. Both dependency-bound PRs #56 and #59 had six passing head checks. The final game main workflow was still running. The local integrated build's Nysa field route measured 5,546 intervals, median 0.98 ms, p95 1.65 ms, p99 1.85 ms, maximum 16.30 ms, with three above 6.06 ms. [Exact final build profile](../../../../../recovery/studio-round-3/performance/r4-playable-wrist/summary.json). [Final game suite](../../../../../recovery/continuous/wrist-release-62.log).
