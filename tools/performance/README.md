# Aurelia route timing

Use Python 3.10 or later on a completed instrumented capture. The reporter
reads the recording in place and writes JSON to standard output. It does
not launch the game or change a graphics setting.

```sh
python -B tools/performance/route_report.py RUN --first 1594 --stop 4818 --window 165
python -B tests/route_report_tests.py
```

For the AUR09 route, frames 1594 through 4817 cover the approach to the
park. The return ends before 8043. A different camera path needs its own
range. The default covers the entire recording. The worst window is the
consecutive set with the greatest total elapsed time. Its width is a count
of application submissions. It does not imply a one-second duration.

## Input contract

Use the paired `manifest.json` and `frames.csv` from the same run. The manifest
must identify the executable, map, catalog, render settings and route by
SHA-256. Include `expected_samples`, `width`, `height` and `image_budget_mib`.
The `capture_layer` flag must be false. A recording carries
four extra readbacks after the measured route. Those rows can complete the
last measured frames. Their wall times do not enter the distribution.

The required CSV columns are listed in `route_report.FIELDS`. Durations are
milliseconds. Each row describes three clocks in NovaCore's renderer stats.

| Key | Data associated with the submission |
| --- | --- |
| `submitted` | CPU work and application interval, current mesh and shadow index totals, LOD savings, material counters and active render profile |
| `gpu_frame` | Completed skinning, shadow, world, postprocessing and UI timestamps |
| `reject_frame` | Completed indirect calls, compaction, rejected commands and indices, and Hi-Z rejects |

Timestamp and visibility readbacks can retire on different rows. Both joins
must cover every measured submission exactly once. Rejected indices span
multiple passes. View-model work can contribute to visibility feedback.
Never subtract this combined counter from world geometry alone.

## Comparing captures

Compare the same route, scene, assets, resolution, movement, quality and
warmup. Check the reported hashes and active flags. Record shader identity,
clock conditions, external load and the precise change under test separately.
For timing, keep screenshot layers off. Use matched frames from a separate
visual run to check silhouettes, occlusion and shading. A profile containing
fallback frames or budget rejections is unsuitable for a quality claim.

The p99 uses the nearest rank. Each interval strictly above 1000/165 ms
counts as a miss, including the final measured submission. Application
timings do not establish monitor scan-out or input-to-photon latency.

## Network match timing

Run `python tools/performance/match_report.py first.log second.log` on separate
client stdout logs from `--join=HOST:PORT --profile-match`. Each result keeps
its own settings, player slot, roster, drawable size and map. Compare runs with
the same scene, settings and role, without screenshot layers. Keep cold-start
and repeated runs separate. The program fails on missing submissions, corrupt
timings and incomplete match windows.

The full interval includes host ticks 120 through 479. The second view starts
at tick 240 to distinguish initial stalls. Each sample measures time between
successful application presents, including work and waits. It does not measure
display scanout. Percentiles use nearest rank. Gaps in GPU query retirement
or backend instrumentation reduce the corresponding metric's sample count.
A world index count is workload evidence, not a measure of elapsed GPU time.
The 165 Hz comparison uses 1000 / 165 ms per interval. A missed budget streak
counts consecutive late submissions, including multiple submissions at a tick.
