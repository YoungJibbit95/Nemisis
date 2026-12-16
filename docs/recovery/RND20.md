# RND20 · Aurelia contact and distance detail · 16 December 2026

Both engine pins advance from NovaCore 2ca9c6124764eed8376573932f6e23de84d0671a to [NovaCore #164](https://github.com/YoungJibbit95/Novacore-Engine/pull/164) at cb0e2091fce79f165971f754c6be04e03322075c. The consumer base is 21e6be1a8d91d8074e98ba6e5bf52edf476cd53e.

## What to inspect

Load aurelia-study. Compare the market crown against the sky, the fountain against the cobbles, the window frames across the street and column feet in the park. The sun uses the same direction, 35 m receiver range and 2048 map. The constant receiver offset at this distance changes from about 98 to 8.4 mm, with additional angle and raster bias. More local occlusion, less atmospheric wash and a cooler shaded side improve separation. User shadow modes still override the scene profile.

For full reconstruction choose Balanced or Quality and restart. The five-metre near rule is measured from the nearest bound in camera depth for eligible static world models with index LODs. A thin object near a threshold can still change tiers abruptly. The game keeps its existing profile defaults.

The Tree Small 02 cook broadens connected leaf patches and removes minute islands on all three levels. Its 19 placements, two woody primitives, embedded images, source recipe and CC0 attribution are retained. The final GLB has 82,764 / 75,307 / 72,738 triangles and occupies 15,756,716 bytes, down from 20,135,804. Two deterministic replays of the pinned near input gave the same result. All 96 views passed the LOD gate. The minimum whole-tree silhouette IoU of 0.997825 compares the new levels against the new near mesh. Coverage deliberately changes from the previous release.

## Windows Vulkan replay

Use the AUR08 map 67f1bacd23fbb248d408f8cce97b4887e3c8f2bb09226634dbcbdcc31460e641 with 5,436 objects and route 84da6744d5660ceb7699021668a8239c805fe0af3f04e0d7a64abb00265145da. Only the tree size estimate changes in the catalog. Baseline 8c83e7eb2e302e762ed8d585b048ab9a0674ca604bddd1625d767b8057a051af, new 2cff3098c2f36d83577cb7db324fad087bed5520dc63444e04a557843009980b.

Release on RTX 3070 Ti, 1920 × 1080 mailbox with three images. Balanced renders the world at 1536 × 864 and Quality at native size. HDR, TAA, FXAA, solar and contact shadows, sky reflections, SSR, indirect lighting, bloom, 16× anisotropy, 1024 MiB texture budget. Private desktop, 720 warm-up frames, 11,009 intervals and four query-drain frames per timed run. Match GPU queries to the submission serial. North approach frames 1594 through 4817 inclusive. A-B, A-B, Quality, A-B. All Balanced intervals pooled per version, nearest-rank percentiles. Shared-machine file activity during the series makes isolated outliers less conclusive. Quality is a single diagnostic. These figures measure submitted game frames. The active monitor was not sampled.

| Metric | Baseline Balanced | New Balanced | New Quality |
| --- | ---: | ---: | ---: |
| Whole route, mean FPS | 242.04 | 268.07 | 231.26 |
| Whole route, p99 ms | 7.33 | 6.65 | 7.48 |
| North to park, mean FPS | 176.52 | 202.15 | 173.44 |
| North to park, p99 ms | 7.65 | 7.08 | 7.77 |
| North to park, percent within 6.06 ms | 54.83 | 89.08 | 60.24 |
| North to park, worst ms | 10.60 | 29.65 | 13.80 |
| North to park, GPU shadow median ms | 1.45 | 0.58 | 0.59 |
| North to park, CPU recording median ms | 2.01 | 1.95 | 1.92 |
| North to park, mean indirect calls | 1286 | 962 | 962 |

The new Balanced approach still had 11 of 9,672 intervals over 10 ms. The longest included 22.26 ms in CPU command recording. Outside the park the worst intervals were 718.80 ms in the baseline run and 252.64 ms in the new run. The latter spent 250.26 ms in presentation with a signaled graphics fence. They occurred during shared-machine activity and are included in the results. The cause of the stalls is unresolved.

All seven runs had zero texture budget rejections and zero material fallback frames. The nine image checkpoints, stationary jitter sequence and moving occluder control were captured separately. The mean absolute 8-bit luminance change across 16 stationary frames fell from 6.36 to 2.52 in the market leaf crop, and from 3.12 to 0.76 at the window. No green test silhouette remained on the first uncovered frame. Fine edges needed fresh samples to converge.

Remaining limits include the slowest approach frames and discrete LOD switches. The historical route intersects a building in the expanded district. Preserve the route for regression and add a separate walkable path when assessing future world changes. Next inspect world geometry cost at the busiest park locations before increasing shadow range.
