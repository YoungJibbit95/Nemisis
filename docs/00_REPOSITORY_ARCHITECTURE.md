# 00 Repository Architecture

<p align="center"><img src="branding/documentation.svg" alt="Project Nemisis technical documentation" width="1040"></p>

<sub>[Repository home](../README.md) · [Documentation](./)</sub>

<p align="center"><img src="branding/diagrams/gameplay.svg" alt="Conceptual gameplay flow; see the detailed technical text below" width="1040"></p>

Nemisis is the game repository. It owns game-specific code, assets, tuning, movement identity, weapons, utility, modes, HUD/menu design, and player-facing behavior. It consumes NovaCore as an external engine dependency.

## Boundaries

The [game architecture plan](development/nexus/README.md) assigns gameplay,
world, networking and Studio integration work to the owning systems. Each
package links to its direct prerequisites and the relevant acceptance notes.

- `game/include/nemisis`: public game-layer headers used inside this repository.
- `game/src`: Nemisis game implementation and executable entrypoint.
- `configs`: game tuning for movement, weapons, input, and modes.
- `assets`: game-owned meshes, materials, animation, audio, maps, and UI art.
- `docs`: game design and implementation plans.

Nemisis must not fork or copy NovaCore engine internals. Shared runtime improvements go to `YoungJibbit95/Novacore-Engine` first, then Nemisis consumes them.

## Code Quality Rules

- Keep `main.cpp` thin; put game behavior in named systems/classes.
- Keep game rules data-driven where tuning speed matters.
- Keep movement, weapons, utility, and modes separated by subsystem.
- Prefer clear component/data boundaries over inheritance-heavy actor code.
- Do not put dedicated server runtime defaults in this repo.

## Authored worlds and editor integration

- `game/include/nemisis/world`, `game/src/world`: runtime adapter for authored
  documents, game-owned catalog resolution, spawn and map validation.
- `configs/maps`: game-owned world content.
- `tests/world`: authored-world runtime contracts and build registration.
- `tools/Launch-WorldEditor.ps1`: stable project entry point for the optional
  NovaCore editor. Its build is isolated from the existing playable release.

Editor UI, editing state, persistence format and renderer access live in NovaCore;
Nemisis consumes only public engine APIs. The runtime never depends on an editor
executable, and editor tooling never implements game collision or gameplay policy.

## Build Rules

Nemisis resolves NovaCore in this order:

1. `NOVACORE_ENGINE_ROOT` CMake cache path.
2. Sibling checkout at `../Novacore-Engine`.
3. Installed CMake package `Novacore`.

The linked engine target is always `Novacore::Engine`.

## Push Rule

Large game work should be committed and pushed to `YoungJibbit95/Nemisis` after each meaningful milestone. Engine changes must be pushed to NovaCore first.

