# Nysa laboratory movement and cover

The instrument occupies the approved northwest stock-cabinet envelope. Three fixed-input traces pass through the actual game motor and the authoritative Nysa arena. Each input stream comprises 45 ticks at 60 Hz. Replay at 30 and 144 render updates per second reproduces the locally predicted position at every tick, with squared position error below 0.000001 m².

| Approach | Start X / Z (m) | Final Z (m) | First collision |
| --- | --- | --- | --- |
| Front of the optical station | −51.95 / 44.94 | 44.3736 | nw_sample_lab_stock |
| Back of the optical station | −51.95 / 42.10 | 42.7064 | nw_sample_lab_stock |
| Aisle east of the stool | −48.50 / 44.94 | 41.2917 | Clear through all 45 ticks |

During test authoring the first proposed aisle start overlapped an existing lab chair. Moving the starting point into the surveyed aisle reproduced the intended approach. This correction changed the test coordinate. The level retains all 363 collision boxes and the original doors and elevated gallery. [Native controller fixture](../../../../tests/match_rules_tests.cpp) · [Contacts, entrance and landing traces](../../../../../recovery/studio-round-3/lab/movement.log) · [Descriptor comparison](../../../../../recovery/studio-round-3/lab/final-map.json)

The existing entrance scenarios still report 5.2 m/s walking and 7.4 m/s sprinting through the openings. Offset runs encounter the frame. On ground and elevated approaches the 0.75 m and 3 m drop cases each deliver a single landing pulse at simulation tick 11 or 29 at both render cadences. The independent map checks cover standing navigation and spawn safety. Wallrunning, mantle and new vertical routes have no new acceptance in this package. [Navigation and spawn evidence](lab.md)
