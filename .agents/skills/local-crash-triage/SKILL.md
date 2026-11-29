---
name: local-crash-triage
description: Group local game, server and Vulkan failures by binary, exception and first actionable frame.
---

# Local Crash Triage

From the failing Nemisis or NovaCore worktree record `git rev-parse HEAD`, local changes, build directory, build type, exact arguments, active backend and working directory. Hash the binary with `Get-FileHash <exe>` and pair it with its build's symbols. Preserve the first log. For CTest use `ctest --test-dir <build> -C <config> -R <exact-test-name> --no-tests=error --output-on-failure` and retain `Testing/Temporary/LastTest.log` before another run.

Reproduce once with the same content and process lifetime. Isolate only one variable (renderer, map, asset or transport) in the comparison. Distinguish setup error, startup crash, device loss and gameplay fault by the first failing invariant. Group only identical signatures/builds; use stack and logs to validate an apparent duplicate.

Hand off a minimal local reproduction, first actionable frame or validation message, matching executable/symbol identifiers and comparison outcome to the owning repo. After a fix, run the original failure path and adjacent regression. An intermittent failure needs a recorded exposure count. Dumps and user directories stay on the local machine.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/MRCalderon3D/everything-game-dev-code/tree/a483ba7850f0081f0d47247e3bf67f4a3d4709c8/skills/qa-release/crash-triage) · [license](../../LICENSE-everything-game-dev-code.txt).
