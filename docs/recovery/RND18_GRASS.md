# Aurelia · Ground cover and frame pacing · 15 December 2026

This builds on the 4,027-object city from Nemisis #178 and the rendering
and reload work in #179 and #180. The standalone validation used both
project pins at NovaCore daeef38b9c97e8015f3d20dae6eec8bdc20bfe09.
No map, catalog, engine pin, user preference or physics change is required.

## What changes in play

The new park has a continuous meadow and 579 generated Erba mats. The
game uses the closest edge of each eligible mat for blade detail. With a
70-degree vertical field of view, default blade height and an eye below
two metres above the bed, the shadow range is 22 m. Geometry is unchanged
through 31 m, then blade height follows a smooth curve towards zero at
55 m. Submission ends at less than 2.5% remaining height. Zooming in and
looking from high above extend the distances. Mesh LOD selection is still
active. Only the three generated Erba tile types in this study use the rule.
Manually placed assets and atypical transforms retain full visibility.
The editor retains all authored instances. The distance rule applies in
the game. The discrete shadow limit can still be visible on a sunlit path.

## Validation

The authored-world test uses actual Erba meshes, overlapping generated
and manual placements, scaled and tilted tiles, zoom and invalid camera
input. The Vulkan smoke verifies the registered resources, expected
transforms, collision and draw counts. MSVC passed 72 tests. Native Vulkan
game and Studio startup passed under validation.

A repeatable Windows Release run used a GeForce RTX 3070 Ti at 1920 × 1080,
Balanced HDR with a 1536 × 864 world, 1024 MiB texture budget and a 2048
shadow map. Each run measured 11,009 intervals after 720 warm-up frames.
The fixed path on map SHA-256 5065bcf04992cb06034beda022205644b007a450fddba12fb217a76913bf004c
reached 2,110 mesh draws before this change and 1,692 afterwards. The
median CPU command recording time fell from 2.621 to 2.401 ms. The GPU
pass sum at P99 fell from 6.104 to 5.909 ms. In that pair, application
intervals at P99 rose from 6.944 to 7.945 ms, including CPU spikes. The
four-image mailbox experiment produced 6.709 ms P99. The normal presentation
policy stays unchanged. These results do not establish a sustained 165 FPS
floor or measure physical display timing. Track the northern approach to
the park separately in follow-up performance work.
