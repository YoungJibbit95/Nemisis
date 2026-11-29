---
name: blender-scene-setup
description: "Inspect units, collection ownership, transforms and unresolved asset references in a Blender scene."
license: MIT
---

# blender-scene-setup

Inspect without the fix option. Check meters, modular pivot, local up and forward, external image paths and source/export collection separation. Hand off the audit and any intentional exceptions with the asset ID.

Use the bundled helper `scripts/scene_audit.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/scene_audit.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
