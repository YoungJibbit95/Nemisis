<p align="center"><img src="branding/documentation.svg" alt="Project Nemisis technical documentation" width="1040"></p>

<h1 align="center">Project Nemisis · Developer Hub</h1>

[Playtest handbook](wiki/Home.md) · [December update](PROJECT_STATUS.md)
<p align="center"><strong>Gameplay · Worlds · Art · Multiplayer · Playtesting</strong></p>
<p align="center">
  <a href="#start-here">Start here</a> ·
  <a href="#gameplay">Gameplay</a> ·
  <a href="#worlds-and-assets">Worlds &amp; assets</a> ·
  <a href="#multiplayer-and-validation">Multiplayer</a> ·
  <a href="#production">Production</a>
</p>

---

## Start here

| Document | Purpose |
| :--- | :--- |
| [Architecture and development plan](development/nexus/README.md) | Match milestones, gameplay ownership, dependencies and acceptance tests |
| 🚀 [IDE and toolchain](17_IDE_TOOLCHAIN_AND_BLENDER_RUNBOOK.md) | Configure and build the game with the correct engine checkout |
| 🎮 [Developer sandbox](15_PLAYABLE_DEV_SANDBOX.md) | Explore the playable range, movement and telemetry |
| 🖥️ [Match hosting](HOSTING.md) | Private matches, dedicated server and joining |
| 🧭 [Repository architecture](00_REPOSITORY_ARCHITECTURE.md) | Ownership and dependency boundaries |
| 📌 [Recovery progress](recovery/PROGRESS.md) | Verified work and limitations |
| 🗺️ [Active recovery roadmap](recovery/ROADMAP.md) | Current milestones and acceptance criteria |

> [!IMPORTANT]
> Nemisis is under active development. The public development guides and archived captures are not release documentation. The current recovery roadmap and progress record take precedence over older plans. Confirm the exact engine revision in [cmake/novacore-revision.txt](../cmake/novacore-revision.txt) before testing.

<br>

## Engine and game

<p align="center"><img src="branding/diagrams/gameplay.svg" alt="Input, simulation, game state, presentation" width="1040"></p>

```mermaid
flowchart LR
    E["NovaCore Engine"] --> P["Public engine API"]
    P --> G["Nemisis game"]
    A["Authored maps · art · configs"] --> G
    G --> M["Gameplay · HUD · matches"]
```

NovaCore owns reusable technology. Nemisis owns player behavior, weapons, game rules, maps, authored assets and game-specific presentation.

[Explore NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine) · [Engine architecture](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/01_ENGINE_ARCHITECTURE.md) · [World Editor guide](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/tools/world_editor/README.md)

## Gameplay

| Discipline | Design and implementation references |
| :--- | :--- |
| Movement | [Player movement](04_PLAYER_MOVEMENT.md) · [Input and controls](10_INPUT_CONTROLLER_MKB.md) |
| Combat | [Gunplay and weapons](06_GUNPLAY_WEAPONS.md) · [Utility and game modes](07_UTILITY_AND_GAMEMODES.md) |
| Characters | [Character animation](05_PLAYER_CHARACTER_ANIMATION.md) · [First-person recovery](recovery/FIRST_PERSON_RECOVERY.md) |
| Interface | [UI, menus and settings](11_UI_MENUS_SETTINGS.md) · [UI design system](ui/UI_DESIGN_SYSTEM.md) |
| Structure | [Gameplay architecture](01_GAMEPLAY_ARCHITECTURE.md) · [Game lore](22_NEMISIS_LORE.md) |

<br>

## Worlds and assets

[Authored World / Editor playtest candidate](AUTHORED_WORLD_PLAYTEST.md)

<p align="center">
  <img src="recovery/visual/private-match/outer-facility.png" alt="Archived Outer Facility greybox match capture" width="800">
  <br><sub>Archived Vulkan development capture; exact revisions are recorded in the hosting guide.</sub>
</p>

| Area | Reference |
| :--- | :--- |
| Level design | [Outer Facility](recovery/OUTER_FACILITY.md) · [Greybox phase plan](20_GREYBOX_PHASE_PLAN.md) |
| Asset authoring | [Asset production plan](16_ASSET_PRODUCTION_PLAN.md) · [Asset import readiness](ASSET_IMPORT_READINESS.md) |
| Coordinate conventions | [Canonical asset coordinate contract](recovery/ASSET_COORDINATE_CONTRACT.md) |
| Rigging evidence | [A1 field glove](art/a1-field-glove.md) · [M4 Armed Idle recovery](recovery/PHASE5_M4_ARMED_IDLE.md) |
| Prop production | [Vesper field cell](art/vesper-field-cell.md) |

## Multiplayer and validation

Start from the [hosting guide](HOSTING.md), then follow the exact-revision [recovery progress](recovery/PROGRESS.md) and [test audit](recovery/TEST_AUDIT.md). Distinguish headless tests, actual graphical backend runs, and interactive match acceptance. A successful compile does not establish playability, visual quality, or Internet production readiness.

```text
Game revision:
Pinned NovaCore revision:
Build preset and platform:
Backend and scenario:
Test evidence:
Known limitations:
```

## Production

- [Active recovery roadmap](recovery/ROADMAP.md) — bounded milestones and acceptance.
- [Project status](PROJECT_STATUS.md) — development records and historical milestones.
- [Master roadmap](00_MASTER_ROADMAP.md) — longer-term vision.
- [Project Kanban notes](19_PROJECT_KANBAN.md) — historical planning reference; check current issues and progress.
- [Agent working rules](../AGENTS.md) — ownership, validation and integration requirements.

<p align="center">
  <a href="../README.md">← Project home</a> ·
  <a href="https://github.com/YoungJibbit95/Nemisis/issues">Issues</a> ·
  <a href="https://github.com/YoungJibbit95/Nemisis/pulls">Pull requests</a>
</p>
