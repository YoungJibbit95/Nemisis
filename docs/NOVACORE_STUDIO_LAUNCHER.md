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

Default smoke: actual SDL/Vulkan Studio startup plus real project map check.
The local full tier is not the Linux X11 suite. Hosted native tier invokes the
five existing real interaction scripts using a virtual display and lavapipe.
Each run writes unique diagnostics and JSON with SHA identities, configuration,
executable hashes, actual results and explicit skipped gates. No physical GPU
or manual acceptance claim. Source reachability is checked before build;
failure never falls back to stale executables. No pins edited by either launcher.
