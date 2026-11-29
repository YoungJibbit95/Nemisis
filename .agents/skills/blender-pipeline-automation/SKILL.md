---
name: blender-pipeline-automation
description: "Inventory or convert a bounded list of assets in a background Blender process."
license: MIT
---

# blender-pipeline-automation

Use --op report on an explicit list first. Check per-file status as well as the summary. Conversion uses a new output directory and unique basenames. The optional script operation imports Python from the supplied path; select only a reviewed project helper.

Use the bundled helper `scripts/batch_process.py` and read its arguments with the local Blender executable:

```powershell
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$skill/scripts/batch_process.py" -- --help
```

Set `$skill` to this directory. Set `$blender` to the installed executable; this workspace carries Blender under `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/`. Run the operation on a task-owned scene/output with explicit object names. Read [the upstream procedure](UPSTREAM.md) for flags and data examples; preview features and engine presets require a local capability check. Follow `Nemisis/docs/recovery/ASSET_COORDINATE_CONTRACT.md` for delivery. Include the inputs, settings, output and reviewed evidence in the handoff.
