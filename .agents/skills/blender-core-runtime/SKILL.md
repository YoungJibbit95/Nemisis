---
name: blender-core-runtime
description: "Diagnose Blender Python lifetime, process isolation, handlers and runtime thread constraints."
license: MIT
---

# blender-core-runtime

Reproduce in a clean background process. Determine if the offending reference survives scene loads, undo or data removal. Check one additional file or repeat pass and report the exact lifetime transition.

Read [the detailed API guide](UPSTREAM.md) and the linked examples for this operation. Use the portable 5.1 background executable on a task-owned scene with `--factory-startup --disable-autoexec --python-exit-code 1`. Deliver a reproduction, measured outcome and source asset or script revision.
