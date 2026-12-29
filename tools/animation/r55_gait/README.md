# Reproduce the in-place walk and directional cycles

The motion is adapted from [The 100STYLE Dataset - Ian Mason](https://www.ianxmason.com/100style/).
[Zenodo record 8127870](https://zenodo.org/records/8127870) supplies the raw
Xsens recording. Keep [the attribution and change notice](NOTICE.txt) with
distributions of the adapted data under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Only the seven derived channels are needed at runtime.

## Check from the Nemisis root

Use Python 3.10+ with NumPy and a C++20 compiler. Choose an external scratch
directory for the recording and executable. In PowerShell, run

```powershell
$tool = "tools/animation/r55_gait"
$out = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -Igame/src "$tool/recorded_gait_test.cpp" -o "$out/gait.exe"
& "$out/gait.exe"
python "$tool/bake.py" "$out/Neutral_FW.bvh" --fetch --verify "$out/gait.exe"
python "$tool/bake_directions.py" "$out" --fetch
```

Only `--fetch` uses the network. It requests individual ZIP members from Zenodo
and checks each SHA-256 before saving. For offline verification, omit `--fetch`
and use the original `100STYLE/Neutral/Neutral_FW.bvh` with SHA-256
`2f28800baa299547c42c257d1c926172542a1e69b46a3d3e6aa0aded0e9b40f6`.
Use `--write` to regenerate the marked rows, then recompile before verification.

For the seven additional cycles place the five original Neutral BVHs (FR,
BW, BR, SW and SR) together in the output directory. `bake_directions.py`
checks their hashes and verifies the entire generated header. Its `CYCLES`
table identifies each left, right and following left strike in source frames.
Both lateral directions use their own walk and run captures. Knee flexion
uses the thigh and shin vectors in 3D so a lateral step retains its bend.
The directional blend shares one continuous phase. The animator applies
world space support only while the current terrain query confirms contact.

## Retargeting and limits

- The zero-channel BVH rest pose has arms extended, legs down, toes along
  +Z, anatomical right along -X and +Y up. The recording uses centimetres
  and 60 Hz. The hierarchy supplies rest offsets. For column vectors,
  local rotation is Ry Rx Rz in channel order, and model rotation is parent
  times local. Each child position adds its parent-rotated offset. Lengths
  become metres once. The thigh and shin stay 0.437439 and 0.432143 m.
- The straight segment uses zero-based frames 578 through 657 inside the
  provider's forward-walk interval 327 to 7445. The next left strike is a
  seam reference. Left and right initial contacts map to phases 0 and 0.5.
  At this speed either an ankle below 13 cm or a toe below 6 cm, moving
  slower than 0.55 m/s in 3D, indicates support. A three-frame triangular
  filter softens transitions. These thresholds estimate support for this
  capture. They provide no force measurement or gameplay events.
- Project onto the stride's horizontal direction and world up. Remove the
  1.20046 m horizontal root displacement. Knee flexion is thigh pitch minus
  shin pitch from vertical down in that plane. Yaw measures the right side's
  lead using hip and shoulder pairs. Centre lift and yaw over the cycle.
  Average the two left-strike poses at the seam and retain 40 phase samples.
- Nemisis model axes are +Z forward, -X right and +Y up. Positive yaw about
  +Y brings the right side forward. Use the shoulder-line angle minus pelvis
  yaw for relative rotation when the pelvis rotation is already inherited.
  The channels are anatomical hints for the target rig's own bind axes and
  lengths. Retain the game's movement, world contact and weapon constraints.
  The original forward walk represents one person's level walk, with no captured firearm,
  running, sliding or landing.

The standalone test checks 8192 phase steps and invalid inputs. The offline
verification compares the compiled sampler with all 80 source poses including
the seam. It checks both feet at a support threshold of 0.5 and bounds errors
in knee flexion, lift, support and yaw.

## Check the solved Project operator

Build `transition_test.cpp` as a separate C++23 test with the same production
sources and libraries as `nemisis_player_hand_constraints_tests`. Replace
`tests/player_hand_constraints_tests.cpp` in the new target's source list.
Enable hand IK and the Project FPS candidate. Pass the directory produced by
`nemisis_project_rifle_ready` as the first argument. It must contain
`arms_ready.glb`, `body_ready.glb`, `observer_ready.glb` and `iris_ready.glb`.

The test replays a sprint, stop, crouched shot, reversal, slide, jump,
stationary landing and second aimed shot on the skinned player and observer.
It varies the initial foot, approach speed and update rate (30, 60 and
120 Hz). The observer also draws every fourth 120 Hz update. Contact order,
pelvis and boot offsets, joint axes, the shoulder catch, hand targets and
aim must stay consistent. During the slide the left hand follows its brace
target until it returns to the rifle. The drift limit is 2 mm at both
ankles in world space from 90 to 240 ms after stationary touchdown.
