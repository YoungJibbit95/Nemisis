---
name: game-accessibility-validation
description: Verify keyboard focus, legibility, motion and settings persistence through a real Nemisis player flow.
---

# Game Accessibility Validation

Choose a player action such as reaching Settings from startup, rebinding aim, navigating back or reading low health. Inspect `game/src/ui/GameMenu.cpp`, `game/src/ui/UiCanvas.cpp`, `configs/input/default_input.json` and `game/src/settings/UserSettingsPersistence.cpp`. Consult the relevant desktop sections of the [feature checklist](references/feature-checklist.md).

1. Record build, resolution/DPI, input mode, current settings and exact route. Use a separate test settings directory or preserve the tester's profile. Start at the normal menu; exercise keyboard-only focus, activation, back and focus restoration. Record shortcuts and the first unreachable or invisible control.
2. Repeat at the smallest supported viewport and normal gameplay scale. Capture the focused state, disabled state and any critical HUD message. Check contrast against its actual background, simultaneous icon/text cues for essential color states, and whether motion prevents reading. Test controller navigation only when a controller or qualified input replay is available.
3. Change one supported setting, leave/reenter, then relaunch and verify observed behavior as well as storage. Run `ctest --test-dir build/playtest-vulkan -R "game_menu|ui_canvas|input_command" --no-tests=error --output-on-failure`.
4. Hand the UI owner one reproduction per issue with action, input device, expected behavior, first failed frame and severity. Separate observed settings persistence, input coverage and legibility. Unexercised hardware or assistive technology remains an open condition.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/bindaksu/gamedev-skills/tree/1ec60d3ba6585021c8d16a5c6db77c8c14425d9e/skills/gamedev-accessibility-specialist) · [license](../../licenses/bindaksu--gamedev-skills/LICENSE).
