---
name: game-ui-ux
description: Build a working Nemisis menu, native HUD, settings or audiovisual feedback flow backed by live state.
---

# game ui ux

## Starting point

Nemisis owns `game/src/ui/GameMenu.cpp`, `UiCanvas.cpp`, `InterfaceFont.cpp`, `game/src/audio` and `game/src/settings`. Inspect `cmake/RmlUi.cmake` and the actual active UI path before selecting a widget or font renderer.

Identify the user action, gameplay state provider, keyboard/mouse/controller route and supported viewport range. Capture the current screen and list focus, press, cancel, error and recovery behavior.

## Procedure

1. Trace one normal flow from input to state and feedback (e.g. Play → map → loading → active match). Keep gameplay-critical HUD readable against both day/night captures.
2. Implement interaction on the current native path. Restore focus after cancellation and respect persisted settings. Drive health/ammo/score and audio cues from the authoritative/presented events.
3. Exercise the flow at supported sizes and back out via keyboard/controller; inspect captured frames for text fit, overlap, focus visibility and contrast during motion.

## Acceptance and handoff

A screen backed by fixed sample values or a join button without failure recovery fails the usable flow. Developer telemetry belongs outside the match HUD.

Require an operable end-to-end route, stable focus, matching gameplay values and reviewed 720p/1080p/1440p frames where covered.

From the indicated repository root, run:

```powershell
ctest --test-dir build/playtest-vulkan -R 'game_menu|ui_canvas|ui_vulkan|game_audio|user_settings_persistence' --no-tests=error --output-on-failure
```

Deliver interaction steps, before/after frames, input devices actually tested and any missing accessible route.
