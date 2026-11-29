---
name: blender-lighting-lookdev
description: "Build offline turntable lighting for material and silhouette review."
license: MIT
---

# blender-lighting-lookdev

Use the same lens, asset size and exposure across revisions. Capture the shadow side as well as the key-lit view. Include an in-engine capture if requesting approval of the runtime material.

Use the bundled helper `scripts/turntable.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/turntable.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
