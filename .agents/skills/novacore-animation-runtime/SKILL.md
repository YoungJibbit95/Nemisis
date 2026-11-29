---
name: novacore-animation-runtime
description: Change glTF skin/clip decoding, skeleton evaluation, socket transforms or palette emission in NovaCore.
---

# NovaCore animation runtime

## Starting point

Read `engine/include/novacore/assets/GltfAnimationBridge.hpp`, `animation/Skeleton.hpp` and `animation/AnimationRuntime.hpp` beneath the public include tree. Nemisis owns character profiles and clip semantics.

Bring the actual GLB, skin index, hierarchy (including non-joint parents), inverse binds, animation target nodes, and sample times. Record whether CPU or GPU skinning is active.

## Procedure

1. Compare the rest transform of a leaf with independent parent composition and inverse-bind evaluation. Preserve intermediary node transforms and matrix/TRS conventions.
2. Sample the clip at endpoints, wrap, an interior key and a socket affected only by an ancestor. Compare hand/prop world transforms from the same pose.
3. Run import and runtime tests. For changes to skinning inputs run the device parity test from a configured graphical engine build and verify a consumer pose on Vulkan.

## Acceptance and handoff

Blindly removing an unweighted parent or sharing mutable pose state between actors can preserve bind pose yet break animated attachments.

Accept numerical transform agreement within the tested tolerance, no non-finite values, and unchanged independent-actor poses. Report any unsupported interpolation explicitly.

From the indicated repository root, run:

```powershell
# From NovaCore. Select an up-to-date configured engine tree.
ctest --test-dir build/windows-vs2022-no-deps -C Debug -N
ctest --test-dir build/windows-vs2022-no-deps -C Debug -R 'gltf_animation|animation_runtime' --no-tests=error --output-on-failure
```

Hand the animation reviewer the GLB hash, skin index, compared matrices and consumer validation.
