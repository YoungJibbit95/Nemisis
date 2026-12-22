# Nysa colony reference at 1080p

Capture the existing 13-station colony route twice from the same Nysa checkout and game binary. Keep the executable, configuration, GPU and driver fixed. The following PowerShell example uses the existing Windows private-desktop runner. Run it from the capture checkout and set the three paths to your build and output locations.

```powershell
$captureProject = (Get-Location).Path
$captureGame = (Resolve-Path .\build\playtest-vulkan\nemisis_game.exe).Path
$captureOut = Join-Path $captureProject 'build\nysa-reference'
foreach ($period in @('day', 'night')) {
    $periodOut = Join-Path $captureOut $period
    py -3 -B tools/run_background_test.py --cwd $captureProject `
        --log (Join-Path $periodOut 'game.log') --audit (Join-Path $periodOut 'audit.json') `
        -- $captureGame --map=nysa --map-reference-run=colony "--time=$period" `
        --profile-size=1920x1080 --directional-shadows --material-textures
    if ($LASTEXITCODE -ne 0) { throw "Nysa $period capture failed" }
}
```

Set the build label to the compiler and configuration that produced the binary. Use the full game and NovaCore source revisions that built the executable. For an out-of-tree engine override, record its revision instead of the game's default engine pin. Pass the original binary path recorded in both audits. The analysis hashes the inputs, the executable and the map, catalog and survey source at the supplied checkout. Retain the capture checkout or its exact inputs with the logs so that those hashes still describe the run.

```powershell
py -3 -B tools/analyze_nysa_reference.py `
    --day (Join-Path $captureOut 'day\game.log') `
    --night (Join-Path $captureOut 'night\game.log') `
    --binary $captureGame --project-root $captureProject `
    --game-revision $captureGameRevision --engine-revision $captureEngineRevision `
    --build 'CLion MinGW x64 Release' --json (Join-Path $captureOut 'report.json')
```

The console table marks the two sample lab portals and the optical bench. The JSON includes all 13 stations, per-pass GPU time, host wall timings, world draws and submitted indices, directional shadow indices and other work counters. Each series uses its median and nearest-rank p95/p99. The pass sum adds the recorded shadow, world, post and UI intervals. It measures the instrumented passes. It does not measure total GPU latency or display cadence.

Each run must have 1,248 consecutive survey frames, with matching camera position, angles and vertical FOV across day and night. The game checks every present and the actual drawable. The analyzer checks the captured argv, Vulkan device and runtime, swapchain extent and presentation, shadow resolution, reflection request state and material configuration. It joins GPU measurements by completed submission ID, which is one greater than the zero-based survey frame. The Vulkan queries for up to the last two submissions may remain unread at shutdown. Only those terminal IDs can lack GPU times, and both runs must have the same measured IDs. Draw and index counts still cover all submissions.

Host intervals come from `range_frame` after the profile's 12-frame warmup. They include time between profiled frames, render preparation and submit-to-end wall time, which can include renderer and presentation waits. The report leaves this section empty when both logs lack host measurements. GPU query and host wall timings overlap and should be read separately. Startup residency, waiting, async reflection readiness and per-frame logging can affect this run. One paired capture on one device establishes a reference for that combination of scene, build and hardware, and leaves minimum-spec budgets and traversal performance open.

The post-processing checks run with `python -B tests/world/nysa_reference_analysis.py` or `ctest -R nemisis_nysa_reference_analysis` from a configured build. They need no Vulkan hardware.

## 13 December 2026 reference

The paired run used game `0f140e6746adc34e304621d1346b0a8f76c135d2` and NovaCore `04c115d850c401c337053cc34eef707062263d32` in MSVC 17.14.40 x64 Release on an RTX 3070 Ti. Each log provided 1,248 work samples, 1,246 GPU samples and 1,236 host intervals. Recorded GPU pass-sum p95 at the south portal was 0.95 ms in each run, 1.47 ms at the north portal in each run, and 1.00 ms by day and 1.01 ms by night at the optical bench. The north portal submitted a median 265 world indexed draws by day and 267 by night.
