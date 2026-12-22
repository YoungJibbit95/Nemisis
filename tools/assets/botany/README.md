# Botany

The library contains six low plants, two shrubs, a small broadleaf tree and three density levels of one meadow mat. The [plant source manifest](sources.json) and [meadow source manifest](meadow-source.json) each record the original model page, creator, CC0 license, exact direct downloads, byte counts and SHA-256 digests. Native imports use the cooked GLBs. Retain the verified source cache for future work.

Use Python 3.13 with NumPy 2.5.5, Shapely 2.2.0 and OpenCV Python Headless 5.1.0.95. Blender's Python bindings 5.1.2 are also required for the named shrub and tree LOD meshes. The cook opens the authorized source blend with embedded scripts disabled and extracts geometry without rendering it. The commands below run offline when the source cache is present. Add `--download` explicitly to acquire missing originals from the listed static CDN. Downloads are verified against the manifest before being saved.

```powershell
python tools/assets/botany/cook.py --source-root build/botany-source --output-root build/botany-cooked --report build/botany-report.json
python tools/assets/botany/cook_meadow.py --source-root build/botany-source --output-root build/botany-cooked --report build/meadow-report.json
python tools/assets/botany/validate.py --root build/botany-cooked --catalog build/botany-catalog.json --report build/botany-validation.json
```

The plant cook clips the original triangle UVs against the scanned silhouette, retaining normals, scale and curvature by barycentric interpolation. Diffuse carries foreground color beyond the contour for stable filtered sampling. The GLBs use opaque, two-sided surfaces, OpenGL-convention normal maps and shared ORM channels. The runtime volumes, collision and lights can be authored separately. The tree is a hero asset with 144,540 triangles. Its leaves use 2K textures and its wood uses 1K textures. Use a reduced index LOD before placing many copies.

All meadow levels occupy a one-metre X/Z placement cell with the origin at its center and the roots at Y = 0. Space centers one metre apart to cover a surface. Curved blades overhang the cell naturally. The lower density levels select nested subsets of the same roots. They share identical 512 × 512 albedo, normal and ORM image bytes. All three combined use at most 4 MiB of RGBA8 full-mip payload when images are reused by the renderer. The GLBs contain blades only. Place them over the underlying terrain material. The atlas has a median sRGB value of RGB (103, 129, 57). The near mesh has a median nominal blade width of 10.3 mm. The leaf shading normals lean upward and the shared normal map uses a scale of 0.48.

| Asset | Blades per m² | Triangles per m² |
| --- | ---: | ---: |
| `env_botany_meadow_mat_1m` | 1,077 | 15,078 |
| `env_botany_meadow_mat_1m_mid` | 432 | 4,320 |
| `env_botany_meadow_mat_1m_far` | 288 | 1,728 |

The validation command checks headers, exact file hashes, triangle and vertex streams, material bindings, unit normals, dimensions, ground pivots and identical meadow texture bytes. Confirm the desired distances, memory behavior and shadows in a Vulkan view of the target level.
