# Studio integration baseline · 2026-11-27

## Working copies and protection

The playable Release uses the local NovaCore sibling. Both repositories had uncommitted development when production started. Rebuilding from either HEAD or the recorded engine pin alone does not reproduce that executable. The shared directory contains the studio launcher entries and an empty Git marker. Git status, remotes and revision IDs below refer to the two actual Git checkouts.

| Repository | Local base and starting inventory | Remote and open integration history |
| --- | --- | --- |
| Nemisis | `foundation/latest-dev` at `e1d8801bb249bacb3afd0c8377d1bc08f4be481c`. 100 tracked files changed, 1,416 untracked files, 28 worktrees, 58 local branches. | Upstream main `c4eecc581deda1f8d03c2127c161f97dbe8eee07`. Changes from #41–47 are represented in #48. #49 builds on that work and targets main. Draft #50 targets the foundation branch, with head `e309db90e14eb380fe60d292fc59e1eac8780e86`. Of the files compared with #50, 10 matched and 27 differed locally. |
| NovaCore | Detached `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`. 52 tracked files changed, 24 untracked files, 15 worktrees, 34 local branches. | Upstream main `50eb84408f6c8e8401ff37967aee8561f419cf36`. #29–31 feed #32, followed by the #33 IPv4 transport work. The game records pin `413f73997f6f498a6793fb999a104bd39f49c515`. Of the #33 files compared, three matched and two differed locally. |

The lead kept the existing checkouts and used separate cook, build and evidence directories for competing versions. The pre-production Git-listed input manifests are under `../../../../recovery/studio-source-audit-20261127`. Their SHA-256 values are `68c90c1d5b2c5f710f333c0a3672241c26793aa009ab81280ca83940a136cb61` for Nemisis and `615da9a9501a189f138d898b341e433569d23a8cfbc9715220b1988ffdc7a1f1` for NovaCore. Per-file paths and digests permit checking the actual local inputs. The initial Nysa client, registry, affected map inputs and core are backed up under `world-02/before` in the same evidence directory. The [world handoff](world-02/HANDOFF.md) identifies the binary used for image comparisons.

## Tools and startup

| Component | Verified local configuration |
| --- | --- |
| Playable client | `build/playtest-vulkan/nemisis_game.exe`, CMake Release, CLion 2026.1.4 MinGW GCC 13.1.0, SDL3, Vulkan, Jolt, RmlUi, FreeType, Ozz. Local server `nemisis_match_server.exe`. Launch from the staged binary directory. |
| Workstation | Windows, Ryzen 5 5500, RTX 3070 Ti 8 GiB, driver 616.92. Vulkan SDK 1.4.350.0. |
| Standalone engine | CMake 4.3.3, MSVC 19.44.35228, Debug dependency-light test build. Ninja 1.12.0 and LLVM 22.1.7 available. |
| Authoring | Portable Blender 5.1.0 `adfe2921d5f3`, embedded Python 3.13.9, host Python 3.13.16. The validated path is `recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/blender.exe` under the shared workspace. |
| Studio | Desktop Codex `0.171.0-alpha.13.2` with strict configuration and actual discovery from three roots. npm CLI `0.167.0` is separately installed. The launcher applies a process-local project root marker. [Roles, skills and native startup](ROSTER.md) |

The starting client SHA-256 was `40724067c3304c55587d5059176b34c7ad50a22a3fd0421f432e421cf9a3fe38`, server `c713a49ea19ad6cdfca81d89dc478224a22ca4b144a7e86da710bf73ca452076`. Before the production changes, the game passed all 54 non-GPU tests in 104.85 s and all seven GPU tests in 39.62 s. NovaCore passed all 11 standalone CTests in 8.40 s. See `baseline-*.log` beside the input manifests.

## Rendering and character audit

Three complete local Helion 6v6 TDM runs used one native 1920 × 1080 Vulkan client, eleven headless clients and a dedicated server. The profile requested automatic GPU skinning and presentation. Actual presentation was mailbox. The route and combat inputs came from `tools/profile_match.py`. Host ticks 0–119 were warmup, ticks 120–479 the measurement, and tick 600 the match end. The [raw report](../../../../recovery/studio-source-audit-20261127/helion-6v6/summary.json) records per-run commands, resolved device, binary and staged content hashes, pass timings, skinning and submitted vertices.

| Run | Frames | Frame interval p50 / p95 / p99, ms | GPU timed passes p99, ms | CPU work p99, ms | Remote pose p99, ms | Server tick p99, ms |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| 1 | 4,562 | 1.1717 / 2.1374 / 2.4052 | 1.0275 | 2.3428 | 0.4689 | 1.2 |
| 2 | 4,458 | 1.2180 / 2.1812 / 2.5182 | 1.2622 | 2.4687 | 0.4759 | 1.2 |
| 3 | 4,734 | 1.1191 / 2.1405 / 2.4757 | 1.0192 | 2.3655 | 0.4634 | 1.5 |

All 13,754 sampled render-loop start-to-start intervals were below the 6.06 ms frame budget. GPU time covers the timestamped passes. Display scanout, whole-process RAM and whole-device VRAM were unmeasured. Each run reported 71 resident texture images and 593,925,120 resident texture bytes. The last material reports recorded 217/24, 185/31 and 216/27 textured/fallback draws. These results establish a baseline for the measured Release. Twelve graphical clients and network impairment require separate runs.

The new optional standalone `novacore_asset_inspect` exercises the public importer. The original Project operator mesh has 78,456 vertices, 108,582 triangles, seven primitives, 937 nodes, 706 skin joints and four clips. Evaluated skeletons include additional hierarchy nodes, and the armed assembly can add more. Keep the historical 709-joint report qualified by asset and evaluation stage. The current renderer already has compute skinning and projected-height index LOD support. Retain the Project skeleton pending a measured deformation or performance problem. [Importer usage](../../../../Novacore-Engine/tools/README.md)

## Production evidence

The [deployed identities](release-identity.json) give final runtime binaries, staged gameplay assets and content hashes for both working copies. The release-input JSON manifests beside the original snapshots cover the same Git-listed build-input directories. All original input paths are accounted for. The final asset readiness scan reported 25 game-ready assets, 94 ready with notes and four needing manual work. Both the A1 arms and Nysa vault passed without issues. The four existing manual items retain their original review status.

The original NET-01 captures, matched world pictures, performance baseline and successive A1 prototypes each identify their own executable. The final staged build has also run the A1 landing route, all three Nysa levels of detail and both Nysa light states. The Blender map opener imported the complete Nysa scene and the placed canonical vault in a fresh background process. A separate core cook reproduced the map descriptor, core GLB and metadata exactly.

Final combined validation passed all 61 Nemisis Release CTests in 126.49 seconds, including seven GPU-labeled tests. All 11 standalone NovaCore MSVC Debug CTests passed in 6.35 seconds. A fresh two-Vulkan-client duel on the final Release agreed across all 22 terminal fields at tick 600. The final run observed elimination at tick 446 and respawn at 536. The discovery probe again found 39 roles and 82 canonical skills in each launch root. [Game CTest log](../../../../recovery/studio-source-audit-20261127/release-game-full.log) · [Engine CTest log](../../../../recovery/studio-source-audit-20261127/final-engine-cpu.log) · [Final graphical duel and hashes](../../../../recovery/studio-source-audit-20261127/net-01/final-release/summary.json)

The [production board](BOARD.md) records combined acceptance and remaining gates. [Source disposition and licenses 1–5](AUDIT-01-05.md), [sources 6–10](AUDIT-06-10.md), the [independent setup checks](SETUP-REVIEW.md) and the [visual critique](VISUAL-REVIEW.md) cover separate parts of the release decision.
