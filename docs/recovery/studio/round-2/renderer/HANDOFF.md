# R2-REN · directional shadow submission on Nysa

The RTX 3070 Ti submitted about 200,000 fewer directional-shadow indices per frame on the 1080p Nysa survey. Shadow-pass GPU time fell in each of three paired runs at both times of day. All ten captured frames matched the original playable Release and the isolated control pixel for pixel. The [station sheet](stations.jpg) shows the five views. The [measurement record](nysa-shadow-survey.json) retains every run's percentiles, binary identities and full-resolution RGB hashes.

| Metric | Day control | Day candidate | Night control | Night candidate |
| --- | ---: | ---: | ---: | ---: |
| Shadow mesh indices per frame, mean | 1,019,988 | 820,024 | 1,020,780 | 823,121 |
| Shadow draws per frame, mean, includes boxes | 74.89 | 91.56 | 76.89 | 93.56 |
| World mesh indices per frame, mean | 519,928 | 519,928 | 520,720 | 520,720 |
| Shadow GPU p50, ms | 0.07674 | 0.06405 | 0.07763 | 0.06630 |
| Shadow GPU p95, ms | 0.07974 | 0.06714 | 0.08048 | 0.06931 |
| Total reported GPU p50, ms | 0.54256 | 0.52832 | 0.54190 | 0.52744 |
| Application frame interval p95, ms | 2.1176 | 2.1645 | 2.0833 | 2.0523 |
| Intervals over 6.06 ms, all three runs | 5 | 5 | 6 | 6 |

Timing cells use the median of the three per-run percentiles. Individual day candidate application p95s ranged from 2.0060 to 3.0878 ms. The additional average 16.68 draws save 19.60% of submitted shadow indices by day and 19.36% by night. The evidence supports a GPU shadow-pass improvement on this route. Application frame times and other hardware require separate measurements.

## Measured change

The game extracts world meshes and their shadow flags into the public `RenderFrameInfo`. At upload, NovaCore constructs bounds over contiguous index ranges on qualifying large opaque static primitives. Previously the world pass used these ranges while any intersecting shadow caster submitted its entire selected index buffer. The new shadow pass checks intersecting full-detail primitives against the directional light's own local-space clip planes. A caster behind the viewer can still affect the shadow map. Rejected bookends and up to two large interior gaps trim the original index sequence. Selected geometry LODs and primitives without immutable range metadata take the existing complete-buffer path.

The range result lives on the recording stack. The underlying index buffer and vertex stream are still owned by the resident mesh. Dynamic vertices, primitive bounds and the shadow framebuffer use the existing current frame slot. The renderer waits for the slot fence before reuse and retains its existing deferred mesh destruction. No extra GPU buffer, image or descriptor is allocated. Counters report actual draw commands and mesh indices. Geometry-LOD savings remain separately attributable to the geometry LOD.

The game change adds a `render_shadow_indices,submission,count` row to the existing developer capture. GPU timestamps use the completed submission ID. The established `render_work` fields retain their layout. See [capture](../../../../../game/include/nemisis/dev/RenderWorkCapture.hpp), [backend](../../../../../../Novacore-Engine/engine/src/render/VulkanBackend.cpp), [draw recording](../../../../../../Novacore-Engine/engine/src/render/VulkanDirectionalShadowMap.cpp), [selection](../../../../../../Novacore-Engine/engine/src/render/SpatialIndexRanges.hpp) and [headless light-volume regression](../../../../../../Novacore-Engine/tests/directional_shadow_tests.cpp).

## Reproduction and review

The source bases are dirty Nemisis `e1d8801bb249bacb3afd0c8377d1bc08f4be481c` and dirty NovaCore `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`. The archived executable, per-file [fixture identities](../../../../../../recovery/studio-round-2/renderer/fixture-sha256.json), [31 shader identities](../../../../../../recovery/studio-round-2/renderer/shader-sha256.json) and native logs identify the actual inputs. Shaders resolve to the absolute directory recorded by the Release build. Their hashes agreed before and after measurement.

1. The original Release ran four timed routes and two SDK capture routes. Its GPU median shadow cost was about 0.077 ms with roughly 75–77 shadow draw calls per submission. Preserve this executable when rebuilding.
2. Build the paired tree with `cmake --build Nemisis/build/playtest-vulkan --target nemisis_game --parallel 4`. The [control builder](../../../../../../recovery/studio-round-2/renderer/build_control.py) relinks the same compiled inputs with one private shadow-range enable expression set to false. Both binaries read the same staged files. The game's global range switch affects the world pass too and would introduce another variable.
3. From the workspace, run `py -3 -B recovery/studio-round-2/renderer/measure.py` in a dedicated device window. The [script](../../../../../../recovery/studio-round-2/renderer/measure.py) starts each build with `--map=nysa --time=day --map-reference-run=survey --profile-size=1920x1080`, repeats with `--time=night`, alternates the order and compares all 480 camera records. Every run produced 468 wall intervals after warmup and 466 aligned GPU submissions. The Vulkan runtime was 1.4.350 with a 3-image mailbox swapchain. Ordinary runs excluded the screenshot layer.
4. The four additional screenshot runs requested frames 88, 184, 280, 376 and 472. These cover the lab gate, field leaves, field roots, salvage and field LOD station. Decode native 1920×1080 PPMs to RGB before hashing. The [full paired logs and two full-size example pairs](../../../../../../recovery/studio-round-2/renderer/paired) and the original day/night PPMs under the same recovery directory are available locally.
5. The MSVC headless engine build and `ctest --test-dir Novacore-Engine/build/windows-vs2022-no-deps-ci -C Debug --output-on-failure` passed 11/11. Headless coverage includes index ordering, shadow volume grazing and a caster behind the camera. The [CTest log](../../../../../../recovery/studio-round-2/renderer/engine-tests.log) and [Release build log](../../../../../../recovery/studio-round-2/renderer/game-build.log) are retained.

The renderer author applied the Vulkan, rendering performance, lighting LOD and verification procedures. Independent lead/performance sign-off owns the combined playable and additional platforms. This paired run covered one map, one GPU and ten still-image samples.

## Independent R2-WORLD tool review

The [review fixture](../../../../../../recovery/studio-round-2/renderer/lod_review.py) exercises the game team's shared prop cooker and the vault-compatible CLI. A 21:1 rigid bench with a freestanding end produced identical 72 / 48 / 24 triangle cooks through both entry points, with silhouette IoU 1.0 at all 16 sampled tier/view combinations. The standalone MSVC asset inspector loaded 216 / 144 / 72 indices. Removing the wide end dropped minimum IoU to 0.799691 and preserved the prior destination. An out-of-range recipe, duplicate near references and modified source metadata were rejected. Originally empty primitive extras passed. The independent review identified the latter two candidate validation gaps before repair. The canonical vault recook matched its shipped SHA-256 `25cc1da1cf1b23536defeefeb56004902ee74e1a8d97ef7206b8c6c55294d7a1`. See the [final fixture log](../../../../../../recovery/studio-round-2/renderer/lod-review/fixture-final.log) and [native loader output](../../../../../../recovery/studio-round-2/renderer/lod-review/native-bench.log).
