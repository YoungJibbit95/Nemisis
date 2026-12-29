# NovaCore Studio launcher

From an existing Nemisis checkout on Windows, with Git, VS 2022 x64,
CMake, Python and the Vulkan/SDL dependencies installed:

    .\tools\Launch-NovaCoreStudio.ps1

Fetch origin/main for both projects. Select the newest game Main and its exact
matching engine pins, verify engine reachability, and create separate clean
detached worktrees. A newer engine Main is reported but never silently substituted.
Relative custom map/save/keymap/layout paths are resolved against the original
game checkout; the default map belongs to the selected source. Personal layout
defaults to build/studio-personal/studio.ini in the original checkout.

The default example is **Nysa Sample Bay**. The map uses two pressure portals,
the STRATA spectrometer and the sample vault from the Nemisis catalog. In
**Map & World**, select a mesh in the hierarchy, edit its transform in the
inspector, and use **File → Save As** to save a working copy in your project.
**Play Map** opens the saved world in the Nemisis executable. To resume an
existing working copy, pass its path with `-Map`. Older game revisions retain
their original example when they do not contain the sample bay.

The editable maps live in `configs/maps/*.world.json`. To resurface the
Sample Bay floor, select **Sample laboratory deck** and use **Inspector →
Base color texture**. The project includes 20 surfaces including Nysa forest floor, wet concrete, ice, basalt and industrial metal. Set
**UV tiling**, press Enter and save. **Shading** previews base color, world
normals and lit shading. **Original surface** restores the original material.
The multiplayer Nysa-3 environment has separate prototype and cooked assets.

The Studio smoke test opens the requested map and the real Nemisis catalog.
Its report compares the loaded world, object and catalog counts, mesh
instances and distinct resident meshes with the input files. The hosted
native interaction suite also edits the selected example and reopens its
saved map. World editing covers boxes, markers, mesh placement, transforms
and construction. Character and Animation preview imported rigs and clips.

Modes: -BuildOnly builds without tests/interactive launch; -TestOnly checks an
existing successful build stamp and executable hashes, then tests without
interactive launch; -FullValidation adds CPU/editor/KCC and game Vulkan checks
to the local smoke tier. -ValidateOnly checks revisions without building.
-NoUpdate uses cached origin refs (not a freshness claim) and an existing
configured FetchContent cache for builds. -GameRef editor/... and -CandidateRef
editor/... are explicit nonproduction evaluation paths. -Workspace selects a
supported native workspace when the selected engine exposes that CLI; otherwise
launch refuses. Engine and game SHA labels are passed to supported Studio builds.
Existing
Launch-WorldEditor.ps1 behavior remains for legacy callers.

The default smoke tier also checks the map with the game executable.
The hosted native tier exercises editor interaction using a virtual display
and lavapipe. The full local tier runs on the workstation's Vulkan device.
Each run writes unique diagnostics and JSON with SHA identities, configuration,
executable hashes, actual results and explicit skipped gates. No physical GPU
or manual acceptance claim. Source reachability is checked before build;
failure never falls back to stale executables. No pins edited by either launcher.

## Nysa-3 in World Studio

Run the CLion profile **NovaCore World Studio - Nysa-3** from the Nemisis Debug configuration. It opens `assets/maps/prototypes/nysa.map` with the game’s asset catalog. **File → Save As** writes a playable `.map` copy. Reopen that copy to continue editing. **Play Map** starts the current saved file with the full Nysa-3 prototype player.

The hierarchy includes the cooked core and detail meshes, the existing field instruments and lab models, the local player start, point lights and collision boxes. The four team spawn markers come from the authoritative `assets/maps/multiplayer/nysa.match`. The match roster, baked layers and sky resources are fixed references. Use the existing asset cook to change baked architecture.

- Move a native model or point light to update its original placement. A native model supports yaw directly. A texture override, scale or other rotation promotes a model or instrument to an individually placed Studio mesh. That instance uses its selected asset and material in the player.
- Move the associated collision proxy independently when moving a native model. A box named **Collision | …** controls its player collider. For a placed mesh, choose **Inspector → Collision → Box collider** to block the player with the transformed mesh bounds, or **Off** to walk through it. The asset default enables blocking for A2 wallrun panels, including panels saved in older maps. Save the map and start **Play Map** to test the change.
- The player retains the day/night skies, lighting, atmospheric effects and the prototype’s normal streaming and distance-based detail. The source format stores new objects in a trailing `studio-world` section. The prototype reader validates the complete file before Studio replaces the destination.
- Save copies outside `assets/maps/prototypes` when testing variations. The asset cook generates the canonical gameplay layout.

From the game root, use `cmake-build-debug/nemisis_game.exe --map path/to/copy.map --check-map` for CPU validation and `--vulkan-smoke` for a bounded full-map render. Run `ctest --test-dir cmake-build-debug -R nemisis_nysa_editor_map_tests --output-on-failure` for the native source, object transforms, protected layers, promotion, copy and player-reader regression.
## Adjust the operator's M4

Open the **Character** workspace and expand **Equipped weapon** on the normal operator. Select a hand anchor and a weapon socket, then drag **Grip offset (m)** and **Pitch / yaw / roll** while previewing the desired animation. **Correction applies to** selects all clips or one named clip. **Save gameplay grip** updates `configs/characters/operator_m4.grip.json`. Restart the game to test the saved attachment. The imported character animation remains the source of the hand motion.
