# Fir Tree 01

This landscape conifer uses Rico Cilliers and Rob Tuytel's [Fir Tree 01](https://polyhaven.com/a/fir_tree_01), released under [CC0](https://polyhaven.com/license). The [source manifest](sources.json) records the exact direct CDN URLs, lengths and SHA-256 digests. The Blender source is retained in the verified cache. The cooker opens the selected LOD mesh with embedded scripts disabled and never renders it.

The 14.50 m tree preserves the trunk, branches and twig placement of source variant C LOD2. The silhouette cook groups neighboring needles into branchlet outlines and cuts the source triangles in UV space. The opaque mesh keeps open spaces between branchlets and requires no alpha shader. The baked contour retains 93.16% of the original atlas mask area with an intersection over union of 0.7826. This is an atlas measurement. Silhouette and lighting on the target GPU still need review.

Use the [Botany cook dependencies](../botany/README.md), including Blender's Python bindings 5.1.2. Run from the repository root. Add `--download` to acquire missing hash-pinned originals from Poly Haven's CDN.

```powershell
python tools/assets/botany_fir/cook_fir.py --source-root build/botany-source --output-root build/fir-cooked --catalog build/fir-catalog.json --report build/fir-report.json
```

The output has 83,191 triangles and four opaque material regions. The two PBR texture sets use 2K for twigs and 1K for wood. The combined RGBA8 full-mip upper bound is 80 MiB. Confirm the geometry and texture budget before scattering multiple instances at full detail. Use editor-authored collision if the trunk needs to block traversal.
