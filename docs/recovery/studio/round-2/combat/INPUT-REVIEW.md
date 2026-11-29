# Scripted Helion duel input under packet loss

The seed-2711 integration gate reproduced twice on the first final candidate. Both players reached empty or depleted magazines with zero confirmed hits. A diagnostic clone added one observation inside the existing authoritative shot resolver. At host tick 261 the shooter was still inside the building at Z 13.36. The target was 29.31 m away, the map blocked the ray at 14.67 m, and the ray passed 2.78 m from the target. The same obstruction intercepted the next three shots. At tick 299 slot 1 was already on the apron and fired toward its opponent still inside, at Z 15.14. Both eventually landed three hits in this instrumented run, but slot 0 spent all thirty rounds and the required elimination never happened. [Original failure](../../../../../../recovery/studio-round-2/combat/final-impaired/summary.json) · [Second failure](../../../../../../recovery/studio-round-2/combat/final-impaired-13/summary.json) · [Authoritative shot trace](../../../../../../recovery/studio-round-2/combat/input-diagnosis/trace/server.log)

The scripted duel used to switch to its outdoor engagement route at tick 210 even if a runner had yet to exit. The respawn scenario could then hold the trigger from tick 280 independently of sight alignment. The corrected input controller uses predicted self position and orientation to finish the north-door approach. It then follows the moving apron route and tracks the remote position displayed by that observer. Both players must have cleared their door and the local view must have turned toward the opponent before the scripted trigger opens. The server continues to simulate ordinary movement and ammunition, trace against map cover, apply bounded rewind and award damage. Temporary shot logging was removed from release sources.

## Native clients

Every post-fix round below used the same game d43494d7754132cb97b1a842cf52bda7d9ed7f1ff7003433faa71d8f7042f72c and host 5a6482f7c58470c8d7c50a786064d245b8106cdb9e04c8ed4c5033a6b5a5be5d. Both graphical clients and the dedicated host agreed on all 22 terminal fields at tick 600 in all four rounds. The screenshot gate independently requires an exclusive first-person flash, an exclusive remote shot, elimination and respawn for each client.

| Connection / size | Shots → hits, slots 0 / 1 | Death / respawn tick | Submitted evidence |
|---|---|---|---|
| Direct, 1920 × 1080 | 9 → 6 / 3 → 3 | 419 / 509 | All eight PNGs. [Manifest](../../../../../../recovery/studio-round-2/combat/input-diagnosis/fixed-clean/summary.json) |
| Seed 2711, 1280 × 720 | 8 → 6 / 4 → 4 | 432 / 522 | All eight PNGs. [Manifest](../../../../../../recovery/studio-round-2/combat/input-diagnosis/fixed-impair-b/summary.json) |
| Seed 2711, 1920 × 1080, SDK stride 8 | 8 → 6 / 3 → 3 | 427 / 517 | Slot 1's local flash overlapped incoming fire on all seven effect rows. [Manifest](../../../../../../recovery/studio-round-2/combat/input-diagnosis/fixed-impair-a/summary.json) |
| Seed 2711, 1920 × 1080, SDK stride 5 | 10 → 6 / 3 → 3 | 409 / 499 | Slot 1's local flash overlapped incoming fire on all four effect rows. [Manifest](../../../../../../recovery/studio-round-2/combat/input-diagnosis/fixed-impair-c/summary.json) |

The two impaired 1080p samples meet the functional checks. Neither has an exclusive still of slot 1's outgoing effect. Increasing capture frequency alone cannot separate effects that already overlap in a submitted frame. The impaired 720p pair records 424 and 232 blended remote frames. The direct 1080p pair records 64 and 21. Each manifest records commands, per-client captures, logs and digests.

## Headless compatibility

The native graphical controller consumes predicted self state. A compatibility run found that the headless bot still passed its last acknowledged self snapshot to that controller. Two bots on the old server each scored three hits, while the first corrected route produced 0 and 2 shots with no hits. Passing the headless client's predicted self and the received remote target restored three shots and three confirmed hits apiece in the isolated build. The headless route has its own server process, UDP handshakes, snapshot interval and final ACK. The default pre-handshake slot is zero; afterward the decoder accepts only slot < 2 × teamSize ≤ 12. Toggling its low bit selects the paired actor in the same roster. [Old bot controls](../../../../../../recovery/studio-round-2/combat/input-diagnosis/bots-before/server.log) · [Rejected candidate](../../../../../../recovery/studio-round-2/combat/input-diagnosis/bots-after/server.log) · [Corrected bot controls](../../../../../../recovery/studio-round-2/combat/input-diagnosis/bots-predicted/server.log)

For reproduction, run from Nemisis using the command below with a fresh output directory. The versioned fixture selects the aim path and the same local relay. The direct run omits the seed. The preserved bot_control.py runs a host and two independent headless bots.

~~~powershell
$env:SDL_JOYSTICK_DIRECTINPUT = '0'
py -3 -B tools/check_match_combat.py build/playtest-vulkan/nemisis_match_server.exe build/playtest-vulkan/nemisis_game.exe ../recovery/studio-round-2/combat/replay-input --two-clients --screenshots --size 1280x720 --capture-every 8 --impair-seed 2711
~~~

## Integrated release

The full shared build regenerated the game, server and affected tests after switching only the headless caller to predicted self state. The integrated game is 84ff051c444b19491d2df49b38fb484bbc168eaa99e8b8bbba9cbd7efa3324c9 and the server is 0010056f3a41099c62650f51ebd1678e646e3a5fcc4f658a96aa1c016c6d93b7. On that exact server, both normal headless bots again landed 3/3 hits, finished tick 600 with ACKs 597 and 596 and returned zero, as did the host. The native-capture table above identifies the earlier graphical-test binaries explicitly. [Integration build](../../../../../../recovery/studio-round-2/combat/input-diagnosis/integration-build.log) · [Integrated host](../../../../../../recovery/studio-round-2/combat/input-diagnosis/bots-integration/server.log) · [First client](../../../../../../recovery/studio-round-2/combat/input-diagnosis/bots-integration/bot-0.log) · [Second client](../../../../../../recovery/studio-round-2/combat/input-diagnosis/bots-integration/bot-1.log)

The final impaired 1080p run also completed the previously outstanding pair of exclusive shot views on both native clients. All eight capture records are present. Both participants agreed with the host on elimination at 428, respawn at 518 and the 22 terminal fields at tick 600. [Integrated graphical run](../../../../../../recovery/studio-round-2/combat/release-impaired-1080/summary.json)
