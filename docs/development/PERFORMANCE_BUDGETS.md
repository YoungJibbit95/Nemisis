# Performance Budgets

Budget revision 2, updated 2026-11-22. Historical 144 Hz measurements retain their original workload and threshold.

Every value is tagged `target`, `measured`, or `unknown`. A measured value must name the command/profile and may not be reused after a materially different build, map, player count, or renderer path without remeasurement.

## Reference profiles

### Client-1080p-165

- Windows x64, release-with-debug-info or representative optimized build.
- 1920x1080, 165 FPS target, Vulkan, one local player and eleven simulated remote players.
- Representative hosted match with HUD, moving characters, weapons, effects and ordinary streaming. Report Nysa and Helion survey runs at day/night separately from the multiplayer acceptance result.
- GPU reference currently intended to include the local NVIDIA GeForce RTX 3070 Ti, but no result is `measured` until a repeatable capture exists.

### Server-12p-60

- Headless optimized build, 60 Hz authoritative fixed tick.
- Twelve connected simulated clients, representative input, movement, combat, spawn, match, and replication load.
- Loss/jitter/reorder simulation disabled for the CPU baseline and enabled in a separate resilience profile.

### Build-clean and build-incremental

- Fresh build directory for clean measurements.
- Incremental measurement changes one representative implementation file and rebuilds the affected targets.
- Asset staging is timed separately from C++ link time.

## Runtime budgets

The 165 Hz reference uses the RTX 3070 Ti at native 1080p. CPU and GPU work can
overlap. The player-facing criterion is the presented-frame interval. For the
first multiplayer slice the proposed GPU p99 allocations are 0.85 ms for
directional shadows, 4.10 ms for world, lighting, fog and first person, 0.40 ms
for post-processing and 0.40 ms for UI. Report each interval and the independently
measured total GPU p99. Per-pass percentiles generally fall on different frames.
Real-time ray tracing is a future quality option with its own on/off comparison.
Keep the raster profile reproducible when comparing these quality options.

| Metric | Value | Kind | Profile / evidence | Notes |
| --- | ---: | --- | --- | --- |
| Client total frame interval | `6.06 ms` | `target` | Client-1080p-165 | 165 FPS target. |
| CPU frame p50 | `<= 4.0 ms` | `target` | Client-1080p-165 | Main + worker CPU wall interval; GPU wait reported separately. |
| CPU frame p99 | `<= 5.5 ms` | `target` | Client-1080p-165 | Leaves limited scheduling margin inside 6.06 ms. |
| GPU frame p50 | `<= 5.0 ms` | `target` | Client-1080p-165 | Timestamp-query result, not CPU submission time. |
| GPU frame p99 | `<= 5.75 ms` | `target` | Client-1080p-165 | Proposed headroom for the 165 Hz display interval. |
| Client fixed tick p50 | `<= 0.75 ms` | `target` | one local + 11 remote | Simulation only; presentation extraction tracked separately. |
| Client fixed tick p99 | `<= 2.0 ms` | `target` | one local + 11 remote | Fixed tick remains 60 Hz. |
| Dedicated server tick p50 | `<= 3.0 ms` | `target` | Server-12p-60 | Includes simulation and replication extraction. |
| Dedicated server tick p95 | `<= 6.0 ms` | `target` | Server-12p-60 | No unbounded catch-up. |
| Dedicated server tick p99 | `<= 8.0 ms` | `target` | Server-12p-60 | Required initial ceiling below 16.67 ms. |
| Draw calls | `<= 1,500/frame` | `target` | Client-1080p-165 | Split world, character, shadow, viewmodel, UI in telemetry. |
| Pipeline binds | `<= 250/frame` | `target` | Client-1080p-165 | Sorted submission target. |
| Descriptor binds | `<= 2,000/frame` | `target` | Client-1080p-165 | Refine after material system exists. |
| Visible mesh primitives | `<= 8,000/frame` | `target` | Client-1080p-165 | Imported primitive submissions before instancing/culling. |
| Visible triangles | `<= 3,000,000/frame` | `target` | Client-1080p-165 | Shadow overdraw reported separately. |
| UI draw calls | `<= 200/frame` | `target` | representative HUD + scoreboard | Production text must batch; no draw-per-glyph-pixel path. |
| Transient CPU memory | `<= 8 MiB/frame` | `target` | Client-1080p-165 | Includes render extraction and command buffers; excludes persistent caches. |
| Transient GPU upload | `<= 8 MiB/frame` | `target` | normal gameplay | Loading screens may use a separately measured burst profile. |
| Asset upload CPU time | `<= 2.0 ms/frame` | `target` | normal gameplay | Upload work is budgeted and deferred, never unbounded. |
| Asset loading burst | `<= 32 MiB/frame` | `target` | explicit loading screen | Must not stall simulation or exceed staging allocation limits. |
| Animation state update | `<= 50 us/player p99` | `target` | 12 players | State/role selection only. |
| Pose evaluation | `<= 150 us/player p99` | `target` | canonical production skeleton | CPU baseline until GPU palettes land. |
| CPU skinning | `<= 0.35 ms/player p99` | `target` | current prototype meshes | Transitional budget; Epic 2 replaces visible-player CPU skinning. |
| Physics query count | `<= 96/player/tick` | `target` | Server-12p-60 | Separate sweep, ground, wall, mantle, and rewind counters. |
| Reconciliation count | `<= 2/client/s steady state` | `target` | nominal 40 ms RTT | Every correction records magnitude/reason. |
| Reconciliation error p95 | `<= 0.15 m` | `target` | nominal 40 ms RTT | Profile-specific; no current live network measurement. |

The [renderer record](../recovery/RENDERER_165HZ.md) links the solo CPU frame-time
baseline, the real-index culling comparison and the matched camera routes. The
engine timestamps GPU passes by completed submission. The historical Helion
duel below measures the first hosted slice. The [Helion 6v6 study](../recovery/HELION_MATCH_165HZ.md)
records twelve active participants, per-submission CPU/GPU costs and both
client presentation modes. Its remaining acceptance issue is the long tail of frame intervals.

### Measured Helion 1v1 on 2026-11-22

Three daylight duels used a dedicated 60 Hz server, a headless UDP opponent and
one native 1920×1080 Vulkan client on the same Windows PC (Ryzen 5 5500,
RTX 3070 Ti, driver 616.92). Each duel started when both operators were ready
and ended at authoritative tick 600. Both moved and aimed, with zero shots
from either operator. The server recorded zero hits and full magazines in all
three rounds. Sampling covered six seconds per run, after two seconds of warm-up.
All swapchains used `immediate` presentation. The recorded runtime hashes stayed
constant across the series. Source trees contained local integration changes.

| Run | Frames | Mean FPS | Frame p99 / p99.9 / max (ms) | Frames over 6.06 ms | GPU passes p99 (ms) | Moving bot in client view (frames) | Client in bot view (snapshots) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 1,314 | 219.0 | 10.77 / 13.07 / 13.72 | 287 (21.84%) | 1.645 | 819 / 1,314 | 169 / 180 |
| 2 | 1,045 | 173.7 | 14.66 / 16.41 / 18.81 | 382 (36.56%) | 1.790 | 641 / 1,045 | 160 / 173 |
| 3 | 1,320 | 220.1 | 11.81 / 15.62 / 15.90 | 291 (22.05%) | 1.719 | 763 / 1,320 | 152 / 179 |

Frame intervals measure elapsed wall time between consecutive application
frame starts. All 3,679 sampled submissions have paired hardware timestamps for
shadow, world, post and UI. The client recorded zero skipped submissions and
zero swapchain recreations. Physical display intervals, CPU work, driver waits
and presentation waits were not individually measured in this historical series.
The [instrumented Helion combat study](../recovery/HELION_MATCH_165HZ.md) follows
the causes through the 1v1 and 6v6 renderer changes. Exclusive GPU use was
coordinated for the historical series. Background CPU load was uncontrolled.

Client visibility uses the animated operator mesh, camera bounds and static
sight lines. Its visible moving pose was updated on 102, 95 and 90 frames.
Bot visibility tests its facing direction and the line to the other operator's
torso at each distinct snapshot. Each operator steers from received snapshots,
so observed paths and visible-frame counts vary. The server's p99 work per tick
was 0.8, 2.0 and 2.5 ms, with zero ticks over its 16.67 ms work budget.
These short loopback movement runs leave combat load, WAN play, eleven remote
operators and display timing to separate profiles.

The [series report and per-run raw data](../recovery/visual/2026-11-22-match-profile/summary.json)
record the executable and runtime hashes, launch commands and pass percentiles.
See the [hosting guide](../HOSTING.md#profile-a-moving-multiplayer-client) to repeat the series.
The measured executables were preserved in the local `build/match-profile-release`
directory as `nemisis_game-helion-timing.exe` and `nemisis_match_server-helion-timing.exe`
before rebuilding for the separate combat check. Their hashes match the series report.

## Network budgets

| Metric | Value | Kind | Profile / evidence | Notes |
| --- | ---: | --- | --- | --- |
| Normal UDP datagram | `<= 1,200 bytes` | `target` | IPv4/IPv6-safe application payload target | Larger logical messages require explicit bounded fragmentation/chunking. |
| Input command packet | `<= 256 bytes` | `target` | bundled recent commands | Maximum commands per packet must be fixed and decoder-enforced. |
| Snapshot datagram | `<= 1,000 bytes` | `target` | relevant delta snapshot | Leaves envelope/reliability margin inside 1,200 bytes. |
| Reliable event payload | `<= 512 bytes` | `target` | bounded gameplay event | Asset/content payloads never use gameplay datagrams. |
| Server outbound/client | `<= 32 KiB/s average` | `target` | Server-12p-60 | Track p95 and burst separately. |
| Client outbound | `<= 12 KiB/s average` | `target` | input + acknowledgements | Voice is out of scope. |
| Snapshot entities/client | `<= 256` | `target` | arena relevance set | Current generic limits are much larger and are not production budgets. |
| Components/entity/snapshot | `<= 24` | `target` | arena snapshot | Per-component payload remains explicitly bounded. |
| Packets in/out | `unknown` | `unknown` | no live UDP path | Add transport telemetry in Epic 4. |
| Packet loss/jitter/reorder | `unknown` | `unknown` | packet simulator absent | Resilience gates begin in Epic 4. |

## Startup, load, build, and test budgets

| Metric | Value | Kind | Profile / evidence | Notes |
| --- | ---: | --- | --- | --- |
| Client process to main menu | `<= 3.0 s p95` | `target` | warm local disk, optimized build | Includes required renderer initialization. |
| Dev Range map load | `<= 5.0 s p95` | `target` | warm local disk | Loading screen allowed; no complete asset-tree copy. |
| Dedicated server startup | `<= 1.0 s p95` | `target` | Server-12p-60 | No renderer/window/audio initialization. |
| NovaCore clean no-deps build | `unknown` | `unknown` | fresh timed run pending | Measure configure and build separately. |
| Nemisis clean MSVC build | `<= 480 s` | `target` | Build-clean | Includes sibling NovaCore once. |
| Nemisis incremental C++ build | `<= 60 s` | `target` | Build-incremental | Asset staging excluded and separately timed. |
| NovaCore warnings-as-errors CTest | `6/6 in 4.06 s` | `measured` | 2026-07-11, `windows-vs2022-no-deps-ci`, Debug | Includes the gated benchmark test. |
| NovaCore MSVC ASan CTest | `6/6 in 5.64 s` | `measured` | 2026-07-11, RelWithDebInfo | MSVC AddressSanitizer only; Linux ASan/UBSan remains unobserved. |
| NovaCore fixed-step benchmark | `31.610 ns/op` | `measured` | 2026-07-11, Windows no-deps JSON benchmark | Portable catastrophe gate: `<= 10,000 ns/op`. |
| NovaCore packet-codec benchmark | `15,092.880 ns/op` | `measured` | 2026-07-11, Windows no-deps JSON benchmark | Portable catastrophe gate: `<= 500,000 ns/op`. |
| NovaCore KCC benchmark | `128,502.380 ns/op` | `measured` | 2026-07-11, Windows no-deps JSON benchmark | Portable catastrophe gate: `<= 1,000,000 ns/op`. |
| Nemisis movement fixed-tick benchmark | `652.084 ns/op` | `measured` | 2026-07-11, Windows no-deps Debug, 100,000 iterations | Portable catastrophe gate: `<= 100,000 ns/op`. One-player movement primitive, not full client tick. |
| Nemisis single-player snapshot roundtrip | `24,097.591 ns/op` | `measured` | 2026-07-11, Windows no-deps Debug, 100,000 iterations | Portable catastrophe gate: `<= 2,000,000 ns/op`. |
| Nemisis dependency-light CTest | `37/37 in 11.50 s` | `measured` | 2026-07-11 integrated final run | Correctness observation; concurrent final validation makes it unsuitable as a build-performance baseline. |
| Nemisis clean visible configure | `69.74 s` | `measured` | 2026-07-11, fresh `windows-msvc-debug` directory | Includes SDL3 dependency configure/fetch metadata. |
| Nemisis clean visible build | `236.07 s` | `measured` | 2026-07-11, MSVC Debug, parallel 4 | Current clean baseline; below the `480 s` target. |
| Nemisis visible Vulkan CTest | `40/40 in 87.76 s` | `measured` | 2026-07-11, clean build, RTX 3070 Ti Debug | Includes 72.98 s of Dev Range/menu content smokes; not a frame-time measurement. |
| Nemisis stale-cache build observation | `246.63 s` | `measured` | 2026-07-11 audit | Historical only and excluded: foreign checkout paths plus concurrent build activity. |
| Asset readiness audit | `6.04 s` | `measured` | 2026-07-11, Blender 5.1.2, 38 catalog entries | Exit 1 truthfully reports six pre-existing strict errors outside A1: five A2 checks and one Project-male hierarchy check. |
| Animation state/pose benchmark | `unknown` | `unknown` | benchmark not implemented | Required before Epic-1 performance exit evidence. |
| Dedicated server tick benchmark | `unknown` | `unknown` | authoritative Nemisis simulation absent | Implement with the Epic-3 shared simulation, not the counter-only NovaCore server world. |

## Measurement protocol

1. Record repository HEADs, working-tree diff state, compiler, configuration, CPU/GPU/driver, and command.
2. Warm up the runtime or benchmark before collecting samples.
3. Capture enough samples for p50/p95/p99; never infer p99 from an average.
4. Keep correctness and performance failures separate but fail the gate for either.
5. Emit machine-readable JSON beside human-readable output.
6. Compare against the last accepted baseline and the target budget.
7. Update only the `measured` row and evidence; do not silently rewrite the target to fit a regression.

## Required telemetry backlog

- CPU frame and fixed-tick timers by system phase.
- GPU timestamp queries by sky, shadow, world, character, viewmodel, UI, and transfer pass.
- Draw, pipeline, descriptor, visible/culled instance, triangle, and upload counters.
- Frame transient allocation count/bytes.
- Animation state, pose, skinning, fallback, and socket evaluation counters.
- Physics query counts and KCC contact/replay hashes.
- Server tick histogram and per-client replication extraction cost.
- Packets/bytes/loss/duplicate/reorder, snapshot bytes/entities/components, and decoder rejection reasons.
- Reconciliation count/error/replay depth.
- Configure/build/link/asset-stage/startup/map-load durations.

## Regression policy

- A budget breach blocks the owning milestone unless the profile or target is explicitly revised through an ADR.
- A result without a reproducible profile is diagnostic only.
- Report GPU shadow, world and UI timestamp intervals with their completed submission IDs. Report total-frame p99, p99.9, maximum, and the fraction exceeding 1000/165 ms on the reference route. Record unavailable instrumentation as `unknown`.
- CI benchmarks use conservative hard ceilings for correctness/performance catastrophes; stable hardware dashboards later enforce narrower variance bands.
