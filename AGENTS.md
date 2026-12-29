# AGENTS.md

## Studio planning and owner communication

Use the current owner request and the active plan. In the paired workspace follow the parent AGENTS.md and Studio-Workflow/ROSTER.md. Check the owning recovery record and relevant pending changes once. Reuse that context until the scope or working state changes. The lead consolidates planning, vault and release records at integration or handoff.

## Independent studio assignments and Graphify

For a clear fix, go directly from the affected code to implementation and a focused check. No separate plan, delegation, full build or status document is required for a routine edit. For a larger assignment give the technical goal and current behavior, gap, ownership and constraints, and observable acceptance. Keep corrections with the same owner. Teams choose the implementation and can run isolated builds and local checks independently. Coordinate shared outputs and heavy jobs.

Use Graphify for substantive work and review. Reuse relevant lookups for the same scope and revision. Verify symbols, callers and tests against local changes. Check both repos for shared contracts. In the paired workspace use Studio-Workflow/Check-Graph.ps1 and the Graphify guide. In an isolated checkout compare commitSha with HEAD and the affected paths. Continue locally on missing or stale results. Never upload private changes to refresh the graph.

Automated windowed tests on the shared Windows workstation use the Nemisis private-desktop runner. GPU use requires an active owner-approved window.

Nemisis is the game built on NovaCore. Preserve the playable server-authoritative match while developing requested modes, maps, graphics, tools, launcher and online features.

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
* Keep gameplay-driven HUD separate from developer overlays. Validate frontend changes
  against the requested player or developer workflow.

Record the exact NovaCore revision for every integration validation. Use playable
validation for visible changes before claiming success. Do not migrate/delete
large source assets or rewrite their Git history implicitly.

## Recovery workflow

Work on local main. Preserve other contributors' edits, source assets and the last working build. Size the change to the requested outcome. Combine related implementation, integration and fixes across subsystems where useful. Keep unrelated work separate. Check open PRs and dependencies before publication or when ownership overlaps.

## Validation and Git discipline

Choose checks by impact. Documentation or workflow edits need a consistency and diff check. For code, start with the affected target and existing tests. Add focused regression coverage for new behavior or reproduced failures. Expand to affected consumers for shared contracts. Run the full applicable build at integration or earlier when the risk warrants it. Reuse valid results for unchanged inputs.

Optional dependency-light commands:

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

Keep existing coverage. Verify replacements before retiring obsolete tests. Never hide failures to obtain green CI. Report relevant gaps or failures. Require runtime evidence for visible results and comparable measurements for performance claims.

## Continuous studio delivery

For YoungJibbit95/Novacore-Engine and YoungJibbit95/Nemisis the owner authorizes studio development, local integration, topic commits, pushes, pull requests and individually gated merges. The integration lead owns publication and final merges. Keep all other projects and user edits outside that authority.

The lead checks actual account limits before dispatch, on increasing concurrency and near the reserve. Account for all workers and in-flight work. Respect the owner's limit and at least 5% reserve. Use the lowest remaining allowance across applicable windows. Never buy credits, reset the account or change billing.

| Remaining allowance | Studio action |
| --- | --- |
| Above 30% | Coordinate normal production and checkpoint regularly. |
| Above 15% through 30% | Reduce package size and publish verified increments continuously. |
| Above 10% through 15% | Finish existing increments, collect reviews and prepare releases. |
| Above 5% through 10% | Enter shutdown. Start no new agents. Preserve unfinished branches, complete essential validation and publish eligible work. |
| 5% reserve | Return the final checkpoint before reaching the reserve. Allow for concurrent use and reporting delays. |

Publish each verified package as a scoped PR to main. Check the public base, exact diff, dependencies, rights and private or generated files. Keep unpublished local work separate. Record the revisions, relevant checks and open risks once per package.

Only the lead may merge after independent review, relevant local suites, real Vulkan and visual acceptance where applicable, successful current-head CI, clean scope, mergeability, satisfied dependencies and compatibility with the target. Preserve branch protection, reviews and tests. Avoid force-pushes, duplicate aggregate integration and history rewrites. For engine changes, validate NovaCore independently and its exact candidate in Nemisis. For dependent releases merge the engine first, pin Nemisis to the reachable integrated commit and repeat consumer validation. Verify main revisions and post-merge CI. At shutdown record pending CI, open PRs, exact identities, unfinished work and the next executable action.

Preserve irreplaceable source assets and existing communication safeguards.

Update the lightweight recovery record with commits/PRs, exact engine revisions,
validation, baseline failures, blockers, and the next executable step. Keep
ownership, architecture, and build instructions accurate. Do not describe plans
as implemented or add large competing documentation systems.
