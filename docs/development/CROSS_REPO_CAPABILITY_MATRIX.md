# Cross-Repository Capability Matrix

Truth audit date: 2026-07-11  
NovaCore baseline: `dbdfc38d092e018952ead43d9cb669333ebf70bc`  
Nemisis baseline: `6b0f411eab1a717656adfd7f70f10e2f76a5dcbf`

Only production code and current validation evidence determine status. Design documents without an exercised implementation remain `planned` or `partial`.

## Engineering and boundaries

### Repository dependency boundary

- Capability: reusable engine/game ownership and one-way dependency
- Owner repository: NovaCore API boundary; Nemisis consumer
- Status: `verified`
- Implemented files: `Novacore-Engine/engine/include/novacore`, `Nemisis/CMakeLists.txt`, Nemisis public NovaCore includes
- Tests: both repositories configure/build; repository scan found no Nemisis include or content dependency in NovaCore production/test trees
- Runtime validation: NovaCore sandbox and Nemisis executable link/run through `Novacore::Engine`
- Known limitations: server/game simulation ownership is not yet separated into the future shared Nemisis simulation library
- Dependencies: CMake sibling checkout or installed `Novacore::Engine`
- Next acceptance criterion: keep the boundary green when shared simulation and dedicated-server targets are introduced

### Engineering control plane

- Capability: durable roadmap, capability matrix, work ledger, budgets, ADRs, CI, sanitizers, benchmarks
- Owner repository: both; cross-repository ledger lives in Nemisis
- Status: `partial`
- Implemented files: both `CMakeLists.txt`/`CMakePresets.json`, both `.github/workflows/ci.yml`, NovaCore `benchmarks/performance_benchmarks.cpp`, Nemisis `tests/game_benchmark_spine.cpp`, and the durable development documents
- Tests: current warnings-as-errors NovaCore 6/6, NovaCore MSVC ASan 6/6, Nemisis dependency-light 37/37, and visible Nemisis 40/40 pass
- Runtime validation: required-Vulkan negative startup proves exact exit code 12; live RTX 3070 Ti Vulkan Dev Range and menu-flow content smokes assert the active backend and pass
- Known limitations: remote Windows/Linux CI and Linux ASan/UBSan remain `implemented-unverified`; animation/pose and authoritative server-tick benchmarks are not implemented; the old stale-cache build observation is excluded from performance baselines
- Dependencies: stable dependency-light presets and fail-closed startup semantics
- Next acceptance criterion: add animation/pose benchmark coverage, then observe the coordinated-ref workflows on Windows/Linux and retain sanitizer/benchmark artifacts without conflating them with live GPU evidence

### Nemisis production library boundary

- Capability: `nemisis_game_lib` separate from executable entry point
- Owner repository: Nemisis
- Status: `verified`
- Implemented files: `Nemisis/CMakeLists.txt`; static `nemisis_game_lib` with alias `Nemisis::Game`, executable-only `game/src/main.cpp`
- Tests: all 37 dependency-light tests link the production library and pass
- Runtime validation: headless, negative-required-Vulkan, live Vulkan, Dev Range, and menu-flow executable paths all pass through the same linked production objects
- Known limitations: the future renderer-independent authoritative simulation boundary still has to be extracted inside Nemisis during Epic 3
- Dependencies: NovaCore public `Novacore::Engine` target only
- Next acceptance criterion: extract shared deterministic simulation behind client/listen/dedicated adapters without regressing this target boundary

## NovaCore

### Core runtime and fixed step

- Capability: application loop, fixed-step accumulator, time, config, logging, filesystem
- Owner repository: NovaCore
- Status: `verified`
- Implemented files: `engine/src/core`, `engine/src/io`, matching public headers
- Tests: `novacore_smoke_tests`; `fixed_step_clock` sandbox
- Runtime validation: sandbox and bounded dedicated-server process completed
- Known limitations: no production job scheduler, frame allocator, crash telemetry, or long soak gate
- Dependencies: standard C++23 runtime
- Next acceptance criterion: benchmark/soak gates with allocation and p50/p95/p99 telemetry

### ECS foundation

- Capability: entity generations, liveness, component attach/remove/query
- Owner repository: NovaCore
- Status: `partial`
- Implemented files: `engine/include/novacore/ecs`, `engine/src/ecs/World.cpp`
- Tests: ECS smoke coverage and `ecs_lifecycle` sandbox scenario
- Runtime validation: sandbox entity lifecycle completed
- Known limitations: unordered-map storage, immediate structural mutation/destruction, no views/archetypes/scheduler/hierarchy/replication metadata
- Dependencies: core identifiers and deterministic tick policy
- Next acceptance criterion: deferred command buffer plus view iteration benchmark without changing public entity identity

### Platform and input

- Capability: window/input snapshots, retained edges, mouse/controller actions, headless fallback
- Owner repository: NovaCore
- Status: `verified`
- Implemented files: `engine/src/platform`, public `platform` headers
- Tests: NovaCore smoke plus Nemisis input/command tests
- Runtime validation: visible Nemisis and headless NovaCore paths exercised in baseline
- Known limitations: cursor policy, raw-input options, controller curve tooling, platform matrix beyond current Windows run
- Dependencies: optional SDL3
- Next acceptance criterion: Linux visible-platform CI/runtime smoke and explicit cursor/raw-input contract tests

### Vulkan renderer foundation

- Capability: Vulkan device/swapchain, shaders, world mesh/box/line/UI/sky/contact-shadow/viewmodel paths, resource lifetime
- Owner repository: NovaCore
- Status: `partial`
- Implemented files: `engine/src/render/Renderer.cpp`, `VulkanBackend.cpp`, `VulkanRuntime.cpp`, `shaders/vulkan`
- Tests: renderer data/resource smoke tests; Vulkan compile gate; Nemisis render-scene tests
- Runtime validation: fail-closed negative tests pass; the clean live RTX 3070 Ti Dev Range and menu-flow smokes assert `vulkan-world` and pass through real content for 72.98 seconds total
- Known limitations: no standalone engine draw/readback oracle; descriptors/textures/culling/GPU skinning/profiler remain absent or partial; live evidence is local hardware evidence, not portable CI evidence
- Dependencies: SDL3, Vulkan loader/SDK, compiled shaders, game presentation data
- Next acceptance criterion: add validation labels/readback or capture evidence plus resize/recreate stress while beginning Epic-2 texture/material residency

### Texture/material residency

- Capability: decoded images, samplers, descriptors, PBR material instances, dependency-aware residency
- Owner repository: NovaCore
- Status: `partial`
- Implemented files: glTF material factors/UV import, renderer fallback factors, generated Nemisis texture assets
- Tests: glTF material parsing and deterministic texture generator checks
- Runtime validation: UV/factor shading is visible through the descriptor-free mesh path
- Known limitations: PNG/glTF image upload, descriptor-backed sampling, material instance cache, eviction, dependency graph, hot reload are absent
- Dependencies: asset streaming and Vulkan resource lifetime
- Next acceptance criterion: one cooked base-color/normal/metal-rough asset becomes resident and renders through a validated descriptor material

### Asset registry and streaming foundation

- Capability: manifest, registry, stable ids, prioritized/coalesced requests, GLB CPU data, renderer handles
- Owner repository: NovaCore
- Status: `partial`
- Implemented files: `engine/src/assets`, public asset headers, Nemisis catalog/bindings
- Tests: NovaCore smoke/import tests and Nemisis catalog/binding tests
- Runtime validation: current Nemisis asset set imports and registers in Dev Range smokes
- Known limitations: no cooker, true async IO, dependency resolver, zone residency/eviction, reference-counted cross-zone ownership, or production hot reload
- Dependencies: filesystem, glTF parser, renderer upload queue
- Next acceptance criterion: cooked dependency graph with bounded async request lifecycle and unload/reload integration test

### glTF mesh, skin, and animation import

- Capability: strict GLB/text glTF parse, node hierarchy/TRS, mesh/material/skin/joints/weights/animation channels
- Owner repository: NovaCore
- Status: `verified` as a foundation
- Implemented files: `engine/src/assets/GltfDocument.cpp`, `GltfAnimationBridge.cpp`
- Tests: `novacore_gltf_animation_import_tests`, `novacore_animation_runtime_tests`, cooked Nemisis skeletal asset test
- Runtime validation: A1 body/arms animate and CPU-skin in Nemisis
- Known limitations: cubic spline is sampled linearly; complex matrix-only helper transforms can lose information when collapsed to TRS; production retarget data remains incomplete
- Dependencies: animation runtime and valid cooked GLB data
- Next acceptance criterion: bound malformed/import-fuzz cases and define matrix/cubic-spline policy before production retarget profiles expand

### Generic animation runtime

- Capability: skeleton/pose validation, clip sampling, crossfade, masks/layers, root motion, sockets, CPU skinning
- Owner repository: NovaCore
- Status: `verified`
- Implemented files: `engine/src/animation`, `engine/src/assets/GltfAnimationBridge.cpp`
- Tests: dedicated runtime/import tests and Nemisis cooked character test
- Runtime validation: live A1 dynamic skeletal resources update in the Dev Range
- Known limitations: CPU skinning is transitional; no retarget solver, inverse-kinematics layer, animation graph asset, GPU palette, or pose-hitbox extraction helper
- Dependencies: glTF import and game-owned semantic state
- Next acceptance criterion: add retarget/pose-hitbox helpers and an animation state/pose benchmark, then retain CPU evaluation as the Epic-2 GPU parity oracle

### Semantic skeleton contract binding

- Capability: versioned semantic roles, accepted aliases, hierarchy and socket-parent validation
- Owner repository: NovaCore generic binder; Nemisis contract data
- Status: `verified`
- Implemented files: NovaCore public `Skeleton.hpp`/`Skeleton.cpp` plus Nemisis `PlayerRigContract.hpp` and `PlayerSkeletalAnimator.cpp`
- Tests: aliases, ambiguity, cycles, parentless root, required/optional dependency validity, direct parents, socket joint/provenance, real A1 body/arms binding, and unparented required-socket rejection
- Runtime validation: current A1 third-person and first-person assets initialize only through versioned profiles and publish exact authored/fallback coverage
- Known limitations: current A1 bones still resolve through visible legacy aliases; the contract does not retarget transforms or author missing clips
- Dependencies: valid imported skeleton and game-owned profile
- Next acceptance criterion: migrate Blender generators to canonical v1 names and add explicit retarget profiles for non-A1 production characters

### KCC and physics foundation

- Capability: static colliders, capsule/multi-contact sweeps, slopes, steps, snap, moving supports, mantle probes, deterministic diagnostics
- Owner repository: NovaCore technology; Nemisis tuning/integration
- Status: `partial`
- Implemented files: `engine/src/physics`, Nemisis `GreyboxCollision` and movement systems
- Tests: `novacore_physics_kcc_tests`, movement replay, greybox collision, sandbox moving-support scenario
- Runtime validation: Dev Range movement and seven sandbox scenarios passed baseline
- Known limitations: no general triangle collision, dynamic rigid bodies, moving-platform rotation, server replay validation, or broadphase scaling proof
- Dependencies: fixed tick, surface metadata, future shared simulation
- Next acceptance criterion: capsule-vs-triangle fixture and authoritative replay validation under recorded command history

### Packet and replication primitives

- Capability: bounded readers/writers, envelopes/checksum, sequence/ack ledger, snapshots/deltas/baselines, interpolation/reconciliation plans
- Owner repository: NovaCore
- Status: `verified` as primitives
- Implemented files: `engine/src/net`, public net headers
- Tests: `novacore_netcode_tests`, Nemisis command/snapshot/prediction tests, loopback sandbox
- Runtime validation: local loopback command/snapshot path runs inside Nemisis
- Known limitations: configured maximum payload/snapshot limits are much larger than production MTU budgets; checksum is not authentication
- Dependencies: future UDP/session/relevance policy
- Next acceptance criterion: MTU-oriented command/snapshot limits plus packet simulator and fuzz gates

### Live UDP, sessions, and security

- Capability: UDP transport, challenge/session proof, replay/rate/timeout controls, reliable events, loss/jitter/reorder simulation
- Owner repository: NovaCore
- Status: `planned`
- Implemented files: only client/server/loopback state primitives exist
- Tests: no two-process UDP test
- Runtime validation: none
- Known limitations: all production connection/security requirements remain open
- Dependencies: bounded protocol and authoritative shared simulation
- Next acceptance criterion: two-process challenge/session handshake with strict MTU and timeout cleanup

### Dedicated server runtime

- Capability: headless process and authoritative server world
- Owner repository: NovaCore host technology plus future Nemisis simulation
- Status: `partial`
- Implemented files: `server/src/main.cpp`, `engine/src/net/Server.cpp`
- Tests: dependency-light server builds and runs 120 frames
- Runtime validation: startup/tick-count/shutdown only
- Known limitations: server tick only increments a counter; no sessions, map/ECS/gameplay/physics/commands/snapshots; structural renderer independence is not yet proven by target composition
- Dependencies: Epic 3 shared Nemisis simulation and Epic 4 sessions
- Next acceptance criterion: headless target test proves no window/renderer startup and runs the same Nemisis simulation fixture as a client/listen host

## Nemisis

### Fixed-tick gameplay input and movement

- Capability: buffered input commands, deterministic movement, sprint/slide/jump/double-jump/wallrun/mantle/crouch and presentation cues
- Owner repository: Nemisis tuning and systems; NovaCore KCC
- Status: `partial`
- Implemented files: `game/src/input`, `game/src/movement`, `game/src/dev/GreyboxCollision.cpp`
- Tests: input command, replay, settings, collision, camera, sandbox tests
- Runtime validation: playable Dev Range baseline
- Known limitations: no shared authoritative simulation, prediction replay integration, triangle world, remote player, or server correction
- Dependencies: NovaCore KCC and future Epic 3/4
- Next acceptance criterion: identical movement replay through client, listen, and dedicated simulation adapters

### Weapons, hitscan, health, and Dev Range drills

- Capability: data-driven prototype weapons/attachments, recoil/ADS/reload/spread, traces, health, multi-lane timed drills, TTK/recoil scoring
- Owner repository: Nemisis
- Status: `partial`
- Implemented files: `game/src/weapons`, `game/src/dev/DevRangeSession.cpp`, `DevTargetRange.cpp`, `player/PlayerHealth.cpp`
- Tests: weapon simulation/shot/metrics/attachments, target/session/sandbox/render tests
- Runtime validation: Dev Range smoke and gameplay path
- Known limitations: local process decides hits/damage; no server event, rewind, respawn/match lifecycle, shotgun production path, audio/VFX polish
- Dependencies: Epic 3 authority and Epic 4 rewind/networking
- Next acceptance criterion: damage/death/respawn execute through shared authoritative hit events with deterministic tests

### Procedural animation state

- Capability: deterministic locomotion/combat/traversal state, phases, events, additive cues, semantic pose output
- Owner repository: Nemisis
- Status: `verified` as procedural state foundation
- Implemented files: `game/src/player/PlayerAnimation.cpp`, matching header
- Tests: `nemisis_player_animation_tests`, first-person rig/render-scene tests
- Runtime validation: fixed tick feeds the live first-person presentation
- Known limitations: coarse role enum does not yet represent the complete production clip list or replicated remote state
- Dependencies: canonical rig/clip profile and skeletal animator
- Next acceptance criterion: serialize a compact semantic animation state and drive a simulated remote player through the same deterministic role-selection path

### Skeletal character and viewmodel runtime

- Capability: cooked A1 body/arms playback, crossfade/layer, CPU skinning, dynamic renderer resource
- Owner repository: Nemisis integration; NovaCore runtime
- Status: `partial`
- Implemented files: `game/include/nemisis/player/PlayerRigContract.hpp`, `PlayerSkeletalAnimator.hpp`, `game/src/player/PlayerSkeletalAnimator.cpp`, and `GameApp.cpp`
- Tests: real cooked body/arms contracts, 25-role authored/fallback coverage, directional/traversal selection, no-T-pose rejection, FP aim/fire pose application, and socket provenance failures
- Runtime validation: strict body/arms playback survives live Vulkan Dev Range and menu-flow content smokes
- Known limitations: body has 3 authored roles and arms 2, with the remaining core roles using explicit fallbacks; no production retarget, simulated-remote, or pose-hitbox path yet
- Dependencies: Epic-1 contract and cooked clip coverage
- Next acceptance criterion: replace the first missing locomotion/traversal/combat fallback batch with reproducibly authored clips, then converge local and simulated-remote state

### Blender and asset production

- Capability: reproducible original `.blend` sources, GLB exports, metadata, previews, readiness scans
- Owner repository: Nemisis
- Status: `partial`
- Implemented files: `tools/blender`, `tools/assets/asset_readiness_check.py`, `assets/source`, `assets/export`, `assets/generated`
- Tests: `asset_readiness_check.py --self-test`, deterministic repeated GLB recook, Blender 5.1.2 source inspection, and strict Skin-0 contract/readiness checks
- Runtime validation: A1 body is `game_ready` with 17 joints, 7 required sockets, and 3 authored + 22 fallback roles; A1 arms is `game_ready` with 7 joints, 5 sockets, and 2 + 23 roles; both survive the final Vulkan smokes
- Known limitations: the strict Blender scan truthfully exits 1 for six existing errors: five A2 operator checks and one Project-male hierarchy check; A1 bones still use legacy aliases, `.blend` bytes are not deterministic, and metadata/orphan cleanup remains
- Dependencies: Blender 5.1, canonical contracts, NovaCore import
- Next acceptance criterion: migrate A1 generators to canonical v1 bone names and author the first missing clip batch, then fix or formally retarget the A2 and Project-male strict failures

### UI and text

- Capability: menu/HUD/debug command canvas and Vulkan primitive rendering
- Owner repository: Nemisis UI behavior; NovaCore rendering
- Status: `partial`
- Implemented files: `game/src/ui`, NovaCore Vulkan UI shaders/backend
- Tests: UI canvas/menu/render-scene and menu-flow smoke
- Runtime validation: menu and HUD command submission occurred in baseline smokes
- Known limitations: bitmap debug text, no MSDF/SDF, clipping, batching, focus graph, localization, accessibility, complete controller navigation
- Dependencies: Epic 2 UI renderer
- Next acceptance criterion: batched scalable text with clipping and keyboard/controller focus regression tests

### Local snapshot/prediction integration

- Capability: game command messages, history, snapshot messages, interpolation
- Owner repository: Nemisis protocol use; NovaCore primitives
- Status: `partial`
- Implemented files: `game/src/net`, `GameApp.cpp`
- Tests: command, loopback, prediction, snapshot tests
- Runtime validation: local process serializes and consumes a local authoritative snapshot
- Known limitations: no UDP, session, remote entities, actual server authority, loss simulation, or correction telemetry in a two-process path
- Dependencies: Epic 3 and Epic 4
- Next acceptance criterion: remote player snapshot is produced by a separate authoritative process and interpolated under simulated network impairment

### Shared authoritative simulation

- Capability: one Nemisis simulation for client, listen server, and dedicated server
- Owner repository: Nemisis
- Status: `planned`
- Implemented files: current logic remains concentrated in `GameApp.cpp`
- Tests: local component/system tests only
- Runtime validation: none across multiple host adapters
- Known limitations: `GameApp` mixes input, simulation, loopback networking, assets, UI, and presentation; no Nemisis server target
- Dependencies: Epic 3 extraction and stable engine host APIs
- Next acceptance criterion: headless simulation library runs team/spawn/damage/death/respawn fixture independent of renderer/window

### TDM and Control

- Capability: 6v6 match lifecycle, teams, objectives, score, timer, spawn, scoreboard, killfeed
- Owner repository: Nemisis
- Status: `planned`
- Implemented files: menu/loading placeholders and config only
- Tests: menu flow proves placeholder navigation, not gameplay
- Runtime validation: none
- Known limitations: no match simulation or two-process play
- Dependencies: Epics 3 and 4, then Epic 5
- Next acceptance criterion: deterministic local TDM lifecycle fixture before networked vertical slice

## Audit corrections applied on 2026-07-11

- `Nemisis/docs/PROJECT_STATUS.md` now identifies older chronological `Next` sections as non-authoritative history and points to this development ledger.
- `Nemisis/docs/15_PLAYABLE_DEV_SANDBOX.md` and `docs/21_DEV_RANGE_SESSION_AND_USER_STATE.md` now record keyboard `P` reset and controller `Y` weapon pickup.
- `Novacore-Engine/docs/PROJECT_STATUS.md` now distinguishes current primitives/foundations from target renderer, network, physics, and server architecture.

## Remaining documentation debt

- `Nemisis/docs/20_GREYBOX_PHASE_PLAN.md` still uses an older phase framing; this master roadmap is authoritative for the current Epic-1 priority.
- `Novacore-Engine/docs/08_NETCODE.md` mixes target UDP architecture with current primitives; live transport remains `planned` here.
- `Novacore-Engine/docs/09_SERVER_ARCHITECTURE.md` is target architecture; the current engine server world only advances a counter.
