---
name: blender-core-api
description: "Inspect Blender RNA, dependency graph and evaluated data when scripts get stale geometry or invalid context."
license: MIT
---

# blender-core-api

Probe RNA on this Blender 5.1 runtime. Compare the original object with evaluated_get(depsgraph) and release temporary meshes. Record the object and before/after measurements.

Read [the detailed API guide](UPSTREAM.md) and the linked examples for this operation. Use the portable 5.1 background executable on a task-owned scene with `--factory-startup --disable-autoexec --python-exit-code 1`. Deliver a reproduction, measured outcome and source asset or script revision.
