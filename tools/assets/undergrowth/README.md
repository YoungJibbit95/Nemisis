# Woodland undergrowth

The [source manifest](sources.json) records the source page, artist or generation provider, CC0 license, exact direct downloads, byte counts and SHA-256 digests. The Mint originals are AI-generated models with embedded base color, normal and ORM. Japanese maple, bristlecone pine and yellow birch keep 2K textures. The smaller props use 512 or 1K textures. Plant sizes use art-authored metre scales because the Mint originals do not establish physical units. Three small geometry islands in the maple were separated by at least 3.4 cm from all other components after scaling. The crop recipe removes their 102 triangles and preserves the 4.5 m tree height. The Poly Haven shrubs keep the original proportions and geometry cut from their texture masks. The dead trunk is a photogrammetry asset by Jenelle van Heerden and Rico Cilliers.

Install the [Botany cook dependencies](../botany/README.md) and keep the Botany tools beside this tool. Run from the repository root. Add `--download` to acquire missing originals from the provider CDN. Existing files are verified before any cook, including offline runs.

```powershell
python tools/assets/undergrowth/cook.py --source-root build/undergrowth-source --output-root build/undergrowth-cooked --scratch build/undergrowth-work --report build/undergrowth-report.json --catalog build/undergrowth-catalog.json
```

The report lists each asset's metre dimensions, origin, triangle count, SHA-256, material and texture footprint. Connected-component counts report the source topology after welding coincident coordinates for inspection. Visually confirm the separate islands in the Mint crowns at the intended camera distance. The meshes are visual assets with no implied collision. Use near inspection for the mushrooms, pine cone and berries. Reduce the index count before dense scattering.
