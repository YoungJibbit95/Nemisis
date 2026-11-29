---
name: blender-animation
description: "Bake Blender actions and evaluate clip channels on a deform rig."
license: MIT
---

# blender-animation

List the source actions first. Identify the deform rig and compare the endpoints, root transform and event frames of the baked action against the input. Check clip selection with the NovaCore animation bridge.

Use the bundled helper `scripts/bake_action.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/bake_action.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
