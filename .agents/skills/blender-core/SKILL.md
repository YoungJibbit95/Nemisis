---
name: blender-core
description: "Inspect the active Blender binary, RNA properties, scene units and headless execution context."
license: MIT
---

# blender-core

Use the bundled host launcher only for its executable lookup (`--which`). For scene processing invoke Blender directly, putting `--factory-startup --disable-autoexec` before the source filename, then `--python-exit-code 1 --python` and the reviewed script. This also keeps the task independent of saved user preferences.

Read references/bpy-patterns.md for context-sensitive operators and compare each required property against the installed RNA. The source guide targets 5.2. The local tool is 5.1.0. Use the explicit portable executable on this workspace and record its reported version with the handoff.

Use the bundled helper `scripts/env_report.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/env_report.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
