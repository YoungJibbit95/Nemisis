# Graphics · RND19 · 16 December 2026

Both consumer pins use [NovaCore #163](https://github.com/YoungJibbit95/Novacore-Engine/pull/163) at 2ca9c6124764eed8376573932f6e23de84d0671a. This change only configures the renderer. It does not change content, geometry, shadow settings, render scale, the default video profile or the presentation policy.

## Use and safeguards

Choose Balanced or Quality under World rendering and restart. The active HDR target requests compatible consecutive world and directional-shadow mesh draws in batches. The GPU compacts visible commands in order where indirect count is supported. With mesh frustum culling enabled, the CPU builds a conservative 128 × 64 depth hierarchy from verified opaque boxes in this frame, and the GPU tests mesh coverage. Disabling mesh frustum culling also disables that occlusion test. Unsupported features fall back independently. Standard retains the original path.

## Fixed camera comparison

The measured game baseline is 1cbab126678d7e1d1d6a9f19d5c2bbe7c3f8e43d with NovaCore 577a7c8fc665923858d297922f2ab2e4a51bce7e. The candidate uses this video policy and the reviewed engine tree at 6df837f272afecca47ac0c320dbc7adf62ce2131, identical to the merged engine tree. Measurements use the frozen 4,027-object world 5065bcf04992cb06034beda022205644b007a450fddba12fb217a76913bf004c, catalog 67a35ebb446565801809bc46baeafc4ad19cee91be4ee8b5c605e7c33078c1ef and camera route 84da6744d5660ceb7699021668a8239c805fe0af3f04e0d7a64abb00265145da. Do not extrapolate these figures to the larger AUR08 map.

Windows Release, RTX 3070 Ti, 1920 × 1080 mailbox output, three images, HDR, TAA, sky reflections, SSR, indirect lighting, GTAO, sun and contact shadows at 2048, 16× anisotropy, 1024 MiB material image budget. Balanced uses a 1536 × 864 world. The native camera replay has 720 warm-up frames, 11,009 intervals and four query-drain frames. Match GPU results by submission serial. Pair order A-B, B-A, A-B, with a separate native-resolution Quality run before the last pair. Pool all intervals per variant and report nearest-rank percentiles. North to park covers indices 1594 through 4817 inclusive.

| Metric | Baseline Balanced | New Balanced | New Quality |
| --- | ---: | ---: | ---: |
| Whole route, mean FPS | 237.53 | 255.81 | 207.94 |
| Whole route, p99 ms | 7.087 | 7.124 | 9.727 |
| North to park, mean FPS | 177.14 | 186.93 | 156.89 |
| North to park, p99 ms | 7.987 | 7.557 | 9.909 |
| North to park, intervals within 1000/165 ms | 69.44% | 68.47% | 41.78% |
| North to park, CPU recording p50 ms | 2.720 | 1.568 | 1.643 |
| North to park, GPU pass sum p99 ms | 6.193 | 6.301 | 7.438 |
| North to park, mean indirect calls | 2214.1 | 1129.7 | 1133.7 |

The baseline issues one call per indirect command. The new Balanced runs removed 244.2 commands per park frame on average, including 239.7 occlusion rejects. No budget rejects or material fallback frames. The northbound park approach still misses a sustained 165 FPS floor. Record time improved more than end-to-end time. The share meeting the budget fell slightly despite higher average throughput. The profile does not guarantee 300 FPS.

## Image checks and presentation

The separate synchronization-validation fixture hid and revealed geometry with identical optimized and reference captures in all 16 frames. In the nine full-resolution game views, two matched exactly. The largest channel change was 9/255. At the pavilion 122 of 2,073,600 pixels changed by at most 2/255. No visual parity claim for other camera paths.

The single desktop run with Vulkan presentation timing returned 11,734 rows including warm-up and drain, one swapchain and no query errors. In the 11,009 measured submissions, 5,674 distinct first-pixel timestamps, eight duplicates and 5,327 entries without timestamps yielded 111.82 unique timestamps per second. On the park approach the application averaged 164.98 FPS in this run. There were 1,599 distinct timestamps (81.83/s), six duplicates and 1,619 unknown. The p99 gap was 24.24 ms. CPU acquire p99 was 6.88 ms versus 0.75 ms in present. None of the 672 focus samples confirmed the game as foreground. These data describe driver events only. Unknown timestamps cannot establish dropped frames. No display settings changed.

In two additional private presentation-timing probes of 5,000 intervals on the same frozen map, moving from three to four mailbox images reduced park acquire p99 from 6.72 to 6.55 ms. The longest interval across that test increased from 23.84 to 33.84 ms. This single diagnostic pair does not support a default change.

## Separate larger-world integration check

AUR08 7f819e60fbb293f12e01e83af640b6f13fe740e3 plus the reviewed FP09 tree and this tuning, world 67f1bacd23fbb248d408f8cce97b4887e3c8f2bb09226634dbcbdcc31460e641, 5,436 objects. One matched Balanced pair with the same executable toggled only multi-draw, compaction and Hi-Z off then on. Both runs include the engine transform optimization. The park results were 163.58 to 171.94 FPS, 11.40 to 9.12 ms p99, 48.60 to 55.27 percent within budget, 2.31 to 2.00 ms median CPU recording and 2897.76 to 1285.54 mean indirect calls. The GPU pass sum p99 moved from 6.56 to 6.37 ms. The longest single park interval rose from 17.82 to 18.05 ms. The entire route averaged 228.04 to 240.73 FPS. Independent renderer and profile reviews, Release tests for tuning and authored worlds, the game smoke and Studio loading 5,436 objects and 412 catalog entries passed. These private-desktop intervals are separate from the six-run comparison and do not measure display refresh. No rejected textures or fallback frames.
