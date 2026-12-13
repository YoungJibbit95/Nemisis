# 19 Project Kanban

<p align="center"><img src="branding/documentation.svg" alt="Project Nemisis technical documentation" width="1040"></p>

<sub>[Repository home](../README.md) · [Documentation](./)</sub>

This file mirrors the active work locally while GitHub Projects also track the larger repo-level milestones.

The [Nexus work packages](development/nexus/README.md) include a
[match and playtest backlog](development/nexus/tasks/BASE.md) and
[regression register](development/nexus/reference/Befunde.md). Use the
linked task IDs when recording evidence for those items.

## Done

- [x] Split NovaCore engine and Nemisis game repositories.
- [x] Add C++23 CMake skeletons.
- [x] Add fixed-tick runtime loop.
- [x] Add custom ECS foundation.
- [x] Add window/input snapshot bridge.
- [x] Add MKB and controller gameplay input.
- [x] Add transient mouse look axes.
- [x] Add movement command simulation foundation.
- [x] Add AR/SMG/shotgun/sidearm weapon data and simulation.
- [x] Add local player entity composition.
- [x] Add command queue and loopback command acknowledgement.
- [x] Add first debug target, shot traces, and target damage.
- [x] Add NovaCore asset manifest, registry, and streaming queue backbone.
- [x] Add Nemisis game asset catalog.
- [x] Add Blender asset plan, agent briefs, and generator script.
- [x] Fix `windows-msvc-debug` so it no longer depends on Ninja or an unset `VCPKG_ROOT`.
- [x] Add SDL debug renderer primitives and bitmap debug text.
- [x] Add barebones main menu, mode selection, dev shooting range entry, and debug overlay.
- [x] Add NovaCore packet bitstream usage for Nemisis command/ack payloads.
- [x] Add relative mouse request flow for active dev-range gameplay.
- [x] Add player health/damage helpers and measured TTK tests.
- [x] Expand debug UI into Gameplay, Network, and Assets pages.
- [x] Fix visible dev launches by auto-fetching SDL3 when vcpkg/package SDL3 is missing.
- [x] Copy MinGW runtime DLLs beside executable targets for direct shell runs.
- [x] Add NovaCore SDL debug line primitives for world/map overlays.
- [x] Add Nemisis `GreyboxWorld` data for the first Dev Shooting Range.
- [x] Draw a visible top-down greybox range with player, view direction, target, cover, ramps, and range markers.
- [x] Spawn the local player from the greybox world definition.
- [x] Generate A0 Blender source/export assets for target, player proxy, first-person arms, soldier proxy, AR, SMG, sidearm, and arena kit.
- [x] Add NovaCore glTF metadata validation and mesh-handle placeholders.
- [x] Bind generated A0 Nemisis assets into NovaCore `MeshCatalog` handles.
- [x] Add first greybox collision queries for bounds, cover/walls, and floor grounding.
- [x] Surface mesh/metadata readiness and collision state in debug telemetry/UI.
- [x] Add NovaCore GLB scene-info import and attach imported A0 scene totals to Nemisis mesh handles.
- [x] Surface imported asset and mesh/node totals in startup logs and the Assets debug page.
- [x] Add NovaCore CPU GLB mesh extraction for positions, optional normals/UVs, and indices.
- [x] Attach extracted A0 mesh data to Nemisis mesh handles and surface primitive/vertex/index totals.
- [x] Add NovaCore Vulkan runtime/device probe and surface detected GPU/runtime in logs/debug UI.
- [x] Add A0 environment GLB wireframe preview from extracted CPU mesh data.
- [x] Expose Vulkan SDK `F:\VulkanSDK\1.4.350.0` to the CMake build.
- [x] Add NovaCore compiled Vulkan backend with swapchain, render pass, framebuffers, sync, clear/present, and first graphics pipeline.
- [x] Add Vulkan shader compilation through `glslc`.
- [x] Add Nemisis `--vulkan`/`--vulkan-smoke-test` and CTest coverage.
- [x] Add NovaCore depth-tested Vulkan world box primitive path.
- [x] Feed Nemisis Dev Range greybox primitives into the Vulkan 3D renderer.
- [x] Add `--vulkan-dev-range-smoke-test` and CTest coverage.
- [x] Add NovaCore Vulkan GLB mesh upload with staging buffers and indexed draw submission.
- [x] Submit A0 and prototype-pack GLB meshes from Nemisis Dev Range into the Vulkan 3D renderer.
- [x] Generate Blender prototype-pack GLBs for SMG, humanoid, wall, floor, crate, ramp, and target stand.
- [x] Catalog and validate prototype-pack assets as required Dev Sandbox renderables.
- [x] Make `nemisis_game --dev-range` boot directly into the Vulkan 3D Dev Range.
- [x] Disable silent SDL debug fallback for the default Vulkan launch profile.
- [x] Add explicit legacy `--sdl-debug` launch flags.
- [x] Add first-person arms proxy and 3D aim marker to the Vulkan Dev Range.
- [x] Promote mesh rendering into renderer-owned resource handles, Vulkan upload queue, residency stats, and deferred destruction.
- [x] Add `DevRangeRenderSceneBuilder` and `nemisis_dev_range_render_scene_tests`.
- [x] Add NovaCore Vulkan world debug line pipeline and submit Dev Range aim/ground-normal lines.
- [x] Add configurable Dev Range render tuning and `nemisis_render_tuning_tests`.
- [x] Add KCC ramp height sampling, low-step handling, ground normals, and ledge blocking tests.
- [x] Replace snap movement with acceleration, friction, air control, slide duration, slide steering, dash duration, and slide-jump momentum.
- [x] Add `PlayerCameraRig` for natural FPS camera smoothing, FOV kick, head bob, recoil view offsets, weapon sway, and ADS fraction.
- [x] Expand weapon runtime with ADS blend, recoil accumulation/recovery, burst tracking, reload progress, movement spread, and view-kick telemetry.
- [x] Expand hitscan traces with runtime recoil, ADS alpha, airborne/sprint spread penalties, and movement speed.
- [x] Add game-owned `UiCanvas` command layer and route menu/debug primitives through it as the NanoVG-style bridge.
- [x] Add `nemisis_ui_canvas_tests` and `nemisis_player_camera_rig_tests`.
- [x] Verify Windows MSVC Vulkan build and 25/25 CTest suite.
- [x] Generate A1 Blender assets for compact rifle, modern rifle, compact sidearm, stylized operator, and first-person arms.
- [x] Catalog, import, extract, register, and Vulkan-reside 20/20 required Dev Sandbox renderables.
- [x] Make plain `nemisis_game` boot into the Vulkan Main Menu while keeping `--dev-range` for direct range launch.
- [x] Expand main menu into Play, Gamemodes, Loadout, Character, Settings, Account, and Loading screens.
- [x] Add live mouse/controller settings, ADS look scaling, HUD scale, damage-number toggles, and aim-assist flags.
- [x] Add six-slot weapon attachment loadouts and effective-weapon build summaries.
- [x] Feed active attachment builds into weapon simulation, shot tracing, HUD, and loading UI.
- [x] Add Account/Profile stats for K/D, win rate, best weapon, and best operator.
- [x] Bind active first-person weapon and arms to camera/view, ADS, sway, and recoil.
- [x] Add `nemisis_weapon_attachments_tests`, `nemisis_game_settings_tests`, and `nemisis_player_profile_tests`.
- [x] Verify Windows MSVC Vulkan build, direct smoke run, and 28/28 CTest suite.
- [x] Persist runtime settings and active loadout to `configs/user/nemisis_user.json`.
- [x] Add Dev Range session scoring, accuracy, streaks, target respawn, reset feedback, and player health HUD data.
- [x] Add keyboard `P` and controller `Y` Dev Range reset action.
- [x] Add `nemisis_user_settings_persistence_tests` and `nemisis_dev_range_session_tests`.
- [x] Verify Windows MSVC Vulkan build, direct smoke runs, and 30/30 CTest suite.
- [x] Add four-lane `DevTargetRange` with nearest-hit selection, active lane tracking, per-lane respawn, and full reset.
- [x] Render multi-lane Dev Range targets and stands through the Vulkan mesh path.
- [x] Surface target alive/down counts and active lane state in HUD, topdown map, debug telemetry, and sandbox logs.
- [x] Add `nemisis_dev_target_range_tests` and expand target/render/sandbox coverage.
- [x] Verify Windows MSVC Vulkan build, direct smoke runs, and 31/31 CTest suite.
- [x] Add `nemisis_game --menu-flow-smoke-test` through the real game executable for Main Menu, Loading, Dev Range, TDM, and Control screen coverage.
- [x] Surface NovaCore Vulkan backend frame stats in the Nemisis Assets debug page.
- [x] Verify Windows MSVC Vulkan build, menu-flow smoke, Dev Range Vulkan smoke, and 32/32 CTest suite.
- [x] Add NovaCore `PhysicsWorld` bridge for Nemisis greybox collision.
- [x] Add wall-run panel greybox primitives, wall-run surface metadata, wall normals, and wall tangents.
- [x] Add first wall-run movement transition and wall-jump replay coverage.
- [x] Generate A2 Blender visual pack for blackout carbine, modular rifle, striker sidearm, pilot/operator, wall-run panel, slide ramp, cover crate, and range hero prop.
- [x] Catalog, import, extract, register, and render 28/28 required Dev Sandbox renderables.
- [x] Add A2 asset preview rendering through `tools/blender/render_a2_preview.py`.
- [x] Verify NovaCore smoke tests and Nemisis 32/32 CTest suite after the A2/PhysicsWorld block.
- [x] Add Vulkan-native UI primitive rendering for `UiCanvas` rects, lines, and bitmap debug text.
- [x] Surface Vulkan UI draw counts in backend stats and the Nemisis Assets debug page.
- [x] Add movement-tech cues for wall-run gravity activation, gravity boots, double-jump energy platforms, wall-jump detach, and mantle reach.
- [x] Add Dev Range placeholder visuals for gravity boots, arm-button activation, energy-step platforms, and mantle reach.
- [x] Shift A2 weapon generator output toward grounded, realistic, unbranded carbine/rifle/sidearm blockouts.
- [x] Document movement lore and animation requirements for gravity-inverter boots, energy-platform double jumps, and future mantle/climb.
- [x] Add NovaCore mantle probes for reachable cover/ledge tops and ledge-top standing resolution.
- [x] Wire Nemisis mantle candidates through GreyboxCollision, GameApp, MovementSystem, HUD/debug telemetry, and Dev Range debug lines.
- [x] Add `mantle-climb` movement-tech cue and replay/debug/render tests for the first mantle foundation.
- [x] Add NovaCore KCC snap controls for rising jump arcs, airborne step-up gating, configurable wall-run probes, and off-support ledge falling.
- [x] Add Nemisis movement coyote time, jump buffering, wall-run probe tuning, and timed mantle exit.
- [x] Fix Dev Range collision handoff so jump, mantle, wall-run, grounded, and airborne transitions no longer fight each other.
- [x] Add Gameplay debug telemetry for coyote, jump buffer, mantle timer, and wall-run timer.
- [x] Upgrade `UiCanvas` rounded-rectangle commands and apply the first modernized main-menu shell/tabs/rows.
- [x] Remove accidental untracked Node artifacts from the Nemisis checkout.
- [x] Add NovaCore `PhysicsWorld::sweepCharacter` with first-hit fraction, normal, collider id, applied displacement, remaining displacement, and iteration telemetry.
- [x] Integrate swept KCC movement into Nemisis Dev Range player collision before final ground/ramp/wall/mantle resolution.
- [x] Add Vulkan world debug lines and HUD/log diagnostics for requested/applied sweep movement and sweep hit normals.
- [x] Fix Vulkan UI/text screen-space orientation and glyph bit order through NovaCore shaders/backend.
- [x] Add NovaCore character contact manifolds for ground, step, wall, bounds, and sweep contacts.
- [x] Surface contact roles through Nemisis GreyboxCollision, Dev Sandbox logs, Gameplay debug HUD, and Dev Range world debug lines.
- [x] Expand `UiCanvas` with text metrics, fit scaling, shadow/outline text, panels, buttons, pills, and dividers.
- [x] Convert mantle from instant snap to a deterministic fixed-tick climb curve with grounded completion handoff.
- [x] Add NovaCore short-tap input edge retention and pointer-position support.
- [x] Add held input fields for jump, slide, mantle, and reload in gameplay commands plus command packet protocol v2.
- [x] Add slide buffering and held-slide latching for reliable sprint-slide activation.
- [x] Fix mantle activation so held jump/mantle can catch valid ledges and active climb interpolation is not overwritten by collision resolve.
- [x] Improve NovaCore KCC ramp/slide grounding for continuous ramp traversal while preserving disabled airborne step-up.
- [x] Add clickable GameMenu tabs and selectable rows through the unified `nemisis_game` UI path.
- [x] Add temporary A2 runtime collision proxies for visible asset-stage ramp, wall-run panel, cover crate, hero prop, plinths, and backboard.
- [x] Add sibling-folder Project GLB runtime bridge and Dev Range preview placement for user-provided character/weapon assets.
- [x] Add asset-readiness audit tooling/report for Blender/GLB import validation.
- [x] Move user-provided Project character/weapon GLBs into `assets/project_assets` and switch catalog/metadata to repo-local paths.
- [x] Copy and catalog `skybox1.glb` as a first-pass Dev Range sky environment mesh.
- [x] Add NovaCore pitch/roll support for `RenderMesh3D` and use it for camera-following first-person weapon/arms placement.
- [x] Remove first-person debug weapon/hand boxes and scale the real imported weapon models for visible ADS testing.
- [x] Lower the local player body mesh out of the camera head while keeping the Project character visible for player/dummy representation.
- [x] Add Dev Range weapon pickup pads, pickup input, direct weapon switching, and command protocol v3 coverage.
- [x] Improve wall-run entry gates, wider probes, double-jump ordering, wall-run camera lean, and ADS FOV feedback.
- [x] Verify Nemisis 32/32 CTest and NovaCore 1/1 CTest after Project asset integration.
- [x] Add `GameplayInputBuffer` fixed-tick latching for jump, double-jump, slide, reload, pickup, and weapon-switch edges.
- [x] Raise base jump height/airtime tuning and add explicit double-jump buffering for coyote/collision timing windows.
- [x] Split ground-jump and double-jump availability so repeated Space presses do not reopen a ground jump while airborne.
- [x] Replace generic Project weapon transform with per-weapon AR/SMG/shotgun/sidearm import-axis corrections and ADS mount offsets.
- [x] Add camera-linked first-person body plus arms mesh anchors for the weapon presentation layer.
- [x] Replace wall-run/mantle/double-jump arm debug-box cues with first-person arms mesh cue submissions.
- [x] Add NovaCore mesh fill/rim/specular/contrast/saturation lighting controls and Nemisis render tuning coverage.
- [x] Verify Nemisis 32/32 CTest and NovaCore 1/1 CTest after fixed-tick input, movement, first-person, and lighting block.
- [x] Replace the cluttered Dev Range HUD with a resolution-aware playable layout: HP bottom-left, loadout/ammo bottom-right, compact score strip top-center, and a small debug overlay top-left.
- [x] Remove the large target-lane/dummy debug panel from normal gameplay HUD output.
- [x] Fix virtual-canvas pointer mapping so clickable menu UI remains aligned when the window resolution or aspect ratio changes.
- [x] Fix landing-time jump buffering so a buffered jump is not erased when the player lands inside the same fixed tick.
- [x] Add wall-run contact grace and detach cooldown state/tuning to reduce probe-jitter and instant reattach issues.
- [x] Expose double-jump buffer telemetry through sandbox samples, logs, and the compact debug HUD.
- [x] Re-orient first-person Project weapon mounts so long guns are upright and SMG/shotgun/sidearm use forward-facing corrections.
- [x] Add regression coverage for same-tick landing buffered jumps, wallrun grace/cooldown, new wall-run config values, and corrected weapon mount rotations.
- [x] Verify Nemisis 32/32 CTest and NovaCore 1/1 CTest after responsive HUD, KCC jump reliability, wallrun grace, and viewmodel orientation work.
- [x] Add `PlayerAnimation` as the first persistent procedural character/viewmodel animation backbone.
- [x] Drive first-person weapon, body, arms, hand-grip, support-hand, and support-elbow mesh anchors from `CharacterAnimationFrame`.
- [x] Hide the full local third-person body whenever the FPS camera rig is active while keeping camera-linked body/arms/weapon presentation visible.
- [x] Add animation regression coverage for locomotion clips, ADS damping, reload/fire overlays, slide, wallrun, mantle, double-jump energy-platform cues, and reset behavior.
- [x] Add render scene coverage for animated first-person mesh submissions and camera-rig local-body hiding.
- [x] Verify Nemisis 33/33 CTest after character animation backbone and first-person viewmodel rig block.
- [x] Add timed Dev Range drill state with score, best score, lane breakdowns, measured TTK, recoil-control scoring, HUD panel data, sandbox telemetry, and regression tests.
- [x] Verify Nemisis Debug build and 33/33 CTest after timed Dev Range drill, TTK, and recoil-control scoring work.
- [x] Add a renderer-owned NovaCore sky pass and switch Dev Range away from the broken large GLB skybox path.
- [x] Keep the old Project skybox GLB as an explicit disabled-sky fallback instead of a normal scene mesh.
- [x] Add per-mesh material fallback response profiles for Project/A1/A2 weapons, characters, environment meshes, and asset debug telemetry.
- [x] Import glTF skins, joints, inverse bind matrices, animation channels, and weighted vertices through NovaCore.
- [x] Play cooked operator/first-person-arm clips through a runtime skeleton and update dynamic Vulkan vertex resources.
- [x] Normalize Project weapon axes, dimensions, origins, muzzle/ejection/grip sockets, and recook Blender exports.
- [x] Upgrade character/arms Blender sources with real armatures plus idle/walk/aim clips.
- [x] Add deterministic animation transitions, event markers, directional locomotion, land/crouch states, and bone/socket poses.
- [x] Improve movement response, air counter-steering, crouch interpolation, hard-landing recovery, slide limits, and wall-run acceleration.
- [x] Add KCC skin width, iterative depenetration, sweep step-up, richer ground/step diagnostics, crouch motor state, and landing telemetry.
- [x] Regenerate prototype map sockets/collision markers and reach a zero-error Blender-enabled readiness audit.

## Doing

- [ ] Expand renderer validation labels and resize stress coverage.
- [ ] Keep UI moving from clickable Vulkan primitive path toward SDF/MSDF text, clipping, batching, focus graph, and richer vector drawing.
- [ ] Add descriptor-backed image/sampler residency so embedded glTF base-color, normal, metallic/roughness, and emissive textures replace fallback material factors.
- [ ] Move skeletal deformation from the current CPU/dynamic-vertex prototype to GPU joint palettes with per-instance animation state.
- [ ] Extend Dev Range drills with recoil graphs, richer lane awards, and future server validation hooks.
- [ ] Continue KCC toward capsule-vs-triangle queries, moving platform rotation, dynamic bodies, and server replay validation.
- [ ] Author reload/fire/mantle/wall-run clips and animation retarget profiles for the final first-person arm rig.
- [ ] Add descriptor-backed PNG sampling and glTF image residency on top of the new cooked UV/material path.
- [ ] Connect NovaCore snapshot baselines/reconciliation primitives to live UDP transport and Nemisis remote-player entities.

## Latest Completed

- [x] Add camera-oriented atmospheric sky rendering with sun, haze, cloud breakup, and runtime tuning.
- [x] Add soft renderer contact shadows for Dev Range actors, props, and weapon-stage assets.
- [x] Add an isolated first-person viewmodel depth/projection layer for held weapons and animated arms.
- [x] Upload cooked UV0 attributes and evaluate per-fragment metallic/roughness micro-surface shading.
- [x] Generate initial weapon/environment PBR PNG texture sets and a deterministic regeneration tool.
- [x] Add camera-look weapon inertia, ADS damping, and landing-settle presentation.
- [x] Layer authored upper-body aim/reload/fire animation over locomotion through NovaCore masks.
- [x] Expand NovaCore KCC with multi-contact sweeps, slopes, steps, snap, moving supports, and landing telemetry.
- [x] Add strict packet envelopes, acknowledgements, snapshot deltas, interpolation, and reconciliation primitives.

## Next Core

- [ ] Cursor policy, raw-input options, and richer controller response curves.
- [ ] Packet simulation for latency, jitter, loss, duplication, and reorder.
- [ ] Vulkan validation debug labels and resize stress tests.
- [ ] Renderer texture/material residency and cross-zone reference counting.
- [ ] Timed mantle attach/climb curves, richer slope/step debug visualization, and capsule-vs-world contact manifolds.
- [ ] Wall-run camera feel, wall detach rules beyond the first cooldown, and surface eligibility tuning.
- [ ] Convert movement-tech debug visuals into authored first-person and third-person animation clips.
- [ ] Promote Project asset import-axis data from hard-coded dev mounts into asset metadata/cooker outputs with socket validation.
- [ ] Upgrade the new NovaCore sky pass from configurable gradient to authored cubemap/atmosphere inputs.
- [ ] Shared server validation for greybox collision and movement corrections.
- [ ] Feed camera/weapon telemetry into prediction-safe replay snapshots for future reconciliation debugging.

## Next Gameplay

- [ ] TDM placeholder match lifecycle.
- [ ] Control placeholder objective lifecycle.
- [ ] Selectable drill variants, lane score breakdown polish, recoil graphs, and measured TTK history panels.
- [ ] Player damage sources, down-state, respawn flow, and future server validation.
- [ ] Recoil/ADS/range-score HUD widgets fed from runtime telemetry.

## Blocked

- [ ] No current engine-core blocker.
