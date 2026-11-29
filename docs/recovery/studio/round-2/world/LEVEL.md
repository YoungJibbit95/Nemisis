# Nysa-3 northwest sample laboratory

Level design cleared both existing doorways for the proposed architectural surround. A standing player can walk through the whole room, sprint through at a three-degree angle or pass within 6 cm of the capsule clearance limit. The real swept controller stops against either west jamb when approached directly. No movement tuning change was needed.

![North-up collision plan of the two Nysa doorways and the exercised lines](portal-plan.png)

## Architectural envelope

The room is 20 × 14 m. Use floor pivots `(-44,0,35)` for the south entrance and `(-44,0,49)` for the north. Their local +Z fronts face outward with yaw 180° and 0° respectively. Both openings span X = −46 to −42 m, ground to Y = 3.00 m. A standing capsule measures 1.80 m high and 0.42 m in radius. Its centre has 3.16 m of usable width and 1.20 m of overhead clearance.

Keep all new geometry below Y = 3 outside local |X| < 2.00 m and leave the floor open. Allowed jamb width runs to |X| = 2.70 m. The lintel may fill Y = 3.00–3.88 m. The wall surface is 0.20 m from the pivot plane. Existing graphite jambs extend to 0.35 m. Recess the backing into the wall and keep the new outer face at most 0.42 m from the plane. These limits clear the existing identification plate and the copper pipe at Y = 4.05 m. Both jambs and the header retain their original map colliders.

## Controller replay

The fixed-step fixture starts from rest at Z = 33 or 51. Hold forward with the stated yaw. It checks every position in the direct FacilityMotor trace against MatchArena replay at 30 Hz and 144 Hz render-frame groupings. Simulation runs at 60 Hz in all three paths. The exit criterion is one metre beyond the second doorway. The obstructed run continues holding sprint for 100 ticks. [Native fixture](../../../../../tests/match_rules_tests.cpp) · [Eight route traces](../../../../../../recovery/studio-round-2/world/controller.log)

| Route, in both directions | First doorway plane | Clear of second doorway | Observed contact or speed |
| --- | ---: | ---: | --- |
| Centre walk, X = −44 | 26 | 200 | 5.20 m/s at both gates |
| Sprint, X = −44, yaw offset +3° | 21 | 143 | 7.40 m/s at both gates |
| Near-edge sprint, X = −45.52 | 21 | 143 | 7.40 m/s at both gates |
| Sprint into west jamb, X = −46.04 | — | — | Tick 16, opposing Z normal, stops at Z = 34.3764 or 49.6236 |

All 1,172 fixed-tick positions agreed within 1 mm at each render cadence. Every route retained ground support. The rejected sprint reported the respective `nw_sample_lab_face-1_-1` or `nw_sample_lab_face1_-1` collider. The map, collision, input, camera and existing movement replay suites also passed. [Five focused tests](../../../../../../recovery/studio-round-2/world/movement-tests.log)

## Access from both teams

The 0.25 m standing grid reached 294,150 positions and all five door-to-door checks. Each of the four multiplayer spawns has an exterior route to either entrance with a 5 m square around the opposite approach closed. The lengths below are shortest horizontal traversable distances to Z = 34 or 50. A straight standing-eye ray from either west spawn can see the south approach. All remaining spawn-to-approach rays encounter cover. [Door and vertical route checks](../../../../../../recovery/studio-round-2/world/topology-before.log) · [Spawn-by-spawn measurements](../../../../../../recovery/studio-round-2/world/approaches.json)

| Team | South exterior from lead / wing | North exterior from lead / wing |
| --- | ---: | ---: |
| West | 45.78 / 43.78 m | 67.79 / 65.79 m |
| East | 83.97 / 82.71 m | 93.82 / 92.55 m |

The lab is a west-side landmark. The shared gallery and forecourt have maximum opposing route differences of 0.60 m and 0.22 m respectively. All four opposing spawn rays are shielded. The warm/cool approach cues pass the map check. [Duel and 2v2 topology](../../../../../../recovery/studio-round-2/world/duel-before.log)

## Identity and replay

Dirty Nemisis base `e1d8801bb249bacb3afd0c8377d1bc08f4be481c` with dirty NovaCore base `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`. Before art placement the Nysa map SHA-256 was `3c27a40046b6d87bb218b9332abb7005689b015ab3c09d91dc5d990403d86f6e`. The multiplayer descriptor was `023c5c290e886dec2246e14d82ee165eb42a15f2e930904bedf130838f0c4830`. The measured native test executable was `0ccd3794f82987979d12b0ad3f78789e5a93f87acb89bea63692657354bd7273`.

From the Nemisis checkout, reproduce the geometry and real-controller checks with the following commands.

```powershell
py -3 -B tools/assets/validate_lore_maps.py nysa
py -3 -B tools/assets/validate_lore_duels.py nysa
cmake --build build/playtest-vulkan --target nemisis_match_rules_tests
ctest --test-dir build/playtest-vulkan -V -R '^nemisis_match_rules_tests$' --no-tests=error
```

## Dressed passage

Level design independently decoded the final `env_nysa_lab_portal_01` GLB. Of its 13,230, 3,968 and 1,586 triangles at the three distances, zero cross the aperture. The fitted mesh spans ±2.7000 m, 0–3.8800 m vertically and 0.190–0.418 m out from the wall centre. Both original doors retained their collision. The staged map SHA-256 is `66a1569e2c9f1efb19fee931a76372d0258b4620eb2ed69f2afa35ade2575001`.

The controller repeated all eight routes on this staged map. Its entry, exit and obstructed ticks match the table above. Independent inspection of the four near native views shows the sign above head height, visible uninterrupted floor, recognizable side jambs and a clear sightline through both doorways in daylight and at night. The south overhead lamp warms the centre of the lettering at night, which remains readable. [Native comparison](entrances.jpg) · [Camera identities](playable.json) · [Staged movement traces](../../../../../../recovery/studio-round-2/world/land-after.log)

The Nysa fixture exercises the shared match movement code in process. Remote animation and packet delivery have their own [multiplayer evidence](../network/HANDOFF.md).
