---
name: blender-asset-qa
description: "Check evaluated mesh topology, UVs, overlap and shading with a multi-angle Blender review."
license: MIT
---

# blender-asset-qa

Pass one asset group and the game profile. Follow with review_shots.py in solid and wire modes. Check skipped triangle-limited tests and intentional touching parts individually. Deliver the issue report and reviewed images at the intended screen size.

Use the bundled helper `scripts/qa_check.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/qa_check.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
