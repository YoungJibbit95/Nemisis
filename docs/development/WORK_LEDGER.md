# Work Ledger

Last updated: 2026-07-11  
Continuation contract: the single `Exact next action` below is the binding resume point for the next `Weiter` request.

## Active epic

Epic 1 - Player Character and Animation Production Spine

## Active milestone

E1.M2 - Reproducible Blender/glTF production

## Current work package

E1.M2.WP1 - Canonical A1 generator migration and first authored core-clip batch

## Last verified commit or working-tree state

- NovaCore: branch `main`, upstream `origin/main`, base HEAD `dbdfc38d092e018952ead43d9cb669333ebf70bc`; dirty integrated working tree containing the Epic-0 control plane plus generic semantic skeleton/socket/import hardening.
- Nemisis: branch `main`, upstream `origin/main`, base HEAD `6b0f411eab1a717656adfd7f70f10e2f76a5dcbf`; dirty integrated working tree containing the Epic-0 game boundary/control plane, E1.M1 runtime/asset slice, and these development documents.
- Repository dependency remains `Nemisis -> NovaCore`; no private NovaCore headers are consumed by Nemisis and NovaCore contains no Nemisis dependency.
- No commit, push, merge, PR, or branch mutation was performed. The two working trees are an atomic cross-repository change: during later publication, validate Nemisis against the exact NovaCore branch/tag/SHA through workflow input `novacore_ref` or repository variable `NOVACORE_REF`.

## Completed acceptance criteria

### Truth audit and Epic 0

- Recorded clean audit baselines, compared status claims with code/tests, and classified the major capabilities with the required status vocabulary.
- Required Vulkan startup fails closed through NovaCore and propagates through `nemisis_game`; the dependency-light process test now checks exact exit code `12`, not merely any non-zero result.
- `nemisis_game_lib`/`Nemisis::Game` owns all non-entry-point production sources; the executable contains only `main.cpp`, and tests link the production library.
- Runtime asset staging is per-file/incremental. The stale visible build directory was removed only after path/process verification; a clean configure/build completed without the former foreign-path `MSB8028` warnings.
- Windows warnings-as-errors, Windows MSVC ASan, Linux Clang ASan/UBSan-capable presets, labeled CTest suites, configurable cross-repository CI, and machine-readable benchmark targets exist.
- NovaCore and Nemisis benchmark spines enforce conservative catastrophe ceilings and return non-zero on integrity/performance failure.
- Roadmap, capability matrix, budgets, ADRs, engine roadmap, and this ledger exist and distinguish local, live-GPU, remote-CI, and sanitizer evidence.

### Epic 1 / E1.M1

- NovaCore exposes a game-agnostic versioned semantic skeleton contract with deterministic aliases, ambiguity rejection, parentless root/direct hierarchy checks, socket binding provenance, and required verified ancestry.
- glTF import preserves authored socket ancestry/TRS offsets, handles socket-as-joint, diagnoses legacy name fallback, and rejects zero-track clips that do not target the selected runtime skin.
- Nemisis owns canonical v1 profiles: third-person body 17 joints/7 required sockets and first-person arms 7 joints/5 required sockets, including profile-correct VFX binding and optional body backpack.
- `PlayerSkeletalAnimator` consumes the generic contract, exposes exact role coverage/fallback telemetry, rejects normal T/bind-pose fallback, and applies FP aim/fire layering through a real root mask.
- All 25 core clip roles are explicit. Current A1 body coverage is 3 authored + 22 named fallbacks; arms coverage is 2 + 23; no role is silently resolved by clip order.
- Blender/readiness validation mirrors runtime Skin-0 selection, root/direct hierarchy, alias ambiguity, socket ancestry, duplicate sockets, and clip channel targeting. A1 body and arms are `game_ready` with zero issues.
- A1 arms Blender source, metadata, and manifest were regenerated; repeated GLB exports are byte-identical at SHA-256 `F7CDD06C7145912BC03D7B0CD5AF76ECD70E2E9C62F9858041708A6999A507DD`.

## Remaining acceptance criteria

### Active E1.M2

- Replace A1 legacy joint aliases with canonical v1 generator output while preserving contract identities and correct skin weights/socket transforms.
- Author missing locomotion, traversal, and combat clips; reduce fallback counts in measured batches and update metadata/manifest role mappings.
- Define and implement production retarget profiles for A2 and the Project male rig instead of weakening the strict A1 hierarchy contract.
- Add stable preview/pose comparison evidence and an animation state/pose performance benchmark.

### Later Epic-1 milestones

- E1.M3: drive local body, FP arms, and a simulated remote body from the same compact semantic animation state; make evaluated sockets the universal character attachment source.
- E1.M4: bind renderer-independent hitbox guides to semantic joints and prove deterministic local/remote pose extraction.
- Epic-1 exit: all core states authored or explicitly accepted/tested, reproducible export, no normal T-pose, pose-following sockets/hitboxes, and data ready for GPU palettes/network replication.

### Non-blocking control-plane follow-up

- Observe the committed Windows/Linux workflows remotely and retain benchmark artifacts; Linux ASan/UBSan remains `implemented-unverified` locally.
- Add animation state/pose and authoritative server-tick benchmarks. Server timing waits for the Epic-3 shared Nemisis simulation rather than benchmarking NovaCore's counter-only server world.

## Known failures

- No current C++ build, CTest, MSVC ASan, benchmark-gate, A1 contract, or live Vulkan smoke failure.
- The strict Blender 5.1.2 readiness run intentionally exits `1` with six real non-A1 errors: five A2 pilot-operator checks (Skin-0 mesh/animation, socket ancestry, clip coverage, source hierarchy) and one Project-male direct-hierarchy/retarget mismatch. A1 body/arms remain zero-issue.
- Remote GitHub Actions and Linux ASan/UBSan have not been observed because nothing was committed or pushed.
- Matrix-only glTF helper transforms and cubic-spline interpolation still need an explicit production policy; current validated A1 sockets use supported TRS hierarchy data.
- `.blend` files are semantically reproducible through scene/rig validation but not byte-identical because Blender serialization contains internal variation; GLB output is byte-identical.

## Exact next action

**Continue E1.M2.WP1: modify `tools/blender/make_a1_prototype_pack.py` and its rig helpers so `--only characters` emits the canonical v1 joint names defined by `PlayerRigContract.hpp`; author and map the first third-person body batch `walk_backward`, `walk_left`, `walk_right`, `run`, `sprint`, `crouch_idle`, `crouch_move`, `jump_start`, `fall`, `land`, and `hard_land`; regenerate body/arms `.blend`, GLB, metadata, and manifest; then prove byte-identical GLBs, A1 zero-issue readiness with those eleven roles counted as authored, full NovaCore/Nemisis tests and benchmark gates, and both live Vulkan content smokes.**

## Recommended subagents

- Blender/Asset: canonical generator rename, authored clip curves, deterministic recook, metadata, readiness, and previews; owns only `tools/blender` plus A1 asset outputs.
- Animation/Character: runtime clip mapping/transition quality and retarget data; owns `PlayerRigContract`, `PlayerSkeletalAnimator`, and their tests, not Blender files.
- NovaCore Animation: only bounded generic importer/runtime changes required by real generated fixtures; owns engine animation/assets APIs and tests.
- Test/Performance: independent negative fixtures, animation/pose benchmark, full gates, and before/after measurements; read-only until a concrete test gap is assigned.
- Documentation/Integration: update matrix, budgets, roadmap, ADRs, and this ledger only after integrated evidence exists.

## Commands to resume validation

```powershell
# Session truth first
Get-Content -Raw "F:\Coding\Project\Novacore-Engine\AGENTS.md"
Get-Content -Raw "F:\Coding\Project\Nemisis\AGENTS.md"
Get-Content -Raw "F:\Coding\Project\Nemisis\docs\development\WORK_LEDGER.md"
git -C "F:\Coding\Project\Novacore-Engine" status --short
git -C "F:\Coding\Project\Nemisis" status --short

# Deterministic A1 character generation
& "F:\Program Files\Blender Foundation\Blender 5.1\blender.exe" --background --python tools/blender/make_a1_prototype_pack.py -- --only characters
python tools/assets/asset_readiness_check.py --self-test
python tools/assets/asset_readiness_check.py --with-blender --blender "F:\Program Files\Blender Foundation\Blender 5.1\blender.exe" --output assets/processed/readiness/asset_readiness_scan.json --quiet

# NovaCore dependency-light warnings-as-errors and sanitizer
cmake --build --preset windows-vs2022-no-deps-ci --config Debug --parallel 4
ctest --test-dir build/windows-vs2022-no-deps-ci -C Debug --output-on-failure
cmake --build --preset windows-vs2022-no-deps-asan --config RelWithDebInfo --parallel 4
ctest --test-dir build/windows-vs2022-no-deps-asan -C RelWithDebInfo --output-on-failure

# Nemisis dependency-light correctness and performance
cmake --build --preset windows-vs2022-no-deps --config Debug --parallel 4
ctest --preset windows-vs2022-no-deps --output-on-failure
cmake --build --preset windows-vs2022-no-deps --config Debug --target nemisis_run_benchmarks

# Clean/visible integration after asset changes
cmake --build --preset windows-msvc-debug --config Debug --parallel 4
ctest --preset windows-msvc-debug --output-on-failure
```

## Last validation evidence

- NovaCore warnings-as-errors Debug build and CTest: `6/6`, `4.06 s`.
- NovaCore MSVC ASan RelWithDebInfo build and CTest: `6/6`, `5.64 s`.
- Nemisis dependency-light build and CTest: `37/37`; exact required-Vulkan negative process exit `12`.
- Clean visible Nemisis configure: `69.74 s`; clean build: `236.07 s`; CTest: `40/40` in `87.76 s`.
- Live content smokes in the clean visible suite: Dev Range `36.16 s`, menu flow `36.82 s`, active `vulkan-world` backend on local RTX 3070 Ti.
- NovaCore gated Debug benchmarks: fixed step `31.610 ns/op`, packet envelope roundtrip `15,092.880 ns/op`, KCC fixed tick `128,502.380 ns/op`.
- Nemisis gated Debug benchmarks: movement fixed tick `652.084 ns/op`, single-player snapshot roundtrip `24,097.591 ns/op`.
- Readiness self-test: pass. Blender 5.1.2 scan: 38 catalog entries in `6.04 s`; six known non-A1 errors, A1 body/arms zero-issue.
