---
name: fps-viewmodel-animation
description: Author or assess first-person arms, clip transitions, hand contacts and camera-relative mounts on a real Nemisis character.
---

# FPS viewmodel animation

## Starting point

Use `game/src/player/PlayerFirstPersonRig.cpp`, `PlayerHandConstraints.cpp`, `ProjectHandConstraints.cpp`, and `docs/recovery/PROJECT_WEAPON_RIG_2026-11-22.md`. Cook artistic offsets once offline under the documented coordinate contract.

Identify actual rig, equipped game asset, camera FOV, grip and sight sockets, action/interrupt ticks and authored/fallback clip mapping. Read `docs/recovery/FIRST_PERSON_RECOVERY.md` before altering the mount.

## Procedure

1. Capture hip, held ADS and one transition in the normal game camera. Inspect the deformed hand surfaces and joint limits alongside numerical grip residuals.
2. Author a reusable action on the existing deform mapping. Keep connected arms and prop on the same evaluated pose; sample entry, peak, interrupted recovery and end. Align cosmetic events to game ticks.
3. Recook a candidate to a separate output. Verify handedness, contact, clipping and sight position across representative poses and camera pitch. Compare crop-matched rendered images.

## Acceptance and handoff

A socket at the correct point can coexist with a twisted wrist or fingers floating through the mesh. A direct-axis patch in the renderer masks an export error.

Require preserved hand identities, existing residual/visibility contracts, accepted gameplay-camera images, and no change to authoritative shot timing.

From the indicated repository root, run:

```powershell
ctest --test-dir build/playtest-vulkan -R 'player_first_person_rig|player_hand_constraints|project_hand_constraints|player_camera_rig' --no-tests=error --output-on-failure
```

Send the critic paired first-person captures, extreme-pose sheet, asset/clip IDs, IK residuals, FOV, event frames and known fallback roles.
