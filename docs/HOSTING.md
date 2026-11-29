# Hosting a Nemisis match

Choose **Play → Private Match with Bots** for local 2v2 team deathmatch. You and one
bot face two opponents on Nysa-3, or select Helion Station on the map plan first.
Escape returns to the menu. All four participants run in one process and share the
same movement, hit detection, scoring and respawn rules as the dedicated host.

Build Nemisis against the NovaCore revision in `cmake/novacore-revision.txt`. The
`nemisis_match_server` target runs the authoritative simulation without a game
window or GPU initialization. Build `nemisis_game` with the usual graphical
preset for players. The built-in arenas run from the dedicated executable alone.

## Start a server

This PowerShell example runs from the Nemisis checkout after building the
Windows dependency-light Release server.

```powershell
.\build\windows-vs2022-no-deps\Release\nemisis_match_server.exe --bind=0.0.0.0 --match-server=27015 --round=outer-facility,duel,1,10,180 --round=dev-range,tdm,6,30,300
```

Each `--round` specifies the map, mode, players per team, score limit and round
duration in seconds, in that order.

| Map slug | Playable map | Modes |
| --- | --- | --- |
| `helion` | Helion Station | Duel, 1v1 or team deathmatch, 2v2 |
| `nysa` | Nysa-3 | Duel, 1v1 or team deathmatch, 2v2 |
| `outer-facility` | Outer Facility | Duel, 1v1 or team deathmatch, 1v1–6v6 |
| `dev-range` | Dev Range | Duel, 1v1 or team deathmatch, 1v1–6v6 |

For a two-map lore rotation, set
`--round=helion,duel,1,10,180 --round=nysa,tdm,2,20,300` on the same server.
The score limit accepts 1–10000 and duration accepts 1–3600 seconds.
A round starts when all slots are occupied and every player has rendered the
server-selected map and reported ready. The timer remains stopped while players load.
Join order alternates teams. A kill awards one point. At
the score or time limit the server sends the final scores, clears the sessions
and opens the next lobby on the same UDP port. The rotation repeats. Players
rejoin to enter the next round. An active player timing out after eight seconds
interrupts the round. A waiting player timing out releases their slot.

With no arguments the dedicated executable serves an Outer Facility duel on
`127.0.0.1:27015`. Set `--bind` to the desired local IPv4 address, or to
`0.0.0.0` to listen on all interfaces. Port zero selects an available port and
prints it on the `MATCH_LISTEN` line. Run one server process per port for
concurrent matches. Stop the process with Ctrl+C.

For a standalone lore-map host, deploy `assets/maps/prototypes/{helion,nysa}.map`
and `assets/maps/multiplayer/{helion,nysa}.match` relative to the working directory.
CMake stages these four small files in the build and configuration directories.
The art team maintains team starts, yaw, exits and flanks in
`configs/maps/duel/{helion,nysa}.json`. After authoring changes, run
`python tools/assets/validate_lore_duels.py --cook` to regenerate the match
descriptors. Running the same command without `--cook` checks the geometry
and detects stale exports. The host and client read the same match descriptors
and collision geometry. Initial deployment and respawn use the assigned slot.
The host loads every map in the rotation before opening the port. Restart the
host after updating map data so the entire rotation uses the updated version.
The original arenas retain MAT5 network compatibility. Lore rounds negotiate
MAT6 and require matching gameplay geometry and spawn data before the clock starts.

## Join from the game

Pass the server's reachable numeric IPv4 address to the graphical executable,
for example `nemisis_game.exe --join=192.168.1.20:27015`. For a server on the
same PC use `--join-local=27015`. The host chooses the map, teams, spawn
positions, damage, timer and score. Press Escape to return to the menu.

## Network behavior and measurements

The client proves that it can receive replies at its UDP endpoint, then uses the
issued session token for inputs and snapshots. Each input has a sequence number
and the snapshot tick the player saw. The server consumes at most one input per
player per fixed 60 Hz tick. The client predicts local movement and weapon
state, restores the acknowledged authoritative state, then replays pending inputs.
Expired or future shot timestamps use current server poses. Rewind covers up to
12 ticks (200 ms), preserves static cover and checks which life a target was in.

During play the server normally sends 30 snapshots per second. Each includes the
recipient's full prediction baseline and compact state for the other players.
`MATCH_STATS` reports host work per tick in microseconds (including receive,
simulation, encoding and sending), ticks over 16.67 ms, outgoing snapshot
payload bytes, packet count and largest payload. It excludes scheduled sleep
and IP/UDP headers. Percentiles use 100 µs histogram buckets.

From the Nemisis directory, run the regression suite after building the
game, dedicated server and tests.

```powershell
ctest --test-dir build/windows-vs2022-no-deps -C Debug -R 'hosted_match|local_facility_duel|match_rules_tests|match_codec_tests' --output-on-failure
```

The headless hosted test rotates through all four maps, checks the result on
every client, exercises repeatable delay and loss, and verifies rejection of
modified collision geometry or spawn orientation. The rules test covers spawn
clearance, movement during rewind, static cover, friendly blocking and respawn boundaries.

## Profile a moving multiplayer client

Use the optimized Vulkan game with its normal staged assets, character and HUD.
From the Nemisis checkout, run the following command with a new output directory.
It launches a dedicated host, one headless network opponent and one graphical client.

```powershell
python tools/profile_match.py build/playtest-vulkan/nemisis_match_server.exe build/playtest-vulkan/nemisis_game.exe build/helion-match-measurement --runtime-root build/playtest-vulkan --runs 3
```

Both players use normal network inputs to leave their Helion spawn rooms, face
one another and move across the northern apron. The host ends each duel after
600 ticks. The client samples native 1920×1080 during host ticks 120–479 and
requests Vulkan immediate presentation. Check the selected presentation mode
in the report. The logs include the acknowledged inputs, opponent displacement,
animation updates and static-geometry sight checks.

Each run writes the application frame intervals, Vulkan timestamp intervals
paired by submission ID, and per-pass timing CSVs. The series report records
the device, build, asset hashes and fraction over 1000/165 ms. Run one series
at a time on the GPU. This 1v1 movement workload covers one animated opponent
on loopback. The 12-player performance profile, live combat and physical display
latency require separate measurements.

## Check a live Helion firefight

To check a renderer change, rebuild `nemisis_game` in CLion with the
`playtest-vulkan` Release preset. Run the following command from the Nemisis
checkout. It uses the original dedicated host and moving network bot with the
new CLion executable and its staged runtime assets.

```powershell
$outputDir = 'build/helion-combat-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
python tools/check_match_combat.py build/match-profile-release/nemisis_match_server.exe build/playtest-vulkan/nemisis_game.exe $outputDir --runtime-root build/playtest-vulkan --screenshots
```

The two operators fire in alternating bursts. A pass requires authoritative shots
and hits from both slots, acknowledged inputs, a moving bot and a regular finish
at tick 600. The client must submit its own weapon with muzzle-flash geometry and
the visible opponent with an animated firing pose and a weapon mesh. The report
records the Vulkan device, submission IDs and process logs. This is a functional
check. With `--screenshots`, the runner uses the Vulkan SDK screenshot layer
and Pillow to save `first-person-fire.png` and `remote-fire.png` in the new
output directory. Inspect the first image to evaluate the shape of the flash
and sight visibility. Omitting the flag runs the same gameplay checks using logs.
The [original run](recovery/visual/2026-11-22-helion-combat/summary.json) includes
the baseline images and the server and client hashes for comparison.
