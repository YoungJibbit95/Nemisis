---
name: novacore-vulkan-rendering
description: Change a NovaCore Vulkan pass, shading feature, visibility rule or graphics-resource lifetime.
---

# NovaCore Vulkan rendering

## Starting point

NovaCore owns `engine/include/novacore/render/Renderer.hpp`, its private backend in `engine/src/render` and `shaders/vulkan`. Nemisis owns extracted map lights, surface choices and camera paths.

Start with a reproducible rendered frame, the active backend and a change/no-change pair. Read `docs/02_RENDERER_VULKAN.md` and the companion game's `docs/recovery/RENDERER_165HZ.md`.

## Procedure

1. Follow one submitted mesh through upload, culling, world and shadow passes. Identify the frame slot and the fence that permits reuse before changing resource ownership.
2. For visibility work, test a mesh straddling each frustum plane, a moving mesh with new bounds, and a caster outside the camera but inside light space. For lighting, compare the same station at day and night.
3. Build the relevant SPIR-V via CMake and run the projection/material suites. Exercise window recreation and device fallback when the change affects pipelines or images.

## Acceptance and handoff

A shadow caster can be camera-invisible. A clean shader compile cannot establish descriptor lifetime or the visual result.

Accept with passing CPU contracts, a live Vulkan device log and inspected paired frames for the changed pass. Run the dependent game against this exact engine tree.

From the indicated repository root, run:

```powershell
cmake --build build/playtest-vulkan --target nemisis_game  # from Nemisis
ctest --test-dir build/playtest-vulkan -R '^nemisis_game_vulkan_dev_range_smoke$' --no-tests=error --output-on-failure
```

Give the renderer reviewer both frames, shader variant, GPU/driver, source identities, fallback exercised and any untested device paths.
