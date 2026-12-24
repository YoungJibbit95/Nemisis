# Hosting a Nemisis match

## Start a local match on Windows or macOS

1. Build the client and dedicated server for the same project revision. Open [LocalMatch.cmd](../LocalMatch.cmd) on Windows or [LocalMatch.app](../LocalMatch.app) on macOS from the checkout. The [launcher setup](../tools/LocalMatch.md) lists the Python requirement, one-time Electron download and custom build folders.
2. Choose **Host + Play** for a client and a server together. For a small first match, select Helion, team deathmatch, two players per team and three bots.
3. **Start server** assigns a port automatically and lists the match. Choose **Join selected**, or start the game separately and use **Modes → Local Servers**.
4. Select the match and choose **Stop server** when done. If a listing is missing, verify that the host still runs and that both programs use the same user profile.

Discovery covers the local computer. Use the explicit network instructions below for other machines. The local host menu offers Outer Facility, Dev Range, Helion, Nysa and Aurelia.

### Aurelia on Windows or macOS

Use **LocalMatch.cmd** or **LocalMatch.app** from the checkout. Choose **Aurelia**, **Duel** with one bot or **Team Deathmatch** with three bots, then **Host + play**. To join later use **Start server** and open the local server list in the game. The port is assigned automatically. The server imports the same authored map as the game. Use the project root as working directory when starting a server manually, so it can resolve the catalog and assets.

```sh
./build/playtest-vulkan/nemisis_match_server --match-server=0 --bind=127.0.0.1 --round=aurelia,tdm,2,20,300 --match-bots=3
```

For local weather previews open **F2 → Weather** on a solo map. Rain and snow presets drive both the sky and falling particles. The two sliders independently edit the film and accumulated snow. Select Dry to clear them or Config to restore the map settings. Online matches keep their shared presentation.

<p align="center"><img src="branding/documentation.svg" alt="Project Nemisis technical documentation" width="1040"></p>

<sub>[Repository home](../README.md) · [Documentation](./)</sub>

<p align="center"><img src="branding/diagrams/multiplayer.svg" alt="Conceptual multiplayer flow; see the detailed technical text below" width="1040"></p>

## Play against bots in one window

Run **Nemisis - Latest Dev (Vulkan)** and choose **Play → Private Match**.
The default arena is Nysa-3. Selecting Helion as the deployment map keeps
the match on Helion. You and one bot face two bots. The game hosts the
round in process, so no additional window or server is needed. Escape
returns to Play. If you see **Team spawn blocked**, check the spawn area
against the edited map in Studio, save the correction and retry.

## Run a two-player Nysa duel in CLion

Use the shared `playtest-vulkan` preset with the same checkout for both roles.

1. Run **Nemisis - Nysa-3 Duel Server** once. Wait for `MATCH_LISTEN 27015`
   and `MATCH_ROUND nysa duel 1`. The server binds to loopback only.
2. Run **Nemisis - Nysa-3 Duel Client** twice. Leave the first window open
   while the second joins. Each process connects directly to the server.
   Alternatively, use **Modes → Join local duel** in two game windows.
3. The clock starts when both players are ready. The round lasts three
   minutes or ends at ten points. Empty slots wait for players. Escape
   leaves the match. Stop the server separately in CLion when done.

If the server is unavailable, check the server console for an occupied
port or a map error. Both clients and the server must agree on the Nysa
layout and spawn files. A separate map playtest opens the scene alone.

## Earlier private match captures

The [Play menu](recovery/visual/private-match/menu.png) and
[Outer Facility during respawn](recovery/visual/private-match/outer-facility.png)
are 1280×720 captures of the Vulkan game at `d0e3c382bcd810bbd525cd6fdced1b8e34897707`
with engine `413f73997f6f498a6793fb999a104bd39f49c515`. The second frame
shows two independently posed opponents. This release uses the existing training
weapon and environment presentation on this host revision.

Run `nemisis_game --game --private-match-smoke` from a directory containing the
game assets and configs to repeat the menu, match and Escape paths. In the captured
run the host reached tick 541 with three posed remote operators and 53 bot hits.
Escape released all three mesh handles and the match session. The dedicated,
loopback, private-match, rules, codec and menu tests also passed.

## Inspect a private match

Click **Dev console** on the Play screen or press **O** during the match. Click
a setting to cycle its value. The arrow keys and Enter also work. Escape closes
the panel first and leaves the match on the next press. Bots keep moving while
the panel is open.

**Hit volumes** draws the same rotated head, torso and leg volumes used by the
private host for hit registration. The training range also draws its spherical
targets. **Material textures** changes the material sampling path. **Shadow map**
selects the scene setting, Off, 512, 1024 or 2048. **Contact shadows** controls
the separate lighting effect. **Restore scene settings** clears the overrides.
These settings apply to the current session.

[Native 1280×720 panel during a private match](recovery/visual/private-match/dev-console.png).
The graphical smoke test exercises the buttons and checks the actual draw settings,
48 box edges per live remote operator, and cleanup on exit.

## Dedicated server

Build Nemisis against the NovaCore revision in `cmake/novacore-revision.txt`. The
`nemisis_match_server` target runs the authoritative simulation without a game
window or GPU initialization. Nysa and Helion need the matching
`assets/maps/prototypes/*.map` and `assets/maps/multiplayer/*.match` files
relative to the working directory. Build `nemisis_game` with
the usual graphical preset for players. Use the same protocol build on both ends.

## Start a server

This PowerShell example runs from the Nemisis checkout after building the
Windows dependency-light Release server.

```powershell
.\build\windows-vs2022-no-deps\Release\nemisis_match_server.exe --bind=0.0.0.0 --match-server=27015 --round=outer-facility,duel,1,10,180 --round=dev-range,tdm,6,30,300
```

Each `--round` specifies the map, mode, players per team, score limit and round
duration in seconds, in that order. Both `outer-facility` and `dev-range`
support `duel` (1v1) and `tdm` (one to six players per team). The score limit
accepts 1–10000 and duration accepts 1–3600 seconds. A round starts when all slots are occupied and every player has rendered the
server-selected map and reported ready. The timer remains stopped while players load. Join order alternates teams. A kill awards one point. At
the score or time limit the server sends the final scores, clears the sessions
and opens the next lobby on the same UDP port. The rotation repeats. Players
rejoin to enter the next round. An active player timing out after eight seconds
interrupts the round. A waiting player timing out releases their slot.

With no arguments the dedicated executable serves an Outer Facility duel on
`127.0.0.1:27015`. Set `--bind` to the desired local IPv4 address, or to
`0.0.0.0` to listen on all interfaces. Port zero selects an available port and
prints it on the `MATCH_LISTEN` line. Run one server process per port for
concurrent matches. Stop the process with Ctrl+C.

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

The hosted process test fills both six-player teams, checks the timed result
on every client, then plays the next map through a UDP relay with repeatable
delay and packet loss. The rules test covers movement during rewind, static
cover, friendly blocking and respawn boundaries.
