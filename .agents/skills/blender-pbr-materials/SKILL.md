---
name: blender-pbr-materials
description: "Build portable metal/roughness PBR materials from local texture sets."
license: MIT
---

# blender-pbr-materials

Use authored or licensed local maps. Mark base color sRGB and normal/roughness/metallic as data. Inspect exported glTF texture indices and material factors, then compare the surface under day and night lighting.

Use the bundled helper `scripts/build_pbr_material.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/build_pbr_material.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
