---
name: blender-sculpting
description: "Create and inspect a high-resolution organic sculpt on a separate Blender source mesh."
license: MIT
---

# blender-sculpting

Start from proportions and deformation landmarks. Use a fresh high-detail duplicate for remeshing. Save reviewed silhouettes and identify where detail will transfer to the low mesh or normal texture.

Use the bundled helper `scripts/sculpt_ops.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/sculpt_ops.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
