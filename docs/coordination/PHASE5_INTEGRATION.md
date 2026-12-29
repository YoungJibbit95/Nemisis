# Phase 5 integration

Historical integration results. The Phase 4 CPU results do not establish physical handedness or visual acceptance.

## Verified starting revisions

GitHub and local worktrees were checked on 2026-10-18. Original dirty checkouts
and the separate UI worktrees were not changed.

| Repository / work | Revision / state at start |
| --- | --- |
| Nemisis main | f15bc0e07281b4beab6899f4688fd703277d4850; #23 merged |
| Nemisis #25, #26, #27 | e2b0488, 571d264, 2264e27; open Drafts, MSVC/Clang green |
| Nemisis #28 | faf02ea5f22b67f0ed3e4b27718e1c426e800a33; open Draft |
| NovaCore main | 38e718bad65001879b482f8039bff338855e5f0b; #12/#13 merged |
| NovaCore #14 | fb33cb5502e6a4ea59ddc6183329529f25c0c279; open Draft, MSVC/Clang green, conflicts against main |
| Combined engine candidate | 5518818a6b89f20b0ad2ddb3c959116786dd9189; local merge of current main and #14 |
| Combined game candidate | 143efac3693f2743e638f9f130950c61080dbf1a; local merge of #27, current main and #28 |

The combined engine retains both CameraMath and VulkanUiRenderer includes and
both progress records. No renderer or UI implementation was replaced to resolve
the merge. These are candidate branches, not merges to GitHub main.

## Visual and performance evidence

On 2026-10-19 the user explicitly granted the exact frozen Phase 5 Vulkan build
`c04c78b` / engine `cca45a41`. Ready hipfire was inspected and **failed** framing
and grip readability; see [original evidence](../recovery/visual/phase5/README.md).
The subsequent look-down capture includes concurrent user input. GUI automation
was paused for inspection. Shadow/crate comparisons were not run. CPU intersections and contact residuals are insufficient visual
acceptance. All six hosted #33 integration jobs pass independently of that result.

Phase 4 saved only phase4/visual/baseline_hip.jpg. Its manifest records the
accidental post-stop R0 launch; no R0/R1 after image exists. It is qualitative
baseline evidence, not a matched image/performance comparison.
