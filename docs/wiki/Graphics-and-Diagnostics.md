# Graphics and diagnostics

Open F2 in a local world. Compare the material and shadow settings under **Scene**, then inspect ambient occlusion, temporal resolve, reflections and indirect light in **Render Pipeline**. Returning to the scene value restores the underlying configuration. Hit volumes need targets or a private match.

The [daylight integration](https://github.com/YoungJibbit95/Nemisis/pull/226) connects time and weather to the renderer. Compare the same paving and vegetation in dry, wet and snowy conditions. Keep the camera, resolution and texture budget fixed. Watch p99 and the slowest turn alongside the average. A sustained 165 FPS requires a frame budget of about 6.06 ms.

[Handbook home](./Home.md)
