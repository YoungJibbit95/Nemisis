---
name: blender-impl-mesh
description: "Use bmesh and bulk mesh access to build deterministic evaluated geometry for export."
license: MIT
---

# blender-impl-mesh

Check BMesh ownership and object/edit mode. Compare evaluated vertex/triangle counts and normals after writeback. Verify the GLB bounds in meters on reimport.

Read [the detailed API guide](UPSTREAM.md) and the linked examples for this operation. Use the portable 5.1 background executable on a task-owned scene with `--factory-startup --disable-autoexec --python-exit-code 1`. Deliver a reproduction, measured outcome and source asset or script revision.
