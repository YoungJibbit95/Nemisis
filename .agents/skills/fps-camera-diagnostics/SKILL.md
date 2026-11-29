---
name: fps-camera-diagnostics
description: Reproduce camera drift, jitter and interrupted first-person transitions independently of fixed-tick movement.
---

# Fps Camera Diagnostics

Read Nemisis `game/src/player/PlayerCameraRig.cpp`, `tests/player_camera_rig_tests.cpp`, `game/src/player/PlayerSkeletalAnimator.cpp` and the corresponding in-game evidence in `docs/recovery/ART_PLAYTEST_2026-11-22.md`. The [framing reference](references/follow-and-framing.md) provides time-constant and transition patterns. Keep camera presentation in the game.

Capture a reproducible input sequence with initial FOV, aspect, stance and tick rate. At the same ticks record physical pose and movement state. At render boundaries record camera/viewmodel transforms. Exercise repeated ADS reversals, land→sprint interruption and one slow-render/catch-up frame. Check continuity at both transition endpoints and compare settling time at two presentation cadences.

Run `ctest --test-dir build/playtest-vulkan -R "player_camera_rig|player_view|movement_replay" --no-tests=error --output-on-failure`. Compare the game-camera image at the same action phase and tick. Stick deflection is a rate; mouse deltas are displacements. Check whether frame delta has already been applied before adding smoothing.

Hand off the tick trace, capture pair, worst displacement/angular error, settling interval, FOV and any unmeasured action. Physics replay, first-person clip contact and camera composition each need their own observations.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/c6ca6c41c839b68319ffc08430b99ab768debc32/skills/disciplines/camera-systems) · [license](../../licenses/gamedev-skills--awesome-gamedev-agent-skills/LICENSE).
