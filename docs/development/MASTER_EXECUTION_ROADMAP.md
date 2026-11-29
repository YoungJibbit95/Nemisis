# Master Execution Roadmap

Last truth audit: 2026-07-11  
Roadmap contract version: 1  
Dependency direction: `Nemisis -> NovaCore`

## Source-of-truth policy

This roadmap orders work. It does not prove capability. A capability is complete only when the production path, current code, and recorded validation satisfy its acceptance criteria. Status values are `verified`, `implemented-unverified`, `partial`, `planned`, and `blocked`.

The durable continuation state lives in `WORK_LEDGER.md`. Its `Exact next action` is the binding resume point for the next `Weiter` request.

## Product goals

1. Build NovaCore into a stable, performant, production-oriented custom FPS engine.
2. Build Nemisis into a server-authoritative 6v6 arena FPS with TDM first and Control second.
3. Keep client, listen server, and dedicated server on one authoritative game simulation.
4. Ship visible features through real renderer, asset, animation, physics, simulation, and network paths.
5. Preserve buildability, deterministic validation, explicit budgets, and repository ownership throughout development.

## Non-negotiable architecture

- NovaCore owns reusable runtime, renderer, asset, animation, physics, networking, and server technology.
- Nemisis owns character semantics, rigs, clips, weapons, movement tuning, modes, maps, UI, balance, and content.
- NovaCore never includes Nemisis code or content.
- Nemisis consumes only NovaCore public headers and targets.
- Authoritative gameplay never depends on renderer state.
- Presentation reads extracted immutable state; it does not decide damage, ammo, position, score, spawn, or match state.
- Network input and asset/parser input remain bounded and explicitly validated.

## Execution hierarchy

```text
Product Goal
└── Epic
    └── Milestone
        └── Work Package
            └── Tasks
                └── Acceptance Evidence
```

## Epic order and dependencies

```text
Epic 0 Engineering Control Plane
  └── Epic 1 Player Character and Animation Production Spine
      └── Epic 2 Renderer Materials, Textures, and GPU Character Support
          ├── Epic 3 Shared Authoritative Nemisis Simulation
          │   └── Epic 4 Live Networking and Remote Players
          │       └── Epic 5 TDM Vertical Slice
          └── later scaling, Control, streaming, content, and polish epics
```

The active priority is Epic 1. Epic 0 is allowed to remain open only for explicitly tracked non-blocking hardening work; a build, test, startup-contract, or documentation-truth regression immediately reopens it as the active dependency workstream.

## Epic 0 - Engineering Control Plane

Local status: `verified` on 2026-07-11; remote Windows/Linux workflows and Linux ASan/UBSan remain `implemented-unverified` until published and observed.

### Problem statement

The repositories had strong local tests but no durable cross-repository execution ledger, CI, sanitizer/benchmark spine, performance budget, or reliable required-renderer failure contract. Nemisis production sources were compiled directly into the executable, and stale build caches could hide path problems.

### Audited starting state

- NovaCore `main` at `dbdfc38d092e018952ead43d9cb669333ebf70bc`, clean: 5/5 dependency-light tests and seven sandbox scenarios passed.
- Nemisis `main` at `6b0f411eab1a717656adfd7f70f10e2f76a5dcbf`, clean: 37/37 tests passed.
- Required Vulkan startup could falsely return success.
- No `docs/development`, CI workflow, sanitizer preset, benchmark target, or `nemisis_game_lib` existed.
- The existing Nemisis MSVC cache contained an obsolete checkout path and emitted `MSB8028`; its 246.63-second build observation is not a clean performance baseline.

### Out of scope

- Rewriting the renderer, ECS, server, or gameplay architecture.
- Treating CI compile success as live GPU validation.
- Completing networking or game modes under the control-plane label.

### Dependencies, architecture, and migration plan

- Preserve the one-way `Nemisis -> NovaCore` boundary and keep both repositories independently buildable.
- Establish truthful local dependency-light gates first, then add fail-closed runtime contracts, reusable game-library linkage, machine-readable benchmarks, sanitizer presets, and remote workflows.
- Replace executable-local production compilation with `nemisis_game_lib` in one step so every test and host links the same objects; retain current behavior through the existing test suite and visible executable smokes.
- Treat local Windows, live GPU, remote Windows/Linux CI, and sanitizer evidence as separate gates with separate status.

### Milestones

#### E0.M1 - Cross-repository truth baseline

- Record branch, HEAD, upstream, and working-tree state.
- Compare roadmaps/status claims with code and tests.
- Classify major capabilities in the capability matrix.
- Run dependency-light and visible builds/tests where available.

Acceptance evidence: `CROSS_REPO_CAPABILITY_MATRIX.md`, baseline commands in `WORK_LEDGER.md`, and passing audit commands.

#### E0.M2 - Startup and build contract

- Required backends fail closed and propagate a non-zero process result.
- `nemisis_game_lib` owns production game sources; `main.cpp` remains executable-only.
- No-dependency validation does not claim Vulkan runtime coverage.
- Runtime data staging is incremental instead of copying the entire asset tree after every link.

Acceptance evidence: negative required-Vulkan test, positive visible Vulkan smoke, clean configure/build, and executable smoke.

#### E0.M3 - Automated quality spine

- Windows dependency-light and Linux Clang CI.
- Warnings-as-errors gate.
- ASan/UBSan-capable configuration.
- CTest labels/timeouts and machine-readable benchmarks.
- Performance budgets with `target`, `measured`, or `unknown` provenance.

Acceptance evidence: local targeted gates pass; remote CI remains `implemented-unverified` until a workflow run is observed.

### Tests and performance budgets

- Fresh dependency-light configure/build/CTest in both repositories, negative required-Vulkan startup, positive live Vulkan backend/content smokes, and representative sandbox scenarios.
- Warnings-as-errors and sanitizer-capable builds plus benchmark catastrophe ceilings; detailed targets and provenance live in `PERFORMANCE_BUDGETS.md`.
- Build, test, startup, and content-smoke durations are evidence only when the checkout, cache state, configuration, and command are recorded.

### Failure cases

- A smoke returns zero after a required backend fails.
- A stale build directory is reported as a clean baseline.
- Vulkan compile/probe evidence is described as a submitted GPU frame.
- Sanitizer or CI configuration exists but is documented as `verified` without a successful run.

### Exit gate

- Truth documents exist and name the exact resume point.
- Required-renderer failure is regression-tested end to end.
- Both repositories build and their relevant current tests pass.
- `nemisis_game_lib`, CI definitions, sanitizer configuration, and benchmark spine exist.
- Any unexecuted remote/sanitizer/live-GPU gate is explicitly `implemented-unverified`, not silently complete.

## Epic 1 - Player Character and Animation Production Spine

### Problem statement

NovaCore has a tested generic CPU animation runtime and glTF importer, while Nemisis has procedural state selection and live A1 skeletal playback. E1.M1 now enforces the versioned A1 semantic skeleton, verified socket ancestry/offsets, explicit 25-role coverage, and no-T-pose policy. The remaining production problem is canonical generator output plus authored clip depth, retarget profiles, pose-driven hitboxes, and convergence on one local/remote character-state contract.

### Audited starting state

- A1 third-person body: authored `idle`, `walk`, and `aim` clips.
- A1 first-person arms: authored `idle` and `aim` clips.
- Project character: `Hard stand`, `Run`, `T_pose`, and `Walk`; approximately Rigify-scale hierarchy and no production retarget profile.
- Runtime silently mapped many states to run/walk/idle and could choose the first clip as a fallback.
- glTF socket import used name heuristics and discarded authored local offsets instead of following actual node ancestry.
- A2 character readiness could be `game_ready` without clip coverage.
- Remote target characters and hitbox guides are not driven by the runtime pose.

### Out of scope

- GPU skinning implementation, which belongs to Epic 2 after CPU/contract truth is stable.
- Motion matching, advanced IK, facial animation, and final art polish.
- Network transport; Epic 1 only prepares deterministic replicated animation state.

### Dependencies

- Epic 0 startup/build/test gates remain green.
- NovaCore public animation and glTF APIs remain game-agnostic.
- Blender source and export remain reproducible and original/licensed.

### Technical architecture

```text
Blender source
  -> canonical rig/clip/socket validation
  -> cooked GLB + metadata
  -> NovaCore strict glTF import
  -> semantic skeleton/clip binding
  -> Nemisis animation state selection
  -> local or interpolated remote pose
  -> socket/hitbox extraction
  -> immutable render presentation
```

The Nemisis canonical contract owns bone, socket, and clip semantics. NovaCore owns generic contract binding, hierarchy checks, authored socket transform preservation, pose evaluation, and skinning APIs.

### Migration plan

1. Bind the current A1 body and arms through explicit canonical profiles while retaining named legacy aliases only as visible migration diagnostics.
2. Correct authored socket hierarchy and offsets in Blender, recook the GLBs, and then make proven ancestry mandatory for production-required sockets.
3. Rename generator output to canonical v1 bone/socket names and author the missing core clip batches without changing runtime semantic identities.
4. Feed local and simulated-remote presentation from one compact semantic animation state.
5. Bind pose-driven hitbox guides, retain CPU evaluation as the parity reference, and hand immutable palette/state data to Epic 2.

### Milestones

#### E1.M1 - Canonical contract and coverage gate

Status: `verified` on 2026-07-11 for current A1 body/arms assets.

- Versioned third-person and first-person-arms profiles.
- Stable canonical names plus explicit legacy aliases.
- Required parent relationships and socket-to-bone bindings.
- Full core clip-role list with explicit, observable fallbacks.
- `T_pose` is never a normal gameplay fallback.
- Actual A1 GLBs are checked by regression tests.

#### E1.M2 - Reproducible Blender/glTF production

Status: active.

- Blender generator/upgrade scripts emit canonical hierarchy and socket parenting.
- Body and arms exports pass scale, axis, parent, offset, skin-weight, socket, and clip validation.
- Core body clips and first-person combat/traversal clips are authored or have accepted tested fallbacks.
- Metadata includes contract version, profile, clip roles, and provenance.
- Preview and readiness reports are reproducible.

##### E1.M2.WP1 - Canonical A1 generator migration and first authored core-clip batch

Tasks:

1. Rename generated A1 body/arms bones from accepted legacy aliases to canonical v1 names without changing semantic role ids.
2. Author and export `walk_backward`, `walk_left`, `walk_right`, `run`, `sprint`, `crouch_idle`, `crouch_move`, `jump_start`, `fall`, `land`, and `hard_land` for the third-person body.
3. Preserve the strict 17/7 body and 7/5 arms joint/socket contracts, Skin-0 targeting, authored socket offsets, and no-T-pose policy.
4. Update metadata/manifest clip-role mappings and regenerate the Blender-backed readiness report.
5. Run contract/import/runtime tests, full dependency-light suites, performance gates, and the live Vulkan Dev Range/menu content smokes.

Acceptance evidence:

- Two consecutive GLB generator runs are byte-identical and Blender source inspection reports the canonical hierarchy.
- Readiness reports the eleven roles as authored rather than fallback, with A1 body/arms still at zero issues.
- NovaCore and Nemisis contract tests reject duplicate aliases, wrong hierarchy, foreign-skin clips, and unverified required sockets.
- Final no-deps and visible CTest suites plus both Vulkan content smokes pass.

#### E1.M3 - Runtime local/remote character convergence

- Local body, first-person arms, and simulated remote body consume the same semantic state contract.
- Directional locomotion and traversal states choose deterministic clip roles.
- Weapons and effects consume evaluated sockets.
- No normal T-pose can enter gameplay.
- Missing mandatory roles fail initialization; optional fallback use is telemetered.

#### E1.M4 - Pose-driven hitbox guide spine

- Hitbox definitions bind to semantic joints.
- Global pose produces bounded hitbox transforms independent of the renderer.
- Local and simulated remote pose produce consistent guides.
- Replay tests cover pose/hitbox determinism and invalid mappings.

### Tests

- NovaCore skeleton-contract validation, glTF socket ancestry/offset, clip validation, runtime pose, and skinning tests.
- Nemisis canonical profile, clip coverage/fallback, current cooked A1 asset, local/remote state, socket, and hitbox tests.
- Blender headless generation and readiness audit.
- Visible Vulkan smoke after animation asset changes.

### Performance budgets

- No unbounded clip, track, joint, key, or socket counts.
- No per-frame asset re-import.
- CPU skinning remains measured and explicitly transitional.
- Animation state update and pose evaluation benchmarks feed `PERFORMANCE_BUDGETS.md`.

### Failure cases

- A semantic role matches multiple joints or clips.
- A socket is guessed onto a similarly named but incorrect joint.
- A missing clip silently selects the first animation or T-pose.
- Readiness reports `game_ready` without mandatory skeleton/socket/clip evidence.
- Renderer-local state becomes the source of hitbox or gameplay truth.

### Exit gate

- Local and simulated remote players use the same versioned canonical contract.
- Weapons follow evaluated sockets and hitbox guides follow evaluated pose.
- Every core state has an authored clip or explicitly tested fallback.
- Blender export and coverage validation are reproducible.
- Normal gameplay has no T-pose path.
- Runtime data is ready for GPU palettes and replicated animation state without changing semantic contracts.

## Epic 2 - Renderer Materials, Textures, and GPU Character Support

### Problem statement and current state

The Vulkan mesh path is usable, but descriptor-backed images/material instances, culling, batching, GPU skinning, production text, shadows, and GPU profiling remain partial or planned. Current CPU skinning and fallback material factors are correctness references, not the target production architecture.

### Out of scope and dependencies

- Out of scope: final art direction, map content production, motion matching, and gameplay animation decisions.
- Dependencies: Epic-1 semantic/pose contracts, asset residency ownership, measured frame/upload budgets, and a fail-closed Vulkan backend.

### Technical architecture and migration plan

Cooked images/materials become dependency-tracked resident handles; immutable render extraction produces sorted instance submissions; character instances reference GPU joint palettes while CPU skinning remains a parity oracle. Migrate one representative material and one character first, prove parity/lifetime behavior, then expand to the full scene before retiring production CPU vertex uploads.

### Milestones

1. Texture decode, image residency, samplers, descriptors, and material instances.
2. GPU joint palettes, animation instance buffers, and migration parity tests against CPU skinning.
3. Frustum culling, draw sorting, instancing, and resource lifetime budgets.
4. MSDF UI text, clipping, UI batching, shadow maps, and GPU profiler.

### Tests, budgets, and failure cases

- Resource-lifetime, descriptor exhaustion, missing image, resize/recreate, CPU/GPU skinning parity, culling, text batching, and renderer-required integration tests.
- Client-1080p-144 CPU/GPU/draw/upload budgets from `PERFORMANCE_BUDGETS.md`; missing GPU timestamps remain `unknown`.
- Fail closed on required resources, never retain dangling zone/material references, and never make renderer state authoritative gameplay truth.

### Exit gate

The defined 1080p profile stays within recorded CPU/GPU/draw/upload budgets; animated local and remote characters render through GPU palettes; descriptor/material/image failure paths are explicit and tested.

## Epic 3 - Shared Authoritative Nemisis Simulation

### Problem statement and current state

The current `GameApp` owns a large local loop and loopback snapshot path; Nemisis has no shared game simulation target for client/listen/dedicated server. Existing deterministic movement, weapon, health, command, and snapshot pieces are inputs to the extraction, not proof of shared authority.

### Out of scope and dependencies

- Out of scope: public UDP transport, lag compensation, production matchmaking, and final game-mode content.
- Dependencies: `nemisis_game_lib`, renderer-independent fixed-tick state, bounded commands, deterministic movement/collision, and Epic-1 semantic animation state.

### Technical architecture and migration plan

Extract data-only simulation state and ordered systems behind a reusable Nemisis target. First run existing local fixtures through the shared API, then adapt client/listen/headless hosts, move protected decisions into authority-only systems, and finally reduce `GameApp` to orchestration/input/presentation.

### Milestones

1. Extract deterministic simulation state and system phases from presentation.
2. Player sessions, teams, spawn, damage, death, respawn, and match state.
3. Client/listen/dedicated adapters over the same simulation library.
4. Bounded replication extraction and replay validation.

### Tests, budgets, and failure cases

- Deterministic replay/state-hash, client/listen/dedicated adapter parity, spawn/damage/death/respawn/match, malformed-command, and headless soak tests.
- Server-12p-60 p50/p95/p99 tick budgets and fixed bounded work per player/entity.
- Reject client authority over position, damage, ammo, score, spawn, or match state; renderer/window/audio must not enter the simulation target.

### Exit gate

Client, listen server, and dedicated server execute the same authoritative simulation tests without renderer/window/audio dependencies.

## Epic 4 - Live Networking and Remote Players

### Problem statement and current state

Packet, snapshot, interpolation, and reconciliation primitives exist, but there is no production UDP connection/session path or real remote player. Checksums currently provide diagnostic integrity only, not authentication.

### Out of scope and dependencies

- Out of scope: platform matchmaking, voice, anti-cheat product integration, and internet-scale orchestration.
- Dependencies: Epic-3 shared authority, strict packet bounds, semantic remote animation state, relevance inputs, and network budgets.

### Technical architecture and migration plan

Place UDP beneath the existing bounded protocol types, add challenge/session state before gameplay traffic, route loopback and UDP through identical encode/decode/authority paths, then enable packet simulation, relevance, prediction/reconciliation, interpolation, disconnect cleanup, and bounded rewind in that order.

### Milestones

UDP transport; challenge/session state; reliable events; packet simulator; bounded command bundles and snapshots; relevance; prediction/reconciliation; remote interpolation; disconnect cleanup; rewind and lag compensation.

### Tests, budgets, and failure cases

- Decoder fuzzing, handshake/replay/rate-limit/timeouts, loss/jitter/duplicate/reorder, correction, relevance, rewind-window, and two-process tests.
- Datagram, command, snapshot, bytes/client, packet-rate, reconciliation, and server-tick budgets from `PERFORMANCE_BUDGETS.md`.
- Reject oversize/over-count payloads before allocation; clean up timed-out sessions; never treat checksum as peer authentication.

### Exit gate

Two processes complete connection, movement, fire, damage, death, respawn, and disconnect under bounded loss/jitter/reorder simulation, with no client authority over protected state.

## Epic 5 - TDM Vertical Slice

### Problem statement and current state

The Dev Range is playable, while TDM and Control are menu placeholders. Gameplay foundations exist, but no complete authoritative multiplayer match lifecycle has been validated.

### Out of scope and dependencies

- Out of scope: Control, ranked progression, broad content catalogs, final balance, and shipping polish.
- Dependencies: Epics 2-4, a bounded 6v6 server profile, one production-like greybox map, and complete spawn/combat/match replication.

### Technical architecture and migration plan

Build one small map and one authoritative TDM ruleset over the shared simulation; connect existing weapons/movement/UI through replicated state; validate a deterministic bot/scripted match before manual two-process and dedicated-server sessions; polish only after correctness and budgets hold.

### Milestones

Small 6v6 greybox map; two teams; warmup/start/timer/score limit; spawn selection; damage/death/respawn; scoreboard/killfeed/HUD; audio/VFX foundation; two-process and dedicated-server validation.

### Tests, budgets, and failure cases

- Rules/state-machine, spawn safety, score/timer, death/respawn, scoreboard/killfeed, reconnect, full-match replay, and real process integration tests.
- Client-1080p-144, Server-12p-60, network, startup, and map-load budgets all apply.
- Prevent double scoring, invalid respawn, client-authored outcomes, stale HUD state, and match divergence across adapters.

### Exit gate

A complete TDM match can be played and deterministically validated across real client/server processes within recorded budgets.

## Later epics

- Physics and ECS scaling: triangle collision, dynamic bodies, deferred structural changes, packed storage, jobs, replay validation.
- Control mode: objective lifecycle, capture rules, overtime, UI, replication, bots/test harnesses.
- Streaming: cooked dependency graph, zones, residency, eviction, hot reload, load budgets.
- Content production: maps, characters, weapons, materials, animation/audio/VFX with provenance.
- Product polish: accessibility, localization, settings, controller parity, crash/reporting, release packaging, soak/performance gates.

## Current priority

Active epic: Epic 1 - Player Character and Animation Production Spine  
Active milestone: E1.M2 - Reproducible Blender/glTF production  
Current work package: E1.M2.WP1 - Canonical A1 generator migration and first authored core-clip batch. The binding task-level resume point is `WORK_LEDGER.md` -> `Exact next action`.
