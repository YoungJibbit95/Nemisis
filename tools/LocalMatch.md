# Nemisis Local Match

![Electron window after a local 2v2 round, with player and bot occupancy and per-seat results](../docs/recovery/visual/private-match/local-match-desktop.png)

The map count reflects the files in the local checkout.

On a Mac with the project dependencies installed, run these commands from the Nemisis checkout. Keep the matching NovaCore checkout next to it. The playtest build preset includes the dedicated server.

```sh
cmake --preset playtest-vulkan
cmake --build --preset playtest-vulkan
open ./LocalMatch.app
```

If you use an existing custom build folder, run `python3 tools/launch_local_match.py --bin /path/to/build` instead.

**Aurelia with bots** – Choose **Aurelia → Team Deathmatch → 2 per team → 3 bots → Host + play**. Confirm the map in the game. For a duel choose one bot. The first import of the city can take longer. Server and client must use the same map, collision data and assets. After saving a map in Studio, restart the server to reload it. Aurelia Relief Study is a separate solo map.

1. Build **nemisis_match_server** and **nemisis_game** from the same revision. Install Python 3.10 or later. No Node or Tk installation is required.
2. Open **LocalMatch.cmd** on Windows or **LocalMatch.app** on macOS from the project checkout. The first launch downloads Electron 45.8.2 from the Electron GitHub release, verifies its SHA-256 digest and unpacks it in your user cache. Allow a minute for the initial download. Subsequent launches use that copy offline. The dashboard opens in its own Electron window. For nonstandard builds, use `LocalMatch.cmd -Bin "build/playtest-vulkan"` or `python3 tools/launch_local_match.py --bin /path/to/build`.
3. In **Match setup**, choose **Server map**, **Game mode**, **Team size** and **Bot count**. Selecting a server map in the browser also sets this dropdown. Solo maps use **Start playtest** and leave your host configuration in place. **Host + play** and **Start server** always use the map in the server dropdown. **Host + play** starts the dedicated server and opens the game in that match. **Start server** leaves it ready in the list. Use **Join selected**, or **Launch game** and choose the server from **Modes → Local Servers** in the game.
4. Select a server and click **Stop server** when finished. Closing the launcher leaves servers running.

The OS assigns the server's UDP port. The launcher and the game share the same loopback server listings. On Windows they live under `%LOCALAPPDATA%\Nemisis\LocalServers` and on macOS under `~/Nemisis/LocalServers`. Listings expire after four seconds without a heartbeat. Servers bind to IPv4 loopback, so both clients must run on the same machine and use the same local account. Launcher-created server logs are in the adjacent `LocalMatchLogs` folder.

All five server maps support Duel (1v1). In Team Deathmatch, Outer Facility and Dev Range allow 1 through 6 seats per team, Helion allows 2 or 6 and both Nysa-3 and Aurelia allow 2. Bots occupy seats that would otherwise wait for humans. A 2v2 with three bots waits for one human to confirm the map. Busy or full servers reopen their lobbies after the round.

The browser includes both built-in arenas, seven stock prototype maps and the map files in `configs/maps`. Isometric previews use static map solids and a gold spawn marker. They omit dynamic props and may simplify large layouts. Relaunch the app to pick up newly added files. The match server does not expose a bot difficulty setting.

The middle panel charts the selected server's recent human and bot occupancy from its heartbeat. For servers started by this app, it also shows the server console and the last round's points, hits, p95 tick work and datagrams after a round completes.

### Command line

Windows retains the PowerShell launcher and the `-Action`, `-Bin` and match switches.

```powershell
.\LocalMatch.cmd -Action Start -Bin ".\cmake-build-release" -Map helion -Mode tdm -Team 2 -Bots 3 -Port 27120 -Score 20 -Seconds 300
.\LocalMatch.cmd -Action List
.\LocalMatch.cmd -Action Join -Port 27120 -Bin ".\cmake-build-release"
.\LocalMatch.cmd -Action Stop -Port 27120
```

The command-line actions default to port 27015. Pass `-Port 0` to **Start** or **Host** to ask the OS for a free port, then use the printed value for a scripted **Join** or **Stop**. A direct game run can also take `--join-local=27120`.

On macOS, the same arguments work with `python3 tools/launch_local_match.py`. The app bundle is the launch shortcut for this checkout; keep it beside `tools` and `configs`. Its game and server targets must be native macOS builds.

### Verification

Run the following commands from the checkout, substituting your actual build folder.

~~~sh
python3 tools/launch_local_match.py --install
python3 tests/local_match_launcher_test.py --bin build/playtest-vulkan
~~~

The smoke test checks two local servers, automatic ports, a headless UDP match, round data, map previews and API access. It checks graphical launch arguments without opening the game. To verify the desktop path, open Local Match, choose Dev Range, Team Deathmatch, 2v2 and three bots. Start a server, check the listing, join, finish a round and check the per-slot chart. Then stop your server.
