# Graphics and diagnostics

## Test a local scene

* **Settings → Graphics** has three pages. The last includes Performance, High and Ultra, a custom 50–100% HDR render scale and a 15–60 m sun shadow distance. Restart for startup settings. Texture memory remains a separate choice.
* **F2 → Weather** offers Clear, Mist, Rain, Snow, Sunset and Night. Drag the rain film or snow cover controls. Compare **Set** to **Live** while the transition runs. Use **Sky & daylight** to change the hour. Restore the authored state after inspection. Surface coverage needs a compatible receiver.
* **Lighting** adjusts scene lighting. **Frame Stats** distinguishes CPU and GPU work. **Render Pipeline** exposes available GPU culling, draw and post-processing overrides. Some controls depend on renderer support.
* **Movement** adjusts gravity, jumps, acceleration and friction in local play. The white mark shows the configured value. Reset before comparing runs. Multiplayer simulation remains authoritative.

The gallery used 1536 MiB of material image memory. Check the fallback and budget counters before judging surface quality. A 1024 MiB test on the same development map exhausted that budget.

Open F2 in a local world. Compare the material and shadow settings under **Scene**, then inspect ambient occlusion, temporal resolve, reflections and indirect light in **Render Pipeline**. Returning to the scene value restores the underlying configuration. Hit volumes need targets or a private match.

The [daylight integration](https://github.com/YoungJibbit95/Nemisis/pull/226) connects time and weather to the renderer. Compare the same paving and vegetation in dry, wet and snowy conditions. Keep the camera, resolution and texture budget fixed. Watch p99 and the slowest turn alongside the average. A sustained 165 FPS requires a frame budget of about 6.06 ms.

[Handbook home](./Home.md)
