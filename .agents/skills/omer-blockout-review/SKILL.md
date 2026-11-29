---
name: omer-blockout-review
description: "Review blockouts for movement-metric mismatch, spawn exposure, landmark readability and accidental one-way routes."
license: Apache-2.0
---

# omer-blockout-review

Local adaptation of Omer Metin's level-design entrypoint. The source guide is preserved in UPSTREAM.md. Use references/patterns.md to choose a blockout experiment, references/sharp_edges.md to diagnose a specific route, and references/validations.md to choose a relevant check. Treat example dimensions and cadence as hypotheses.

Read the current Nemisis movement parameters, map topology and collision. Run `python -B tools/assets/validate_lore_maps.py nysa` from Nemisis and the corresponding validate_lore_duels.py check for team spawns. Inspect the actual route at movement speed. Record world coordinates, controller settings, camera image, before/after route times and the observed pass/fail condition. Hand the measured layout to the level designer before requesting environment art.
