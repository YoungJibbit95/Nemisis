---
name: blender-time-of-day
description: "Develop matched offline dawn, day or night lighting studies for the same map camera."
license: MIT
---

# blender-time-of-day

Compare fixed-exposure reference views with the existing in-engine map profiles. Record sun direction, silhouette readability and any fog density used. Translate only supported parameters to the runtime light profile.

Use the bundled helper `scripts/scene_mood.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/scene_mood.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
