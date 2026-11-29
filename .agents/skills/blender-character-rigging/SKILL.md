---
name: blender-character-rigging
description: "Inspect Blender deform hierarchies, skin weights and deformation at extreme poses."
license: MIT
---

# blender-character-rigging

Run the rig check without fixes. Use stress_poses.py on a duplicate to capture wrists, elbows, shoulders, hips and knees. Record positive influences, ancestor coverage and unchanged socket axes; the normalized observer has 706 skin joints. Rigify is optional for a new control rig when available in the background process.

Use the bundled helper `scripts/rig_check.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/rig_check.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
