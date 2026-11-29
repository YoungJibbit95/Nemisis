---
name: blender-export-pipelines
description: "Export selected Blender objects as standard glTF for NovaCore import checks."
license: MIT
---

# blender-export-pipelines

Choose the generic gltf preset and a dedicated GLB path. Match the asset coordinate contract. Round-trip hierarchy, bounds, materials and animation with the real public importer before registering the cooked ID. Other engines’ presets in the source references apply solely to their named engines.

Use the bundled helper `scripts/export_asset.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/export_asset.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
