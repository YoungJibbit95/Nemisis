# R2-NET · Helion, local UDP and native Vulkan

Two native clients passed the clean and impaired duels. Four native rendering clients plus eight independent UDP bots passed the full 6v6 combat and visual workload. Six native clients plus six bots reached tick 600 twice. Those runs missed the workload acceptance criteria. Independent review belongs to the integration lead.

## Duel results

Both clients and the dedicated host agreed on all 22 terminal fields at tick 600 in each round. Slot 0 scored once in both rounds. Each client retained four 1280 × 720 SDK captures with submission identity. Client A (slot 1) shows the outdoor REDEPLOY countdown, followed by the indoor spawn and 150 health. Client B (slot 0) stays outside. Flash and remote firing are attributed by submitted-frame telemetry. [Paired visual evidence](duels.jpg) · [Clean manifest, raw logs and PNG hashes](../../../../../../recovery/studio-round-2/network/clean/summary.json) · [Impaired manifest](../../../../../../recovery/studio-round-2/network/impaired/summary.json)

| Metric | Direct UDP | Seed 2711 |
|---|---:|---:|
| Slot 0 shots / confirmed hits / final input ACK | 21 / 6 / 581 | 16 / 6 / 572 |
| Slot 1 shots / confirmed hits / final input ACK | 8 / 1 / 575 | 12 / 2 / 576 |
| Host elimination / respawn tick, actor 1 | 477 / 567 | 450 / 540 |
| First observed host ticks for elimination / respawn, A | 484 / 572 | 455 / 547 |
| First observed host ticks for elimination / respawn, B | 478 / 570 | 451 / 541 |
| Submitted playing frames per view | 616 | 592 |

The fixture assigns independent seeded one-way delays uniformly from 20 to 46 ms. Each uplink drops every eleventh packet and each downlink drops every thirteenth. Client A dropped 54/597 outgoing and 24/319 incoming. B dropped 54/600 and 24/323. Actual relay hold p50/p95 was 39.8/55.2 ms outbound and 45.3/47.2 ms inbound for A, 40.1/54.6 and 45.6/47.3 ms for B. A/B uplinks forwarded 340/346 packets after a higher ordinal. These timings include host scheduling. The seed fixes the delay sequence, while process timing and slot assignment can vary.

## Six versus six

All runs used twelve network processes plus the server, Helion TDM, a 600-tick round, and native 1920 × 1080 immediate presentation on each rendered view. Tick statistics are from the dedicated server. VRAM is device-wide and sampled, and available RAM is machine-wide. [Four native views](roster.jpg) · [Two-view acceptance](../../../../../../recovery/studio-round-2/network/roster02/summary.json) · [Four-view acceptance](../../../../../../recovery/studio-round-2/network/roster04/summary.json)

| Rendered + headless | Workload | VRAM peak / min free MiB | Min free RAM MiB | Host p99 / max ms |
|---|---|---:|---:|---:|
| 2 + 10 | Passed | 3,513 / 4,505 | 14,457 | 10.7 / 57.4 |
| 4 + 8 | Passed | 5,385 / 2,633 | 11,647 | 8.7 / 19.3 |
| 6 + 6 | Bot 0 had zero moving-visible samples and four slots recorded zero shots | 6,983 / 1,035 | 10,518 | 5.4 / 15.1 |
| 6 + 6, less frequent capture | Every slot fired. Only slot 6 landed a hit in the measurement window | 6,952 / 1,066 | 10,806 | 5.0 / 19.4 |

At four native views each observed all eleven remote slot IDs across its route, with 233–312 frames showing moving visible remote pose updates. All four matched their slot's host ACK. Their p99 wall times with SDK readback were 261–286 ms. These simultaneous capture figures include shared CPU, GPU and disk work. The server exceeded its 60 Hz budget on one tick. Four PNG sets cover near, medium and far remote geometry. Both six-view rejection records and raw process logs remain available. The six-view measurements leave about 1 GiB device headroom on this RTX 3070 Ti. Twelve native clients on independent machines and a twelve-view performance verdict remain open. [First six-view run](../../../../../../recovery/studio-round-2/network/roster06/summary.json) · [Less frequent capture](../../../../../../recovery/studio-round-2/network/roster06-sparse/summary.json) · [Device and process samples](../../../../../../recovery/studio-round-2/network)

## Replication and procedure

The normal local command path goes through FacilityMatchClient::tick. The client numbers the input, predicts it through MatchArena::simulate and sends the oldest unacknowledged input plus up to seven recent inputs. The host consumes the contiguous command, advances its 60 Hz simulation and broadcasts authoritative snapshots every second tick. The client accepts the newest applicable snapshot, restores the acknowledged actor and replays outstanding inputs. In the native probe, input 1 predicted Z = −25.9872 / −16.0128 for slots 0/1. The host and both reconciled clients reported those same values at tick 3, ACK 1. The graphical duels establish terminal agreement and event receipt. They do not emit numeric per-frame correction distance. [Full test trace](../../../../../../recovery/studio-round-2/network/game-test-detail.log)

The starting client maintained separate animation/pose state per slot but placed roots directly from the latest authoritative position and yaw. That observation triggered the subsequent graphical playback repair. Both direct and impaired duels exercised intermediate remote roots. The final release repeated the four-view roster with all twelve slots ready at the start. [Playback repair and evidence](../combat/HANDOFF.md) · [Integrated roster](../../../../../../recovery/studio-round-2/network/roster04-release/summary.json)

Applied the gameplay engineering, NovaCore networking and multiplayer netcode procedures to trace the command, snapshot and acknowledgment. Applied match telemetry review, third-person character animation and studio soak testing to separate client views, check life events and sample memory. Nine focused Nemisis CTests, one NovaCore netcode CTest and eleven profile-analysis tests passed. [Game tests](../../../../../../recovery/studio-round-2/network/game-tests.log) · [Engine test](../../../../../../recovery/studio-round-2/network/engine-tests.log) · [Profile tests](../../../../../../recovery/studio-round-2/network/profile-tests.log)

## Reproduction

Run from Nemisis. Use a fresh output directory per execution. The stable copies in build/playtest-vulkan preserve the starting game SHA-256 66b5e93240daaa3587fde610987a1ebfa4097b8d2d2b950fadc738ff73061850 and host 646741a2ee1a7756280cee989fee15876868c3b8edee76c52ee891b54a3319cf. Nemisis HEAD e1d8801bb249bacb3afd0c8377d1bc08f4be481c and NovaCore HEAD fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56 had local changes. Each manifest records the runtime or map hashes, commands and local endpoint.

~~~powershell
$server = 'build/playtest-vulkan/r2-network-server.exe'
$client = 'build/playtest-vulkan/r2-network-game.exe'
$out = '../recovery/studio-round-2/network'
$env:SDL_JOYSTICK_DIRECTINPUT = '0'
py -3 -B tools/check_match_combat.py $server $client "$out/replay-clean" --two-clients --screenshots --capture-every 8
py -3 -B tools/check_match_combat.py $server $client "$out/replay-impaired" --two-clients --screenshots --capture-every 8 --impair-seed 2711
py -3 -B tools/check_match_visual.py $server $client "$out/replay-four" --graphical-clients 4 --capture-every 29
~~~

Set --graphical-clients to 2 or 6 for the other roster stages. The six-view retry used --capture-every 59. A separate PowerShell process running samples.ps1 -OutputFile <new-jsonl-path> from the raw evidence directory records the GPU, system and per-process samples while the prefixed binaries run.
