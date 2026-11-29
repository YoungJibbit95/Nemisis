---
name: studio-soak-testing
description: Measure stability across repeated rounds, map rotations or a sustained match-server lifetime.
---

# Studio Soak Testing

Choose the failure to detect and the intended exposure before the run. Record the game/engine HEADs and local changes, executable hashes, map, quality, player count, session duration and a warmup checkpoint. Read `docs/HOSTING.md`, `docs/development/PERFORMANCE_BUDGETS.md` and the matching profile in `docs/recovery/HELION_MATCH_165HZ.md` from Nemisis.

1. Reproduce one round first. For the protocol and rotation contract run `ctest --test-dir build/playtest-vulkan -R nemisis_hosted_match --no-tests=error --output-on-failure`. For frame drift, use the recorded `tools/profile_match.py` command with the selected team size and a fresh output directory.
2. Separate sustained-process lifetime from successive fresh launches. Record host PID, maps and completed transitions. Preserve the same host across the measured interval when investigating leakage. A fresh process per round provides a startup control.
3. At uniform intervals and after returning to the same idle map/state, record process private bytes, working set, relevant engine resource counts and host tick/frame p95/p99. For Windows process counters use `Get-Process -Id <hostPid> | Select-Object Id,PrivateMemorySize64,WorkingSet64,HandleCount`. Compare like units and like workloads. Distinguish initial asset residency from repeat growth after warmup.
4. Check reported terminal state, droppages and process exit. Keep the first failing log even on retry. Report actual duration, checkpoints, repeated-state deltas, thresholds from the ticket, longest spike and any unavailable counters. A crash is a finding even in a shortened run. A short or restarted run leaves the intended long-lived gate open.

The game QA owner supplies logs and one reproduction command. The independent performance reviewer assesses trend, variance and workload equivalence. Application logs alone cannot establish GPU memory residency.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/Donchitos/Claude-Code-Game-Studios/tree/abc0de79d6ceb0b5d7aa693945849b3937afbe6a/.claude/skills/soak-test) · [license](../../licenses/Donchitos--Claude-Code-Game-Studios/LICENSE).
