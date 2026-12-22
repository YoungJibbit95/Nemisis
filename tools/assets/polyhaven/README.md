# Curated Poly Haven models

The [source manifest](provenance.json) records the authors, original URLs and SHA-256 digests of 18 [CC0 models](https://polyhaven.com/license). Studio opens the local catalog offline. A future live integration should follow the [Poly Haven API terms](https://polyhaven.com/our-api).

Use the Blender 5.1.2 Python bindings, Pillow and NumPy in an isolated environment. Run from the Nemisis project root. The first command retrieves missing originals into a local cache. Omit `--download` for later offline runs.

    python tools/assets/polyhaven/cook.py --download --source-root build/polyhaven-source --output-root build/polyhaven-near --report build/polyhaven-near/report.json
    python tools/assets/polyhaven/apply_lods.py --near-root build/polyhaven-near --output-root build/polyhaven-lod --evidence build/polyhaven-lod-evidence

The cook verifies source-file hashes, imports original glTF and 1K textures, welds coincident vertices at 1e-6 for large meshes, reduces topology and writes textured GLB. It leaves source files intact. Compare the candidate files against the hashes in provenance.json before use. Blender exporter output can vary across toolchain versions.

The second command adds [two index levels](LOD-README.md) to eleven props. The remaining seven models use the near mesh. The production pin supports opaque materials. Use separate WorldBox collision where needed. Placement should preserve player routes, landing zones and sightlines.
