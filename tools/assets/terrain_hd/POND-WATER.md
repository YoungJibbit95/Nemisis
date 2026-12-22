# Pond material study · RND-WATER-13

Open `configs/maps/terrain-hd-pond-study.world.json` directly in Studio. Nine instances join a 12 m square pond with a clear view from the raised near bank. `env_thd_pond_water` is a 4 × 4 m visual surface with a Y=0 centre pivot and about ±1 cm of periodic height. The preview uses the existing opaque dielectric PBR path, including sun and environment response. Surface roughness varies from about 0.13 to 0.23. The shader sees linear OpenGL tangent-space normals and packed ORM, with zero metallic and full AO. The RGB map adds subtle depth tint. The staged material sample is static.

The source is an original procedural asset, using periodic functions for the broad geometry, the ripples and the depth tint. The original source and GLB digests appear in its metadata. Each tile uses 2,048 triangles. The GLB contains 1024² color and ORM maps and a 2048² normal map.

From the Nemisis checkout with Python, Pillow and NumPy installed, regenerate with:

```powershell
python tools/assets/terrain_hd/cook_pond_water.py --output-root build/pond-water --records build/pond-water/catalog-snippet.json
```

The water uses the terrain cook's GLB helper. Authors can add the record from `catalog-snippet.json` to the Studio catalog and snap the water modules by 4 m across X/Z. The stage preview keeps the banks as separate box geometry.
