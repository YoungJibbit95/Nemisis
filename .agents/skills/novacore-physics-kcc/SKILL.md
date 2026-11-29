---
name: novacore-physics-kcc
description: Diagnose reusable capsule sweeps, ground contacts, steps, slopes, supports or mantle queries in NovaCore.
---

# NovaCore physics kcc

## Starting point

Start in `engine/include/novacore/physics/CharacterController.hpp`, `MovementSimulation.hpp`, and `tests/physics_kcc_tests.cpp`. Nemisis owns input, wallrun policy and movement tuning.

Supply the capsule, fixed timestep, initial transform, contact geometry, velocity and failing tick sequence. For an arena failure include the collision geometry and map ID.

## Procedure

1. Reduce the failing route to the smallest deterministic sweep or series of ticks. Preserve support normal, contact fraction and incoming/outgoing velocity.
2. Test both sides of the boundary: seam, near-vertical slope, threshold step, underside or moving support. Compare stationary, glancing and high-speed contact if relevant.
3. Re-run the consumer replay and map collision suite against the exact engine candidate. Keep camera easing outside the solver.

## Acceptance and handoff

An arbitrary upward displacement can hide a penetrating start and break stepping at a different speed.

Accept a finite, reproducible final transform, correct contact classification and passing adjacent boundary cases. Report actual numbers and tolerance.

From the indicated repository root, run:

```powershell
# From NovaCore, using a configured MSVC tree
ctest --test-dir build/windows-vs2022-no-deps -C Debug -R 'physics_kcc' --no-tests=error --output-on-failure
# From Nemisis
ctest --test-dir build/playtest-vulkan -R 'movement_replay|greybox_collision|outer_facility' --no-tests=error --output-on-failure
```

Hand off reduced geometry, ordered inputs and the first differing tick to the game traversal owner.
