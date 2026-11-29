---
name: studio-orchestration
description: Coordinate dependency-aware NovaCore/Nemisis studio work, specialist handoffs and local integration.
---

# studio orchestration

## Starting point

Read the owning `AGENTS.md`, `docs/recovery/ROADMAP.md` and `PROGRESS.md`. The current board is `Nemisis/docs/recovery/studio/BOARD.md`; the native roster lives beside it. The user owns creative direction. The lead schedules integration.

Inspect both working trees, consumer pins, source/executable identities and available agents. The shared workspace contains independent Git repositories and historical worktrees.

## Procedure

1. Pick one ready board ID. State repo, scope, dependencies, inputs/skills, deliverable, numeric or observable acceptance, reviewer, validation commands and handoff. Open and apply the selected SKILL files.
2. Assign only disjoint file sets; serialize public engine API changes and consumer pinning. Preserve dirty files. When a clean worktree omits local dependencies, use a unique output path against the actual working tree.
3. Coordinate scarce resources: schedule GPU measurements, Blender renders and large compilations in separate windows. With four live slots including lead, start at most three concurrent specialists.
4. Independently review evidence, fix verified defects, record passed/failed/blocked gates in the board, then approve bounded local integration. The integration lead publishes and merges under the continuous studio delivery gates in the owning AGENTS.md. Read the official usage windows before dispatch, before additional concurrent work and at release checkpoints.

## Acceptance and handoff

A worktree at a historical PR head may silently use an older simulation. A newly written profile is only available to a running session if discovery actually lists it.

Require traceable inputs, exact engine/game identities, independent review, test output and a reproducible next action. Distinguish scripted clients, actual graphics and human visual acceptance.

From the indicated repository root, run:

```powershell
# From the shared workspace
git -C Nemisis status --short --branch
git -C Novacore-Engine status --short --branch
git -C Nemisis worktree list
git -C Novacore-Engine worktree list
```

Update the existing recovery record and board. Keep the original owner on the item until independent evidence and lead integration are recorded.
