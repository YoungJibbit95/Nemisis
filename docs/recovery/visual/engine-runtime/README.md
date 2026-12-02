# Nemisis runtime verification · 2 December 2026

The game and Studio select NovaCore `edba1e0b600d0e723979ce1e9c78156f219f0017`. The measures below use separate controlled workloads. The graphics runs used an RTX 3070 Ti and the character-controller replay used a Ryzen 9 5950X.

| Runtime change | Reference and result |
|---|---|
| Authored mesh LOD | The Nysa sample vault supplied all three index streams. At projected coverages of 350, 130 and 60 pixels the world and shadow passes drew 51,744, 15,522 and 6,204 indices respectively. The full-detail control drew 51,744 at all three distances. The 640 × 360 near images matched exactly. [NovaCore #104](https://github.com/YoungJibbit95/Novacore-Engine/pull/104) |
| Authored material response | Fixed day and night cameras showed the laboratory lamp retaining its authored base color. The replicated daytime baseline matched pixel for pixel. Four textured shader variants changed and the other 27 compiled modules matched their previous binaries. [Native lamp comparison and shader change](https://github.com/YoungJibbit95/Novacore-Engine/pull/105) |
| Procedural world-box culling | Four source boxes produced four color draws in the reference path and two with culling. Both paths drew three shadow casters, including one outside the camera. All 230,400 output pixels matched. The Dev Range's first frame recorded 42 of 45 box draws. [NovaCore #107](https://github.com/YoungJibbit95/Novacore-Engine/pull/107) |
| Character sweeps | Six Nysa approaches produced 988 movement queries against 363 colliders. The complete contact and pose traces were byte-identical. Median CPU time per query changed from 45.08 to 27.30 µs across 20 interleaved timing samples per revision using MSVC Release. Each sample averaged 2,964 sweeps. The 95th percentiles of those sample means were 63.12 and 29.70 µs. [NovaCore #109](https://github.com/YoungJibbit95/Novacore-Engine/pull/109) |

![Three distances in the native Nysa sample vault LOD probe](nysa-authored-lod.png)

The normal game `--map configs/maps/nysa-sample-bay.world.json --vulkan-smoke` reports the number of submitted box draws and mesh indices saved by LOD. In timed Facility and prototype runs, `--profile-no-frustum` disables the camera-space culling of both boxes and meshes for a control measurement.
