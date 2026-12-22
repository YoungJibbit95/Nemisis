# RND15 Â· Park foliage

See the [lighting study](https://github.com/YoungJibbit95/Nemisis/pull/167) for context. Two opaque shrub variants now supply three index tiers. The reference map for this measurement had 187 shrubs, raising tier coverage from 44 to 231 of 389 placed meshes. The subsequent courtyard integration at bef29c6 retains 121 of these shrubs (44 A, 77 C) and adds other plant species. This package uses its shared park cooker and leaves the new map untouched.

The [offline cook](../../../tools/assets/aurelia/README.md) preserves the near binary data, UVs and embedded 2K PBR textures. It appends 513,356 bytes of indices across the two unique meshes. The smallest measured mask intersections over union across color and shadow thresholds were 0.9910168 and 0.9919558. This does not guarantee unchanged shading or eliminate abrupt switches. The full catalog and independent verification both use the same runtime files. Collision remains unchanged.

## Paired route

The [NovaCore record](https://github.com/YoungJibbit95/Novacore-Engine/blob/ccbf8d8fcd747eecc21ac09c1387196abc8e7327/docs/recovery/RND15.md) identifies the exact 1080p candidate probe, route, base catalog and settings. This test reuses that MinGW Release probe with the Aurelia lighting, camera and GTAO enabled in all four runs. The two middle runs change only the two cooked meshes and their catalog sizes. The local development catalog for those runs has SHA-256 d0fd4863177a2948baa5941c45faa793de8170249e9ae97e0ed0c40c1b9f3207. Each route measures 11,009 frames after 720 warmup frames on a GeForce RTX 3070 Ti and Ryzen 9 5950X.

| In order | Frame P50 / P95 / P99 ms | GPU P95 ms | Frames within 165 / 300 FPS budgets |
|---|---|---|---|
| Full shrubs | 2.405 / 3.793 / 4.190 | 2.949 | 99.95% / 82.72% |
| Tiered shrubs | 2.175 / 3.676 / 4.593 | 2.819 | 99.81% / 88.36% |
| Tiered shrubs | 2.174 / 3.659 / 4.126 | 2.829 | 99.88% / 86.60% |
| Full shrubs | 2.225 / 3.772 / 4.523 | 2.948 | 99.83% / 84.55% |

The average submitted color mesh triangle count fell from 2,210,138 to 2,032,673. On the north-to-park leg GPU P95 fell from 3.079â€“3.085 to 2.930â€“2.953 ms. GPU times sum timestamped passes by submission ID. Peak textured draws stayed at 898 with no material fallbacks or budget rejections. Frame P99 still varies and 300 FPS remains a target. Next inspect tree leaf coverage during tier switches, add hysteresis and retest visibility along this route before relaxing any silhouette requirement.
