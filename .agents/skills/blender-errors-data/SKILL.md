---
name: blender-errors-data
description: "Diagnose invalid Blender RNA references, nested data mutation and unowned datablocks."
license: MIT
---

# blender-errors-data

Identify the datablock and its users before/after the failing operation. Resolve the ID again after operations that invalidate references and rerun the exact input twice.

Read [the detailed API guide](UPSTREAM.md) and the linked examples for this operation. Use the portable 5.1 background executable on a task-owned scene with `--factory-startup --disable-autoexec --python-exit-code 1`. Deliver a reproduction, measured outcome and source asset or script revision.
