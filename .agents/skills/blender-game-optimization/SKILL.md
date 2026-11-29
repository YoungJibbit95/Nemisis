---
name: blender-game-optimization
description: "Measure mesh cost and generate evaluated LOD variants in Blender."
license: MIT
---

# blender-game-optimization

Measure the original and each candidate at the same gameplay distance. Compare silhouette and material slots. Bind the resulting index ranges through the game cook for assets using shared geometry, including the existing observer LOD chain.

Use the bundled helper `scripts/mesh_stats.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/mesh_stats.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
