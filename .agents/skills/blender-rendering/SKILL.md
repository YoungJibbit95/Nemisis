---
name: blender-rendering
description: "Produce reproducible offline Blender frames with fixed cameras, resolution and color settings."
license: MIT
---

# blender-rendering

Specify the camera and explicit PNG path in a review directory. Check output dimensions, transparency, exposure and frame selection. Record viewport width or target pixel coverage beside the reviewed output.

Use the bundled helper `scripts/render_batch.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/render_batch.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
