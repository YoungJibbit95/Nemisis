# Local matches on Windows

Build the **nemisis_match_server** and **nemisis_game** targets in the same checkout. Double-click **LocalMatch.cmd** in the project root. Choose **Create** to leave a server running, or **Host + play** to start a client too. The launcher checks common CLion output folders. For a custom build use the executable directory explicitly.

```powershell
.\LocalMatch.cmd -Action Start -Bin ".\cmake-build-release" -Map helion -Mode tdm -Team 2 -Bots 3 -Port 27120 -Score 20 -Seconds 300
.\LocalMatch.cmd -Action List
.\LocalMatch.cmd -Action Join -Port 27120 -Bin ".\cmake-build-release"
.\LocalMatch.cmd -Action Stop -Port 27120
```

The same options work with `tools\LocalMatch.ps1`. For a normal CLion launch open **Game Modes → Local Servers**, select a **JOIN** row and click or press Enter. Rows show the map, UDP port, players (P), bots (B), team size and status. Select a row to see rules and time. The old direct shortcut still targets port 27015. A run configuration can also pass `--join-local=27120` to the game.

All four maps support Duel with one player per team. In TDM, Outer Facility and Dev Range allow 1 through 6 per team, Helion allows 2 or 6 and Nysa allows 2. Bots occupy the last seats. A 2v2 with three bots starts as soon as the single human confirms the map. With two bots it waits for two humans. Playing and full rounds reject late admission. After a round the server reopens its lobby.

For direct CLion server launches, use e.g. `--bind=127.0.0.1 --match-server=27120 --round=helion,tdm,2,20,300 --match-bots=3`. Use the project root as working directory. Repeated rounds must each leave a human seat. All local launcher traffic uses IPv4 loopback. Servers advertise status to the current Windows user in `%LOCALAPPDATA%\Nemisis\LocalServers`. Listings expire after four seconds without a heartbeat. Use **Stop** before closing the session. Leaving the menu open is optional.
