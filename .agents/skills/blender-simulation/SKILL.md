---
name: blender-simulation
description: "Bake offline Blender cloth and rigid-body studies into authored asset poses or clips."
license: MIT
---

# blender-simulation

Limit the simulation to a defined asset and frame interval. Write the cache to isolated scratch space and bake only selected results. Show a repeatable export on the target skeleton; authoritative player movement is owned by Nemisis simulation.

Use the bundled helper `scripts/sim_setup.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/sim_setup.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
