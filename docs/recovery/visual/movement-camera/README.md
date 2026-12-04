# First-person camera travel

The A1 first-person camera now follows horizontal movement and jump height on the tick the character motor resolves them. It still eases footstep bob and the height change on steps and stance transitions. The Project rig uses its animated eye socket.

[Watch the paired Dev Range jump](dev-range-camera.mp4). The left side shows the baseline and the right side shows the change. The first pass plays at 60 fps. The second repeats the same frames at quarter speed.

## What changed on screen

The Windows Release client ran its existing `--a1-landing-check` on Vulkan at 1280 × 720. It jumps on ticks 24 and 106 and interrupts the second landing with ADS. Both builds completed 200 consecutive tick/present pairs with identical clip names, landing weights, FOV and ADS values. The maximum measured hand-anchor gap stayed below 0.001 mm in both runs.

The video preserves all 65 consecutive frames from ticks 20 through 84. Each view is reduced to 640 × 360 for the comparison. The table gives the row of the near grey cover's top edge at column 185 in the original 1280 × 720 captures. The camera rises immediately at takeoff and reaches the floor on contact.

| Tick | Event | Before (px) | After (px) |
|---:|---|---:|---:|
| 20 | Standing | 378 | 378 |
| 24 | Takeoff | 381 | 391 |
| 32 | Rising | 448 | 472 |
| 59 | Landing clip starts | 432 | 377 |
| 84 | Recovered | 378 | 378 |

## Rig regression

At 60 Hz with presentation motion disabled, the regression fixture compares the camera to the solved eye after 30 running ticks at 8.6 m/s, an abrupt stop, takeoff, descent and touchdown. It also checks that a 20 cm stair rise stays gradual.

| Measurement | Before | After |
|---|---:|---:|
| Horizontal lag after 30 running ticks | 409.6 mm | 0 mm |
| Camera travel on the first stationary tick | 106.2 mm | 0 mm |
| Eye lag on a 100 mm takeoff step | 74.1 mm | 0 mm |

A separate Release microbenchmark measured 240,000 camera updates per sample on one Ryzen 9 5950X logical core. Across 12 interleaved samples per binary, the medians were 0.570 µs before and 0.574 µs after. This measurement covers the camera function only.

## Reproduce

Build the Vulkan game with hand IK enabled and engine revision `062b9e6e4f4c64878a210ce0d1400a0344f3f788`. Run the [camera regression](../../../../tests/player_camera_rig_tests.cpp) through CTest. Launch the normal game executable with `--a1-landing-check` from its staged runtime. On Windows, launch through `tools/run_background_test.py` on a private desktop. The SDK screenshot layer can record presented frames 20–84.

The captures identify the binaries by SHA-256.

- Baseline game `505edada5881159ed2e4645058459b9ec9297242` — `3c7367b821570035e2cd723cbc9aa00c2e8e908c38d036c5c549bfcb57cf4e88`
- Same game and engine with the camera change — `c816ee23994d1893c11a93002e752f03f7d90951ccca2a4ce7ab2b0cc3966117`
