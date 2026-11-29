# Landing on collision-backed floors

An ordinary fall onto Nysa's gallery missed the game's landing pulse and hard-impact recovery. The capsule reached walkable support while MovementSystem's fallback ground plane was still below the predicted feet. FacilityMotor then removed the downward speed. Even a three-metre drop left the player with full ground acceleration on the next tick. The same defect occurred on the south approach at ground level because the controller can snap onto the collider before crossing the analytic plane. [Failing native run](../../../../../../recovery/studio-round-2/world/land-before.log)

FacilityMotor now records a descending airborne player's impact as soon as the swept controller accepts support. The two support paths use the existing impact threshold, recovery curve and landing-event bit. Ground support continues to determine the contact tick. Local prediction and dedicated authority both enter this code through MatchArena. Its codec already transmits impact speed, recovery and the landing pulse. The existing audio collector consumes that pulse once per tick.

## Matched falls

Start from rest at X = −44, Z = 32 over the south approach, or X = 0, Z = −23 over the three-metre gallery. Set feet 0.75 m or 3 m above the surface. Hold forward from the first tick after support through tick 48. The fixture repeats each case at a 60 Hz simulation step with 30 Hz and 144 Hz render-frame groupings. Each result below held at both locations and both cadences. [Native replay and codec, audio, movement and collision suites](../../../../../../recovery/studio-round-2/world/land-after.log)

| Drop | First supported tick, both builds | Landing pulses, before → after | Impact, before → after | Recovery, before → after | Speed on first forward tick, before → after |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.75 m | 11 | 0 → 1 | 0 → 4.033 m/s | 0 → 0 s | 0.767 → 0.767 m/s |
| 3 m | 29 | 0 → 1 | 0 → 10.633 m/s | 0 → 0.106 s | 0.767 → 0.521 m/s |

The 8.5 m/s hard-impact threshold and 0.68 initial acceleration multiplier come from the existing tuning. The test also checks the feet end at the authored surface and a sustained run across it produces only one landing pulse. The dedicated match test with this replay has SHA-256 `29935d36579961d4e30f11101c5cd35a26789eedca5071bdc207d76d8abebb31` at the [paired local revisions](LEVEL.md). The collision course covers native simulation. Perceived sound and camera motion still require a player assessment.

```powershell
cmake --build build/playtest-vulkan --target nemisis_match_rules_tests nemisis_match_codec_tests nemisis_movement_replay_tests nemisis_greybox_collision_tests
ctest --test-dir build/playtest-vulkan -V -R 'match_rules|movement_replay|greybox_collision|match_codec|game_audio' --no-tests=error
```
