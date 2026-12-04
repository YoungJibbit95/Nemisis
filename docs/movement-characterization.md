# Character movement traces

Build the `nemisis_movement_trace` CMake target. From the game checkout, run
`nemisis_movement_trace configs/movement/player_movement.json > baseline.csv`
using the executable from your build directory. Pass a second tuning file to
the same executable to compare profiles without changing the match settings.

Each route starts from a fresh state and produces 150 rows at 60 Hz. The flat
floor isolates walking to a stop, reversing, jumping, and sprinting into a
slide. The Dev Range routes start in front of the authored training ledge and
already airborne alongside the left wall panel. They exercise mantle support
and the wallrun to wall-jump to platform-throw sequence.

Positions use metres, velocities use metres per second, and accelerations use
metres per second squared. `mode` and `ground_kind` follow the game enums.
Read the ground kind and normal only on a supported tick. Camera and clip
fields describe the procedural rig. The sampled CPU intervals cover the
shared facility motor including collision, and the procedural animation state
update. Skeletal sampling, skinning, rendering and display latency need
separate measurements. The two timing columns vary between runs.
