<p align="center">
  <img src="docs/branding/hero.svg" alt="Project Nemisis — Movement. Precision. Teamplay." width="1200">
</p>

<h1 align="center">Project Nemisis</h1>

<h3 align="center">A competitive arena FPS built from the ground up on NovaCore Engine.</h3>
<p align="center">
  Fast movement · Precise gunplay · Skill-based team combat
</p>

<p align="center">
  <a href="docs/01_GAMEPLAY_ARCHITECTURE.md"><img alt="Game: Arena FPS" src="https://img.shields.io/badge/Game-Arena%20FPS-0891b2?style=flat-square"></a>
  <a href="docs/00_MASTER_ROADMAP.md"><img alt="Target format: 6v6" src="https://img.shields.io/badge/Target-6v6-0e7490?style=flat-square"></a>
  <a href="https://github.com/YoungJibbit95/Novacore-Engine"><img alt="Powered by NovaCore" src="https://img.shields.io/badge/Engine-NovaCore-475569?style=flat-square"></a>
  <a href="docs/recovery/PROGRESS.md"><img alt="Development status: pre-release" src="https://img.shields.io/badge/Status-Pre--release-0891b2?style=flat-square"></a>
</p>
<p align="center">
  <a href="https://github.com/YoungJibbit95/Nemisis/commits/main/"><img alt="Last commit" src="https://img.shields.io/github/last-commit/YoungJibbit95/Nemisis/main?style=flat-square&amp;color=0891b2"></a>
  <a href="https://github.com/YoungJibbit95/Nemisis/issues"><img alt="Open issues" src="https://img.shields.io/github/issues/YoungJibbit95/Nemisis?style=flat-square&amp;color=0e7490"></a>
</p>

<p align="center">
  <a href="https://github.com/YoungJibbit95/Nemisis/stargazers"><img alt="Stars" src="https://img.shields.io/github/stars/YoungJibbit95/Nemisis?style=flat-square&amp;color=0891b2"></a>
  <a href="https://github.com/YoungJibbit95/Nemisis/forks"><img alt="Forks" src="https://img.shields.io/github/forks/YoungJibbit95/Nemisis?style=flat-square&amp;color=0891b2"></a>
  <a href="https://github.com/YoungJibbit95/Nemisis/pulls"><img alt="Open pull requests" src="https://img.shields.io/github/issues-pr/YoungJibbit95/Nemisis?style=flat-square&amp;color=0e7490"></a>
</p>

<p align="center">
  <a href="https://github.com/YoungJibbit95/Nemisis/actions/workflows/ci.yml"><img alt="Headless CI" src="https://github.com/YoungJibbit95/Nemisis/actions/workflows/ci.yml/badge.svg"></a>
  <a href="https://github.com/YoungJibbit95/Nemisis/actions/workflows/physics.yml"><img alt="Dev Range physics workflow" src="https://github.com/YoungJibbit95/Nemisis/actions/workflows/physics.yml/badge.svg"></a>
  <br><sub>Live workflow results · headless status does not certify GPU or visual acceptance</sub>
</p>

<br>

<p align="center">
  <a href="#the-game">Game</a> ·
  <a href="#development-preview">Preview</a> ·
  <a href="#getting-started">Playtest</a> ·
  <a href="#documentation">Docs</a> ·
  <a href="https://github.com/YoungJibbit95/Novacore-Engine">NovaCore Engine ↗</a>
</p>


<br>

<p align="center"><img src="docs/branding/focus.svg" alt="Design pillars: movement, gunplay, worlds and teamplay" width="1040"></p>

## Explore the project

<table>
  <tr>
    <td width="50%" valign="top"><h3>🚀 <a href="#getting-started">Build &amp; play</a></h3><p>Set up the pinned engine and launch the dev playtest.</p></td>
    <td width="50%" valign="top"><h3>🧱 <a href="docs/recovery/OUTER_FACILITY.md">Outer Facility</a></h3><p>Explore the relay yard and map validation notes.</p></td>
  </tr>
  <tr>
    <td width="50%" valign="top"><h3>📘 <a href="docs/">Developer documentation</a></h3><p>Browse game systems, art and implementation guides.</p></td>
    <td width="50%" valign="top"><h3>🧭 <a href="docs/recovery/ROADMAP.md">Active roadmap</a></h3><p>Milestones and acceptance criteria.</p></td>
  </tr>
</table>

<br>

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

## Development preview

<sub>ARCHIVED DEVELOPMENT CAPTURES · Not release visuals</sub>

<p align="center">
  <img src="docs/recovery/visual/private-match/menu.png" alt="Early Nemisis prototype menu with Outer Facility, Firing Range and Loadout options" width="1040">
  <br><sub>Archived development capture · prototype UI, not final artwork</sub>
</p>

The current developer sandbox includes the Firing Range, the Outer Facility training map, fixed-step player movement, weapon and shot telemetry, local gameplay UI, and asset loading through NovaCore. The integrated weapon/arms animation and rendering paths remain subject to visual acceptance.

<details>
<summary><strong>View archived Outer Facility prototype</strong></summary>

<br>
<p align="center">
  <img src="docs/recovery/visual/private-match/outer-facility.png" alt="Archived early Outer Facility greybox match capture with prototype geometry and HUD" width="1040">
  <br><sub>Development evidence · greybox world and match HUD, not a release screenshot</sub>
</p>

[Outer Facility design and validation notes](docs/recovery/OUTER_FACILITY.md)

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
