# A1 field observer landing

The A1 remote operator previously selected idle for a landing. Its new 240 ms
action lowers the pelvis, inclines the chest and flexes both knees over planted
boots. The equipment socket remains attached to the spine. The original source
rig is the project's own `chr_a1_stylized_operator_01.blend`.

![Previous idle fallback and authored compression at 80 ms](comparison.jpg)

The image compares the two actual observer GLBs in Blender 5.1.0 at a fixed
camera and lighting. It shows the asset pose before match equipment and hand IK.
The game selects `chr_a1_field_observer_01_land` from the airborne-to-grounded
transition and crossfades back to its normal standing pose. The skeletal animator
test encodes and decodes a 12-seat match snapshot before sampling the remote
actor's movement state. At 60 Hz the previous asset failed this same check.
The replacement reached 96.53 mm of pelvis compression and both ankles stayed
within 0.58 mm of their planted positions after the entry crossfade. The actor
returned to idle. The test samples the real skin palette headlessly; this
comparison has no new multiplayer Vulkan recording.

Run `tools/blender/bake_a1_observer_landing.py` with Blender in background mode
to regenerate its sampled local tracks. On this workstation launch Blender via
the project's private-desktop test runner. Then run
`py -3 -B tools/assets/cook_a1_match_operator.py` to package the GLB and metadata.
The normal cook uses the checked-in tracks and needs only Python. The mesh,
materials, index LODs, prior actions and authored Blender source are retained.
