# NET-01 · Helion duel on two graphical clients

The integration lead repeated the graphical duel on the final staged client `66b5e93240daaa3587fde610987a1ebfa4097b8d2d2b950fadc738ff73061850` and server `646741a2ee1a7756280cee989fee15876868c3b8edee76c52ee891b54a3319cf`. Host and clients again agreed on all 22 terminal fields at tick 600. Actor 1 was eliminated at tick 446 and respawned at 536 in this repeat. The original reviewed run below has its own process timing and binaries. [Final-run raw evidence](../../../../../recovery/studio-source-audit-20261127/net-01/final-release/summary.json)

The dedicated host and two independent Vulkan clients reported the same 22 terminal fields at tick 600. Actor 1 was eliminated at tick 440 and respawned at 530. Both clients first showed each life change at the corresponding server snapshot tick. The two clients ran on one Windows machine with a Ryzen 5 5500 and RTX 3070 Ti. Each used its own 1280 × 720 mailbox swapchain, process, input sequence and localhost UDP socket. The host ran at 60 Hz. The test used a 10-second round, a 240-second watchdog and no induced delay or loss.

| Process | Slot | Shots / confirmed hits | Final input ACK | Score | Health | Magazine | Submitted playing frames | Own flash / visible remote firing frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Client A | 0 | 16 / 6 | 583 | 1 | 38 | 14 | 988 | 96 / 96 |
| Client B | 1 | 7 / 4 | 577 | 0 | 150 | 30 | 978 | 35 / 192 |

The host counts shots. Both clients independently confirmed their hits and ACKs. Both terminal records include each player's position, active weapon and holstered ammunition. The host emitted 604 snapshot datagrams totaling 337,557 bytes during the measured round. The largest was 560 bytes. Over 600 ticks, host work p50/p95/p99 was 0.3/0.4/0.6 ms. The maximum was 6.272 ms and zero ticks exceeded 16.67 ms. This short run leaves sustained process lifetime, WAN behavior and long-term memory growth unmeasured.

### Matched images

| View | Own firing | Remote firing | Actor 1 eliminated | Actor 1 respawned |
| --- | --- | --- | --- | --- |
| Client A, slot 0 | [Actor 0, tick 248](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-a/first-person-fire.png) | [Actor 1, tick 298](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-a/remote-fire.png) | [Tick 440](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-a/actor-1-eliminated.png) | [Tick 530](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-a/actor-1-respawned.png) |
| Client B, slot 1 | [Actor 1, tick 292](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-b/first-person-fire.png) | [Actor 0, tick 254](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-b/remote-fire.png) | [Tick 440](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-b/actor-1-eliminated.png) | [Tick 530](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-b/actor-1-respawned.png) |

Both endpoints first submitted the eliminated life at local submission 932, and the restored life at 1088. The SDK captures at 942 and 1098 fell inside those same observed snapshot ticks on each client. In B's two native captures, the HUD shows the redeployment countdown and 0 health, then the indoor spawn, 150 health and a full magazine. The shooter stays outside and continues to see the cleared lane. The indoor spawn occludes the victim from the shooter's camera. The integration lead owns independent visual acceptance.

### Reproduction and identity

From the Nemisis checkout, use an unused output directory. The helper preserves each process log, hashes the logs and eight PNGs, and writes the exact ephemeral endpoint, commands, executable and layout hashes into the run manifest.

```powershell
$b = 'build/playtest-vulkan'
$out = '../recovery/studio-source-audit-20261127/net-01/duel-' + (Get-Date -Format yyyyMMdd-HHmmss)
cmake --build $b --target nemisis_game nemisis_match_server -j 4
python -B tools/check_match_combat.py "$b/nemisis_match_server.exe" "$b/nemisis_game.exe" $out --runtime-root $b --two-clients --screenshots --capture-every 12
ctest --test-dir $b -R 'match_codec|hosted_match|local_facility_duel' --no-tests=error --output-on-failure
ctest --test-dir ../Novacore-Engine/build/windows-vs2022-no-deps -C Debug -R netcode --no-tests=error --output-on-failure
```

The Release was built with CLion 2026.1.4 MinGW from dirty Nemisis `e1d8801bb249bacb3afd0c8377d1bc08f4be481c` and dirty NovaCore `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`. Client SHA-256 was `c75ca51ebecaeacd382634250bb33ba50da8bb10534086cdaa4cd0e1bd30e2ab`, host `098164758ee43464c4a7b0a842f5a644cb611b5acabc53e21fc8db8bbb77bb95`. Helion used lore wire revision `0x4d415406`. The dedicated host applied the ordinary commands and emitted snapshots. Each graphical process used its decoded authoritative frame for the result and drew its predicted view. [Run manifest and all hashes](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/summary.json) · [Host](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/server.log) · [Client A](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-a.log) · [Client B](../../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-b.log)

The existing firefight route deliberately keeps both operators alive. The new opt-in `--match-respawn-check` keeps its opening exchange and then allows slot 0 to continue firing from tick 400 until the opponent changes life. The normal match rules produce the elimination and respawn. Input generation, life sampling and terminal result output are in GameApp; the regular host and client share the existing result formatter. MatchCommandLine and main validate the option. The Python driver rejects unequal final fields, incorrect local confirmations, missed life phases and inconsistent render submissions. Four individual in-memory mutations to real logs (terminal ammo, ACK, life sample and host death event) each failed. The retained original one-bot fixture passed its previous parser contract. [Driver](../../../../tools/check_match_combat.py)

The first attempt exited during early option parsing. Both logs were retained. Extending the existing match-option allowlist fixed the launch. The new run used a fresh directory and both clients exited cleanly. The three focused Release CTests passed after the parser correction in 35.99 seconds. The NovaCore Debug netcode test passed in 0.17 seconds. [First attempt](../../../../../recovery/studio-source-audit-20261127/net-01/duel-01/summary.json) · [Focused regression log](../../../../../recovery/studio-source-audit-20261127/net-01/final-hosted-fixtures.log)

### Independent REN-01 baseline review

The three existing 1920 × 1080 Helion 6v6 captures used a dedicated host, one Vulkan client, eleven moving headless players, automatic GPU skinning, built-in settings and mailbox presentation. The driver was NVIDIA 616.92. All three had 120 host ticks of warmup and measured ticks 120–479. The window contained 13,754 consecutive submission IDs across three launches. Each CPU row, frame interval, backend acceptance and completed GPU sample joined to the same submission within its own run. All three launches used the same original client `40724067…a3fe38` and server `c713a49e…52076`. Staged content identities matched before and after the series. [Producer manifest](../../../../../recovery/studio-source-audit-20261127/helion-6v6/summary.json)

| Run | Submissions | Application wall p50 / p95 / p99, ms | Sum of timed GPU passes p50 / p95 / p99, ms | App work p99, ms | Host p50 / p95 / p99, ms |
| --- | ---: | --- | --- | ---: | --- |
| 1 | 4,562 | 1.1717 / 2.1374 / 2.4052 | 0.77011 / 0.94637 / 1.02752 | 2.3428 | 0.6 / 1.0 / 1.2 |
| 2 | 4,458 | 1.2180 / 2.1812 / 2.5182 | 0.77958 / 0.94675 / 1.26224 | 2.4687 | 0.6 / 1.0 / 1.2 |
| 3 | 4,734 | 1.1191 / 2.1405 / 2.4757 | 0.72099 / 0.94003 / 1.01917 | 2.3655 | 0.6 / 1.0 / 1.5 |

Nearest-rank percentiles were recomputed from native CSVs. The slowest application wall interval was 4.4309 ms. Zero exceeded 1000/165 ms. Across the three windows, the GPU ran 24,696 / 24,626 / 23,079 deformation dispatches for 256,353,408 / 255,568,848 / 238,230,072 vertices. The world submitted 8,782,806,822 / 8,652,537,990 / 7,067,125,395 indices. The shadow passes submitted 6,211,037,484 / 6,089,127,468 / 5,088,625,779. The final run represents a different observed distribution of visible geometry on the same scripted route.

The material image cache reported 71 resident textures, 593,925,120 bytes against a 1 GiB envelope, and zero rejected allocations in each run. Total device residency, transient allocation bytes, total uploads per frame, per-process private memory, display scanout and full GPU-frame timestamp coverage were unavailable. These windows measure warm app submission intervals and a sum of paired timed GPU passes. They do not measure long-running growth.

The earlier controlled 6v6 experiment enabled either CPU skinning or GPU deformation on the same archived executable using immediate presentation. Reanalyzing that series identified three qualified pairs plus one rejected GPU attempt. In pair one, renderer-return p95 was 46.7395 ms (377 CPU-path frames) and 2.3033 ms (4,212 GPU-path frames). CPU-path palette accepts were zero. GPU-path accepts were 716 local and 1,384 remote. This archived experiment supports attribution to the skinning switch only on that build and presentation mode. The retained mailbox numbers characterize the later producer baseline. [Controlled comparison](../../../../../recovery/studio-source-audit-20261127/net-01/ren-independent/historical-skinning-control.json)

```powershell
$raw = '../recovery/studio-source-audit-20261127'
1..3 | ForEach-Object {
    $run = 'run-{0:D2}' -f $_
    python -B tools/analyze_match_frames.py "$raw/helion-6v6/$run" --verify-run --output "$raw/net-01/ren-independent/$run.json"
}
$archive = 'docs/recovery/visual/2026-11-22-helion-165'
python -B tools/analyze_match_frames.py "$archive/final-squad-cpu" --against "$archive/final-squad-gpu" --output "$raw/net-01/ren-independent/historical-skinning-control.json"
python -B tests/match_profile_analysis_tests.py
```

The telemetry fixture passed all 11 checks. Applied local procedures covered authoritative UDP and reconciliation (`novacore-networking`, `multiplayer-netcode-patterns`), per-actor pose lifetime (`third-person-character-animation`), failure and regression checks (`verification-loop`), submitted work and paired timing (`novacore-rendering-performance`, `match-telemetry-review`, `performance-budgeting`), cache scope and lifetime (`memory-budgeting`, `studio-soak-testing`). Inputs included the project board, roster and local source audit, HOSTING, PERFORMANCE_BUDGETS, HELION_MATCH_165HZ, FacilityMatchCodec, MatchRules, GameAppMatch and the engine netcode fixture. All diagnostics used local project tools. NET-01 graphical validation and REN-01 baseline review have separate capture identities and workloads.
