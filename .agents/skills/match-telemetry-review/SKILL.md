---
name: match-telemetry-review
description: Check that CPU, GPU, simulation and presentation metrics refer to the correct completed match frame.
---

# Match Telemetry Review

Use Nemisis `tools/analyze_match_frames.py`, `tools/analyze_match_display.py` and `docs/recovery/HELION_MATCH_165HZ.md` as the event contract. NovaCore owns generic timestamp production; Nemisis owns the workload, route, formatting and analysis. Identify submission ID, frame ID, tick, process and GPU timestamp domain before joining records.

1. Use an existing captured run and run `python -B tools/analyze_match_frames.py <run-directory> --verify-run`. Inspect missing, duplicate and out-of-order samples. Counters tied to asynchronous completion must attach to the completed submission.
2. Compare identical camera routes, presentation modes and combat workload, warmup boundaries and settings. Report denominator and qualified attempts. Mark missing presentation timestamps as unknown rather than assigning zero.
3. Verify instrumented cost with a paired disabled-control run when the purpose is performance. Keep values from different clocks in their own domains. Run the existing analysis fixture through the CTest registration or `python -B tests/match_profile_analysis_tests.py` after inspecting its command-line requirements.

Hand off the capture manifest, query, raw subset and affected frame IDs. QA must be able to reconstruct each quoted p99, coverage fraction and worst sample from the retained records.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/MRCalderon3D/everything-game-dev-code/tree/a483ba7850f0081f0d47247e3bf67f4a3d4709c8/skills/engineering-common/telemetry-instrumentation) · [license](../../LICENSE-everything-game-dev-code.txt).
