# Studio to local play

Start from the Nemisis checkout. Use **Aurelia - Playtest.cmd** on Windows or
`sh Launch/Studio-Playtest.sh` on a Unix host with a working native Vulkan build.
The optional first argument selects a different saved map. CLion uses the same
flow with the project as working directory and `--map configs/maps/aurelia-reference.world.json`.
Keep the checkout, maps and personal StudioClips together. Builds do not publish personal takes.

## Aurelia bridge and lake

Build the playtest-vulkan targets nemisis_game, nemisis_match_server and novacore_world_editor.
From the checkout run `"Launch\Aurelia - Duel.cmd"` for a scripted M4 duel on a local UDP host.
The first player sprints from spawn through Mercato, Parco and Ponte, stops behind the planter,
aims, misses, hits, sees the return shot and turns into the trees before climbing to Lago.
Both clients and the server use the reference scene. The console prints the session log folder.
Python 3 is required. Each participant has a separate log. Manual play uses your regular game settings.

* -Both opens both scripted viewpoints. Without a switch the opponent runs headless.
* -Probe runs the same two scripted clients without windows and verifies the server trace.
* -Play gives you the first seat for four minutes. Take the path north over the bridge,
  turn right at the end and stop by the planter at X -94.1, Z -38.8. The second player waits
  across the opening at X -93, Z -48 and returns fire after your first confirmed hit.
  The manual session does not score the route.

Open **Aurelia - Bridge Studio.cmd** for the Ponte view at 74 degrees. In **View costs**,
filter for **obj-0101**, select the instance and inspect its geometry. Compare it with
**sen-bot-10-05**. Triangle counts describe mesh data. Individual GPU time is unavailable.
Use **Aurelia - Reference Route.cmd -Original** to revisit the earlier study.

In the Windows `playtest-vulkan` preset, choose **NovaCore Studio - First Person**.
Its `nemisis_first_person_dev` target builds the game and editor, then prepares the
animation catalog from that build's rig. After building, **NovaCore - First Person.cmd**
opens the same editor and catalog. Pass `-Probe` to check a rendered animated rig
without changing the editor layout. A probe requires a Vulkan device.

1. Open First Person in Studio using the cooked M4 arms. Capture a pose, change
   a joint, set keys and choose **Save as new take** with a fresh name.
2. With the M4 equipped, the newest compatible `StudioClips/take-*/motion.nct`
   loops automatically. A running preview checks about once per second.
   Explicit joint tracks override normal hand solving on those joints.
   Untouched joints continue using gameplay motion. A static edit holds its pose.
   Move a take out of the library to fall back to the previous one, or move
   the whole library aside for normal gameplay. Source meshes are unchanged.
3. Save the **same file** in the map editor. The standalone playtest checks the
   settled file and starts a fresh local session at spawn, rebuilding physics
   and rendering. Invalid maps leave the current session running. Save As
   requires starting that other file. Main-menu sessions load maps on entry.

Use matching engine pins, the playtest-vulkan preset (project FPS cook and hand
IK enabled) and the project root on both computers. On macOS a native Vulkan
setup and the build dependencies are required. This is a source workflow,
not a prebuilt Mac application. For an alternate build use NEMISIS_GAME.
For CPU verification run nemisis_player_skeletal_animator_tests. The optional
`--studio-cook /absolute/build/project-fps-candidate` check requires an empty
scratch working directory and verifies a wrist edit on the cooked arm/body rig.

## Install Studio on a chosen Windows drive

After building the Release playtest preset, set the parent folder in the
PowerShell session that runs setup. For example, from the checkout run

```powershell
$env:NOVACORE_STUDIO_LOCATION = 'F:\Games'
& '.\Launch\NovaCore - Studio Setup.cmd' install
& '.\Launch\NovaCore - Studio Setup.cmd' validate
& '.\Launch\NovaCore - Studio.cmd' -Installed
```

The editor and playtest game run from the same version under
`NovaCore Studio\current`. The shortcuts live under `Shortcuts\NovaCore Studio`.
Keep the checkout, its assets and matching build shaders available. Use the same
location with `update`, `rollback` or `uninstall`. Personal layouts in
`Settings\NovaCore Studio\Layouts` survive removal. Omitting the variable
continues to select the original per-user location. For direct use of
`tools/studio/studio_setup.py` the equivalent option is `--location F:\Games`.

## Aurelia 6v6

Run **Nemisis - Aurelia 6v6** in CLion or **Aurelia - 6v6.cmd** on Windows.
This starts one private loopback host, 11 bots and the local player. The
first team to reach 60 points wins, with a five-minute limit. Close the game
to stop the private host. Use LocalMatch and select Aurelia, TDM, 6 per side
to leave seats open for friends. The duel and 2v2 openings remain at the
market. The two full squads start behind the northern and southern buildings.
Use matching game and server versions because the map handshake includes
both sets of starts.

## Aurelia Benchmark

Build the playtest-vulkan desktop target and run **Nemisis - Aurelia Benchmark**
in CLion or open **Aurelia - Benchmark.cmd**. A private loopback host, one
opponent and one Vulkan client run a scripted duel at 1920 × 1080 with the
High preset at native world resolution. The summary shows median and p99
present intervals, the percentage within 6.06 ms and consecutive misses.
The complete log, content identities and results.json are in a fresh folder
under build/playtest-vulkan/benchmarks. Use the same build and content for
repeat runs. Launching the script with -Probe runs two CPU clients, verifies
both finish at tick 600 and exits without opening a game window.
