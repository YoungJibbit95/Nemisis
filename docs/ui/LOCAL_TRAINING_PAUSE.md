# Local training pause

Open **Play → Firing Range**. Press **Esc**, press **Start** on a controller,
or click the middle mouse button to pause. The drill stops and releases the
pointer. **Settings** opens the same controls used by the main menu. Back
restores focus to the Settings row. **Resume training** recaptures the mouse
and continues the drill. **Leave for main menu** returns to the Play tab.

![Training paused in the firing range](evidence/training-pause.png)

![Training settings with mouse sensitivity selected](evidence/training-pause-settings.png)

## Verification

The captures show the local Vulkan game at 1280 × 720 on a GeForce RTX 3070 Ti,
using the native font atlas. The same 146-frame route also passed with the bitmap
font backend. During the captured atlas run, the drill clock stayed at 0.783
seconds through pause and settings. Mouse sensitivity changed from 1.20 to 1.25.
The session retained its one recorded shot and its initial reset after a held
Resume click. The fixed tick advanced again after release. Both runs checked
the native SDL relative-mouse state at entry, pause, settings, resume and exit.

The pause screen uses a lighter label for available actions and a darker fill
for the selected action. In these 720p frames, foreground core pixels against
the adjacent panel measured 6.20:1 for Settings, Leave and Back and 5.61:1
for Resume. The previous captures measured 3.59:1 and 4.36:1 respectively.
Ratios use linearized sRGB relative luminance on the composited pixels.

To repeat the interaction in the normal game, enter the range from Play,
fire once, then pause. Open Settings, adjust mouse sensitivity, and return.
Press and hold the primary mouse button on Resume. Check that the shot count,
ammunition and range state survive. Release the button, open pause with a
middle click and choose Leave for main menu.

The menu test exercises the keyboard, pointer and controller action routes,
focus restoration and the existing exit behavior outside local training.
The native desktop check used SDL events. Controller button mappings were
exercised with input snapshots.

```sh
ctest --test-dir build/local-debug-no-deps -R 'nemisis_(game_menu|game_settings|user_settings_persistence|input_command)_tests' --no-tests=error --output-on-failure
```
