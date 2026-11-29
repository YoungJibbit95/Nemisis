# R3-RENDER · Vulkan residency for animated observers

Eleven independently animated operators on the RTX 3070 Ti used **76,319,200 bytes** of compute skinning buffers after the change, down from **139,084,000 bytes**. The saving was **62,764,800 bytes (59.86 MiB, 45.1%) per process** for this roster. Both Release executables submitted the same geometry through fifty frames. All six pairs of native 1920 × 1080 captures had identical RGB pixels. [Results and frame identities](../../../../../recovery/studio-round-3/renderer/results.json) · [Eleven operators at frame 17](../../../../../recovery/studio-round-3/renderer/native-17.png)

## Measured workload

Round 2's Nysa survey had already reduced median shadow-pass time from 0.07674 to 0.06405 ms by day and from 0.07763 to 0.06630 ms by night. Round 3's Helion multiplayer workload exposed a separate limit. Six simultaneous graphical clients peaked at 6,947 MiB of device usage. Seven reached 7,587 MiB and left 431 MiB free. The client log recorded eleven remote mesh registrations with seven primitives, 78,456 vertices and 325,746 indices apiece. The same immutable glTF model entered each registration. [Nysa survey](../round-2/renderer/HANDOFF.md) · [Helion memory budget and tick costs](network.md) · [Seven-client mesh uploads](../../../../../recovery/studio-round-3/network/seven-clean/client.log)

The probe used the real imported observer, the game's skeletal animator with independent walk and idle phases, the public mesh-resource API, production shaders and the complete Vulkan graphics backend. The camera looked along +Z from (0, 1.15, −4.2) m with vertical FOV 60°, yaw, pitch and roll zero. Six actors stood in the nearer row and five in the rear row. Material sampling and directional shadows were enabled. Both executables used the same game objects, fixture object, input GLB (SHA-256 `0b6a2836ca940decaab83fe685cbf378ca9d2a649a1a601ef282fb032f9c61ba`), Vulkan 1.4.350 and mailbox presentation. The checked-in measurement field covers Vulkan's reported memory requirements for skinning input, output and palette buffers. System-wide device-memory usage and simultaneous match timing have separate samplers. [Fixture source](../../../../../recovery/studio-round-3/renderer/residency_probe.cpp) · [Binary and source identities](../../../../../recovery/studio-round-3/renderer/sha256.json)

| Frame and event | Accepted palettes | Control bytes | Candidate bytes | Compute dispatches | World draws / indices |
| --- | ---: | ---: | ---: | ---: | ---: |
| 5 · first operator | 1 | 12,644,000 | 12,644,000 | 7 | 7 / 325,746 |
| 17 · eleven operators | 11 | 139,084,000 | 76,319,200 | 77 | 77 / 3,583,206 |
| 18 · short palette and CPU update for first operator | 10 | 139,084,000 | 76,319,200 | 70 | 77 / 3,583,206 |
| 21 · first handle released, command retirement pending | 10 | 139,084,000 | 76,319,200 | 70 | 70 / 3,257,460 |
| 24 · first handle's private buffers retired | 10 | 126,440,000 | 69,951,680 | 70 | 70 / 3,257,460 |
| 37 · independent source with identical IDs and changed positions | 11 | 139,084,000 | 82,595,680 | 77 | 77 / 3,583,206 |
| 39 · all handles released in reverse order | 0 | 139,084,000 | 82,595,680 | 0 | 0 / 0 |
| 42 · final retirement | 0 | 0 | 0 | 0 | 0 / 0 |

Frame 17 also dispatched 863,016 skinned vertices and drew 77 directional shadow casters in each executable. The first observed GPU palette submissions for newly registered handles were rejected while base residency was pending in both variants. Frame 18 deliberately submitted one matrix for the first resident actor, then used the same solved pose through the CPU vertex path. At frame 19 all eleven actors resumed GPU deformation. The unchanged opaque-factor fallback for glTF material 3 appeared in both runs. [Control log](../../../../../recovery/studio-round-3/renderer/control-probe.log) · [Candidate log](../../../../../recovery/studio-round-3/renderer/candidate-probe.log) · [Headless CPU fallback](../../../../../recovery/studio-round-3/renderer/headless.log)

## Ownership and failure handling

The game registers separate generation-checked dynamic handles backed by one shared immutable mesh. Match extraction attaches each visible observer's root and LOD height to its own world draw. The game camera cone retains the existing two-metre reach allowance. Dynamic skinned geometry keeps its per-actor vertex buffers and existing conservative visibility rules. [Game registration and extraction](../../../../game/src/net/GameAppMatch.cpp) · [Public renderer](../../../../../Novacore-Engine/engine/src/render/Renderer.cpp)

The Vulkan backend now looks up a read-only compute input by the address of its immutable source primitive. An aliasing shared pointer retains the mesh that contains that primitive. Each input includes the baked positions, normals, both UV sets, joint indices and weights. A separately allocated mesh with matching asset or primitive IDs receives its own upload. Descriptor pools, both frame-slot palettes, both output buffers and CPU-update state remain per handle. Each accepted allocation charges Vulkan's exact requirement once against the existing 192 MiB device budget on this card. New allocations subtract both currently charged bytes and pending private bytes. The upload failure branch destroys the temporary descriptor pool and all acquired references and outputs. This run exercised palette rejection and CPU fallback. Forced device allocation failure was reviewed in source. [Backend](../../../../../Novacore-Engine/engine/src/render/VulkanBackend.cpp) · [Compute input packing](../../../../../Novacore-Engine/engine/src/render/GpuSkinningData.hpp)

Resource creation, update and release occur on the renderer thread. A released mesh enters deferred destruction for the two in-flight frame slots plus one submission. The backend checks retirement after waiting on the frame fence. Each retired actor destroys its descriptors before dropping its bind-stream references. The last reference removes the weak lookup and frees the shared Vulkan allocation. Shutdown waits for the device and drains active and deferred owners before destroying the device. [Observed retirement sequence](../../../../../recovery/studio-round-3/renderer/results.json)

## Reproduction and review

The author applied the Vulkan rendering, rendering performance and memory budgeting procedures. The baseline checkouts were dirty NovaCore `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56` and Nemisis `e1d8801bb249bacb3afd0c8377d1bc08f4be481c`. The private build takes flags and linked objects from the playable Release. The retained byte-exact original backend and current candidate are compiled separately. The renderer reviewer can reproduce the pair from the shared workspace with the commands below. The integration lead owns independent sign-off and the final concurrent match measurement. GPU performance on other hardware remains unmeasured. [Control source](../../../../../recovery/studio-round-3/renderer/control-VulkanBackend.cpp) · [Build procedure](../../../../../recovery/studio-round-3/renderer/private_build.py) · [Device assertions and pixel comparison](../../../../../recovery/studio-round-3/renderer/measure.py)

~~~powershell
python recovery/studio-round-3/renderer/private_build.py engine probe game
python recovery/studio-round-3/renderer/measure.py
& recovery/studio-round-3/renderer/bin/candidate-probe.exe Nemisis/build/playtest-vulkan/project-fps-candidate/observer_ready.glb headless
~~~

## R3-CAPTURE · A1 handling film

The opt-in Vulkan recorder wrote all 270 native 1920 × 1080 A1 frames in 8.03 seconds including startup and shutdown. Over the same Nysa handling ticks 60–89, median/p95 submission intervals were 275.15/311.80 ms with the LunarG screenshot layer, 2.99/3.82 ms with the native recorder and 1.26/2.40 ms with recording disabled. The SDK run requested 32 images. The native recorder wrote all 270 to a pre-reserved NVMe file. All 269 post-startup native capture intervals had p99 158.14 ms and a maximum of 1,224.66 ms at tick 191. Seventeen of those intervals exceeded 16.67 ms. All measurements used a separate non-input Windows desktop. Its audits reported zero foreground violations. The combined playable and film are under independent integration review. [Full capture handoff, lifetime, limits and reproduction](capture.md) · [Per-tick timings](../../../../../recovery/studio-round-3/capture/reserved.json) · [Private desktop audit](../../../../../recovery/studio-round-3/capture/reserved-desktop.json)

The SDK and engine decoded these four simultaneously recorded frames to identical 1920 × 1080 RGB images. The maximum differing-pixel count was zero. [Same-submission comparison](../../../../../recovery/studio-round-3/capture/same-submit.json)

| Zero-based submission | SHA-256 of native and SDK RGB |
| ---: | --- |
| 0 | `1351bc7d0aa9b15f4eb4151f656a8b1230a53e3c41caed7e82cb549fa7bb22a4` |
| 82 | `b666455c664e27c97380908220b20093e6e9cd06951cc144eb0ae470c2ab06ff` |
| 88 | `a0244b141fb128c6f88aefbd962380729a91647df1508fa8b2483e00166f7deb` |
| 269 | `6bdc22466bd144a1b0e891750933ea3ad1c02b627086c9e601785add926c48fc` |
