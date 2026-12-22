# UI roadmap

<p align="center"><img src="../branding/documentation.svg" alt="Project Nemisis technical documentation" width="1040"></p>

<sub>[Repository home](../../README.md) · [Documentation](../)</sub>

## Playable UI audit · 4 December 2026

The [Nemisis design references](design-references/README.md) pair seven visual concepts with an interaction and a runtime acceptance criterion for each screen.

The shipping frontend, training HUD and settings belong to `GameMenu` and
`GameApp`. The optional Component Gallery exercises the native RmlUi/FreeType
path. Studio has its own ImGui tools. NovaCore owns the ordered geometry packet,
GPU resources, upload and clipping. Keep screen state and game-specific
validation in Nemisis when moving a screen onto the shared renderer.

The source inventory began at game `9de295e`. The CPU benchmark landed on
game main at `c3190ff` and the gallery update at `0abb642`. The evidence below
identifies the separate gallery and settings revisions. The engine fix for empty fractional scissors landed at
`d8b80ef`; the game tracks its default and UI pins together. [CPU benchmark
#114](https://github.com/YoungJibbit95/Nemisis/pull/114) · [NovaCore scissor
#120](https://github.com/YoungJibbit95/Novacore-Engine/pull/120) · [Game pins
#119](https://github.com/YoungJibbit95/Nemisis/pull/119)

## Run the screens

From the repository root, use a configured Vulkan/SDL3 build and the engine
revision selected by the [UI pin](../../cmake/novacore-ui-revision.txt).
The `playtest-vulkan` preset enables RmlUi and FreeType. In CLion use the same
source root as the working directory. For the production flow open Settings
from the game menu. For the gallery, run the game with the explicit showcase
flag. [Build prerequisites and interactive checks](UI_DESIGN_SYSTEM.md)

```powershell
cmake --preset playtest-vulkan
cmake --build --preset playtest-vulkan --target nemisis_game nemisis_ui_showcase_tests
.\build\playtest-vulkan\nemisis_game.exe --ui-showcase --ui-size=1280x720
.\build\playtest-vulkan\nemisis_ui_showcase_tests.exe
.\build\playtest-vulkan\nemisis_ui_showcase_tests.exe --benchmark
```

Open the gallery’s Components, Typography and Input lab tabs. Verify focus
restoration after closing a modal and the Reduced motion toggle. Launch the
normal game without `--ui-showcase` to check a production setting, enter Dev
Range, and verify its gameplay effect. The safe-area candidate exposes an
80–100% slider with a live health/ammo anchor preview and persistence.
[Settings workflow #116](https://github.com/YoungJibbit95/Nemisis/pull/116) ·
[Before](https://github.com/YoungJibbit95/Nemisis/blob/952472fb25f563ae24a0fc14b3b6c6a3b64ac8e3/docs/ui/evidence/hud-safe-area-before.png) ·
[80%](https://github.com/YoungJibbit95/Nemisis/blob/952472fb25f563ae24a0fc14b3b6c6a3b64ac8e3/docs/ui/evidence/hud-safe-area-after.png) ·
[100%](https://github.com/YoungJibbit95/Nemisis/blob/952472fb25f563ae24a0fc14b3b6c6a3b64ac8e3/docs/ui/evidence/hud-safe-area-wide.png)

## Screen inventory and next acceptance

| Screen or path | Verified scope | Next observable check |
| --- | --- | --- |
| Main menu, Play and map selection | Game-owned screens, map catalog, keyboard, pointer and controller routing. | Preserve selection and focus on return from loading or Settings. |
| Direct connect, private match and lobby | Host and authoritative match paths exist. Some game-mode selectors are demonstrations. | Join, cancel and reconnect two real clients. Check version and connection failures. |
| Loading | Loading presentation and resource-readiness hooks exist. | Measure first-load time and verify progress against completed work. |
| Training and match HUD | Core health, ammo, reticle, weapon and training values use game state. Match state and redeploy feedback exist. | Compare two clients with server snapshots. Check HUD legibility during movement and safe-area scaling. Full scoreboard, spectator and results need separate evidence. |
| Pause, Settings and resume | The audited baseline returns from gameplay to the main menu. A complete pause round trip is a separate work package. | Restore focus, mouse capture and the same game state. Verify online simulation continues. |
| Settings | Existing sensitivity, HUD scale, camera-motion, hit feedback and bloom rows use the settings model. HUD safe-area calibration has separate evidence above. Aim assist can be stored; its gameplay effect remains unverified. | Exercise apply, restart and recovery. Verify output devices, graphics capability handling, display rollback and keybind conflicts per setting. |
| Loadout, Gunsmith and character | Loadout and six attachment slots expose stats. Character customization has fixed selection rows. | Use catalog IDs for saved variants; cancel stale preview loads and verify a separately rendered rotating model. |
| Account and profile | Local statistics are displayed. | Verify empty and populated data. Online accounts and progression need service ownership. |
| Debug, sandbox and Studio | Diagnostics and developer overlays exist. Studio has native asset and world panels. | Verify save/reload in Studio. An in-game spawner needs permission checks, confirmation and undo. |
| Component Gallery | Three RmlUi views exercise native focus, controls and modal routing. Components has Vulkan captures at 720p, 1080p, 1440p, [3440×1440](evidence/gallery-3440x1440.png) and [3840×2160](evidence/gallery-3840x2160.png). | Capture the other tabs and modal on current hardware. Check live resize, physical controllers and device changes. |

The revised Components page distinguishes selection with a cyan stripe,
keyboard focus with a light outline, and the primary action with a filled
button. The motion value has its own column. Matched captures with the same
CLion Debug executable reported 80 then 71 UI draws at each resolution. The
candidate checkout lacked optional Dev Range meshes; the gallery page uses UI
geometry and fonts. [Gallery workflow #115](https://github.com/YoungJibbit95/Nemisis/pull/115) ·
[720p before](https://github.com/YoungJibbit95/Nemisis/blob/3f2c4fef8b4e39fc3cb7ab8b723df16917708a79/docs/ui/evidence/gallery-controls-before-720p.png) ·
[720p after](https://github.com/YoungJibbit95/Nemisis/blob/3f2c4fef8b4e39fc3cb7ab8b723df16917708a79/docs/ui/evidence/gallery-controls-after-720p.png)

## Frame budget and measurements

The project’s 165 FPS target at native 1080p gives the **whole frame 6.06 ms**.
The following measured baselines can reveal regressions on equivalent hardware.
A binding CPU, GPU or memory allocation for production UI still needs agreement
against the full game workload.

| Gallery at 1920 × 1080 | CPU total p50 / p95 / p99, ms | GPU overlay p50 / p95 / p99, ms |
| --- | --- | --- |
| Components idle | 0.0348 / 0.0551 / 0.1111 | 0.045056 / 0.046080 / 0.047104 |
| Tab cycling | 0.0642 / 0.3443 / 0.5518 | 0.045056 / 0.052224 / 0.054272 |

Each Release CPU case on the Ryzen 9 5950X measures 300 frames after 60
warm-up frames. Total wall time covers input dispatch, update/layout and
geometry extraction. Tab cycling sends a pointer click every tenth frame.
Simulation advances at 60 Hz. Each size and workload starts a fresh gallery.
The benchmark runs idle and tab cycling at all five supported preview sizes.
The native input test clicks the Input lab tab and its checkbox at each size
and verifies the viewport dimensions on the resulting draw packet. Launch
`--ui-showcase --ui-size=3440x1440` or `--ui-showcase --ui-size=3840x2160`
to inspect the larger layouts. Each linked full-resolution capture is the
third framebuffer from its Vulkan smoke run.
The benchmark reports nearest-rank percentiles. The machine-readable results
include maxima for native commands, vertices and CPU-side atlas bytes.
[720p, 1080p and 1440p measurements](evidence/gallery-performance-20261204.csv)

The separate 1080p Vulkan measurement used the gallery assets from `3f2c4fe`,
an RTX 3070 Ti, driver 616.92 and mailbox presentation. Three runs per workload
yielded 900 matched submissions each. The GPU interval starts after postprocessing
and ends after the HUD render pass, including its closing work. CPU and GPU
samples came from separate runs. These results cover the gallery. Production
screens, offscreen previews, upload stalls, cold start and 4K GPU cost need their own
measurements before setting release thresholds.

For context, a separate Facility HUD trace at 1080p matched 9,086 submissions.
Its GPU interval from postprocessing through the HUD pass, including the legacy
overlay and native geometry, measured 0.0266 / 0.0266 / 0.0276 ms at p50 / p95 / p99.
The trace used a different scene and workload from the gallery.

## Capability and delivery gates

| Capability | Current maturity | Next release gate |
| --- | --- | --- |
| Ordered geometry, text and rectangular clips | Functional in the gallery. RmlUi uses real font metrics and atlas textures. NovaCore #120 addresses empty fractional scissors. | Test additional DPI factors, long translated text, fallback glyphs, RTL and assistive technology. |
| Layout, animation and input | Gallery flex layout, dp scaling, focus, reduced motion and keyboard/pointer/controller routing work. Production still has a separate canvas. | Migrate one real screen without losing focus, supported actions or existing settings. Test controller disconnect and global motion/text scaling. |
| Materials, resources and previews | Partial. Vertex gradients and font halo are visible. Frame slots retain texture sources. The gallery draws a transparent fallback surface. | Add a measured offscreen preview with cancellation. Bound atlas and texture residency, measure first upload, and verify capability-based blur and mask fallbacks. |
| Authoring | Prototype tooling. Developers edit RML and RCSS, and Studio supplies native panels. | Exercise asset hot reload and editing of layout, materials and animation through an actual game consumer. |

The seven design concepts cover the main menu, arena HUD, graphics settings,
loadout, entity spawner, frame inspector and material lab. Each has an interaction
contract and a proposed runtime acceptance test. Their displayed values and scenes
are design inputs. [Design references and contracts](https://github.com/YoungJibbit95/Nemisis/blob/8e8a3e96575d3d7eb5fbe82219fab17f21f8e09b/docs/ui/design-references/README.md) ·
[Design package #117](https://github.com/YoungJibbit95/Nemisis/pull/117)

## Historical spike · 18–19 October 2026

The first RmlUi/FreeType spike exercised the native gallery, focus and modal
routing at 720p. Its build records reported 34 passing game CPU
cases and five engine Vulkan test suites. One interactive frame reported
0.2369 ms for update/layout, 0.1502 ms for extraction, 76 draws and 1,966,080
atlas bytes. The smoke and profiler coverage in December supersede those early
limits. The original technology and font notices remain with the assets.
[Original showcase #28](https://github.com/YoungJibbit95/Nemisis/pull/28) ·
[Engine adapter #14](https://github.com/YoungJibbit95/Novacore-Engine/pull/14) ·
[Historical typography capture](evidence/typography-720p.png) ·
[Third-party notices](../../assets/ui/THIRD_PARTY_NOTICES.txt)
