# Curated Poly Haven models

Five CC0 1.0 models and their authors, exact source URLs and source-file SHA-256 values are recorded in provenance.json. Poly Haven license: https://polyhaven.com/license. API terms: https://github.com/Poly-Haven/Public-API/blob/master/ToS.md. Any future UI that surfaces live Poly Haven API content must comply with those terms, including required attribution.

Use the Blender 5.1.2 Python bindings in an isolated environment. Run from the Nemisis project root.

    python tools/assets/polyhaven/cook.py --source-root assets/source/polyhaven --output-root build/polyhaven-candidate --report build/polyhaven-candidate/report.json

The cook verifies source-file hashes, imports original glTF and 1K textures, welds coincident vertices at 1e-6 for large meshes, reduces topology and writes textured GLB. It leaves source files intact. Compare the candidate files against the hashes in provenance.json before use. Blender exporter output can vary across toolchain versions.

The outputs contain one mesh level per model. The production pin supports opaque materials. Use separate WorldBox collision where needed. Placement should preserve player routes, landing zones and sightlines.
