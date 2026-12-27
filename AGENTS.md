# AGENTS.md

## Studio planning and owner communication

When the NEMISIS Studio Vault is available, begin with its agent entry, Idea
Inbox, linked owner lists, Planning Desk, Development Queue and latest
checkpoint. Preserve each original idea and its ID, link it to an owning
subsystem and write down the first implementation step and its acceptance.
Return proposals, decisions, tested revisions, PRs and outstanding work to the
vault at each package boundary. Develop locally on `main` and publish each
verified package through its own scoped PR to `main`. The integration lead
merges after review and validation. Preserve unpublished local work.

Nemisis is the game built on NovaCore. The immediate milestone is one complete
server-authoritative two-player match: one arena, a primary and sidearm, movement,
damage/death/respawn, score/timer/end, minimal HUD, and basic audio/hit feedback.
Defer matchmaking, accounts, progression, extra modes/maps/rosters, broad frontend
work, new renderer technology, and speculative multiplayer optimization.
Existing features need not be deleted, but must not expand the shipping path.

## Independent studio assignments and Graphify

In the paired workspace read the shared AGENTS.md, Studio-Workflow/BOARD.md
and Studio-Workflow/ROSTER.md from the parent directory. Use the live files,
not archived startup scripts. The lead schedules heavy builds, integration,
independent review, shared records and publication. Work through the assigned
outcome, consumer checks and fixes autonomously. Report blocking decisions,
collisions or safety issues promptly and return one consolidated handoff.
Respect the higher of the owner-specified reserve and the standing reserve,
including all in-flight work.

Before assigning or revising work, compare the plan with local code, pending
changes and active assignments. Drop completed or duplicate scope. Each team
owns one or two substantial features per run, integrated through the actual
game or editor. Require observable improvement against the baseline. Time,
line counts and isolated tests cannot establish delivery. Team and
subagent briefs contain only the technical goal and current behavior, the
specific gap, owned paths and task-specific constraints, and measurable
acceptance at the consumer. Leave implementation choices to the assigned specialist.
Keep standing instructions out of briefs. Research, planning and documentation
must support a technical decision or implementation check.

For substantive development and review, use Graphify to find the affected
symbol, callers or impact and linked tests. Query each repository separately
for shared contracts. In a paired workspace follow the parent directory's
Studio-Workflow/skills/graphify-development/SKILL.md and run
Studio-Workflow/Check-Graph.ps1 with the repository and graph commitSha.
In a standalone checkout compare commitSha with `git rev-parse HEAD`, inspect
`git status --short`, and diff relevant paths from the graph revision when
available. Verify local callers, build switches, assets and tests directly.
Continue locally when the index is missing, partial or stale. Record the
revision, relevant dependency, actual tests and any gap in the handoff.
Never upload private changes to refresh the graph.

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
