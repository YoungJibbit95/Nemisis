# Authored world playtest candidate (Phase A)

<p align="center"><img src="branding/documentation.svg" alt="Project Nemisis technical documentation" width="1040"></p>

<sub>[Repository home](../README.md) · [Documentation](./)</sub>

Both engine pins now target the actual integrated NovaCore main revision
cac2d00b112a4585019ba2595d2dd692829d30fd (merged NovaCore #63). The integration PR is not yet merged; exact-head consumer CI,
independent review and applicable physical-GPU acceptance remain required.

Supported: schema-1 and schema-2 documents, one spawn marker, up to 4096
objects, axis-aligned solid boxes and nonblocking visible boxes. IDs are
preserved. Schema 2 additionally supports render-only static mesh instances
resolved through the actual project catalog; mesh collision is not supported.
Unknown content and unsafe spawn clearance are errors. Existing greybox
rendering and collision consume the same box list; no hardcoded range targets,
props or synthetic boundary collisions. Local profile excludes network and
legacy map modes. Leaving the scene by a large safety margin respawns the
player, not invisible walls. Escape exits; P resets. Advanced movement,
graphical acceptance and visual parity still require validation.

## CPU validation (no window or GPU)

    cmake --preset windows-vs2022-no-deps
    cmake --build --preset windows-vs2022-no-deps --target nemisis_game nemisis_authored_world_tests
    ctest --test-dir build/windows-vs2022-no-deps -C Debug -R nemisis_authored --output-on-failure
    .\build\windows-vs2022-no-deps\Debug\nemisis_game.exe --map .\configs\maps\editor-room.world.json --check-map

Use isolated game and engine worktrees; configure with
-DNOVACORE_ENGINE_ROOT=<absolute-engine-worktree> as needed.

## Graphical candidate (unverified here)

    cmake --preset windows-msvc-debug -DNOVACORE_ENGINE_ROOT=<absolute-engine-worktree>
    cmake --build --preset windows-msvc-debug --target nemisis_game
    .\build\windows-msvc-debug\Debug\nemisis_game.exe --map .\configs\maps\editor-room.world.json

Run from the game checkout so configs/cooked assets resolve. Launch requires
actual Vulkan. Open the same JSON in the editor, save to a separate path,
walk through the central doorway, test wall and nonblocking box, exit and
relaunch against modified JSON without rebuilding. Capture real GPU logs and
screenshots. Do not overwrite the shipped release.


## Same-engine modular candidate

Use the pinned engine branch main for both the
editor and game. In the Nemisis worktree:

    cmake --preset windows-msvc-debug -DNOVACORE_ENGINE_ROOT=<absolute-pinned-engine-worktree> -DNOVACORE_BUILD_WORLD_EDITOR=ON -DNOVACORE_REQUIRE_EDITOR_NATIVE=ON
    cmake --build --preset windows-msvc-debug --target nemisis_game novacore_world_editor
    .\build\windows-msvc-debug\Debug\nemisis_game.exe --map .\configs\maps\editor-room.world.json --vulkan-smoke

The smoke exits successfully only after actual Vulkan world frame submission,
authored spawn validation and render/static collider parity checks. The automated
Linux software-Vulkan job drives the real editor on a virtual 1280x800 display,
selects door-left in the hierarchy, changes X by 0.25 m, saves, launches Play Map,
reopens and resaves, and loads both files with the same game executable.
The job is a candidate test; do not claim success until its current-head CI passes.
Physical GPU and human interactive/visual acceptance remain required.


## Readiness regression

The original CI artifact (run 46166234933, job 141044266761) contained
successful Vulkan initialization and world/UI draw-submission messages, despite
a timeout waiting for the buffered backend log. The interaction harness now
waits for the editor's explicitly flushed submitted-frame readiness line and
checks the frame count, geometry count and extent while the process is alive.
It also waits for a flushed successful child-process exit report and verifies
the game executable hash remains unchanged throughout the original/modified
map tests. The existing readiness deadline was not increased.


The next run (46167732560) confirmed the readiness signal, editor modification
of door-left X from -3 to -2.75, saved JSON, actual game launch and exit code
zero. Its remaining failure was an X11 BadWindow after xdotool windowclose
destroyed the client window without a window manager. The harness now sends
the advertised WM_DELETE_WINDOW ClientMessage and requires zero editor exit
status plus renderer cleanup. The message layout/protocol was exercised with a
real X11 client under local Xvfb before publication. This does not alter the
editor's graphical acceptance criteria or disable any test.


## Windows one-command launcher

From the Nemisis checkout:

    powershell -NoProfile -File .\tools\Launch-WorldEditor.ps1

The launcher checks the two identical engine pins and verifies their
reachability from the fetched remote main. It creates a separate detached
engine worktree under build/world-editor-local and an isolated incremental
Debug build for both executables. It never resets, stashes, or overwrites your
existing release. It launches from the project root so the asset catalog and
cooked data resolve. It opens the example map without authorizing overwrite.

For an integrated engine pin, launch the docked Studio without CandidateRef:

    powershell -NoProfile -File .\tools\Launch-WorldEditor.ps1 -StudioUi

Use -EngineRepository to locate a different original engine repository,
-EngineCheckout to use an already clean exact pinned engine worktree,
-Map to choose another JSON file, -SaveAs only to authorize a destination,
-ValidateOnly for pin/worktree/catalog checks without building, or -BuildOnly
to build without opening a window. The existing Visual Studio 2022, SDL3,
Vulkan SDK and glslc requirements remain. The script does not install tools.

Expected executables under build/world-editor-local/g<12-char game SHA>-e<12-char engine SHA>:
Debug/nemisis_game.exe and Novacore-Engine/Debug/novacore_world_editor.exe.
The launcher reports exact paths only after both are present. The Windows
graphical launch remains a local acceptance gate.


The full revision IDs are recorded in the isolated build directory before
CMake runs. The Windows CI launcher contract uses a disposable local Git
fixture to test exact pin validation, unmerged-revision rejection, explicit
candidate opt-in, dirty checkout rejection and preservation of the original
checkout. It does not build or exercise real graphical hardware.

## Module ownership

The authored document adapter is under `game/include/nemisis/world` and
`game/src/world`, with its own source registration and tests under `tests/world`.
The game still uses the existing greybox rendering and collision contracts;
only the source location/namespace has changed. Editor-specific UI and document
editing remain in NovaCore's optional tool. The existing PowerShell launcher,
round-trip test protocol and map paths are unchanged. This candidate inherits
previously implemented game integration; it does not duplicate or rewrite it.

## Modular extraction regression evidence

At game cb23c435997b5bcf9780c5ff08850e787cd5fb8e and NovaCore 6bb681a9c1c96ed62de075d7e3703e0bdf4aa981, the full native
software Vulkan round-trip passed (run 46390138670, job 141750245069): real
editor startup, eight stable objects, geometry modification, save/reopen,
Play Map child exit 0, original/modified map Vulkan smokes and unchanged
game executable digest. The Windows launcher contract also passed. Both
pins now target the follow-up dependency-light public camera and generic
project launch boundary commit 79a63a40a382a24db8027de93ba4b3bd3bc8384a; repeat all CI gates at this head.
Physical-GPU/manual acceptance and independent review remain outstanding.

## Input and keybind candidate

Hold Space or RMB over the viewport to navigate, WASD/QE fly, Shift boosts,
release to edit. F focuses selection, F1 shows shortcuts. The native test
retains its original mouse-driven wall edit/save/reopen/Play Map checks and
also asserts camera capture, movement, look, release, keyboard save,
modal/numeric focus isolation, duplicate/delete/undo/redo and a custom
camera=V keymap on the reopened document. The Windows launcher accepts
-Keymap <path> and passes it to the editor without editing that file.
No runtime gameplay keymap changed. Prior #66 passed 8/8 exact checks;
this branch requires fresh consumer CI and the actual integrated engine pin
before merging. Physical GPU and independent review are separate gates.

## Integrated Studio UI and asset preview

NovaCore #55 and #62 are merged into main. Prior exact Nemisis #73
1058ecf6bbe34d1dd326aa8df6a1fa22a36f7c32 passed all eight checks.
Nemisis #76 c911b61cebc18a32a2bea54901b573fea3925875 passed native Studio search, inspector, save/reopen,
Play Map and actual project crate GLB preview (job 141794795069). This
aggregate retains the existing native tests and launcher changes once, atop
current game main c27059d792fecdf50bc364803326d79460336085. It now revalidates against integrated engine
6290d0baed15fb5e26f4eb8bd808a5572dfc5fcb, including its renderer changes. No temporary assembly pin.

    powershell -NoProfile -File .\tools\Launch-WorldEditor.ps1 -StudioUi

The launcher uses the real project manifest and optional personal Studio
layout/keymap. Static mesh preview is not asset placement yet. Software Vulkan
is not physical-GPU acceptance. No independent review is claimed.

## Schema 2 static meshes (candidate)

Both engine pins target integrated NovaCore main cac2d00b112a4585019ba2595d2dd692829d30fd (merged #63; tree identical to candidate 5d848068adeac455b394e0974b6dde4da928fe47).
Static GLBs resolve through the actual project catalog and the same bounded
engine loader as Studio. Two instances of the same asset share one CPU import
and one static renderer resource. The common WorldMeshDraw helper supplies
exact position, pitch/yaw/roll and scale. Mesh instances are nonblocking;
explicit authored box collision remains unchanged. Missing/skinned/invalid
assets are errors, not fallback geometry. Existing schema-1 maps and game
modes remain supported. Current-head CI and native placement validation required;
validate the exact integrated engine pin before merging this branch.

The additional native placement test exercises real catalog selection, grid
click, numeric yaw/scale, duplicate, undo/redo, exact saved/reopened map,
shared resource count, CPU map loading and actual game Vulkan smoke without
rebuilding. The original schema-1, Studio and preview tests are retained.
The new native test is pending CI; no manual or physical GPU claim.

## Studio integration recovery

Nemisis #78's prior native workflow 46406864655 failed during compilation:
`DevRangeRigidBodies::setVisual` resolved `assets::GltfMeshData` to the game
namespace after the authored-world adapter exposed it. The definition now
explicitly names the engine types, matching the header; physics behavior is
unchanged. #76 passed four hosted workflows at e3787423. The aggregate
preserves #73's native regression tests and launcher checks, plus #76/#78's
preview and placement coverage. Fresh CI and independent physical-GPU/manual
acceptance are outstanding.

Historical #73 regression: job 141785482878 exposed the unsupported ImGui
InputScalar option. The existing InputText fix and native cancel/commit
regression remain in place.
