# A1 observer · Directional locomotion

RND17-BODY uses the rendered root position and facing of the remote
observer to drive the contact cycle. Stance anchors are in world space.
The swing foot lifts, both knees bend forward and the pelvis makes room
for the stance leg. A spine correction keeps the upper body attachment
in place. In the A1 path the existing hand constraints still run. The
default character selection, simulation and network messages are unchanged.

Run nemisis_player_skeletal_animator_tests and nemisis_player_hand_constraints_tests.
The cooked A1 test covers walk, both strafe directions, backpedal and
sprint. At 30 and 60 Hz the largest measured left ankle drift during
178 consecutive contact pairs was under 0.001 mm, with a mount difference
under 0.0002 mm. These measurements concern sampled poses on level ground.
At the existing 30 Hz near and 15 Hz far animation update rates the
rendered root can move between palette updates. Fast turns, distant
characters and uneven ground can still show foot slide.

[Compare the authored and adjusted motion](visual/rnd17/observer-motion.png).
The preview uses CPU-deformed vertices from the original rig. The camera,
floor and translated root are shared between the paired poses.

For an in-game check start two clients with --a1-match-presentation
and observe the second operator from the front quarter in Outer Facility.
Compare walk, strafe, sprint, stop, turn and a transition out of a jump.
Check knees and supporting foot at close range and at the cadence change.
