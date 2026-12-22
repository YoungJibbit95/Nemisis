# Realistic architecture kit · AST-ARCH-13

Open `configs/maps/architecture-study.world.json` or search for `architecture` in the Studio Content Browser. The pack includes six textured building exteriors and two steel details. All are Y up and use a floor-centre origin at Y=0. The buildings face +Z at native rotation. The width chosen for each Mint house is a scene-authoring dimension. The two Poly Haven details retain their source scale. Each uses native 2048 × 2048 texture maps.

| Asset | Width | Source |
| --- | ---: | --- |
| A-frame cabin | 5.8 m | [Mint A-Frame Cabin](https://mint.gg/free-3d-models/a-frame-cabin) |
| Brick terraces | 13.5 m | [Mint British Terraced House](https://mint.gg/free-3d-models/british-terraced-house) |
| Brutalist concrete house | 14.5 m | [Mint Brutalist Concrete House](https://mint.gg/free-3d-models/brutalist-concrete-house) |
| Roadside fuel stop | 11 m | [Mint Abandoned Gas Station](https://mint.gg/free-3d-models/abandoned-gas-station) |
| Brick railway station | 17 m | [Mint Brick Train Station](https://mint.gg/free-3d-models/brick-train-station) |
| Sheet-metal warehouse | 18 m | [Mint Industrial Metal Warehouse](https://mint.gg/free-3d-models/industrial-metal-warehouse) |
| Fire escape stair | 2.99 m | [Poly Haven Modular Fire Escape, Juniix](https://polyhaven.com/a/modular_fire_escape) |
| Steel service shutter | 1.08 m | [Poly Haven Rollershutter Door, MP](https://polyhaven.com/a/rollershutter_door) |

The Mint buildings are generated exterior shells intended for medium-distance set dressing. Their texture atlases retain source detail and source imperfections. The GLBs are visual assets. Author the walkable structure and collision separately. The study has a walkable ground plane and one shutter frame.

## Rebuild

Run in the Nemisis checkout with Python, Pillow and NumPy installed. Use `--download` with curl once to acquire missing originals. The source list verifies every file by SHA-256 before cooking, including the 2K map bytes retained in the runtime assets. It records individual CC0 grants and creators. The static export removes triangles with zero surface area, rebases selected geometry to its placement pivot and supplies tangent vectors for the original normal maps. The clean roller shutter uses the core opaque glTF material properties.

```powershell
python tools/assets/architecture/cook.py --cache build/architecture-cache --output-root build/architecture --records build/architecture/catalog-snippet.json
```

[Source archive identities and individual licenses](sources.json)
