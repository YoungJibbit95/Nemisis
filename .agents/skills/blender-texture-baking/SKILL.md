---
name: blender-texture-baking
description: "Bake normal and AO or pack PBR textures onto a UV-mapped runtime mesh."
license: MIT
---

# blender-texture-baking

Name the high/low pair, specify a new output folder and freeze triangulation. Check tangent convention and normal seams on reimport. Compare UV padding at the smallest target mip, and record image dimensions and bytes.

Use the bundled helper `scripts/bake_maps.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/bake_maps.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
