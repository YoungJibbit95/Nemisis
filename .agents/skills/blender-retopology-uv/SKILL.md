---
name: blender-retopology-uv
description: "Check UV density and packing or retopologize a Blender runtime mesh."
license: MIT
---

# blender-retopology-uv

Measure the before state. Compare seams, UV stretch, island padding and silhouette at delivery resolution. auto_retopo.py changes topology and invalidates untransferred skin weights; verify the bind vertices on a separate candidate.

Use the bundled helper `scripts/texel_density.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/texel_density.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
