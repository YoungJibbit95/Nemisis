# Frame pacing at native 1080p

The studio target is 165 FPS with detailed materials, lighting and animated operators. One frame has 6.0606 ms at 165 Hz. Report the median, p95, p99, maximum and count over budget. Count unique output timestamps separately from application submissions. A claim of sustained 165 Hz also needs sustained display output on the target hardware. Short runs here cover representative routes.

## The footage and the live windows

The Nysa screenshots at 12:57:32 and 12:57:51 fall inside a 270-image 1080p capture that ran from 12:56:47 to 12:58:04. Writing a separate PPM with the Vulkan screenshot layer for each frame produced approximately 3.5 images per second. A matched 30-frame section had a 275.15 ms median interval. The native staging-buffer recorder reduced the same section to 2.99 ms. A complete 270-frame process with the new recorder took 8.03 seconds, including initialization. Its largest post-start interval was 1.225 seconds. The native capture copies only the game's rendered images. The test windows and child processes run on a private Windows desktop. [Capture comparison and limitations](capture.md) · [Background Nysa window audit](../../../../../recovery/studio-round-3/background-nysa.json)

The previous event WebPs contain 6–15 images with holds of 100–733 ms. They are suitable for identifying a shot or respawn by server tick. The first local handling movie had 30 images per second. The new review movie contains 270 native 1920 × 1080 images encoded at 60 fps for 4.5 seconds. The normalized simulation timestamps keep file playback independent of disk readback during capture. [1080p60 handling](../../../../../recovery/studio-round-3/hands/release-60/handling.mp4) · [Shot-by-shot identities and contacts](../../../../../recovery/studio-round-3/hands/release-60/summary.json)

Six or eight concurrent graphical clients share the machine's processor, memory, GPU and presentation queue. Each native window renders a separate world and submits its own assets and operator poses. Per-window end-to-end timings and host costs for those runs belong in the [multi-client measurements](network.md).

## A single playing window

These isolated runs used one RTX 3070 Ti, the optimized local Release, native 1920 × 1080 and the normal mailbox presentation mode. The Nysa player moved for 360 fixed ticks and fired eight times on each route. Shadows, sky reflections and detailed materials were active. Each route reported zero skipped submissions and zero material-budget rejections. The Helion scenario used one native view and eleven separate UDP participants with a dedicated host. The table reports application intervals after warm-up. Image readback was disabled.

| Scene and run | Measured intervals | p50 / p95 / p99 ms | Slowest ms | Above 6.06 ms |
| --- | ---: | ---: | ---: | ---: |
| Nysa, day 1 | 4,345 | 1.32 / 2.12 / 2.47 | 11.75 | 1 |
| Nysa, day 2 | 4,445 | 1.24 / 2.11 / 2.43 | 12.38 | 4 |
| Nysa, night | 4,426 | 1.26 / 2.15 / 2.47 | 11.19 | 3 |
| Helion, 6v6, first run before camera correction | 4,082 | 1.38 / 2.37 / 3.08 | 22.94 | 7 |
| Nysa, day, A1 and Vesper before the anatomy revision | 3,336 | 1.54 / 3.70 / 4.63 | 18.55 | 7 |

On the final combined Release the two uninstrumented Helion 6v6 runs returned p50 of 1.37 / 1.49 ms, p95 of 2.57 / 2.81 ms, p99 of 3.56 / 3.91 ms and maxima of 23.98 / 15.40 ms. Seventeen of 7,849 application intervals exceeded 6.06 ms. GPU p99 measured 1.29 / 1.42 ms and host simulation p99 measured 1.4 / 1.3 ms. [Final repeated matches](../../../../../recovery/studio-round-3/network/release-profile-auto/summary.json)

The Nysa GPU world pass had p99 values from 0.84 to 0.88 ms. The first Helion run measured p99 of 1.26 ms in GPU work and 1.40 ms in host simulation. Across two Helion mailbox runs seven of 8,225 application intervals exceeded the target. One separate immediate-mode run included a 265.88 ms interval, with 263.88 ms in the preceding Vulkan presentation call. The GPU passes for that submission took 0.72 ms. The measurement identifies where the stall was observed. It does not identify a driver or OS root cause. [Nysa day 1](../../../../../recovery/studio-round-3/performance/nysa-day-1/summary.json) · [Nysa day 2](../../../../../recovery/studio-round-3/performance/nysa-day-2/summary.json) · [Nysa night](../../../../../recovery/studio-round-3/performance/nysa-night-1/summary.json) · [Helion CPU, GPU, host and presentation distributions](match-performance.json)

On the 165 Hz primary monitor, Vulkan reported 926 distinct first-pixel-out timestamps over six seconds. Their median interval was 6.06 ms, p99 18.18 ms and maximum 42.42 ms. Another 2,552 submissions had unknown scan-out status. The system also has two 60 Hz displays. Rates below the application budget on most frames coexist with missed display refreshes. [Driver output timing](../../../../../recovery/studio-round-3/network/current-profile-auto-display/run-01/summary.json)

## Local camera cadence

In a separate native trace before correction, the moving local camera repeated its horizontal position on 3,534 of 3,861 adjacent present pairs. The median position jump was 5.60 cm. The game had applied its render interpolation to offline travel and remote players, while the local network view followed the 60 Hz motor directly.

The network client now supplies the final predicted command's actual collision sweep. The renderer replays the accepted part of that ground travel for the eye, held equipment and muzzle presentation at the current sub-tick time. Life transitions, reconciled jumps, crouch changes, ramp and wall contacts use their latest fixed pose. The host still simulates movement, hit registration and ammo at the original fixed tick. A focused controller test checks the midway position on a clear aisle and the absence of interpolation into cover. Changes in yaw and pitch still follow the existing tick-based input path. [Baseline native trace](../../../../../recovery/studio-round-3/perf/before-eye-result.json) · [Collision-backed fixture](../../../../tests/match_rules_tests.cpp) · [Working-tree identities](release-identity.json)

On the integrated source, 90.24% of 3,393 moving present pairs advanced the eye. The corresponding figure had been 8.47%. Median movement per changing image decreased from 5.60 cm to 0.483 cm. The eye moved on 2,739 of 3,070 pairs where the fixed-step player's feet stayed identical, up from zero of 3,534 in the control. The buffered probes used the same measurement procedure. Their captures are separate from the uninstrumented frame-time runs. [After-correction native trace](../../../../../recovery/studio-round-3/perf/after-eye-result.json)
