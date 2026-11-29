---
name: blender-hardsurface-modeling
description: "Author beveled hard-surface parts with a reproducible modifier stack."
license: MIT
---

# blender-hardsurface-modeling

Start with a scale drawing and gameplay distance. Apply the stack on a named mesh only. Check the broad silhouette and planar highlights, then view packed UVs and normal transitions on an exported copy.

Use the bundled helper `scripts/apply_stack.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/apply_stack.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
