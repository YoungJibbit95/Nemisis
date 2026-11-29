# HUD-01 · Keep local duel focus on retry

When a local duel join was cancelled or failed, a stationary mouse could move controller focus from **Join local duel** to a different game mode. A subsequent press of A opened the highlighted preview. The menu now records pointer positions during loading and gameplay. When relative gameplay input releases the pointer, the first absolute sample establishes its position. The next movement or click can select another row. Focus, hover and retry use the existing input and presentation paths.

![Previous and corrected focus after the same connection failure](comparison.png)

## Reproduction and state trace

From Play, use RB to reach Modes, then A to join. Move the pointer over Team Deathmatch during loading and press B to cancel. Retry with Enter. Return from relative gameplay input through the connection error callback with the pointer over Control. Press A again. The regression fixture drives the native action map and checks request consumption. The Vulkan capture driver exercises the same menu transitions with a scripted failure and both input modes.

| Event | Previous selection or result | Corrected selection or result |
| --- | --- | --- |
| Modes opens | Join local duel | Join local duel |
| Cancel loading | Team Deathmatch | Join local duel |
| Connection error, absolute pointer restored | Control, error text visible | Join local duel, local server instructions and error text visible |
| Controller A after failure | Opened the Control preview, zero join requests | Began a duel retry, exactly one join request |

All three new behavioral assertions failed against the previous menu and passed after the fix. The existing menu suite also covers keyboard, pointer activation, live HUD values, hit feedback between ticks and independently disabled hit markers and damage text. The UI canvas suite passed authoritative scoreboard and health/ammo presentation fixtures, reload priority, death interruption and reduced-motion hit markers. Input in these checks is replayed through the supported bindings.

## Device and files

Four source-matched Release harness runs used the native NovaCore Vulkan renderer on the RTX 3070 Ti, the full-game menu layout, its shipped Space Grotesk font atlas and debug overlay off. Each resolution and implementation produced four consecutive presents without skips or swapchain recreation. Compared at 1280 × 720 and 1920 × 1080, the corrected error frame shows the selected join row, its local-server panel and the warning text fully inside the menu. The initial join frame was pixel-identical across versions. The focus transfer is immediate. The algorithm adds no animation or delay.

[Previous 720p](before-720-error.png) · [Corrected 720p](after-720-error.png) · [Previous 1080p](before-1080-error.png) · [Corrected 1080p](after-1080-error.png) · [RGB hashes for all sixteen frames](frames.json)

Changed `game/src/ui/GameMenu.cpp` and `tests/game_menu_tests.cpp`. Current local source SHA-256 values are `be9935129e4ac11224cfb9ed1d86499827f419468ccdf3bd8fdc675c2c1f1913` and `09481ef1bf633258acaad67aab4cba2102a78cdcb5c1eac35745515db1dfca7a`. The previous menu source SHA-256 is `5b8dd735ab614954729d91ea372d094ef4cb8749652c4231752062eddd450aa6`. Build inputs and device configuration match the [paired studio baseline](../BASELINE.md).

The source snapshots, separate Release harnesses, raw PPM frames, compiler commands, state traces and regression logs are in the shared workspace's `recovery/studio-source-audit-20261127/hud-01`. The final captures use the `*-relative` directories. Their executable SHA-256 values are `697b83e0bdb9ab888c54f54c69d7ad7b10014151ad7c4ec321a01dacbeca13d7` before and `bbf7e1144c86bcad39b14c6ce6f963d4efba8d33010b45f807aff35a05e87d2b` after. Run the permanent regression fixture from Nemisis with the following commands.

```powershell
cmake --build build/playtest-vulkan --target nemisis_game_menu_tests nemisis_ui_canvas_tests
ctest --test-dir build/playtest-vulkan --no-tests=error -R 'nemisis_(game_menu|ui_canvas)_tests' --output-on-failure
```

Applied `game-ui-ux` and `game-accessibility-validation` to navigation and the actual local failure callback. Applied `ui-animation-pipeline` and `game-feel-design` to immediate focus feedback and cancellation. The data covers rendered menu states on the workstation. Physical-controller usability and a manual network-timeout session remain separate from the replay. The integration lead owns independent acceptance.

The integration lead accepted the corrected focus behavior after checking the failure/retry fixture, the device comparison and the integrated Release. In the previous error view the preview row was highlighted. In the corrected view the Join row and its server panel are visible together with the connection message. [Paired views](comparison.png)
