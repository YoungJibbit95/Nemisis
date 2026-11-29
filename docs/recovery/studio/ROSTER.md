# Studio roster and handoffs

The user owns creative direction and product decisions. The primary agent owns task assignment, scheduling, the engine-to-game dependency sequence, independent review and local integration. The lead opens `studio-orchestration` and `orchestration-patterns` before assigning work. The capability pool has 39 native profiles. The project sets `agents.max_threads = 4` and `agents.max_depth = 1`. Budget the lead plus up to three simultaneous workers and serialize resource-intensive builds, Blender rendering and device runs.

## Opening the studio

The canonical native configuration lives in `Nemisis/.codex/` and the skills in `Nemisis/.agents/`. The shared workspace entries are directory links to those locations. PowerShell 7.2 or later can initialize or verify those links. Installation preserves any verified legacy copies under the workspace’s `.backup-pre-sync` and stops if a prospective migration encounters differing files.

From the shared workspace run the following commands.

```powershell
.\Nemisis\tools\studio_workspace.ps1 -Mode Install
.\Nemisis\tools\studio_workspace.ps1 -Mode Verify
```

Start a fresh session in the intended working directory. From the workspace use `.\Nemisis\tools\studio_workspace.ps1 -Mode Start`. From Nemisis use `.\tools\studio_workspace.ps1 -Mode Start`. From NovaCore use `..\Nemisis\tools\studio_workspace.ps1 -Mode Start`. The launcher selects the shared `.novacore-studio` root marker for that process. This retains the checkout’s own AGENTS rules while loading the shared project layer. Bare sessions in a child Git root can resolve a different project/trust boundary. Global trust and permissions are managed by the user.

Verification uses the installed binary’s strict configuration check and local `debug prompt-input` without submitting a model turn. It checks the names in the actual `spawn_agent` schema and the discovered skill catalog for each working directory. Existing chats can retain the tool catalog from session creation. A fresh studio session loads the current roster.

On 2026-11-27 the desktop binary `codex-cli 0.171.0-alpha.13.2` accepted the project configuration and reported 39 studio roles and 82 skills from the canonical path in all three working directories. The separate npm CLI is 0.167.0. The launcher prefers the desktop `codex.exe` on this host. All profiles inherit the session model. The catalog check exercises discovery and performs no production delegation.

## Skill assignments

Every assignee opens the listed `SKILL.md` files from the native catalog, applies the relevant procedures and records the actual commands, evidence and unresolved gates. The profile named in the final column independently checks the result, or the lead assigns another qualified reviewer who did not author the work. The lead makes the combined local integration and gated publication decisions under the owning checkout’s continuous delivery policy.

### Engine

| Native profile | Ownership | Required skills | Review handoff |
| --- | --- | --- | --- |
| `engine_architect` | NovaCore public interfaces, runtime architecture and headless compatibility. | `studio-orchestration`, `verification-loop` | `architecture_review` |
| `renderer_runtime` | Vulkan submission, geometry visibility, dynamic meshes and GPU resource lifetime. | `novacore-vulkan-rendering`, `novacore-rendering-performance` | `performance_qa` |
| `engine_lighting` | Reusable lighting, shadows, atmosphere and shader fallback paths. | `novacore-vulkan-rendering`, `lighting-lod-pipeline` | `visual_review` |
| `engine_kcc` | Capsule sweeps, contact resolution, supports, grounding and fixed-step mechanics. | `novacore-physics-kcc`, `physics-gameplay-patterns` | `gameplay_qa` |
| `animation_runtime` | Skeletal evaluation, glTF hierarchy, palette construction and runtime playback. | `novacore-animation-runtime`, `rigging-skinning-pipeline` | `architecture_review` |
| `network_transport` | Network primitives, socket lifetime, packet serialization and tick/sequence mechanics. | `novacore-networking`, `multiplayer-netcode-patterns` | `integration_review` |
| `engine_performance` | CPU/GPU frame cost, skinning uploads, memory residency and budget regressions. | `novacore-rendering-performance`, `memory-budgeting` | `performance_qa` |

### Gameplay

| Native profile | Ownership | Required skills | Review handoff |
| --- | --- | --- | --- |
| `gameplay_architect` | Game lifecycle, fixed-tick systems, input and deterministic feature integration. | `nemisis-gameplay-engineering`, `input-abstraction` | `architecture_review` |
| `traversal` | Game movement tuning and transitions for slide, wallrun, mantle and jump. | `nemisis-fps-movement`, `movement-map-validation`, `game-feel-design` | `gameplay_qa` |
| `gunplay_targets` | Fictional game weapon states, deterministic cadence, target rules and hit feedback. | `nemisis-gunplay`, `combat-design`, `game-feel-design` | `gameplay_qa` |
| `gameplay_animation` | First-person camera and viewmodel state integration, shared pose and interruption behavior. | `fps-viewmodel-animation`, `animation-state-patterns`, `game-feel-design` | `visual_review` |
| `simulation_netcode` | Authoritative hosted match lifecycle, prediction, snapshots and per-client presentation. | `nemisis-gameplay-engineering`, `novacore-networking`, `multiplayer-netcode-patterns` | `integration_review` |
| `bot_navigation` | Arena bot navigation, movement decisions and deterministic game AI. | `nemisis-gameplay-engineering`, `movement-map-validation` | `gameplay_qa` |

### Blender

| Native profile | Ownership | Required skills | Review handoff |
| --- | --- | --- | --- |
| `art_director` | Art direction, silhouette, materials, gameplay scale and reference approval. | `blender-high-quality-asset-production`, `visual-quality-review` | `asset_critic` |
| `character_artist` | Anatomy, clothing, armor layers, attachment construction and deformation topology. | `character-production`, `blender-high-quality-asset-production` | `asset_critic` |
| `hard_surface_artist` | Original modular machinery, fictional equipment, edge treatment, bevels and silhouette. | `blender-high-quality-asset-production`, `nemisis-asset-cooking` | `asset_critic` |
| `environment_art` | Modular architecture, landscape props and visual realization of approved routes. | `modular-environment-production`, `blender-high-quality-asset-production` | `asset_critic` |
| `material_artist` | Portable PBR resources, UVs, texture baking, trim sheets and material budgets. | `blender-high-quality-asset-production`, `materials-shading-pipeline` | `asset_critic` |
| `technical_artist` | Artist tooling, deformation diagnostics, portable material setup and content budgets. | `nemisis-asset-cooking`, `blender-high-quality-asset-production` | `architecture_review` |
| `technical_rigging` | Skeleton hierarchy, deform joints, skin weights, sockets and extreme-pose integrity. | `character-skeleton-rigging`, `rigging-skinning-pipeline` | `asset_critic` |
| `first_person_animator` | Authored first-person arms, grip, equipment clips and contact timing. | `fps-viewmodel-animation`, `3d-animation-pipeline` | `asset_critic` |
| `third_person_animator` | Authored third-person locomotion, aim offsets, transitions and remote presentation. | `third-person-character-animation`, `3d-animation-pipeline` | `asset_critic` |
| `blender_export` | Headless authoring, reproducible export/reimport and game asset registry integration. | `nemisis-asset-cooking`, `3d-asset-pipeline` | `integration_review` |

### Blender / review

| Native profile | Ownership | Required skills | Review handoff |
| --- | --- | --- | --- |
| `asset_critic` | Independent asset quality review of actual images, proportions, materials and deformation. | `visual-quality-review`, `character-production` | `integration_review` |

### Level design

| Native profile | Ownership | Required skills | Review handoff |
| --- | --- | --- | --- |
| `arena_layout` | Competitive arena topology, spawns, routes, timing, greybox and sightlines. | `fps-multiplayer-level-design`, `level-design` | `spatial_qa` |
| `traversal_routes` | Movement route envelope, links, vertical access and recovery routes. | `movement-map-validation`, `nemisis-fps-movement` | `spatial_qa` |
| `world_presentation` | Environment composition, landmarks, set dressing and gameplay readability. | `modular-environment-production`, `lighting-lod-pipeline`, `vfx-pipeline` | `visual_review` |
| `world_lighting` | Authored map lighting, atmospheric composition and actor visibility. | `novacore-vulkan-rendering`, `lighting-lod-pipeline` | `visual_review` |

### Level design / review

| Native profile | Ownership | Required skills | Review handoff |
| --- | --- | --- | --- |
| `spatial_qa` | Independent route, collision, spawn safety and accessibility validation. | `movement-map-validation`, `fps-multiplayer-level-design`, `playtest-analysis` | `integration_review` |

### UI and audio

| Native profile | Ownership | Required skills | Review handoff |
| --- | --- | --- | --- |
| `ui_ux` | Game interface design, navigation flows, typography, hierarchy and accessibility. | `game-ui-ux`, `ui-hud-patterns`, `input-abstraction` | `gameplay_qa` |
| `native_ui` | Native screens, RmlUi/FreeType integration, focus and state binding. | `game-ui-ux`, `ui-hud-patterns` | `gameplay_qa` |
| `hud_feedback` | HUD motion, hit confirmation, readable match state and reduced-motion behavior. | `game-ui-ux`, `ui-animation-pipeline`, `game-feel-design` | `visual_review` |
| `game_audio` | Game audio events, spatial presentation, feedback timing and mix behavior. | `audio-implementation`, `game-feel-design` | `gameplay_qa` |

### Independent QA

| Native profile | Ownership | Required skills | Review handoff |
| --- | --- | --- | --- |
| `architecture_review` | Independent technical correctness and ownership review across runtime and game code. | `verification-loop`, `studio-orchestration` | Integration lead |
| `gameplay_qa` | Gameplay regression, deterministic replay and real player-flow acceptance. | `qa-test-matrix`, `playtest-analysis`, `verification-loop` | Integration lead |
| `visual_review` | Independent in-game quality review of actual frames, motion and readability. | `visual-quality-review`, `verification-loop` | Integration lead |
| `performance_qa` | Independent reproducibility, frame-time distributions and resource-budget review. | `novacore-rendering-performance`, `performance-budgeting`, `memory-budgeting` | Integration lead |
| `security_review` | Defensive review of imported tools, untrusted content, dependencies and permissions. | `verification-loop`, `studio-orchestration` | Integration lead |
| `integration_review` | Independent verification of exact engine/game revisions, imports and end-to-end behavior. | `verification-loop`, `qa-test-matrix`, `studio-orchestration` | Integration lead |

## Additional skills by task

Use these specialist workflows when the assigned work reaches the indicated stage. The owner opens the selected skill file and its relevant references, applies the audited procedure, and records the result. External tools require the authorization recorded in the source audit and the active task. The project’s offline coordinate and import contracts govern runtime assets.

| Owner | Trigger | Skills |
| --- | --- | --- |
| `gameplay_animation` | Gameplay camera and viewmodel framing | `fps-camera-diagnostics` |
| `bot_navigation` | Steering, pathfinding or stuck-route analysis | `arena-bot-navigation` |
| `art_director` | Concept, reference and scene-scale approval | `studio-art-direction`, `blender-scene-setup` |
| `character_artist` | Original, rights-cleared reference modeling, sculpt and topology | `blender-sculpting`, `blender-image-to-3d`, `blender-retopology-uv` |
| `hard_surface_artist` | Machinery, modeling operations and reusable procedural geometry | `blender-hardsurface-modeling`, `blender-geometry-nodes` |
| `material_artist` | Portable shaders, baking and neutral lighting tests | `blender-pbr-materials`, `blender-texture-baking`, `blender-lighting-lookdev` |
| `technical_artist` | Blender API, mesh or node diagnostics, context and data faults | `blender-core-api`, `blender-core-runtime`, `blender-core-versions`, `blender-errors-context`, `blender-errors-data`, `blender-impl-mesh`, `blender-impl-nodes`, `blender-headless-geometry`, `blender-simulation` |
| `technical_rigging` | Deform skeleton, binding and stress poses | `blender-character-rigging` |
| `first_person_animator` | Action authoring and clip export | `blender-animation`, `blender-syntax-animation` |
| `third_person_animator` | Locomotion authoring and clip export | `blender-animation`, `blender-syntax-animation` |
| `blender_export` | Headless execution, reproducible exports and measured mesh optimization | `blender-core`, `blender-export-pipelines`, `blender-pipeline-automation`, `blender-game-optimization` |
| `asset_critic` | Independent Blender render, wireframe and deformation sheets | `blender-art-stage-review`, `blender-asset-qa`, `blender-rendering` |
| `arena_layout` | Arena encounter space and early blockout evaluation | `mattstruble-arena-design`, `omer-blockout-review` |
| `world_lighting` | Offline time-of-day comparison before runtime testing | `blender-time-of-day` |
| `spatial_qa` | Spatial layout and blocked route investigation | `spatial-layout-diagnostics` |
| `ui_ux` | Accessibility and input evaluation | `game-accessibility-validation` |
| `gameplay_qa` | Local crash diagnosis | `local-crash-triage` |
| `visual_review` | Native UI render and art inspection | `native-ui-art-review` |
| `performance_qa` | Match telemetry and sustained server or rendering lifetime | `match-telemetry-review`, `studio-soak-testing` |
