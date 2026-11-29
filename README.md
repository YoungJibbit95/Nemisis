# Nemisis

A 6v6 competitive arena shooter built on the **NovaCore Engine**. Fast-paced gameplay with advanced movement mechanics, precise gunplay, and skill-based combat.

<p align="center">
  <img src="https://img.shields.io/github/last-commit/YoungJibbit95/Nemisis?style=for-the-badge&color=8b5cf6" />
  <img src="https://img.shields.io/github/repo-size/YoungJibbit95/Nemisis?style=for-the-badge&color=6366f1" />
  <img src="https://img.shields.io/github/issues/YoungJibbit95/Nemisis?style=for-the-badge&color=ec4899" />
  <img src="https://komarev.com/ghpvc/?username=YoungJibbit95-Nemisis&label=repo%20views&color=8b5cf6&style=for-the-badge" />
</p>

## Overview

Nemisis is a ground-up game project targeting a commercial-ready competitive FPS experience with:

- 6v6 team-based gameplay
- Advanced movement system blending Titanfall, Apex-style flow, and BO-like TTK
- Precise gunplay and weapon balance
- Multiple game modes
- Custom networking architecture
- Cross-platform support (Windows/Linux first)

For server startup, map rotations, team sizes and the client join command, see
the [match hosting guide](docs/HOSTING.md).

## Project Structure

- `game/include/nemisis/` - Game-layer headers
- `game/src/` - Game implementation and executable entrypoint
- `configs/` - Game configuration files (modes, weapons, movement, input)
- `assets/` - Game assets (models, textures, animations)
- `tools/blender/` - Blender/Codex asset-agent automation
- `docs/` - Game design and implementation documentation

## Build Requirements

- NovaCore Engine (separate repository)
- C++23 compatible compiler
- CMake 3.27+
- Ninja

Visual Studio 2022 preset support is also available for no-dependency local bootstrapping.

## Build Instructions

The game resolves NovaCore from `NOVACORE_ENGINE_ROOT`, then `../Novacore-Engine`, then an installed `Novacore` CMake package.

### With full support:

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
```

`windows-msvc-debug` uses the Visual Studio generator and does not require Ninja or `VCPKG_ROOT`.

### Play Nemisis in CLion

Use the NovaCore revision in `cmake/novacore-revision.txt` in the sibling
`Novacore-Engine` checkout. The Ninja playtest preset builds an optimized game
with the Project rifle, hand IK, native UI and Jolt. Open this repository's
`CMakeLists.txt` in CLion. On Windows select **Nemisis - Latest Dev (Vulkan)**.
If CLion shows no eligible target, enable the `playtest-vulkan` Release profile
under **Settings → Build, Execution, Deployment → CMake** and apply the change.
Run builds `nemisis_latest_dev` and opens the main menu with the project root
as its working directory. Settings and loadout changes use `configs/user/nemisis_user.json`.

In **Play**, the first row starts at **Outer Facility**. With that row selected,
use Left/Right or click either half of the map plan to browse **Helion Station**,
**Kairon-9**, **Orison Prime**, **Nysa-3**, **Khepra**, **Boreas-17** and **Umbra Null**.
Press Enter or click the first row to deploy on the selected map. **Firing Range**
opens the training drills. **Settings** and **Loadout** are available from the
top tabs. Esc or controller B returns from those tabs to the selected map.
All seven maps can be explored solo. **Modes → Join local duel** uses the server's
map. The default is Outer Facility. Helion Station and Nysa-3 also support hosted duels.

The same launch from a terminal is

```powershell
cmake --preset playtest-vulkan
cmake --build --preset playtest-vulkan
./build/playtest-vulkan/nemisis_game.exe --game
```

Use `--game --outer-facility --profile-range=600` to profile the relay yard, or `--vulkan --dev-range --project-rifle-ready --material-textures --physics-props --profile-range=600` for the original firing range. Both record after 12 warm-up frames and exit. The facility profile runs a repeatable sprint, slide, jump and aimed burst sequence from the south gate. It reports distance traveled, shots and hits at shutdown.
Each `range_frame` CSV row contains the frame index, fixed ticks since the last
frame, total frame time, time before the frame callback, scene preparation time
and time spent in the renderer calls. Timings use wall-clock milliseconds and
include any waits.

### Full vcpkg/Ninja support:

```powershell
cmake --preset windows-ninja-vcpkg-debug
cmake --build --preset windows-ninja-vcpkg-debug
```

### Full vcpkg support without Ninja:

```powershell
cmake --preset windows-msvc-vcpkg-debug
cmake --build --preset windows-msvc-vcpkg-debug
```

### Sibling checkout fallback:

The reproducible recovery baseline uses `ci-headless-linux` (Ubuntu/Clang),
`ci-headless-windows` (Windows/MSVC), or `ci-headless` (local Ninja): configure,
build and run CTest with the same preset name. CI checks out the full NovaCore
commit in `cmake/novacore-revision.txt`; use that revision locally to reproduce it.
These presets validate from the source checkout without staging authoring assets.

The headless CTest presets explicitly exclude the `gpu` label. All three graphics
smokes remain registered and require an active Vulkan backend, loaded runtime data
and a successful process exit. With a graphical build and usable GPU run:

```text
ctest --test-dir build/windows-msvc-debug -C Debug -L gpu --output-on-failure
```

For a legacy no-deps build, use:

```text
ctest --test-dir build/local-debug-no-deps -LE gpu --output-on-failure
```

A headless run is not GPU validation. See
[recovery progress](docs/recovery/PROGRESS.md) before continuing.

```powershell
cmake --preset local-debug-no-deps
cmake --build --preset local-debug-no-deps
```

### Visual Studio no-deps fallback:

```powershell
cmake --preset windows-vs2022-no-deps
cmake --build --preset windows-vs2022-no-deps
```

## Documentation

See `docs/` for game design, mechanics, and implementation guides.

Start with:

- `docs/PROJECT_STATUS.md` for the current GitHub-visible progress log.
- `docs/15_PLAYABLE_DEV_SANDBOX.md` for the first playable developer sandbox, controls, telemetry, and current runtime limits.
- `docs/16_ASSET_PRODUCTION_PLAN.md` for Blender-to-glTF asset production and agent briefs.
- `docs/17_IDE_TOOLCHAIN_AND_BLENDER_RUNBOOK.md` for IDE setup, local run commands, and Blender CLI setup.

## Current Dev Sandbox

The first playable dev loop is wired through `nemisis_game`: NovaCore window input snapshots update Nemisis actions, the main menu can load the dev shooting range, fixed ticks simulate the local player entity, and dev telemetry logs movement, weapon, command queue, and shot trace data.

At the moment, local configure still requires either Ninja plus a visible C++ compiler in PATH, or Visual Studio 2022 Build Tools for the VS preset.

The game also loads `configs/assets/nemisis_assets.json` into a game asset catalog and queues dev-sandbox preload requests through NovaCore's asset streaming backbone.

For quick runtime checks, `nemisis_game --smoke-test` exits after a few frames and is registered as `nemisis_game_smoke` in CTest.

## Related Projects

- **NovaCore Engine**: https://github.com/YoungJibbit95/Novacore-Engine

## License

See LICENSE file for details.





