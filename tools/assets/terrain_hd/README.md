# Terrain HD · AST-SURFACE-14

Search for `terrain_hd` in the Studio Content Browser. The ten visual GLBs carry a complete opaque PBR material. The matching JPEG entries apply base color to authoring primitives. The modules use one texture repeat, Y up, a base-center pivot and a top at 0.10 m. Place adjacent square modules on a 2 m grid. Broken flagstones have a 2 × 1 m footprint and preserve the source map's aspect ratio. Give the walkable level explicit collision underneath the visual modules.

| Catalog suffix | Source and visual use |
| --- | --- |
| `forest_moss` | [Forest Leaves 02](https://polyhaven.com/a/forest_leaves_02), organic moss, woodland debris and fine branches |
| `meadow_grass` | [Grass 003](https://ambientcg.com/view?id=Grass003), dense green procedural blades with little patterning |
| `woodland_path` | [Ground 086](https://ambientcg.com/view?id=Ground086), forest footpath with moss and embedded stones |
| `riverbank_soil` | [Ground 106](https://ambientcg.com/view?id=Ground106), silt, small stones and fallen leaves |
| `broken_flagstones` | [Paving Stones 149](https://ambientcg.com/view?id=PavingStones149), uneven flagstones, chips and gravel-filled spaces |
| `stone_setts` | [Paving Stones 070](https://ambientcg.com/view?id=PavingStones070), cool gray granite blocks and fine moss |
| `slate_slabs` | [Slab Tiles](https://polyhaven.com/a/slab_tiles), large dark slate pieces and warm mortar |
| `weathered_concrete` | [Hacked Concrete](https://polyhaven.com/nl/a/hacked_concrete), patched gray concrete with chisel marks and pores |
| `damp_grass_mat` | [Grass 005](https://ambientcg.com/view?id=Grass005), densely packed short bright blades. The authored roughness factor of 0.76 gives a damp response under grazing light. |
| `leafy_grass` | [Leafy Grass](https://polyhaven.com/a/leafy_grass), green blades with trampled leaf litter |

## Rebuild

Run from the Nemisis checkout with Python, Pillow 11.3.0 and NumPy 2.3.1. Supply the verified source cache or add `--download` once to fetch absent files through curl. The runtime has no download path.

```powershell
python tools/assets/terrain_hd/cook.py --cache build/terrain-hd-cache --output-root build/terrain-hd --records build/terrain-hd/catalog-snippet.json
```

[Source signatures](sources.json) identify the source pages, CC0 terms, credits, release, URLs and individual SHA-256 digests. Source heights remain in the cache. An average from each wrapped portion of the height map creates low-frequency relief, with a matching edge profile and vertex normals on opposite boundaries. The exported surface range is 1.7–4.0 cm across the set. Each GLB retains 2,306 triangles, except for 4,482 triangles on the broken flags. The extra vertices align the large stone edges through the rectangular scan. Placement dimensions share a 2 m grid and differ from some individual source scan dimensions listed in metadata.

The 2048-pixel-wide base color uses sRGB. AmbientCG base/normal JPEGs are repacked in 4:4:4 at quality 94/96. Poly Haven color JPEGs keep source bytes and its OpenGL normals are saved as linear RGB PNG. Packed ORM uses red AO, green roughness, and zero metal in blue. The atmospheric and light response comes from the existing PBR shader. The packing and map binding follow the [glTF material specification](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#materials). [MatSynth](https://www.gvecchio.com/matsynth/) documents using tileable CC0 surfaces with distinct reflectance maps and source scale.

The image allocation estimate at full resolution with mipmaps is about 53.33 MiB per square material when its normal uses RG8, and up to 64 MiB if RGBA8 is required. The flagstone image area is half that. These figures exclude additional texture placements and allocator overhead. Adjacent copies of the same mesh can reuse the same material resource.
