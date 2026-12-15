# RND15 · First-person landing

On the Aurelia approach, the camera follows the solved base height on
contact. On the following ticks it compresses according to the last
airborne vertical speed and returns with a critically damped spring.
The previous visual displacement is removed before smoothing stance.
Simulation, view angles and the third-person pose remain independent.

Reproduce with the landing case in `nemisis_player_camera_rig_tests`.
At 60 Hz with default tuning, a stationary grounded pose following one
descending tick produced the following CPU rig displacements. The baseline
was f69cefad7b57e9f60d7c8a7f0eceab192fdeff38. The paired Release used
NovaCore 633abd85bb29388d415b9ed8d307916af2c948e5 with the RND15 renderer
candidate. This camera package adds no engine API dependency.

| Input | Previous peak | Peak now | Delay |
|---|---:|---:|---:|
| 2 m/s | 0 mm | 3.03 mm | 67 ms |
| 10 m/s | 0 mm | 15.17 mm | 67 ms |
| 10 m/s aimed | 0 mm | 3.79 mm | 67 ms |
| 10 m/s motion disabled | 0 mm | 0 mm | — |

A separate CPU replay of 52 archived Aurelia movement positions gave
8.32 mm peak compression four ticks after landing at tick 189, with
0.03 mm remaining at tick 224. No horizontal eye or pitch/yaw changes
were measured. This replay does not assess comfort. Recheck repeated
low-ceiling jumps and sprint landings in the playable build.
