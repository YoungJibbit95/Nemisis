# Graphics · Mesh submission on Aurelia · 15 December 2026

RND18 moves both project pins to [NovaCore #161](https://github.com/YoungJibbit95/Novacore-Engine/pull/161)
at daeef38b9c97e8015f3d20dae6eec8bdc20bfe09. [Nemisis #177](https://github.com/YoungJibbit95/Nemisis/pull/177)
added two shared-index LODs each to the cypress and flowering myrtle.
The original meshes remain available. Medium and far cypresses have 7,992
and 7,056 triangles. Medium and far myrtles have 10,008 and 8,640.

In Graphics → World rendering select Balanced or Quality and restart.
The active HDR target requests GPU-generated mesh commands for the world,
directional shadows and the first-person layer. Coarse visibility, resource
binding and LOD selection remain on the CPU. Meshes with unreliable
animated bounds receive conservative visibility. Standard and
unsupported paths retain direct drawing. The renderer reuses a single
lookup string per scene and accounts for authored instances when reserving
draw storage. Missing resources remain per-instance misses.

On the fixed 2,531-object #176 scene with #177 foliage the initial
Balanced A/B isolated indirect submission before the CPU assembly change.
There were 11,009 intervals per run after 720 warm-up frames, 1920 × 1080
output, 1536 × 864 world, 1024 MiB image budget and a Windows RTX 3070 Ti.
Median / P99 intervals were 3.091 / 5.243 ms direct and 3.085 / 5.231 ms
indirect. This small difference does not establish a general speedup.
The GPU pass median increased from 2.276 to 2.473 ms. Five indirect
intervals exceeded 1000 / 165 ms. The longest lasted 11.289 ms, including
7.126 ms in Present with the graphics fence signaled on return.

For presentation diagnostics enable CPU profiling. NOVACORE_PRESENT_MODE=mailbox4
requests a fourth image on eligible mailbox surfaces. The default retains
the normal swapchain policy. Frame intervals cover application work and
scheduling as well as rendering. They do not measure display scan-out.
Use separate capture runs for pixel comparisons. With the new LODs and
the same settings, eight of nine cameras matched between direct and indirect
submission and the ninth changed by at most two channel levels in 63 pixels.
