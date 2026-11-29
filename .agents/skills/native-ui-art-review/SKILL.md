---
name: native-ui-art-review
description: Check the real native UI assets for readability, scaling, glyph coverage and import attribution.
---

# Native Ui Art Review

Start in Nemisis `assets/ui`, `game/src/ui/UiCanvas.cpp`, `game/src/ui/GameMenu.cpp` and `cmake/RmlUi.cmake`. Record whether the screen uses the gameplay canvas or the RmlUi showcase. Confirm the production renderer and its supported primitives before relying on CSS, texture slicing or atlas features.

Trace one icon or font from its licensed source and notice through its runtime path. Check required glyphs and active/focused/disabled contrast against the real background. Capture at two supported viewports and compare pixel dimensions, scale, clipping and readability. Verify hover and keyboard focus when the asset participates in a control. For an image with a fixed border check distortion at both sizes.

Run `ctest --test-dir build/playtest-vulkan -R "ui_canvas|game_menu|ui_showcase" --no-tests=error --output-on-failure`. Keep the smallest reproducible capture and asset identifier. A showcase-only result does not establish the gameplay HUD. Report renderer, viewport, package size, missing glyphs, first bad state and signed-off capture to UI implementation and the independent visual reviewer.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/MRCalderon3D/everything-game-dev-code/tree/a483ba7850f0081f0d47247e3bf67f4a3d4709c8/skills/art-audio-content/ui-asset-pipeline) · [license](../../LICENSE-everything-game-dev-code.txt).
