---
name: third-person-character-animation
description: Author locomotion, transitions and per-remote poses for a Nemisis body rig.
---

# third person character animation

## Starting point

The game owns semantic clip roles in `game/include/nemisis/player/PlayerRigContract.hpp`, `game/src/player/PlayerSkeletalAnimator.cpp` and remote cadence in `game/include/nemisis/net/RemotePoseCadence.hpp`. NovaCore evaluates the skeleton.

Supply the actual body GLB, authored animation names and times, fixed-step movement velocities, reference stance and camera distance. Inspect existing clip channels and current selection before writing replacements.

## Procedure

1. Check root-motion policy and foot plants in a loop. Compare first/last pose, horizontal travel during loaded-foot intervals and abrupt pose/velocity changes at entry and exit.
2. Author the new role on the current rig. Keep fallback mappings available for other states; confirm role counts and sample real skin data through the importer.
3. In a hosted match, observe two remote actors moving differently, including a pause, turn or respawn. Verify distinct states, sockets and update lifetimes at representative distances.

## Acceptance and handoff

An identical bind pose or synchronized walk cycle on two actors conceals a shared pose buffer. Project rig aliases differ from strict A1 semantic profiles.

Require nonzero authored channels/duration, a continuous loop where intended and no cross-actor pose leakage. Record stride/contact observations and the actual source of each tested pose.

From the indicated repository root, run:

```powershell
ctest --test-dir build/playtest-vulkan -R 'player_animation|player_skeletal_animator|snapshot_messages|hosted_match' --no-tests=error --output-on-failure
```

Deliver the source action, cooked clip, role mapping, pose sheet and local/remote capture with actor IDs and ticks.
