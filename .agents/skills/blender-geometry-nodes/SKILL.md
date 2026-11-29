---
name: blender-geometry-nodes
description: "Build repeatable Blender geometry-node networks for modular environment meshes."
license: MIT
---

# blender-geometry-nodes

Inspect node types in the installed release. Use a local reviewed JSON graph for a repeated asset detail and record the controlling dimensions and seed. Apply or realize the evaluated mesh on an export copy and compare resulting extents and triangle counts.

Use the bundled helper `scripts/gn_builder.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/gn_builder.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
