# Project Nemisis

A first-person arena shooter built around chained movement, precise gunplay and team matches.

[Playtest](#getting-started) · [Host a match](docs/HOSTING.md) · [Handbook](docs/wiki/Home.md) · [Nemisis Wiki](https://github.com/YoungJibbit95/Nemisis/wiki) · [NovaCore Wiki](https://github.com/YoungJibbit95/Novacore-Engine/wiki)

<a href="docs/screenshots/aurelia-loggia-ultra.png"><img src="docs/screenshots/aurelia-loggia-ultra.png" alt="The market stalls beneath the arches of the Aurelia loggia" width="100%"></a>

<sub><strong>Aurelia · Market loggia</strong> &nbsp; / &nbsp; Vulkan · Ultra · Native 1920 × 1080 · Temporal AA · 16× anisotropic filtering · 2048² sun shadows</sub>

<a href="https://github.com/YoungJibbit95/Nemisis/actions/workflows/ci.yml"><img alt="Headless CI" src="https://github.com/YoungJibbit95/Nemisis/actions/workflows/ci.yml/badge.svg"></a> <a href="https://github.com/YoungJibbit95/Nemisis/actions/workflows/physics.yml"><img alt="Dev Range physics workflow" src="https://github.com/YoungJibbit95/Nemisis/actions/workflows/physics.yml/badge.svg"></a>

## From the market to the lake

<table>
<tr><td width="50%"><a href="docs/screenshots/aurelia-market-ultra.png"><img src="docs/screenshots/aurelia-market-ultra.png" alt="A fruit cart between the plaster walls and limestone columns of the market" width="100%"></a></td><td width="50%"><a href="docs/screenshots/aurelia-bridge-ultra.png"><img src="docs/screenshots/aurelia-bridge-ultra.png" alt="Ironwork and lanterns on the bridge through Aurelia park" width="100%"></a></td></tr>
<tr><td>Mercato · 10:30</td><td>Park bridge · 15:30</td></tr>
</table>

The three scenes above use the in-engine survey camera with the HUD hidden. The 1536 MiB texture budget kept every visible material resident in these captures.

Follow the arcade past the stalls, then step out into the park. The pillars break up sightlines at the market. By the lake, reeds and willow branches frame a longer view across the water.

<table>
<tr><td width="50%"><a href="docs/screenshots/aurelia-lake.webp"><img src="docs/screenshots/aurelia-lake.webp" alt="Looking across the lake beneath a willow in Aurelia" width="100%"></a></td><td width="50%"><a href="docs/screenshots/studio-aurelia.png"><img src="docs/screenshots/studio-aurelia.png" alt="The market fountain and striped stalls in the NovaCore Studio viewport, with hierarchy and asset drawer" width="100%"></a></td></tr>
<tr><td><strong>In play</strong> · Lakeside path</td><td><strong>In Studio</strong> · Market square</td></tr>
</table>

[Explore Aurelia in Studio](docs/wiki/Aurelia-and-Studio.md) · [Launch the editor](docs/NOVACORE_STUDIO_LAUNCHER.md) · [First-person editing](docs/wiki/Movement-and-Weapons.md) · [Graphics & F2](docs/wiki/Graphics-and-Diagnostics.md)

## Nysa-3 · Sample Lab

<table>
<tr><td width="50%"><a href="docs/screenshots/nysa-lab.webp"><img src="docs/screenshots/nysa-lab.webp" alt="Approaching the Sample Lab with the M4 held at the ready" width="100%"></a></td><td width="50%"><a href="docs/screenshots/nysa-vesper.png"><img src="docs/screenshots/nysa-vesper.png" alt="Looking down the Vesper sights into the Sample Lab doorway" width="100%"></a></td></tr>
<tr><td><strong>M4 Service Rifle</strong> · Approach</td><td><strong>Vesper</strong> · Aiming down sights</td></tr>
</table>

**Play locally.** With Python 3.10+ and a matching game and server build, open [LocalMatch.cmd](LocalMatch.cmd) on Windows or [LocalMatch.app](LocalMatch.app) on macOS and choose **Host + play**. You can also join a running host from **Modes → Local Servers** in the game. The first launch downloads Electron once. See [hosting](docs/HOSTING.md) for setup and other connection methods.

## The game

**Project Nemisis** aims to deliver a fast, readable, competitive FPS where fluid movement, aim and team decisions matter. The long-term format is **6v6 arena combat**, with an advanced movement system, carefully tuned weapons and a server-authoritative multiplayer foundation. Windows and Linux are the first target platforms.

| Design pillar | Vision |
| :--- | :--- |
| 🏃 **Movement** | Responsive acceleration, air control, sprinting, sliding and traversal that reward mastery |
| 🎯 **Gunplay** | Precise input response, readable recoil, predictable feedback and carefully balanced time-to-kill |
| 🤝 **Teamplay** | Competitive arena layouts, coordinated routes, meaningful engagements and clear match objectives |
| 🎨 **Presentation** | Cohesive environments, expressive first- and third-person animation, responsive UI and strong visual readability |
| 🌐 **Multiplayer** | Fixed-tick gameplay and authoritative combat, using NovaCore's networking foundation |

> [!IMPORTANT]
> Nemisis is a development project, not a released competitive game. The immediate milestone is a verified, complete server-authoritative **two-player match**. The full 6v6 format and broader feature set are long-term targets. See the [active roadmap](docs/recovery/ROADMAP.md) and [recovery progress](docs/recovery/PROGRESS.md).


<br>

<details>
<summary>Earlier menu and Outer Facility prototype</summary>

[Prototype menu](docs/recovery/visual/private-match/menu.png) · [Outer Facility match](docs/recovery/visual/private-match/outer-facility.png) · [Level notes](docs/recovery/OUTER_FACILITY.md)

</details>

<details>
<summary><strong>Art, rigging and animation development</strong></summary>

<br>

| Asset development | Evidence |
| :--- | :--- |
| A1 field glove and grip poses | [Asset / rig documentation](docs/art/a1-field-glove.md) · [Reload surfaces](docs/art/a1-field-glove/native-reload-surfaces.jpg) |
| Vesper field cell | [Asset documentation](docs/art/vesper-field-cell.md) · [Camera-state reference](docs/art/vesper-field-cell/four-states.jpg) |

These records describe specific development checkpoints and may require runtime integration beyond the current main branch. They are not final-game feature claims.

</details>


<br>

## Getting started

### 1 · Prepare the workspace

Nemisis uses NovaCore as a separate dependency. For a fresh local checkout, keep both repositories side by side:

```text
workspace/
├── Novacore-Engine/
└── Nemisis/
```

```powershell
git clone https://github.com/YoungJibbit95/Novacore-Engine.git
git clone https://github.com/YoungJibbit95/Nemisis.git
cd Nemisis
git -C ../Novacore-Engine checkout --detach (Get-Content cmake/novacore-revision.txt).Trim()
```

> [!NOTE]
> Use the exact engine revision in [`cmake/novacore-revision.txt`](cmake/novacore-revision.txt) for reproducibility. The checkout command above is intended for a fresh engine checkout; preserve any existing local work. CMake resolves the engine from `NOVACORE_ENGINE_ROOT`, then `../Novacore-Engine`, then an installed `Novacore` package.

**Requirements:** NovaCore, C++23 compiler, CMake 3.27+, and Ninja for the Ninja presets. Visual Studio 2022 presets are also available. A graphical playtest requires the appropriate Vulkan/SDL3 dependencies and a usable GPU.

### 2 · Launch the developer playtest (Windows)

The optimized Vulkan playtest preset includes the Project rifle, hand IK, native UI and Jolt.

```powershell
cmake --preset playtest-vulkan
cmake --build --preset playtest-vulkan
cd build/playtest-vulkan
./nemisis_game.exe --game
```

| In the main menu | What to try |
| :--- | :--- |
| **Play → Outer Facility** | Explore the relay yard and clear its three targets |
| **Firing Range** | Training drills and weapon feedback |
| **Settings / Loadout** | Inspect available configuration between runs |

Escape returns to the menu.

<details>
<summary><strong>CLion · recommended developer run configuration</strong></summary>

<br>

Enable the `playtest-vulkan` Release profile in **Settings → Build, Execution, Deployment → CMake** and apply the change. Select **Nemisis - Latest Dev (Vulkan)**. This builds the preset-specific `nemisis_latest_dev` target and launches `nemisis_game`.

See the [IDE and Blender runbook](docs/17_IDE_TOOLCHAIN_AND_BLENDER_RUNBOOK.md) for toolchain setup.

</details>

<details>
<summary><strong>Alternative build presets · Visual Studio, vcpkg, Linux and headless</strong></summary>

<br>

| Environment | Configure / build preset |
| :--- | :--- |
| Visual Studio 2022 | `windows-msvc-debug` |
| Ninja + vcpkg | `windows-ninja-vcpkg-debug` |
| Visual Studio + vcpkg | `windows-msvc-vcpkg-debug` |
| Visual Studio, no dependencies | `windows-vs2022-no-deps` |
| Local Ninja, no dependencies | `local-debug-no-deps` |
| Linux / Clang | `linux-clang-debug` |
| Linux / Clang + vcpkg | `linux-clang-vcpkg-debug` |

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
```

`windows-msvc-debug` uses the Visual Studio generator without Ninja or `VCPKG_ROOT`. Replace the preset name in both commands to select another configuration. See [CMakePresets.json](CMakePresets.json).

</details>

<details>
<summary><strong>Profiling and smoke-test commands</strong></summary>

<br>

Append `--outer-facility --profile-range=600` to the normal `--game` launch for the repeatable relay-yard profile. The original range profiling flags are:

```powershell
./nemisis_game.exe --vulkan --dev-range --project-rifle-ready --material-textures --physics-props --profile-range=600
```

Both profiles record after 12 warm-up frames and exit. The facility profile exercises sprint, slide, jump and aimed bursts and reports distance, shots and hits. Each `range_frame` CSV row includes the frame index, fixed ticks, frame time, pre-callback time, scene preparation and renderer call time. Wall-clock timings include waits.

`nemisis_game --smoke-test` performs a short runtime check and is registered in CTest as `nemisis_game_smoke`.

</details>

### Hosting & multiplayer

The [match hosting guide](docs/HOSTING.md) documents server startup, map rotations, team sizes and the client join command. Follow the [two-player acceptance criteria](docs/recovery/ROADMAP.md#two-player-match-acceptance) for the current milestone rather than assuming full multiplayer release readiness.


<br>

## Validation

Use the pinned NovaCore revision and matching `ci-headless-linux`, `ci-headless-windows` or local `ci-headless` configure/build/test presets. For example:

```bash
cmake --preset ci-headless-linux
cmake --build --preset ci-headless-linux
ctest --preset ci-headless-linux
```

The headless presets exclude the explicit `gpu` label and validate from the source checkout without staging authoring assets.

<details>
<summary><strong>Graphical acceptance and legacy no-dependency tests</strong></summary>

<br>

Run registered GPU smokes on a graphical Windows build with a usable Vulkan backend and loaded runtime data:

```text
ctest --test-dir build/windows-msvc-debug -C Debug -L gpu --output-on-failure
```

For a legacy local no-dependency build:

```text
ctest --test-dir build/local-debug-no-deps -LE gpu --output-on-failure
```

A headless run is not GPU validation. Successful builds alone do not certify visual quality or multiplayer readiness.

</details>


<br>

## Project structure

| Location | Purpose |
| :--- | :--- |
| [`game/include/nemisis/`](game/include/nemisis) · [`game/src/`](game/src) | Game-layer API, implementation and executable |
| [`configs/`](configs) | Game modes, weapons, movement, inputs and asset configuration |
| [`assets/`](assets) | Game models, textures, rigs, animations and content |
| [`tools/blender/`](tools/blender) · [`tools/assets/`](tools/assets) | Authoring, cooking and asset validation |
| [`tests/`](tests) | Gameplay and integration validation |
| [`docs/`](docs) | Game design, development and acceptance records |


<br>

## Documentation

| Start here | Explore |
| :--- | :--- |
| [Recovery progress](docs/recovery/PROGRESS.md) | [Active recovery roadmap](docs/recovery/ROADMAP.md) |
| [Project status / historical milestones](docs/PROJECT_STATUS.md) | [Gameplay architecture](docs/01_GAMEPLAY_ARCHITECTURE.md) |
| [Player movement](docs/04_PLAYER_MOVEMENT.md) | [Gunplay and weapons](docs/06_GUNPLAY_WEAPONS.md) |
| [Animation](docs/05_PLAYER_CHARACTER_ANIMATION.md) | [UI, menus and settings](docs/11_UI_MENUS_SETTINGS.md) |
| [Developer sandbox](docs/15_PLAYABLE_DEV_SANDBOX.md) | [Outer Facility](docs/recovery/OUTER_FACILITY.md) |
| [Asset production](docs/16_ASSET_PRODUCTION_PLAN.md) | [IDE and Blender runbook](docs/17_IDE_TOOLCHAIN_AND_BLENDER_RUNBOOK.md) |
| [Match hosting](docs/HOSTING.md) | [Game lore](docs/22_NEMISIS_LORE.md) |


<br>

## Project ecosystem

<table>
  <tr>
    <td width="50%" align="center">
      <h3>NovaCore Engine</h3>
      <p>Reusable C++23/Vulkan engine technology.</p>
      <a href="https://github.com/YoungJibbit95/Novacore-Engine"><strong>Explore the engine ↗</strong></a>
    </td>
    <td width="50%" align="center">
      <h3>Project Nemisis</h3>
      <p>Gameplay, maps, authored content and presentation.</p>
      <strong>You are here</strong>
    </td>
  </tr>
</table>

**Licensing:** [Project rights and third-party notices](LICENSE.md). Nemisis is public for development transparency; no additional open-source license is granted for original game content, code or branding.

---

<p align="center">
  <strong>PROJECT NEMISIS</strong><br>
  <sub>Movement. Precision. Teamplay.</sub><br><br>
  <a href="https://github.com/YoungJibbit95/Nemisis/issues">Issues</a> ·
  <a href="https://github.com/YoungJibbit95/Nemisis/pulls">Pull requests</a> ·
  <a href="https://github.com/YoungJibbit95/Nemisis/commits/main/">Development activity</a>
</p>
