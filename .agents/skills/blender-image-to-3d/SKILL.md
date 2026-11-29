---
name: blender-image-to-3d
description: "Match a Blender game asset to original or licensed drawings using camera registration, measured silhouettes and game-size renders."
license: MIT
---

# blender-image-to-3d

Calibrate the asset's height, axis and camera with an approved drawing. Use the background Blender executable from the studio toolchain. Work in an isolated asset directory with a new master and output paths. Read [the phase guide](UPSTREAM.md), then load references/categories.md and the category-specific evidence requirements in references/delivery-and-acceptance.md.

Use scripts/init_master.py for reference planes and scale, review_render.py for matched front, side and game-size views, and compose_review.py for the width profile and intersection-over-union of a trustworthy reference mask. Scripts take arguments after `--`; request `--help` on the individual script. The latter tool runs in host Python with Pillow. world_gate.py uses NumPy in Blender. Keep uncertain or unseen forms identified. Render actual deformation frames with scripts/validate.py and scripts/review_render.py where applicable.

Export a GLB to scratch, reimport with scripts/roundtrip.py and check the real NovaCore importer and Nemisis catalog. The generic SOCKET_ names and manifest examples describe the source toolkit. Preserve the actual project socket names, orientation, transforms and asset IDs. Route the comparison images, source, exported content, measured dimensions and remaining deviations to a separate visual reviewer.
