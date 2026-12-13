# Automatic tree index LODs

The cook appends two reviewed index streams to the selected material primitives. Each recipe is bound to the exact SHA-256 of its near-only GLB. The near binary buffer, base index streams, vertices, normals, texture coordinates, images, PBR materials, node transforms and scene remain intact. The original plant and fir cooks supply the near files and retain their own Poly Haven provenance. Unselected materials retain their original indices at every distance.

Use Python 3.13, NumPy 2.5.5 and OpenCV Python Headless 5.1.0.95. From Nemisis root, first cook the original `env_botany_tree_small_02` and `env_botany_fir_tree_01_c` into separate roots. The original sources and instructions are in `tools/assets/botany` and `tools/assets/botany_fir`. Then apply these recipes offline.

```powershell
python tools/assets/tree_lods/apply_lods.py --near-root build/botany-near --near-root build/fir-near --output-root build/tree-lod --evidence build/tree-lod-evidence
```

Pass `--catalog-source` for each near catalog array and `--catalog` for a new array including the cooked byte sizes. Regeneration is optional and uses `--generate-with` pointing to meshoptimizer 1.1. If regenerating, check the change against the pinned near files and review the evidence for both tiers. The supplied recipes were built with the local meshoptimizer 1.1 shared library whose SHA-256 is `3fa6d903971559150ae25d86cc19abd9746613415bc60b688778d817f8a10fd2`.

Validation reads the exported index accessors, checks successively smaller triangle streams and rejects geometry or original-buffer changes. It measures the silhouettes of the whole tree and every reduced material at eight yaw angles and three elevations. Both color and shadow switch sizes are evaluated for each tier at four times resolution. Every comparison must reach at least 0.99 intersection over union. This evidence concerns projected silhouettes and index counts. View-dependent shading and frame cost require native capture on the target map.

The authored world draw path enables bounds-based size selection. NovaCore uses the full, medium and far index streams at projected bounding sphere diameters of 165 and 80 pixels for color, and 240 and 115 pixels for directional shadows. The actual distances depend on the instance scale, camera field of view and frame height.

| Asset | Near triangles | Medium triangles | Far triangles | Minimum isolated-primitive IoU |
| --- | ---: | ---: | ---: | ---: |
| `env_botany_tree_small_02` | 144,540 | 124,536 | 115,963 | 0.9901535 |
| `env_botany_fir_tree_01_c` | 83,191 | 70,588 | 65,989 | 0.9912555 |

The broadleaf tree uses a 32-bit leaf index accessor. The fir adds 16-bit streams for twigs and the main trunk. The renderer expands indices to 32 bits for the Vulkan draw buffers. Small wood batches keep their near topology. More aggressive trial profiles fell below the isolated foliage threshold.
