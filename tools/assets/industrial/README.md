# Street hardware · AST-INDUSTRY-13

The 14 visual meshes use metres, Y up, a local +Z front and opaque glTF
metallic-roughness materials. Place separate colliders if the level needs them.
The power cabinet preserves its original open-door pose.

## Placement

All IDs start with `env_ind_`. Dimensions below are X × Y × Z in metres.
The generated metadata gives precise bounds relative to each pivot.

| Suffix | Pivot | Dimensions | Triangles |
| --- | --- | --- | ---: |
| `utility_box_01` | Base center | 0.52 × 1.12 × 0.43 | 4,404 |
| `utility_box_02` | Base center | 0.92 × 1.12 × 0.43 | 6,268 |
| `barrel_02` | Base center | 0.49 × 0.88 × 0.48 | 2,688 |
| `power_box_01` | Lower back center | 0.46 × 0.50 × 0.40 | 21,272 |
| `pole_01` | Mast base, guy wire to −Z | 1.20 × 6.13 × 1.96 | 31,932 |
| `pole_02` | Mast base, straight run | 1.20 × 6.13 × 0.85 | 26,466 |
| `pole_03` | Mast base, offset crossarm | 1.29 × 6.13 × 0.85 | 35,012 |
| `span_6m` | Ground midpoint | 0.92 × 1.21 × 5.20 | 3,120 |
| `span_10m` | Ground midpoint | 0.92 × 1.38 × 9.20 | 5,520 |
| `cable_box_4way` | Lower back center | 0.20 × 0.20 × 0.04 | 1,780 |
| `cable_switch` | Lower back center | 0.15 × 0.38 × 0.05 | 3,330 |
| `cable_double_alt_long` | Lower back center | 0.10 × 0.61 × 0.02 | 1,620 |
| `cable_double_turn_long` | Lower back center | 0.21 × 0.22 × 0.03 | 1,256 |
| `cable_plug_covered_2` | Lower back center | 0.06 × 0.18 × 0.07 | 1,566 |

Place `pole_02` at (0,0,0) and (0,0,10), then `span_10m` at (0,0,5).
For a shorter section use Z coordinates 0, 6 and 3 with `span_6m`.
Rotate the entire arrangement for a different street heading. Both spans
follow the five attachment points of preset 02, with the original kit cable
profile swept along sagging curves. They assume level ground. Presets 01 and
03 are standalone end or corner props.

## Reproduce offline

Use Python 3.13, NumPy 2.3.1 and Pillow 11.3.0. Keep the original cache outside
the checkout. Each [source record](sources.json) lists the exact download URL,
size and SHA-256 for each input. A cache has one directory per source ID,
containing the glTF, BIN and textures in their listed relative paths.
The cook verifies all inputs and never connects to a network.

```powershell
py -3 -B tools/assets/industrial/cook.py --source-root build/industrial/sources --output-root build/industrial/export --records build/industrial/catalog-assets.json
```

Append `--check` to compare every generated GLB, metadata sidecar and the
catalog snippet byte for byte with an existing export. The snippet uses raw
tags. Assign project categories when integrating it with the live catalog.

The exporter bakes rigid transforms once, preserves each assembled preset,
combines same-material primitives, filters zero-area triangles and writes
UV-derived tangents. The cabinets, barrel and poles retain the original 2K
JPEG maps. The five wall fixtures share two 1K atlas sets. Both overhead
spans use the same lossless 121 × 295 pixel crop from the cable atlas.
The normal map is OpenGL oriented. Red AO, green roughness and blue metalness
share one texture. The 27 unique encoded images would occupy about 417 MiB
if loaded together as RGBA8 with full mip chains, excluding allocator overhead.
The 14 GLBs total 95,598,224 bytes.

## Source credits

All six Poly Haven sources carry [CC0 1.0](https://polyhaven.com/license).
Each exported metadata file records its direct source, author and license.
The meshes and textures were adapted for this catalog.

- [Barrel 02](https://polyhaven.com/a/Barrel_02) by Jorge Camacho
- [Utility Box 01](https://polyhaven.com/a/utility_box_01) and [Utility Box 02](https://polyhaven.com/a/utility_box_02) by James Ray Cock
- [Power Box 01](https://polyhaven.com/a/power_box_01) by Rico Cilliers, rigged by Yann Kervran
- [Modular Electricity Poles](https://polyhaven.com/a/modular_electricity_poles) by James Ray Cock
- [Modular Electric Cables](https://polyhaven.com/a/modular_electric_cables) by Kuutti Siitonen
