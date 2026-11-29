# Architecture Decisions

This is the compact cross-repository ADR log. Decisions are append-only in intent: supersede an ADR explicitly instead of silently rewriting its meaning.

## ADR-001 - One-way repository dependency

Status: accepted  
Date: 2026-07-11

### Context

NovaCore must remain reusable engine technology, while Nemisis owns game rules, tuning, content, and product presentation.

### Decision

The dependency is always `Nemisis -> NovaCore`. NovaCore public API lives under `engine/include/novacore`; Nemisis may not include NovaCore private headers. Engine code cannot name or load Nemisis concepts/assets.

### Alternatives

- Monorepo-style bidirectional access: rejected because it hides ownership and prevents reuse/headless isolation.
- Copy engine subsystems into Nemisis: rejected because it creates forks and divergent fixes.

### Consequences

Cross-repository features extend a general NovaCore API first, then integrate it in Nemisis. Changes may span two repositories but remain separately reviewable.

### Validation

Repository scan found no Nemisis dependency in NovaCore production/test targets; both repositories independently configure/build.

## ADR-002 - One authoritative Nemisis simulation

Status: accepted; implementation planned for Epic 3  
Date: 2026-07-11

### Context

The current game runs local simulation and loopback protocol primitives in `GameApp`. Client, listen server, and dedicated server must not grow separate game-rule implementations.

### Decision

Nemisis will own one renderer-independent deterministic simulation library. Client, listen, and dedicated processes adapt input/output around it. The server owns position validation, damage, ammo, score, spawn, objective, and match state.

### Alternatives

- Keep the client loop and create a separate server rewrite: rejected due to drift and exploit risk.
- Put Nemisis rules in NovaCore server classes: rejected because the engine must not know the game.

### Consequences

`GameApp` will become orchestration/presentation rather than gameplay authority. Replication extraction consumes simulation state; rendering reads presentation snapshots only.

### Validation

Epic-3 exit tests must run identical fixtures through client, listen, and headless dedicated adapters and compare deterministic state hashes.

## ADR-003 - Fail closed for required runtime capabilities

Status: accepted  
Date: 2026-07-11

### Context

The truth audit found that a required Vulkan backend could fail while `Renderer::create` returned success and `nemisis_game` exited zero. This made smoke tests capable of false success.

### Decision

An explicitly required capability must return failure, remain not-ready, provide a diagnostic, and propagate a non-zero process exit. Fallback is permitted only when the caller did not require that capability.

### Alternatives

- Log a warning and continue through the null renderer: rejected for required profiles.
- Let each smoke parse logs: rejected because process/API contracts should be authoritative.

### Consequences

Dependency-light CI uses an explicit SDL/null/headless smoke. Vulkan smokes prove an active Vulkan backend rather than merely finishing frames.

### Validation

Negative no-Vulkan tests assert `create == false`, `isReady == false`, a non-empty error, and non-zero Nemisis exit; visible smoke asserts the backend and submitted frame stats.

## ADR-004 - Generic semantic skeleton binding in NovaCore, canonical character data in Nemisis

Status: accepted  
Date: 2026-07-11

### Context

Character assets use different bone naming schemes. A production character spine needs stable roles without teaching the engine Nemisis bone names.

### Decision

NovaCore owns a data-driven semantic skeleton-contract binder: required/optional roles, accepted aliases, direct parent checks, socket-to-joint checks, ambiguity rejection, and diagnostics. Nemisis owns versioned third-person and first-person-arms contract data, canonical names, legacy aliases, clip roles, fallback policy, and content acceptance.

### Alternatives

- Hard-code Nemisis names in NovaCore: rejected by repository ownership.
- Continue substring heuristics inside the animator: rejected because plausible wrong matches silently succeed.
- Force every legacy asset to be renamed before any runtime validation: rejected as an unsafe migration cliff; explicit aliases allow staged migration.

### Consequences

Legacy aliases remain visible as warnings. Multiple matches, wrong hierarchy, or missing mandatory roles fail the binding. Contract version becomes part of asset/readiness telemetry.

### Validation

NovaCore tests cover aliases, ambiguity, missing optional/required roles, direct parents, and socket joint binding. Nemisis tests bind current cooked A1 body/arms profiles.

## ADR-005 - Preserve authored glTF socket ancestry and offsets

Status: accepted  
Date: 2026-07-11

### Context

The old bridge detected `socket_*` nodes, guessed a joint from the socket name, and set the local transform to identity. Rigify assets can contain similarly named ORG/DEF bones, and authored muzzle/camera/grip offsets were discarded.

### Decision

Socket import walks the actual glTF node ancestry to the nearest skin joint and composes intervening local transforms. Name-based binding remains only an explicit warned legacy fallback when no joint ancestor exists. Unknown sockets do not silently attach to root.

### Alternatives

- Continue name heuristics: rejected due to wrong-joint and zero-offset failures.
- Convert sockets to game-side hard-coded transforms: rejected because authored asset data must remain the source.

### Consequences

Blender exports must parent sockets below the intended deform joint. Readiness validation checks parent and offset, not only node existence.

### Validation

A NovaCore glTF fixture uses a misleading socket name below a hand joint and an intermediate helper; the runtime socket must retain the authored combined transform and bind to the actual hand ancestor.

## ADR-006 - Explicit clip coverage and fallbacks; no T-pose gameplay fallback

Status: accepted  
Date: 2026-07-11

### Context

The current animator maps many traversal/combat states onto run/walk/idle and could select the first imported clip. A first clip can be `T_pose`, making missing content look successful.

### Decision

Nemisis defines every core clip role and records whether it resolves to an authored clip, an approved named fallback, or is missing. Mandatory missing roles fail the relevant production profile. `T_pose`, bind pose, and retarget reference clips are forbidden as normal gameplay fallbacks.

### Alternatives

- Pick the first clip: rejected as nondeterministic and visually unsafe.
- Require all final clips immediately: rejected for staged development; approved fallbacks keep the game runnable while staying visible in coverage.

### Consequences

Coverage count, fallback count, missing roles, and selected role become test/debug/readiness data. Epic-1 completion requires authored clips or explicitly tested fallbacks for every core role.

### Validation

Tests use current A1 body/arms, assert required coverage, exercise directional/traversal/combat selection, and prove a T-pose-only asset cannot initialize for gameplay.

## ADR-007 - CPU skinning is a validated migration path, not the final renderer architecture

Status: accepted  
Date: 2026-07-11

### Context

CPU skinning currently proves imported weights, clips, poses, and live deformation. Uploading complete per-player vertex data every frame will not meet production scaling targets.

### Decision

Keep CPU skinning as a correctness reference and fallback during Epic 1. Epic 2 migrates visible characters to GPU joint palettes and per-instance animation state. The semantic contract and pose/socket results remain stable across the migration.

### Alternatives

- Remove CPU skinning immediately: rejected because it is current validation evidence.
- Treat CPU skinning as production-final: rejected due to upload/CPU scaling.

### Consequences

Benchmarks track state, pose, and CPU skinning separately. GPU parity tests compare representative vertex/socket results before the CPU production path is retired.

### Validation

Current cooked asset tests and live dynamic mesh path remain green; Epic-2 parity tests are required before removal.

## ADR-008 - `nemisis_game_lib` is the production game-code boundary

Status: accepted  
Date: 2026-07-11

### Context

Nemisis production sources were compiled directly into `nemisis_game`, while tests compiled selected copies. This obscures the reusable game-code boundary and increases build duplication.

### Decision

All non-entry-point production sources belong to static target `nemisis_game_lib` with alias `Nemisis::Game`. `nemisis_game` contains only `main.cpp` and links the library. Tests should link the production library unless a deliberately isolated unit fixture requires a smaller source set.

### Alternatives

- Keep executable-only sources: rejected because Epic 3 needs reusable game/simulation code.
- Make the entire game a header-only/test-source collection: rejected due to compile time and ownership ambiguity.

### Consequences

The executable and integration tests exercise the same linked production objects. A later simulation library can be extracted inside Nemisis without moving code into NovaCore.

### Validation

CMake target graph, clean build, all tests, and executable smokes must pass; `main.cpp` is the only source on the executable target.

## ADR-009 - CI separates dependency-light correctness from visible GPU evidence

Status: accepted  
Date: 2026-07-11

### Context

Portable CI runners can validate C++/headless behavior but usually cannot prove a Windows Vulkan window/swapchain/present path.

### Decision

Windows and Linux dependency-light jobs run build/tests with warnings as errors. Linux Clang additionally runs ASan/UBSan. A visible Windows/Vulkan compile gate is separate, and live GPU runtime evidence remains a named local/hardware job rather than inferred from headless CI.

### Alternatives

- Run Vulkan-required smokes unconditionally in headless CI: rejected because correct fail-closed behavior would fail them.
- Skip cross-platform CI until renderer hosting exists: rejected because most core/game correctness is dependency-light.

### Consequences

Workflow presence is `implemented-unverified` until observed remotely. Reports distinguish compilation, runtime probe, actual backend activation, submission, and presentation evidence. Nemisis CI accepts an explicit NovaCore branch/tag/SHA through `novacore_ref` or `NOVACORE_REF` and records the resolved SHA so cross-repository API changes are validated against a reproducible engine revision rather than implicit latest `main`.

### Validation

Local presets mirror workflow commands; remote job URLs/results will be added to the ledger when observed.

## ADR-010 - Production-required character sockets need proven joint ancestry

Status: accepted  
Date: 2026-07-11

### Context

The glTF compatibility importer can infer a socket joint from the socket name when authored hierarchy is absent. That keeps legacy content inspectable, but it can make a required character contract pass with an offset expressed in the wrong coordinate frame.

### Decision

NovaCore records whether every runtime socket-to-joint relation is explicit, proven by imported node ancestry, or inferred by a legacy name fallback. Nemisis production-required body/arms sockets accept explicit or proven ancestry and reject legacy name-only binding. Blender/readiness validation uses the same profile-specific socket relationships before export is accepted.

### Alternatives

- Remove all name fallback globally: rejected because generic legacy inspection and migration still need a diagnosed compatibility path.
- Let Nemisis parse importer warnings: rejected because warnings are not a stable runtime trust contract.
- Treat socket name and final joint index as sufficient: rejected because that loses the evidence needed to distinguish authored truth from a plausible guess.

### Consequences

Legacy assets remain loadable for non-strict tooling, but required gameplay profiles fail closed until their Blender hierarchy is corrected. Socket-binding provenance is public, game-agnostic engine data and does not contain Nemisis semantics.

### Validation

NovaCore tests distinguish hierarchy and legacy-fallback bindings. Nemisis tests reject an unparented required VFX socket, while regenerated A1 body/arms assets pass their strict 7/5 socket profiles and preserve authored offsets.
