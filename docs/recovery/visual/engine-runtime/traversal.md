# Dev Range movement capture

The Windows production executable landed on `ledge_training_mid` at feet position (3.97, 1.30, −7.08) m after receiving movement, sprint and jump key messages through its native window. Its telemetry continued to report the same support from ticks 270 to 360. The game used revision `cfa4f1e5a44ec5fd8017e59324cbdfda68ec01ec` and NovaCore `edba1e0b600d0e723979ce1e9c78156f219f0017`. The game source tree also shipped in merge `fba7e580d21c8039d290031dca2dba330ee68161`.

The video uses those game objects with a diagnostic driver, a fixed timestep of 1/60 s and SDL key events. It records 455 native Vulkan frames at 800 × 450 on an RTX 3070 Ti. The player starts at the Dev Range spawn and approaches the training ledge. Later segments reset the player before the crouch and slide demonstrations.

| Transition | Recorded behavior |
|---|---|
| Mantle | The climb started at tick 197. The front of the capsule stayed at least 3.23 mm outside the face until the feet reached ledge height. Stable support began on tick 211 at (3.96709, 1.30, −7.08) m. |
| Crouch to sprint | Speed rose from 3.10 to 8.60 m/s by tick 286 after releasing crouch and holding sprint. |
| Slide to sprint | The player slid from ticks 383 through 437. Standing resumed at tick 438 with 4.90 m/s of lateral speed. Holding sprint returned the player to 8.60 m/s at tick 446. |

Two independent runs matched all 439 tick records for which their inputs agreed and all ten sampled frame images over that interval. Both left the user's active desktop untouched. The captured camera recovers its height over multiple frames. At landing the forearms rise close to the reticle and hand contact with the ledge is hard to read. A hands-on playtest and a clearer grab pose remain open.

![Movement transitions in the Dev Range](dev-range-movement.png)

[Play the 455-frame capture](dev-range-movement.mp4) · [Movement and collision change](https://github.com/YoungJibbit95/Nemisis/pull/99)
