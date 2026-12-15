# Aurelia study assets

The Poly Haven subset in the shared Nemisis catalog contains five independently placeable GLBs and five
2K base colors for Studio box surfaces. The meshes retain their PBR images.
The box colors are the original sRGB JPEGs. They provide no normal or height
channel when applied to a box.

The eight [Poly Haven](https://polyhaven.com) sources are
[CC0 1.0](https://polyhaven.com/license). [The source recipes](sources.json)
record the artist, asset page, license, individual file URLs, upstream MD5
and local SHA-256 digests. Preserve the 24 source files in a private cache
outside the tracked tree. Runtime and CI use only the committed outputs.

## Verify the checked-in assets

Run from the Nemisis root with Python 3 and the standard library.

```powershell
py -3 -B tools/assets/aurelia/verify.py
```

This checks catalog paths and categories, provenance, sizes, digests, GLB
structure, triangle counts and embedded material bindings. It performs no
downloads.

## Reproduce the exports

The verified Windows cook used Python 3.13, NumPy 2.3.1, Pillow 11.3.0,
Shapely 2.2.0 and opencv-python-headless 5.1.0.95. Choose a separate output
directory. Each source belongs under its source key within the cache, with
the relative filenames from the recipe. For an empty cache add the explicit
`--download` option to the cook command once. The existing cookers use curl
and validate the pinned sizes and SHA-256 digests before accepting a file.

```powershell
py -3 -B tools/assets/aurelia/cook.py --source-root build/aurelia-cache --output-root build/aurelia-check --records build/aurelia-check/records.json
py -3 -B tools/assets/aurelia/verify.py --root build/aurelia-check --catalog build/aurelia-check/records.json
```

The industrial importer applies the original rigid rotations and translations.
The architecture packer separates the cafÃ© furniture and bust. The botany
cooker clips each shrub against its alpha mask, preserving the silhouette
with opaque triangles. The terrain source verifier supplies the original
base colors. Every cooked payload must match its pinned hash before export.
The records file is for comparison with the shared catalog.

One copy of each mesh totals 76,021 triangles. The ten runtime files occupy
30,611,876 bytes on disk. Neither value measures GPU residency or frame time.
The meshes use ground-level pivots and visual-only geometry. Author collision
in the level. No additional mesh LODs are included in this study.

## Original stonework

Run python tools/assets/aurelia/stone.py to regenerate the fountain,
ribbed cupola and modular arch. The standard library generator uses metres,
Y up and a local base origin. It embeds the existing CC0 texture
[tex_acg_limestone_check_basecolor](../ambientcg_sources.json) and writes
the dimensions, source hash, mesh hash and triangle count beside each GLB.
The cupola starts at the column tops. Place consecutive arches eight metres
apart on the Z axis. The study keeps gameplay collision in separate boxes.
