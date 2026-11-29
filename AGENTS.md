# AGENTS.md

## Studio production

On this Windows workstation, run automated graphical tests and recordings on a private desktop so the user can continue working. From this checkout use `py -3 -B tools/run_background_test.py --cwd <runtime> --log <log> --audit <audit.json> -- <absolute executable> <arguments>`. A harness launched there can start its clients on the same desktop. Leave interactive launches for the user on their own desktop.

The [production board](docs/recovery/studio/BOARD.md) sets the current order for bounded animation, environment, movement, combat feedback, rendering, multiplayer and interface work. A ready card identifies an owning specialist, file scope and independent reviewer. Open the assigned skills, establish the current working-tree baseline and label offline, import and playable evidence individually. Use the [native roster and launcher](docs/recovery/studio/ROSTER.md) from this checkout or the shared workspace. The user owns creative direction and publication decisions.

Nemisis is the game built on NovaCore. The integrated CLion client opens the
main menu, settings and the playable map selection. The multiplayer slice builds
on the existing Facility duel, with Helion and Nysa as the next authored arenas.
Preserve authoritative movement, damage, death, respawn, score and round end
through map selection. The reference performance target is 165 FPS at native
1080p. Track actual results on the documented multiplayer workload. Matchmaking,
accounts, progression and additional rosters remain later milestones.

## Ownership

Dependency direction is always `Nemisis -> NovaCore`. Use only public NovaCore
headers/targets. Do not copy engine internals, fork the engine inside the game,
or include private headers. Keep engine changes separate and record dependencies.

NovaCore owns reusable runtime, rendering, import, ECS, physics/KCC mechanics,
animation runtime, networking primitives, and headless support. Nemisis owns
movement policy/feel, weapon/damage/TTK, teams/matches/spawns, gameplay UI, maps,
asset mounts, input tuning, and game presentation choices.

Reduce GameApp toward lifecycle/composition by incremental extraction. Keep Dev
Range drills, telemetry, KCC visualization, showcases, and performance overlays
separate from match simulation/rendering and HUD. Preserve useful developer tools
without introducing a new debug framework.

## Contracts to preserve

* Deterministic fixed-tick movement, input edge retention, replay coverage,
  grounding/jump-buffer/mantle/collision fixes, and working movement mechanics.
  Keep camera/animation/visual cues separate from authoritative physics state.
  Do not expand abilities during recovery.
* Weapon definitions separate from runtime state; preserve ammo, reload, cadence,
  recoil/spread, ADS, damage, and feedback. Clients never decide authoritative
  damage, hits, score, spawns, objectives, or match results.
* Serialization/sequence, entity lifetime, existing prediction/reconciliation,
  and headless/dedicated-server contracts.
* Stable asset IDs/handles through the engine registry/import/resource path.
  Separate source/cooked/metadata, CPU assets, and GPU resources. Never load
  `.blend` at runtime or silently ignore invalid required metadata/assets.
* Canonicalize coordinates exactly once offline. Runtime mounts use sockets and
  artistic poses, not per-asset axis repairs. Verify one representative weapon's
  view, ADS, muzzle/grips, scale, and animation before removing old fixes.
* Keep gameplay-driven HUD separate from developer overlays. Frontend work must
  serve the two-player match rather than expand placeholder screens.

Record the exact NovaCore revision for every integration validation. Use playable
validation for visible changes before claiming success. Do not migrate/delete
large source assets or rewrite their Git history implicitly.
## Recovery workflow

Prioritize stability, simplification, playability, and shipping. Prefer small to
medium, coherent, validated changes with one responsibility per PR. Simplifying
code and deleting unnecessary complexity are valuable outcomes. Historical
feature lists are reference, not the active backlog.

At every session start check Git status, branches/remotes, open PRs, and
`docs/recovery/PROGRESS.md` plus `ROADMAP.md` when present. Preserve uncommitted
user changes and isolate work in a separate worktree when needed.

* Preserve behavior during refactoring; avoid full rewrites.
* Reuse existing structures before adding files/classes or interfaces.
* Add abstractions only for real, current ownership boundaries. Do not create
  managers, registries, frameworks, service locators, event buses, or generic
  interfaces for one-off problems.
* Add features only for a current product need or concrete stability blocker.
* After implementation, search for obsolete code, duplicate paths, workarounds,
  tests, and documentation. Verify replacements before removing old behavior.
* Do not combine broad renderer, KCC, networking, assets, and gameplay changes.
* Give concise progress updates for meaningful findings; keep routine edits quiet.

## Map rendering and performance

Map authors own the cooked geometry, materials, light placements and visual
profiles. Keep their parameters in the map or render configuration. Put reusable
visibility, sampler and shader behavior in NovaCore. Put deterministic measurement
routes and capture formatting under the game's dev modules, so the normal player
camera and match rules remain independent of test cameras.

When reviewing a dense map, retain the build revision, map, time of day, pixel
size, route and warmup alongside the timings. Compare identical camera frames
for vegetation silhouettes, door openings, moving shadows and LOD transitions.
The [performance budgets](docs/development/PERFORMANCE_BUDGETS.md) define the
hardware profile and acceptance targets.

## Validation and Git discipline

Start with the dependency-light build:

```powershell
cmake --preset local-debug-no-deps
cmake --build --preset local-debug-no-deps
ctest --test-dir build/local-debug-no-deps --label-exclude gpu --output-on-failure
```

On MSVC use `windows-vs2022-no-deps` and CTest with `-C Debug`. For visible
Windows validation use `windows-msvc-debug`; use `windows-ninja-vcpkg-debug`
only when its toolchain is available. Missing GPU/SDK support is not a successful
Vulkan test. Preserve graphics code when the environment cannot validate it.
The `ci-headless*` CTest presets exclude only the explicit `gpu` hardware label.
Run that label separately with a graphical build and usable Vulkan backend.

Run relevant existing tests and the available full build. Add/update tests for
new behavior or real bugs, not merely to justify an AI-generated workaround.
Refactors retain behavior coverage. Before deleting/substantially changing a
test, record its original contract, current validity, and replacement coverage.
Never disable failures merely to obtain green CI. Separate passed, failed before
the change, not run, and environment-blocked checks in reports.

## Continuous studio delivery

For YoungJibbit95/Novacore-Engine and YoungJibbit95/Nemisis the owner authorizes studio development, local integration, topic commits, pushes, pull requests and individually gated merges. The integration lead owns publication and final merges. Keep all other projects and user edits outside that authority.

Read the supported Codex account rate limits at start, at package boundaries, before increasing concurrency and before shutdown. Record the reported windows, remaining percentages and reset times. Use the lowest remaining percentage across applicable windows. When a window is unavailable, record that, work in small checkpoints and request a reading if needed. Context capacity is a different measurement. Never buy credits, reset the account or change billing.

| Remaining allowance | Studio action |
| --- | --- |
| Above 30% | Coordinate normal production and checkpoint regularly. |
| Above 15% through 30% | Reduce package size and publish verified increments continuously. |
| Above 10% through 15% | Finish existing increments, collect reviews and prepare releases. |
| Above 5% through 10% | Enter shutdown. Start no new agents. Preserve unfinished branches, complete essential validation and publish eligible work. |
| 5% reserve | Return the final checkpoint before reaching the reserve. Allow for concurrent use and reporting delays. |

Inspect local changes, existing aggregate PRs, the reachable engine pin and the last verified playable baseline before new production. Audit the intended diff, asset rights, large files, credentials, private paths and generated output. Publish validated packages through focused topic PRs. Record both revisions, the department, dependencies, local tests, head-specific CI, reproducible evidence and limitations. Use repository-accessible images, motion evidence or matched performance measurements as applicable.

Only the lead may merge after independent review, relevant local suites, real Vulkan and visual acceptance where applicable, successful current-head CI, clean scope, mergeability, satisfied dependencies and compatibility with the target. Preserve branch protection, reviews and tests. Avoid force-pushes, duplicate aggregate integration and history rewrites. Validate NovaCore independently and its exact candidate in Nemisis. Merge the engine first, pin Nemisis to the reachable integrated commit and repeat consumer validation. Verify main revisions and post-merge CI. At shutdown record pending CI, open PRs, exact identities, unfinished work and the next executable action.

Preserve irreplaceable source assets and existing communication safeguards.

Update the lightweight recovery record with commits/PRs, exact engine revisions,
validation, baseline failures, blockers, and the next executable step. Keep
ownership, architecture, and build instructions accurate. Do not describe plans
as implemented or add large competing documentation systems.
