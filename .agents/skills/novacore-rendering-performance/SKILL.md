---
name: novacore-rendering-performance
description: Measure NovaCore frame time, GPU passes, skinning and presentation in the Helion or Nysa consumer.
---

# NovaCore rendering performance

## Starting point

The renderer owns timestamps, mesh residency and submission counters. Nemisis owns `tools/profile_match.py`, `tools/profile_lore.py`, camera scripts and `docs/development/PERFORMANCE_BUDGETS.md`.

Collect game/server hashes, source revisions and dirty-state identities, driver, resolution, present mode and build flags. Read `docs/recovery/HELION_MATCH_165HZ.md` in the game.

## Procedure

1. Pick either the same fixed survey or the same hosted workload. Run baseline and candidate separately with the same warmup, player count and presentation mode. Give each invocation a fresh output directory.
2. Join CPU and GPU samples by completed submission ID. Record presented intervals, p50/p95/p99, outliers, draw/triangle counts, upload bytes, CPU/RSS and device memory where observable. Mark unavailable counters.
3. For remote skinning, separate animation evaluation, palette uploads, vertex deformation and present wait. Compare the existing GPU path with `--cpu-skinning` as a diagnostic.

## Acceptance and handoff

Adding per-pass p99s or treating headless clients as independent graphics devices produces misleading attribution.

Repeat the optimized client workload and retain complete raw runs plus qualified sample counts. Use 6.06 ms as the reference budget at 1080p/165 Hz.

From the indicated repository root, run:

```powershell
$b = 'build/playtest-vulkan'  # Nemisis
python tools/profile_match.py "$b/nemisis_match_server.exe" "$b/nemisis_game.exe" build/studio-perf-baseline --runtime-root $b --engine-root ../Novacore-Engine --team-size 6 --runs 3 --present-mode auto
```

Give performance QA the raw directories, executable hashes and controlled variable. Record actual workload composition and remaining tail misses.
