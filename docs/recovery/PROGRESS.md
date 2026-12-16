# Recovery progress

## Movement · HoloStep support · 16 December 2026

MOV27-STEP uses [NovaCore #165](https://github.com/YoungJibbit95/Novacore-Engine/pull/165)
at 35b8d2add48cbe2bad191e481a364e456bc1cf99 for runtime and Studio.
The motor integrates flight and reserves the charge. The Facility adapter
now confirms a straight swept segment before the ability can give lift.
A wall, roof, landing, mantle or transfer to a wall run interrupts flight.
The standalone simulation retains its analytic floor and launch timing.
No projectile collider or sub-tick reintegration was added.

Run nemisis_movement_replay_tests, nemisis_match_rules_tests and
nemisis_greybox_collision_tests. The new crossing tests include the
0.500/0.501 m footprint boundary, expiry and interrupted traversal.
On 21e6be1 with this step and the identical engine candidate, the
Windows headless MinGW suite passed 73/73. Repeat on the integrated
graphics base before delivery, then inspect the first-person gesture.

## Iris · Rounded game art · 16 December 2026

FP09 follows [Aurelia #183](https://github.com/YoungJibbit95/Nemisis/pull/183)
with the existing NovaCore pin 577a7c8fc665923858d297922f2ab2e4a51bce7e.
The [before and after views](visual/iris-finish.jpg) share one offline
camera and lighting setup. The [in-game views](visual/iris-aurelia.jpg)
show the actual Vulkan first-person pass. The source models by vinish.dev
retain their original bytes. See [credits and changes](../../assets/project_assets/iris/CREDITS.md)
for attribution and the CC BY 4.0 licence.

Three catalog entries now point to game-specific GLBs with smoother curved
surfaces, rounded silhouettes and authored UVs for the new surface detail.
The first-person cook reuses the refined model and its embedded textures.
The two other models remain selectable Studio props. There is no new
loadout or simulation behaviour. Keep the existing two project FPS build
options enabled for the integrated preview.

Regenerate the derivatives in a scratch directory with
`py -3 -B tools/assets/iris_finish.py --source-dir assets/project_assets/iris --output-dir build/iris-recheck`.
The five finish checks, seven first-person cook checks, CPU import of the
three GLBs and independent review passed. In three settled 1920 × 1080
captures the largest reticle offset was 0.06009 pixels, within
the one-pixel limit. Ready GLB SHA-256 on Windows was
`12e6cb0e6d9cbce25056092fdbf8363671ddfad63457fb5f644139d0f501c2c5`.
Rebuild the candidate and run the Studio and game launchers together
with the next engine pin.

## Aurelia · Loggia and Passeggio · 16 December 2026

AUR08 uses Nemisis 1cbab126 and NovaCore 577a7c8fc665923858d297922f2ab2e4a51bce7e
as its baseline. Rebuild the game before opening this revision. The authored
playtest limit is now 6,144 objects. The map contains 5,436, including 2,089
solids and 96 distinct asset references. See [the editing notes](../../tools/assets/aurelia/README.md).

Five florists have three upper storeys each and five osterias have two.
Their stairs, returns, rails, open windows and upper rooms are part of the
house meshes. Move the collision primitives with their building. Other
closed façades stay closed. Passeggio adds 228 editable placements in the
lanes and park, including lamps, awnings, flowering vines, planted pots,
benches, reed beds and lily pads. Lanterns are decorative. No new dynamic
lights are required.

The standing controller ascended and descended all 25 connections with
horizontal input alone. The Windows headless suite passed 84/84 during
development. After the placement corrections the controller test passed
again. Independent checks retained 26 ground routes, 20 street approaches
and 20 door-to-stair paths. Final stair trim preserves the swept volumes.
A clean recook matched both houses and all seven new props. The offline
verifier checks all 579 grass placements and their nominal cell coverage.

World SHA-256 `67f1bacd23fbb248d408f8cce97b4887e3c8f2bb09226634dbcbdcc31460e641`.
The [Vulkan views](visual/aurelia-loggia.jpg) show the final map in the
instrumented 1080p Release with an FP09 art preview. See [Iris credits](../../assets/project_assets/iris/CREDITS.md)
for the adapted vinish.dev models under CC BY 4.0. Across 7,040 sampled
frames there were no material fallback frames or final budget rejections.
These are visual checks on a shared GPU. Measure the park separately against
6.06 ms before accepting 165 FPS.

## Iris · First-person game art · 15 December 2026

FP08 uses the metadata contract from [NovaCore #162](https://github.com/YoungJibbit95/Novacore-Engine/pull/162)
at 577a7c8fc665923858d297922f2ab2e4a51bce7e. Rebuild consumers after
this change. Both NOVACORE pins refer to that revision.

With NEMISIS_BUILD_PROJECT_FPS_CANDIDATE and NEMISIS_ENABLE_HAND_IK on,
the Ready manifest selects iris_ready.glb in Aurelia. The cook retains
rifle_ready.glb as a reference and leaves the normalized source intact.
The new variant defaults to the folded pose. Iris_Fold and Iris_Unfold
are reversible 0.32 s glTF clips for model inspection. There is no live
switch, loadout change or new match rule. The three original props are
available under Equipment / First person. Retain the [credits](../../assets/project_assets/iris/CREDITS.md)
when redistributing. The derivative carries the credit and change note.

[Local Vulkan views](visual/iris-ready.jpg) show the same optic on the
market and the shop approach. The posed camera measured less than
0.05 pixel reticle error at both fully blended views, 1920 × 1080.
Zero texture budget rejects and zero material fallback frames in the
4,800-frame capture. The CLion playtest and Studio startup probes passed
with 4,027 map objects and 405 catalog records. The MSVC Debug consumer
suite passed 83/83 against the engine candidate with the same tree.
Next, evaluate viewmodel motion during turns and transitions separately.

## Aurelia · Rione · 15 December 2026

AUR07 builds on [#177](https://github.com/YoungJibbit95/Nemisis/pull/177)
at 1e20841 with the #160 engine pin 368e0a4. The 4,027 editable objects
include ten ground-floor through-routes, fourteen closed street shells,
six new balustrades, fifteen additional hedge runs and 579 grass patches
over 8,908 eligible grid cells. Two winding paved park connections lead
from the bridge and the pavilion. See the [authoring guide](../../tools/assets/aurelia/README.md#rione-the-two-open-storefronts-and-park)
and the [Vulkan views](visual/aurelia-rione.jpg). No match spawns changed.
The views include the local presentation test with an adapted Holographic
Sight game model by [vinish.dev](https://vinish.dev/free-3d-models/ammo-scopes-and-attachments),
licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

Independent route audit and the standard-library verifier cover the
existing walks, local collision recipes, transformed passages, painted
ground and blade exclusions. The offline checks do not prove frame pacing.
A paired local Release Vulkan run at 1920 × 1080 Standard, 1,024 MiB,
11,009 frames on the same camera route gave 3.26 / 5.46 ms median / p99
on #177 and 4.05 / 7.01 ms here. Zero final budget rejects and zero
fallback frames on both runs. The 6.06 ms budget was exceeded on 12.77%
of Rione frames. The diagnostic camera links local CLion objects and
shaders. This is a local content comparison, not a clean release benchmark.

Next, profile recording and world draws along the park approach. Recheck
the same route after batching or LOD changes. There are 69 object slots
left before the 4,096 limit. Keep the two shop turns and the paving clear.

## Graphics · Linear world profiles · 15 December 2026

RND17 moves the runtime and Studio pins together to [NovaCore #160](https://github.com/YoungJibbit95/Novacore-Engine/pull/160)
at 368e0a4a6e9d57cbd5ebec0fc93c19f865e57100. Select Graphics → World rendering → Balanced or Quality
and restart. The current render dimensions and active effects are
reported on that row. Standard stays the default. The video.world_quality
setting accepts standard, balanced and quality.

Both enhanced modes request linear world color, temporal AA, a diffuse
screen-space bounce and local screen reflections. The Reflections row
also controls the environment. FXAA is a separate optional post filter.
Balanced uses 80% of each output dimension and a spatial resolve. Quality
uses native dimensions. The interface stays at the output resolution.
Presentation is SDR. An unsupported world target falls back to Standard
rendering. Shader features require the corresponding Vulkan capabilities.

Camera motion is reconstructed from depth. Dynamic vertices skip history
reuse and screen-space receiver effects. Animated rigid transforms have
no object velocities. SSR and diffuse bounce see only the current screen.
Eligible linear images use BC4/BC5 after a quality check. Uploads can
resume across frames with a quota of twelve new images. A single upload
can still stall. GPU box visibility only applies to eligible batches.

The following is an early instrumented Aurelia replay on an RTX 3070 Ti.
It uses the 2,109 object map before #174 and the pre-integration
renderer. There was concurrent build activity. Treat the results
as a functional check and a first timing sample. Each pass covers
493.66 m at 1920 × 1080 with a 1,024 MiB material budget, FXAA, GTAO,
16x anisotropy and 2048 sun shadows. Measure 11,009 frame intervals
after 720 warm-up frames. Percentages count individual frames inside
each time budget, including presentation.

| Profile | Median ms | P99 ms | 165 FPS | 300 FPS | Peak material MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Standard | 3.158 | 5.881 | 99.08% | 53.93% | 970.07 |
| Balanced | 2.990 | 5.165 | 99.63% | 60.12% | 958.06 |
| Quality | 3.517 | 7.429 | 98.06% | 45.00% | 958.06 |

All three passes used twelve reduced images and had zero budget
rejections or material fallback frames. The enhanced passes compressed
19 images. Quality missed the 165 FPS budget in the slowest percentile.
The longest Standard frame took 180 ms. No profile sustained 300 FPS.

Compare the fountain in [Standard](visual/rnd17/standard-fountain.jpg),
[Balanced](visual/rnd17/balanced-fountain.jpg) and
[Quality](visual/rnd17/quality-fountain.jpg). The arcade isolates
[HDR without SSR and bounce](visual/rnd17/hdr-column.jpg) and
[the complete Quality profile](visual/rnd17/quality-column.jpg).
The [Vulkan walk comparison](visual/rnd17/walk-vulkan.png) shows
the A1 fixture described in [the animation checks](RND17_A1.md).

Check the standard and enhanced profiles from the same spawn. Compare
the cobbles near the market fountain and the park arcade, pan past a
foreground edge and return to the menu. Switching profiles must leave
the active renderer unchanged until restart. Check the game and Studio
on the same Aurelia map after each pin change.

## Aurelia · Stone, brick, wood and plaster · 15 December 2026

RND16 pins both the game and Studio to [NovaCore #157](https://github.com/YoungJibbit95/Novacore-Engine/pull/157)
at f2eb36e. Ten existing CC0 texture entries opt into surface-pbr.
On the #172 map, 1,279 of 2,109 objects reference these materials.
The cook records provenance, hashes and channel conventions. Studio
and the player use the same maps for authored box geometry. Collision,
sizing, mesh silhouettes and imported mesh materials stay unchanged.

Compare the fountain [before](visual/rnd16/base-fountain.jpg) and
[after](visual/rnd16/pbr-fountain.jpg), and the market bricks
[before](visual/rnd16/base-brick.jpg) and [after](visual/rnd16/pbr-brick.jpg).
The screenshots use the same poses with a 1,536 MiB material image
budget. Capture and timed runs are separate.

Aurelia Release replay on RTX 3070 Ti at 1920 × 1080, 16× anisotropy,
2048 sun shadows, environment, GTAO and FXAA. One pass per setting,
720 warm-up frames then 11,009 samples along the same 493.66 m path.
Compare the existing catalog with only the ten material tags changed.
Frame intervals include submission. They do not measure display latency.

| Catalog | Budget MiB | Median ms | P99 ms | Within 165 FPS | Within 300 FPS | Peak MiB | Reduced |
|---|---:|---:|---:|---:|---:|---:|---:|
| Original | 1024 | 3.124 | 5.378 | 99.61% | 59.14% | 960.03 | 9 |
| PBR | 1024 | 3.175 | 5.833 | 99.25% | 55.62% | 970.07 | 12 |
| PBR | 1536 | 2.989 | 4.734 | 99.94% | 63.07% | 1138.07 | 0 |

No rejected images or fallback frames. Median GPU world time rose
from 1.303 to 1.447 ms at 1024 MiB. The route averaged 2.05 million
submitted mesh triangles. The peak covers tracked material images only.
Enabling lossless RG packing saved 17.33 MiB at full texture resolution.
Run-to-run scheduling can affect the wall clock. These results do not
guarantee sustained 300 FPS, cold load speed or multiplayer performance.
For a visual repeat, open aurelia-study in the Vulkan player with 1536 MiB,
compare the fountain and brick curb, then remove only surface-pbr from
the ten catalog rows in an isolated copy and relaunch at the same poses.

## Studio and player · Directional shadow pin · 15 December 2026

RND06 moves both public consumer pins together from ccbf8d8 to
[e885600](https://github.com/YoungJibbit95/Novacore-Engine/pull/156).
The only runtime change between these two engine merges is a
pass-local optimization of directional caster pipeline bindings.
The engine's independent headless, native and matched Vulkan replay
checks passed. The game still owns its lighting choices and all assets.

The MSVC consumer passed all 70 non-GPU checks on the exact new pin.
The local MinGW Vulkan player and World Studio exercised the 2,017-object
city. The separate relief study also passed the real gameplay refusal
and bounded smoke checks. The local development tree contains additional
first-person and editor work, so it is distinct from the clean CI pair.

The first post-merge Studio run of #167 timed out while waiting for the
saved file after the aspen preview. A mouse release alone does not confirm
that Studio has submitted the map toolbar again. The native regression now
requires a widget snapshot with Save present and Return to Map absent
before issuing Ctrl+S. Five cases using recorded widget rows covered an
empty log, an unrelated row, a preview, a completed return and a reopened
preview. The on-disk equality check and real X11 input remain mandatory.
Monitor the native workflow for a recurrence.

## Aurelia · Authoring relief · 15 December 2026

AUR-R04 / STU06 adds two [editable terrain tiles](visual/aurelia-relief.jpg)
in a separate World Studio example on top of [the park](https://github.com/YoungJibbit95/Nemisis/pull/168).
Use the CLion **NovaCore World Studio - Aurelia Relief Study** profile.
The [offline recipe](../../tools/assets/aurelia/README.md#circular-relief-study)
uses the NovaCore #153 CLI. The runtime reads ordinary GLBs. Neither the
format nor the match rotation changes.

The two isolated recooks matched their shipped hashes. 70 non-GPU MSVC
Debug checks passed with the existing 4957f2d engine. MinGW Vulkan with
the engine tree from e885600 loaded both surfaces and 357 catalog records.
Review caught an unsafe Play Map path. The profile now omits the game
argument, and interactive launch checks the world ID even in a renamed
copy. The real renamed file returned the authoring-only diagnostic with
exit 1 and passed the bounded Vulkan smoke with exit 0. Both are covered
by nemisis_aurelia_relief_launch on a graphics desktop. The five ground
boxes meet the tile edges. Do not treat either surface as walkable until
terrain collision, movement and server parity are verified.

## Aurelia · Park, Piazza and Palazzo · 15 December 2026

AUR04 / AST04 builds on f69cefa and keeps the existing public NovaCore
pin 4957f2d. The [park](visual/aurelia-parco.jpg) adds six CC0 species
from Poly Haven, three smaller Mint derivatives, cypresses and flowering
myrtle. [Eight fluted columns](visual/aurelia-colonne.jpg) surround the
existing pavilion supports. [Twenty-four timber fronts](visual/aurelia-mercato.jpg)
fit under the market awnings. [Thirty-four surrounds](visual/aurelia-finestre.jpg)
give the south Palazzo recessed glazing against a closed backing wall.
These are editable meshes. See [the recipes](../../tools/assets/aurelia/README.md)
for authorship, recooking and detail levels.

The study has 2,017 objects and the catalog has 355 entries. All 522
collision objects match the previous study. The same 26 sampled paths
connect in a 0.5 m grid. The MSVC Debug consumer passed 68 non-GPU tests.
Native private desktop probes loaded the study in game and Studio. The
images above use temporary first-person camera poses and local Vulkan
objects with the RND-SH04B optimization. The saved start is unchanged.

Two separate runs with the earlier e6ae7c4 local Release test harness
and first-person rig sampled 11,009 intervals each at 1920 × 1080 with
FXAA, sky, bloom, reflections, 4× anisotropy and 2,048 shadows. The park
route used the new map (SHA-256 4cb21e42abca33f6dfe0150aa136dc943100e2752c1bb388ffe9a18a4df98fc2).
Tracked material images peaked at 1,001,051,136 bytes within 1 GiB with
zero budget rejections or fallback frames. P99 was 5.224 / 4.431 ms.
34 / 11 intervals exceeded 6.06 ms and the slowest took 54.934 ms.
This camera test cannot certify stable 165 FPS or a multiplayer match.
Profile the spikes and the single-level cypress and myrtle meshes next.

## Aurelia · South market facades · 15 December 2026

AUR03 follows the [afternoon market](https://github.com/YoungJibbit95/Nemisis/pull/163).
The [native view](visual/aurelia-palazzo.png) uses a temporary camera
at (−3, 0, 17) behind the fountain. The playable start remains (0, 0, −13).
The [three authored modules](../../tools/assets/aurelia/README.md)
replace decorative boxes on the houses, trattoria and workshop. Windows
that used to mask the workshop and trattoria doorways now sit on masonry.
Buildings with solid cores remain closed. Balconies are visual details.

The 522 movement boxes match the previous world, including IDs, order
and transforms. The 26 sampled routes remain connected in the 0.5 m
occupancy grid. The clean consumer passed 68 non-GPU MSVC Debug tests on
the engine pin. Two cooks matched and the two canopies were unchanged.

The local MinGW build with NovaCore e6ae7c4 opened 1,686 objects and
341 catalog entries in World Studio. At the original market spawn a
1280 × 720 game probe with the local first person rig recorded 628 shadow
casters, 634 textured draws, 956,596,224 bytes of resident material images
in a 1 GiB budget and no rejected textures or fallback draws. This short
probe checks residency and placement. It does not measure frame pacing.

## Player movement and camera · 15 December 2026

MOV165, FP165 and ANM165 follow the [market study](https://github.com/YoungJibbit95/Nemisis/pull/163).
A neutral dash follows momentum or projected facing. Limit horizontal speed
before the step travels. Prediction and authority share the motor. Deploy
matching client and server builds together. Grounded sprint cues now follow
the actual stance under a low ceiling. Leaving a landing releases its hold.

All 68 non-GPU MSVC Debug tests passed on the public engine pin, including
prediction, replay, hosted and private matches. A separate instrumented
MinGW Vulkan comparison ran 231 fixed ticks on the local pair with the
afternoon market and 522 solid boxes. For ticks 65–89 the peak absolute
vertical bob fell from 13.11 to 4.21 mm, with the held crouch FOV settling
at 74 degrees. Dash travel at tick 138 fell from 0.2933 to 0.2167 m at
the reported 13 m/s. After touchdown on tick 189 and takeoff on tick 192,
landing weight reached zero on tick 194 instead of holding at one.
This trace covers a scripted local route. Live network feel still needs
a multiplayer playtest.

## Aurelia · Afternoon market · 15 December 2026

AUR02 builds on [#162](https://github.com/YoungJibbit95/Nemisis/pull/162)
at e324f70. See the [native game view](visual/aurelia-afternoon.png) and
[market kit](../../tools/assets/aurelia/README.md). Each of the 24 fabric
roofs is a single selectable mesh. Consolidation retires 400 decorative
pieces. Eight more produce props bring the world to 1,729 objects with the
same 522 blocking boxes. All 26 sampled routes remain connected. World
Studio opened all 338 catalog entries, including 17 tagged for Aurelia.

The MSVC Debug non-GPU suite on 4957f2de14a10a8a49c74bc18d77e3904e5375bf
passed 68/68. The four market GLBs and metadata recooked byte for byte
on Windows. The local walkthrough uses an afternoon sky and shadows.
Moving clouds, scattering, fire and dust require corresponding engine
capabilities. The local Release Vulkan check on 2ee1066d9a2beefdb6968680ed78a970b3818b5b
recorded 647 shadow draws, 677 environment draws and 115 particles at
1280 × 720. The Studio viewport retains independent presentation controls.

An instrumented MinGW build with local development edits followed a fixed
camera path from the market to the park and gallery. After 720 warmup frames
two 11,009-frame runs at 1080p on RTX 3070 Ti used FXAA, 4x anisotropy, 2048
sun shadows, reflections, bloom and a 1 GiB image limit. Application p99 was
3.898 and 3.946 ms. One interval in each run exceeded 6.06 ms. Peaks were
6.089 and 6.445 ms with no image rejections or material fallback frames.
Retest with populated streets and a live match. Sparse tree silhouettes
and the provisional building shells still need an art pass.

## Aurelia · Market clearance and repeatable stone cook · 15 December 2026

AUR01-F follows [#161](https://github.com/YoungJibbit95/Nemisis/pull/161) at
c3003ed. Move the café set clear of the planter and shorten two herb beds.
All 2,121 authored IDs and the lengths of 26 sampled routes are preserved.
The [offline checks](../../tools/assets/aurelia/README.md) exercise placement,
import and a separate output root. All three original GLBs and metadata files
recooked byte for byte on Windows. The four CLion launch checks passed. The
public engine pin stays at 4957f2de14a10a8a49c74bc18d77e3904e5375bf.
Next, inspect the market sightlines and upgrade its provisional shells.

## Aurelia · Studio layout study · 15 December 2026

AUR01 uses the [existing Studio authoring path](../development/nexus/tasks/BASE.md#nem-49af50ae).
Open **NovaCore World Studio - Aurelia Study** or **Nemisis - Aurelia Study
Playtest** on playtest-vulkan. Search for aurelia in Content Browser for the
[13 new assets](../../tools/assets/aurelia/README.md). The [editable world](../../configs/maps/aurelia-study.world.json)
covers 300 × 228 m with one solo start at the market. The west garden and
east gallery test movement, sightlines and interior scale. The pond and
crater are surface studies on continuous ground. Roof beams, awnings and
building shells still need a detail pass. The layout has no multiplayer
binding or bot routes. Nysa stays the development reference.

A Windows Debug build passed 68 non-GPU tests with the unchanged NovaCore
pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf. The local Release on sibling
371cfa2ac92b79afb1b05867a2cb41c635c6183c opened [World Studio](visual/aurelia-study.png)
with 2,121 objects and 334 catalog entries. Three-frame Vulkan playtests on
a GeForce RTX 3070 Ti at 1280 × 720, including temporary park and arcade
start positions, showed 957,570,048 resident image bytes with a 1 GiB limit,
zero rejected material requests and zero fallback draws. These short probes
do not establish sustained frame time. Next check both gallery approaches
in motion and compare the dry pond routes before deciding team starts.

## Repeated training and Nysa loads · 14 December 2026

GAME14C follows [the shared training and match baseline](../development/nexus/tasks/GPL.md#nem-50be4ffe).
From Play enter the range, leave via the pause menu, start a private Nysa
match, wait for three remote models, then return to Play. Repeat in the same
process. On #159 with the local development scene, two cycles accumulated
177 rejected material requests at 1024 MiB and 117 at 512 MiB. Both counts
fell to zero after retiring unused mesh handles between maps and restoring
cached meshes through the existing upload path. The deployment smoke now
checks the exact range and facility sets on both return trips.

The measurements used MinGW Release and sibling NovaCore
`371cfa2ac92b79afb1b05867a2cb41c635c6183c` on a GeForce RTX 3070 Ti.
The production pins are unchanged. This is a loading-screen policy.
It retains CPU data and does not evict visible textures during play.
Next, measure load time and system memory over longer mixed-map rotations.

## Nysa private match and local duel · 14 December 2026

[NET14](../development/nexus/tasks/BASE.md#nem-7893fa02) separates the
[two launch paths](../HOSTING.md). #156 corrected a blocked start, #157
added 26 visual placements in the west and #158 removed the extra training
load when entering the private match. The public scene has 214 Studio
placements. Both engine pins remain at `4957f2de14a10a8a49c74bc18d77e3904e5375bf`.

On game `9f3a422060351079297946f4e38b405ac5b85a48` with the local development
overlay and sibling engine `371cfa2ac92b79afb1b05867a2cb41c635c6183c`, the
Vulkan private match reached tick 960 with three bots in Debug and Release.
Both returned to Play with no active sessions or remote meshes. A loopback
server and two Release clients entered Nysa and displayed the opposite
player slot. The launch tests check the preset, paths, roles and flags.
Next, repeat the two-window check from the IDE after a clean profile reload.

## Material budgets · 14 December 2026

GAME-VIS14 follows [the editable Nysa test](../development/nexus/tasks/BASE.md#nem-49af50ae).
[Nemisis #154](https://github.com/YoungJibbit95/Nemisis/pull/154) added 22
placements behind the eastern wreck. In the Nysa-3 playtest, approach the
wreck from the east to find the cart, stacked crates and understory.
The public map contains 188 Studio placements on schema 3. Both engine pins
remain at `4957f2de14a10a8a49c74bc18d77e3904e5375bf`.

In Settings / Graphics, select Material image budget. The status shows current
residency and cumulative rejections. A requested limit takes effect at the
next start on capable engines. With a NovaCore checkout advertising
`NOVACORE_RENDER_HAS_MATERIAL_MIP_REDUCTION`, the menu also counts resident
images using one coarser mip. A small budget can still exhaust available space.
The pinned renderer keeps automatic budgeting and shows the supported counters.

MSVC passed the pin-compatible menu, game settings, persistence, tuning and
CLion tests. Native menu probes exercised a pending 768 MiB selection and a
separate active cap at 1280×720 and 960×540. Next, measure retention over
repeated map changes before considering any lifecycle change.

## Cedarwatch clearing · 13 December 2026

AST-GREEN-03 extends [nem-49af50ae](../development/nexus/tasks/BASE.md#nem-49af50ae)
on the unchanged game and UI pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`.
Open `configs/maps/cedarwatch-clearing.world.json` or search for `vegetation`.
The original cabin example and the playable rotation are unchanged.
Five opaque [Mint models](../../tools/assets/mint_green/sources.json) add a fir,
aspen, two shrubs and lemongrass. These AI-generated CC0 props are best at
medium distance. The meshes are visual. The clearing has separate editable
trunk boxes, a path and an open approach facing the cabin.

Run `python tools/assets/mint_scifi/cook.py --kit green --download --output-root build/green`
once. Subsequent runs use the cache without `--download`. The unmodified
default selection rebuilds the sci-fi kit. The green cook places 28 detached
leaf clusters against their branches using source-specific rigid translations.
It preserves the trunk, axes and UVs. The included recipes bind two index
levels to the SHA-256 of each corrected near mesh. The validator writes eight
silhouette comparisons per level to `build/mint-lod-evidence`. The minimum
intersection over union measured across all five models was 0.990365.

The pinned Studio and game ran the 55-instance clearing on an RTX 3070 Ti
in MSVC Debug. The game reported 51,948 indices saved, 696,539,136 resident
material bytes and zero budget rejections. Six fallback draws remained when
the cabin mesh alone was removed. Adding just the cabin to the same boxes
raised that count to nine, matching the complete clearing. Its window and
two foliage materials use factors without maps. The plants alone introduced
no additional fallbacks. This smoke does not establish traversal or frame time.

## Studio environment library · 13 December 2026

The second owner-requested content set adds 55 records to the 194-entry
catalog from [#140](https://github.com/YoungJibbit95/Nemisis/pull/140). The
[Nysa authoring task](../development/nexus/tasks/BASE.md#nem-49af50ae)
continues on game/UI pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`.
Open Content Browser with `tools/Launch-NovaCoreStudio.ps1 -Workspace content`.
Use an example under `configs/maps` to see the pieces in context.

| Editable example | Browser search | What to expect |
| --- | --- | --- |
| nysa-field-depot.world.json | `polyhaven` | Trees, roots, stones and industrial props. Eleven meshes have two additional index levels. |
| nysa-signal-lab.world.json | `mint` | Twelve stylized sci-fi props. These are AI-generated decorative models without gameplay behavior. |
| nysa-finish-gallery.world.json | `ambientcg` | Eight more pairs of 2 m PBR panels and base-color textures. |
| cedarwatch-cabin.world.json and sunward-outpost.world.json | `building` | Two furnished buildings with separate visible box colliders. The standalone GLBs are visual only. |

Search `panorama` for the six 2K backgrounds and their matching JPEGs.
Center one sky mesh around the scene. The radius is 64 m at unit scale.
The emissive surface stays fixed in the world. The native sun, reflections
and environment lighting are independent of this visual backdrop.

Source URLs, credits, checksums and CC0 scope accompany each offline cook.
See [Poly Haven](../../tools/assets/polyhaven/README.md),
[ambientCG](../../tools/assets/ambientcg_sources.json),
[SceneCrate](../../tools/assets/scenecrate_sources.json),
[Mint](../../tools/assets/mint_scifi/sources.json) and
[sky sources](../../tools/assets/skies.json). SceneCrate archive viewers
and third-party libraries are excluded. Downloading is never part of boot.

The five examples in #142 passed Studio and game smoke on RTX 3070 Ti in MSVC
Debug. The field depot saved 158,007 indices versus zero before LODs in
the same build at 699,343,872 resident material bytes in both runs. The
five games reported zero material budget rejections and the same six
fallback draws as the Sample Bay control. Studio reported no unsupported
material. Six isolated sky tests checked both the sphere and flat texture.
Run CTest with `-R nemisis_map_` to repeat the example imports.
Manual traversal, distant transitions and lighting review remain open.

**Building entry correction · nem-49af50ae.** Frame captures showed that
the default +Z view faced away from the cabin and the outpost. The offline
cook now turns each building and its box centres by 180 degrees and starts
the player at Z = -9.4 m. Both GLBs and all collider sizes remain unchanged.
Run `ctest -R nemisis_scenecrate_approach` with Python 3.10+ detected to
check the orientation and the clear standing corridor for both entrances.
After the correction, private Vulkan captures show both entrances at spawn.
The cabin and outpost now have 49 and 46 textured draws respectively.
Their 9 and 11 fallback draws include the three and five factor-only
materials on the now visible buildings. Neither map exceeded the texture
budget. The existing first-person arms obscure part of the lower frame.

## Nysa material yard · 13 December 2026

AST-PBR-01 and AST-MESH-01 are owner-requested content work for
[Nysa authoring](../development/nexus/tasks/BASE.md#nem-49af50ae).
The shared loader migration remains open. Production engine and UI stay at
`4957f2de14a10a8a49c74bc18d77e3904e5375bf`.

Open `configs/maps/nysa-material-yard.world.json` in Studio. Search
`polyhaven` for five props and `ambientcg` for nine 2 m surface modules
and their nine matching base colors. Place GLBs to retain normal and ORM
maps. Apply a texture to change base color only. Each prop and tile is
visual. The yard uses explicit solid boxes for the floor and sample wall.
The playable rotation is unchanged.

The [model sources and cook](../../tools/assets/polyhaven/README.md) and
[surface sources](../../tools/assets/ambientcg_sources.json) are CC0.
Rebuild surfaces with `python tools/assets/cook_ambientcg.py --download --output-root build/ambientcg`
using curl, Pillow and NumPy. Downloads are opt-in and size/hash checked.
Use `python tools/assets/bake_studio_thumbnails.py --check` for the binary
catalog sidecar. Run CTest `nemisis_material_yard_check` for CPU import.

In Windows MSVC Debug on RTX 3070 Ti, Studio drew 26 instances from 25
resources with 194 catalog records. A masked fern triggered the opaque
fallback on its own and was excluded. The replacement plant uses opaque
geometry. The game smoke on the yard used 702,128,640 material bytes,
versus 520,315,392 on Nysa Sample Bay in the same build. Both runs had
six fallback draws and zero budget rejections. These are whole-scene
figures with different geometry, not an isolated per-asset memory cost.
No automatic LOD switching or human visual approval is implied.

## Studio native display lifetime · 13 December 2026

[stu-a1b082a7](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-a1b082a7)
reproduced before SDL window creation in
[Asset Preview](https://github.com/YoungJibbit95/Nemisis/actions/runs/49104099883)
after four successful steps. Construction was the earlier failure point.
The failing run did not capture an X server reset. A short-lived X client
can disconnect before SDL opens its display. Each suite now keeps its own
Xvfb generation alive across that gap and proves it with a root property
across separate connections before executing the original command once.

Run the native tier with x11-utils installed. Inspect each suite log for
the display, PID, authority-file presence, requested SDL driver, validation
layer, ICD and readiness. Xvfb stderr is separate. The report exit code
belongs to the wrapped command, not the server. Check all eight steps
including construction and workspaces at the unchanged pin below.
Per-phase editor startup timing and hardware acceptance remain separate.

## Outer Facility life replication · 13 December 2026

[nem-7893fa02](../development/nexus/tasks/BASE.md#nem-7893fa02) extends the
local duel and adds the dedicated host with two independent game processes.
The old probes reported the final result and one respawn marker. They could
not establish which life each client saw. The probe now reports authoritative
transitions, preserving the existing result, prediction and ACK checks.

Run CTest with `-R "nemisis_(local|dedicated)_facility_duel" -V`. Both runs
require one terminal record per process and the same respawn tick on both
clients. Observed snapshot ticks may lag the host. A timed-out round cannot
satisfy the score-limit check. Production engine and UI stay at
`4957f2de14a10a8a49c74bc18d77e3904e5375bf`. The two-client graphical
playthrough, HUD/audio comparison and replay profiling remain open.

## Architecture planning · 13 December 2026

The [game development plan](../development/nexus/README.md) connects 155
game tasks to the shared engineering backlog. The source baseline is
`2abcee7e51987c221c7bb60c9b6f2874d54ce116` with both NovaCore pins set to
`4957f2de14a10a8a49c74bc18d77e3904e5375bf`. The [native run](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858)
stopped at X11 startup before construction. Repeat that workflow separately
from the complete Facility match test and manual two-client playthrough.

## Movement and animation checkpoint · 4 December 2026

The [capability audit](movement/Movement-Faehigkeiten.md) records the source
and runtime evidence for physics, presentation, animation and networking.
The [lab measurements](movement/Movement-Labor/README.md) include six 60 Hz
routes and a one-parameter friction comparison. The production movement
configuration retains its existing values. [Implementation roadmap](movement/Movement-Roadmap.md)
and [skill provenance](movement/Movement-Skills.md) accompany the measurements.

The swept landing buffer, A1 camera and developer trace are in [#118](https://github.com/YoungJibbit95/Nemisis/pull/118),
[#122](https://github.com/YoungJibbit95/Nemisis/pull/122) and [#121](https://github.com/YoungJibbit95/Nemisis/pull/121).
The game and Studio pinned the published motor replay fix together in
[#123](https://github.com/YoungJibbit95/Nemisis/pull/123). Follow the package
records for the [playable ledge course](https://github.com/YoungJibbit95/Nemisis/pull/127),
[observer landing](https://github.com/YoungJibbit95/Nemisis/pull/129),
[first-person contact prototype](https://github.com/YoungJibbit95/Nemisis/pull/130)
and [ramp physics](https://github.com/YoungJibbit95/Nemisis/pull/131) for their
individual acceptance evidence and merge status.

## Native Studio reference workspaces

[Engine #108](https://github.com/YoungJibbit95/Novacore-Engine/pull/108)
integrated as `1840b84df4c4dc142f5645c4b5833ca9e6eb7fd2`.
[Nemisis #106](https://github.com/YoungJibbit95/Nemisis/pull/106) adds the Content launcher
option and native input coverage. Both production pins retain the integrated
technology revision `09321128`, which includes the Studio changes above.

The verified consumer `ac065ce2` exercised Engine `02205e10`. It opened the
Nysa instrument and a second asset, armed and cancelled placement, navigated
the diagnostic pages, paused and cleared a real frame history, inspected a
joint, scrubbed a real imported track, and saved a keyboard-committed
transform. All seven native interaction suites passed.
[Native run and original artifacts](https://github.com/YoungJibbit95/Nemisis/actions/runs/46848505400).

[Catalog with the Nysa instrument](visual/studio-design/content-browser.png) ·
[Imported operator and clip tracks](visual/studio-design/animation-scrub.png).
These are 1280 × 800 X11/lavapipe captures. The independent physical Windows
review also captured the Diagnostics panel at 1920 × 1080 and 96 DPI.
Full Windows validation on the preceding shell pair `0e4b1585 / 4cd868bd`
passed eight checks on the RTX 3070 Ti. The shared cold game launch exceeded
the 120-second threshold once. The unchanged tier passed on retry.

The Rigging, First Person, Materials, Gameplay and UI/Menu references remain
authoring targets. The current character workspace inspects and plays
imported clips. Store design decisions and remaining human/HiDPI acceptance
in the shared Studio Vault.

## 2026-12-02 · First-person and native interface

The Vulkan Nysa private 2v2 route passed 960 ticks, including all ten developer-console phases, with three remotes, 38 confirmed bot hits and zero sessions or remote meshes left on exit. Independent capture review accepted deployment, settings, armory, HUD and diagnostics. Both first-person rigs completed 270-frame 1080p motion captures, with a maximum observed 0.968 mm M4 contact gap. The Frontier example placed 68 meshes from 24 unique models with 12 blockers and eight tileable material sets. See the [native captures](visual/fp26/README.md), [animation #103](https://github.com/YoungJibbit95/Nemisis/pull/103), [Frontier #104](https://github.com/YoungJibbit95/Nemisis/pull/104) and [interface #105](https://github.com/YoungJibbit95/Nemisis/pull/105) for evidence and delivery status.


## 2026-12-02 · Studio checkpoint 05

[Room integration #95](https://github.com/YoungJibbit95/Nemisis/pull/95) preserved
the native seven-piece construction test and runtime doorway KCC fixture.
[Launcher #96](https://github.com/YoungJibbit95/Nemisis/pull/96) fixed MSVC
compiler detection under long build paths and CMake dependency fetching on
Windows. A failed configure previously stopped before any editor could open.

[Production consumer #97](https://github.com/YoungJibbit95/Nemisis/pull/97)
merged as `3a4cf4c24d18ad163377cca5afd4d9820e2bbe2a` with both pins on
`d99cc6819f53046b87ddee5a4153648ddd60567f`. The underlying native tab lost
a press when the pointer entered on the same frame as mouse-down. The engine
input regression reproduced that behavior and all six native consumer suites
passed after repair. [Post-merge native run](https://github.com/YoungJibbit95/Nemisis/actions/runs/46833818319).
Both original validation-only PRs #93 and #94 were superseded.

Windows MSVC Debug consumer `69ad48c` passed eight full-tier checks and the
normal launcher opened a previously saved room in Animation on the RTX 3070
Ti. The editor hash was `2a1cce452fb489bcdeacea6805a6304121ed79a2cb124cc0b348693e9fec5fac`
and the game hash was `4696559581cc5df7f2d2e4fd81dd61f55f3ed14428de9e69514a8f944b161349`.
The private desktop recorded a clean close, a persistent layout, an unchanged
map hash and zero foreground violations.

In the next operator preview, four named helper nodes are omitted using
authored metadata. The GLB and all three evaluated clips retain their
identities. The independently reviewed [native consumer](https://github.com/YoungJibbit95/Nemisis/actions/runs/46833498722)
rendered seven visible primitives and showed the complete operator in bind and
walk. The inspector still clips long numeric rows at 1280 × 800. High-DPI and
owner visual acceptance remain open. Track the owner wishlist, next work
packages and the latest verified game/engine pair in the Studio Vault.

## 2026-12-02 · Nemisis reference project for Studio

The managed launcher opens the Nysa sample laboratory with the Nemisis catalog. Both pins select NovaCore `8aa4176c04f8050861d0caad124d949dab70fb1b` ([project smoke integration](https://github.com/YoungJibbit95/Novacore-Engine/pull/102)). The studio and game rendered four authored mesh instances from three GLBs on an RTX 3070 Ti. The World workspace reads the 17-object document and the game loads its 12 colliders. The native project round trip edits one instance through the inspector, exercises undo and redo, saves, reopens and loads the resulting file in Nemisis. Its CI artifact contains the reopened document and a screenshot.

## 2026-11-30 Studio P0 integration recovery

- Reverified NovaCore main `cac2d00b112a4585019ba2595d2dd692829d30fd` (merged #63, identical tree to its candidate) and Nemisis main `45bc31abbbbde4147e2de2dce8ba4e39b1f3e467`. Both existing game main pins were `b46eb7e589469374a6a2fe4a40467c202d59c679`. #76 exact head `e3787423c9c70e950bd9dc0123f260223818a07f` passed four workflows but diverged from main; #78 exact head `5f47f5a83b8cbe7d0ff542676ad6a2e48a9deeff` failed three workflows, native job 141807363822 confirms namespace shadowing in `DevRangeRigidBodies.cpp`.
- Reconcile #76/#78 with actual main in one aggregate, retaining existing #73 test blobs and launcher behavior plus the new preview/placement tests. Explicitly qualify NovaCore mesh types in the definition; no physics behavior change. Both candidate pins now use the integrated engine revision above. No production main changes or completed CI claimed. No independent review, local build, physical GPU or manual acceptance in this environment. Account allowance unavailable. Next: inspect aggregate current-head CI, fix failures, independently review and validate, then merge only when eligible; verify main before P1 direct placement/picking.

## 2026-11-30 Studio integration onto real main pin

- NovaCore #55/#62 integrated, main 6290d0baed15fb5e26f4eb8bd808a5572dfc5fcb. Nemisis #73 all 8 CI passed; #76 native Studio round-trip and real crate preview passed at c911b61cebc18a32a2bea54901b573fea3925875 (job 141794795069). Preserve both packages in one reviewable integration onto actual game main c27059d792fecdf50bc364803326d79460336085; update both pins to 6290d0baed15fb5e26f4eb8bd808a5572dfc5fcb. Fresh exact-head CI required. No independent review or physical-GPU acceptance from this session. Prior release and parallel validation branches untouched.


## 2026-11-30 Modular World Editor consumer candidate

- Nemisis main `46be595ea37f61154eccb38cecf7786b6e87be66` had not yet received the authored-world runtime and launcher. The existing local integration `60980b6e4cbb377b5a0e734ec83963de40444f2f` is reused without modifying that branch or recreating completed work. Both draft pins target NovaCore #44 `79a63a40a382a24db8027de93ba4b3bd3bc8384a` for exact consumer testing; no production pin changed.
- Prior exact modular consumer pair `cb23c435997b5bcf9780c5ff08850e787cd5fb8e` / `6bb681a9c1c96ed62de075d7e3703e0bdf4aa981` passed native round-trip job 141750245069 and the Windows launcher safety test. The follow-up engine head removes the hardcoded game catalog check from NovaCore and requires a fresh consumer run.
- Move the existing game-side document adapter to `game/src/world` with its own CMake registration, runtime contract tests to `tests/world`, and keep map data/launcher paths unchanged. Existing authored box/spawn/collision and software Vulkan round-trip contracts retained. Full current-head CI and independent/physical GPU acceptance remain pending. Repin to the actual integrated NovaCore main commit before game integration.


## Dev Range combat HUD, November 2026

Hit confirmation now persists for 240 ms across fixed ticks. The Settings tab
has independent hit-marker and damage-number controls. The weapon panel shows
magazine level during firing and refill progress during reload. The session
and menu tests cover rapid events, expiration, toggles and reload priority.
Locally verified both suites against NovaCore `50eb84408f6c8e8401ff37967aee8561f419cf36`.

## 2026-10-19 Armed Idle / direct-light / query consumer gate

- Exact game runtime `7d6b9a57a3091bfb014d455b2aec4811d482e8d4` uses both
  public engine pins at `383505fbf283c14ded424dc7a1d6c1be47ee09e9` (engine #26).
  The existing UI, Jolt/sensor fixture and material/shadow switches remain.
- Integrated First-Person #36's distinct M4 Armed Idle and corrected physical
  finger/stock pose. Explicit developer Walk/Run compositions let the existing
  runtime blend the actual displayed endpoints. Original clips, palettes,
  geometry, weights and unmasked channels remain; full armed locomotion/combat
  and Project weapon switching are still open. Added the metadata cook dependency.
- Complete212-step Release game build passes; all48 non-GPU suites pass in
  131.64s, including both350-sample direct/production Ready gates and native UI.
  Combined headless Ready/material/shadow/props smoke exits0:111 samples/skins/
  CPU resource updates per subset, one pose owner, zero invalid/unreachable IK,
  six props/111 native ticks. Texture/shadow GPU readiness is correctly zero.
  Concurrent Vulkan compilation means these durations are not a performance gate.
- Engine383505f passes full headless/server/sandbox,10/10 CPU and a fresh74-step
  Vulkan engine/server/sandbox build; all27 SPIR-V modules validate. Only two
  opt-in material fragment binaries differ from14d33a7. The later test-only PH7
  merge also passes10/10 CPU; its runtime/API/shader source is byte-identical.
- [Offline CPU diagnostic](visual/phase5/armed-idle-offline.md) is explicitly
  separate from the original failed Vulkan captures. Component #36 has both
  hosted compilers green. The separate complete310-step Vulkan game target also
  passes; [frozen candidate/hash/matrix](visual/phase5/armed-idle-vulkan-review.md).
  Exact consumer hosted CI and all device/visual/timing gates remain open.
  GUI remains paused; no new launch, control or successful sight test is claimed.

## 2026-11-20 M4 fire and reload presentation

- [Nemisis #42](https://github.com/YoungJibbit95/Nemisis/pull/42) implements the
  fixed-tick shot kick, recovery, and two-handed reload dip in runtime
  `4338fe2458a78eeedcc0059b08f55ad67fd6ee7b` with NovaCore
  `50eb84408f6c8e8401ff37967aee8561f419cf36`. The weapon mesh, palms, and moving
  muzzle flash use the same final pose. A retained Dev Range trace preserves
  the simulation endpoint during the shot window.
- The focused GCC 13.2 Release build with Project FPS and hand IK passed all
  86 steps. The scene, Ready, and cook tests all passed in 66.25 seconds.
  The two 350-tick Ready sequences exercised single shots, bursts, and reload
  across locomotion changes. Maximum palm position error was 0.998 mm in the
  direct sequence and 0.985 mm with gameplay animation inputs.
- The [Vulkan playtest steps](PHASE5_M4_ARMED_IDLE.md#m4-fire-and-reload-presentation)
  cover shot timing, aiming-point visibility, and the two-handed reload dip.
  Visual acceptance and ADS sight alignment remain open.

## 2026-11-20 FR17 first-person hand contact

In full-game mode with hand IK enabled, equipping the FR17 now gives the A1
arms the firing and support sockets of the registered FR17 mesh. The pose
update and render fallback use the same rule.

Against NovaCore `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`, the previous
path missed the sampled FR17 grips by up to 21.3 cm on the firing side and
24.8 cm on the support side. The real-asset hand constraint suite passes
the rifle/SMG switch sequence and 189 FR17 samples through ADS, firing, and
the 99-tick reload, with a 1 mm grip tolerance. In-game hand posture and
finger wrap still need a visual check. The reload is the existing procedural
dip. Glock and the NCAR used by the shotgun slot still need separate pose review.

## 2026-10-19 Full material-texture consumer gate passed

- Exact game `60cd2596bfb2bbfd072d9f9a33edd44d7385f49f` / public engine
  `14d33a77a9eedef6a48227226d1ef80d593015b9`: complete211-step Release build
  with native RmlUi/FreeType, Project/IK and Jolt passes. All48 non-GPU suites
  pass in51.77s, including refreshed upstream UI code/assets from main `0beffd5`.
  Only the conflicting UI engine pin required resolution; both pins retain14d.
- Combined headless boot with `--material-textures --physics-props
  --project-rifle-ready --no-vulkan --smoke-test` exits0:125 samples/skins/resource
  updates per subset, one logical pose owner, zero invalid/unreachable IK,
  125 native prop ticks. Texture readiness/images/bytes correctly stay0 on null.
  Mixed `--ui-showcase --material-textures` exits2 before application creation.
- Engine14d passes complete headless/server/sandbox and10/10 CPU(.99s), full
  separate74-step SDL3/Vulkan engine/server/sandbox and27 SPIR-V checks. The old
  23 shader modules are byte-identical. This does not execute the GPU path.
  Source #33's frozen actual Vulkan framing failure remains open; no new GUI.
  Query and direct-light work remain separate reviewed specialist slices.

## 2026-11-20 Fixed-step catch-up in the Vulkan Dev Range

The CLion Debug playtest ran at 1.65 FPS on a Ryzen 5 5500 and RTX 3070 Ti
at 1280×720. A frame at the 15-tick catch-up limit evaluated hand IK, skinned
50,068 visible vertices and queued both dynamic mesh updates 15 times.
The game now accumulates animation time across ticks and deforms only the
pose submitted by the next frame. Both runs used NovaCore `50eb844`, the
Project rifle, material textures and Jolt props. Each sample covers 60 frames
after 12 warm-up frames. Other builds were active on this machine.

| Debug game | Mean FPS | Median frame | 95th percentile frame |
| --- | ---: | ---: | ---: |
| Main, with frame timing enabled | 1.65 | 596.86 ms | 630.96 ms |
| Visible pose once per frame | 13.34 | 63.41 ms | 82.17 ms |

The new run processed 315 physics ticks and submitted 71 poses in 72 frames.
Both character meshes recorded 71 updates. All 71 hand solves were reachable.
The optional `--profile-range` switch reproduces the measurement with the
ordinary game executable. See the playtest preset in the README.

## 2026-10-19 Optional material-texture consumer integration

- Both pins now select engine `14d33a77a9eedef6a48227226d1ef80d593015b9`
  (Draft engine #23), including R3 #22 and existing UI/R2/physics. Its complete
  headless engine/server/sandbox build and10/10 CPU suites pass in0.99s; separate
  fresh Vulkan and full game consumer gates follow before this game is published.
- `--material-textures` selects the existing range and forwards the actual
  public frame setting only in gameplay. The optional existing render-config key
  `material_textures.enabled` defaults false. No persisted UI control is implied.
  Shutdown exposes actual texture/fallback draws, resident images/bytes and budget.
  UI showcase rejects mixed preview flags; its separate resource ownership stays.
- World mesh assets with supported maps are eligible, including the Project
  FPS World subsets. Greybox RenderBox floors/walls remain untextured. Existing
  teal prototype surface maps and authored modules are audited for later linking;
  they are not neutral concrete textures. No texture/GPU/visual acceptance yet.
  Frozen reviewed Vulkan build/content/shader directories remain unchanged.

## 2026-11-20 Personal Holo step in the Dev Range

An accepted air-jump press spends the charge and releases a small emitter
in the player's facing direction. It inherits movement velocity and falls
under the same gravity as the player. When it crosses boot height inside
the 0.50 m support radius, it gives the configured upward impulse once. The
usual crossing is on the fourth 60 Hz tick. A miss, early landing or switch
to another movement mode cancels the pending step. The unfolded surface
stays at the contact point for 0.32 s.

The previous replay checked for the boost on the input tick. The updated
replay checks charge consumption and release on that tick, then measures
the boost at contact. It covers moving throws, repeated input, a saved
mid-flight state, misses and landing. The scene test exercises the flight
trail and deployed footprint with developer overlays off.

MSVC 2022 Debug built the dependency-light game and passed both targeted
suites against NovaCore `50eb84408f6c8e8401ff37967aee8561f419cf36`.

The current rule applies to the local owner's feet. Shared solid surfaces
and online projectile replication remain open. Manual visibility and feel
should be checked by sprinting, jumping and pressing Space again in mid-air.

## 2026-10-19 Local animation direction follows actual view

- GameApp now supplies the existing animation input's horizontal forward/right
  from actual PlayerView vectors. Previously the trailing aggregate fields used
  fixed world-axis defaults, so turning changed movement without its local gait
  direction. Proper physical right at yaw zero is -X, consistent with the camera.
- Aim pitch/yaw/turn addends remain unchanged: the Project presentation root
  already applies view orientation. No new pose/simulation owner or authored-clip
  completeness claim. Game rebuild plus six existing view/animation/Ready and
  actual headless game smoke suites pass in23.69s against engine `130c4fd`.

## 2026-10-19 Native sensor/material integration in the existing range

- Both engine pins now use public combined runtime
  `130c4fdadd05d7cb0e7d8f808deeec35f29f10fa` (Draft engine #21). The existing
  opt-in `--physics-props` fixture consumes native bounded contact/sensor events.
  Six existing crate meshes retain their prior mass/friction/impulse policy.
- Game-owned Concrete/Metal material IDs and Floor/Prop/Obstacle/Player/Sensor
  surface IDs reach actual contact and ray-hit records. They do not change KCC
  tuning. The player proxy and explicit nonblocking sensor use symmetric filters;
  the sensor has one pre-solve tick latency. Real shot normals and the matching
  sensor bounds appear only as developer lines in this optional fixture.
- The real fixture test passes tagged floor contacts, one native player Enter
  and Exit from bounded KCC walking, physical hit tags/static occlusion, reset
  cleanup and a 1.21828m walked crate push. Independent source review found no
  actionable issue. Exact game runtime `ed99f79116ffd702b6a844340aee90f9da326120`
  builds completely (205 steps); all 48 non-GPU suites pass. The accidentally
  unfiltered CTest command also attempted six GPU suites: all fail explicitly
  because this package has no SDL3 backend and uses the null renderer. Overall
  CTest is 48/54, exit 1,88.91s; it is not a successful graphics/full-CTest gate.
  No new graphical window, sensor GUI result, networking or performance claim.

## 2026-10-19 Actual Vulkan review: Ready framing fails

- Following the explicit fresh GUI grant, the frozen `c04c78b` / engine
  `cca45a41` Vulkan build was launched for Ready hipfire and then look-down.
  [Original captures and exact hashes](visual/phase5/README.md) record the result.
  The hipfire receiver occupies too much of the right side and hides the firing
  hand; support fingers remain open. CPU contact/frustum tests did not establish
  a readable grip. This is a failed presentation gate, not visual acceptance.
- The first window shut down normally after 6238 accepted body/arm skin updates,
  one logical pose owner and zero invalid/unreachable IK samples. The look-down
  capture includes concurrent user movement and cannot validate body continuity.
  The user is inspecting that window; automation is paused at their request.
  No crate or shadow-on GUI comparison has run. Frozen artifacts remain unchanged.
- All six hosted integration jobs for #33 pass: MSVC/Clang standard, native UI
  and Jolt. A genuine M4 Armed Idle/finger correction is being authored separately;
  these green builds do not override the actual failed visual result.

## 2026-10-19 Reviewed integration build ready for optional visual gate

- Exact runtime `c04c78bf6d95d30e69a611619ad8b30b4430d0da` with engine
  `cca45a41aded8b13171943553e27f85071c76ed3`: complete followup Release build
  and all 48 CPU tests pass again in 94.07s, including the nonzero-roll fix.
- Complete separate SDL3/Vulkan game with Jolt, native RmlUi/FreeType,
  Project candidate and hand IK builds successfully (310 steps, plus final
  GameApp refresh). All dependencies use public installed engine targets.
  EXE: `C:/Users/Administrator/.codex/tmp/nemisis-phase5-vulkan/nemisis_game.exe`.
  SHA256 `5be1c86eb12f55055e247ed312bfb90770e92a360e16bb2e870b3b4d52c8fc78`.
  Pose SHA256 remains `f59c8151c3950778ae457f748b2bb4341ff62d6b623597b5c1c2ea716cd5cc5e`.
- Reproducible candidates use `--project-rifle-ready`, optionally
  `--project-fps-look-down`, `--physics-props`, `--directional-shadows`.
  Legacy anatomical comparison uses `--dev-range --first-person-hand-ik`
  with weapon keys 4/5/6. These are prepared commands, not executed GUI tests.
- No Phase 5 graphical application/window automation has run. A fresh explicit
  grant is still required for captures/control. Default legacy no-IK presentation,
  finger/stock quality, complete Project arsenal/armed states/third person and
  dynamic-character shadow acceptance remain open. R3 and sensor/material event
  source work continue in their isolated specialist branches.

## 2026-10-19 Combined CPU gate and camera-roll continuity followup

- Exact game `ff539763302683212406a8b38bad751394cb3faf` with public engine
  `cca45a41aded8b13171943553e27f85071c76ed3`, RmlUi/IK/Project/Jolt ON:
  complete Release build and all 48 CPU tests pass in 102.17s. This includes
  actual FR17/Glock geometry, Ready source skin, real GameApp physics boot,
  original movement/network/weapon tests and native UI documents. Engine #19
  has four green hosted jobs (standard/Jolt, MSVC/Clang). No graphical run.
- Independent review then found the FPS body still used positive camera roll
  while arms/eye/IK used negative roll. Commit `34930ca` reuses the same existing
  Project root for all subsets; legacy world-body behavior remains unchanged.
  The new 288-pose regression varies camera roll through both signs and checks
  all matrix elements. Old code fails 574 checks; fixed code passes both scene
  suites (2/2,9.14s), retaining 1mm contact and anatomical hand/frustum tests.
- Last measured rolled sample: maximum contact .00099167m, minimum physical
  camera-right margin +.0103469m,158/2275 actual R/L hand-frustum vertices.
  Full followup build/tests and separate Vulkan game build are in progress.
  Shutdown now logs actual shadow readiness/resolution/caster counts for future
  authorized captures, without treating counters as visual/GPU acceptance.

## 2026-10-19 Directional-shadow game preview

- `--directional-shadows` enters the existing Dev Range with real R2 enabled;
  default remains off. The existing render config exposes resolution 256/512/
  1024/2048, distance 1..150m, finite depth/slope bias. GameApp passes those
  public settings only for gameplay frames. No separate UI implementation.
- Local Project World-depth body, arms and held rifle explicitly exclude
  casting/receiving shadows, as do legacy viewmodels/diagnostics/muzzle flashes.
  The sky shell is excluded. Shared weapon resources remain eligible in world
  showcase instances; ownership is decided per submission, never globally by
  resource handle. A complete external animated character shadow remains open.
- Targeted tests pass 3/3 in 5.89s: real Project Ready 288-pose exclusions,
  shared-resource/legacy/sky policy and config bounds/nonfinite fallback.
  Both engine #18 and combined #19 have green hosted MSVC/Clang; #19 also has
  both Jolt jobs green. Exact combined engine remains `cca45a41aded8b13171943553e27f85071c76ed3`.
- Full combined game build/CPU CI follows. This is technical integration;
  shadows/resize/synchronization, material appearance and GPU cost have not been
  inspected in Vulkan. No Phase 5 GUI was launched and no visual result claimed.

## 2026-10-19 Ready strict runtime gate passed

- Final offline mount X=-.16,Y=1.61,Z=.17m: after the measured lateral/depth
  correction, actual .R skin was still below the eye frustum. Raising the whole
  authored weapon7cm and solving both real chains yields158R/2275L hand vertices
  inside the original74-degree frustum. No FOV or test tolerance changed.
- Recooked paired integration passes all288 Idle/Walk/Sprint/stop samples:
  minimum firing camera-right margin+.00907103m, maximum palm residual.000991491m,
  minimum weapon-forward dot.643083. Actual original weighted skin,1mm/.5-degree
  contact, positive scales, immutable eye/chest and render-matrix checks pass.
- Blender wrist residuals25.03um/.224um, original local T/S preservation below
  7.79e-7m/1.05e-6;72 tracks. Pose SHA256
  f59c8151c3950778ae457f748b2bb4341ff62d6b623597b5c1c2ea716cd5cc5e.
  Physical-contact mutation checks pass. Updated full/hosted gates remain pending;
  no Vulkan/finger-quality/complete-armed-animation or default migration claim.


## 2026-11-20 Sprint, slide steering and jump input

A slide now catches incoming ground or landing velocity. Lateral input turns
that momentum in proportion to stick deflection. Opposing input brakes and a
slide jump carries the direction reached on the launch tick.

At 60 fixed ticks per second, sprinting forward and pressing slide and diagonal
strafe together formerly snapped the velocity by 45 degrees. Entry now stays
straight at 10.00 m/s with default tuning. From a 9 m/s slide, eight ticks of
full side input retain 8.07 m/s versus 7.33 previously. Quarter and full stick
produce 0.25 and 1.00 m/s lateral speed respectively, previously 0.69 for both.

Using the game's action map, command buffer and view transform, the 100-tick
replay agrees tick-for-tick on position, velocity, mode and landings at 30,
60 and 144 render updates per second. One physical jump press reaches one fixed
tick even during catch-up, preserving the air jump. GNU Release passed the
movement and input suites against NovaCore `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`.
Manual input and camera feel remain to be checked in the integrated playtest.

## 2026-11-20 Jump contact with roof undersides

The game keeps the ceiling role reported by the capsule sweep. A jump loses
upward speed on the impact tick and starts falling on the next tick. The
greybox CPU suite covers vertical and diagonal jumps beneath a 2.20 m roof
and a side-wall hit followed by a roof hit in the same sweep. Restoring the
previous role mapping and velocity response fails seven assertions in these
cases. GNU Release passed the collision and movement replay suites against
NovaCore `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`.

## 2026-11-20 Wall-run contact and replay

The Dev Range fixed tick catches a tagged panel within 0.12 m of the capsule
when the player carries at least 4 m/s along its face. A head-on jump stays
airborne. The run follows incoming momentum and the wall jump carries that
direction away from the face.

Windows MSVC Debug passed `nemisis_movement_replay_tests` against NovaCore
`50eb84408f6c8e8401ff37967aee8561f419cf36`. The KCC replay checks mirrored
panels and both travel directions. At 30, 60 and 144 render updates per second,
the 60 Hz simulation lands on the same tick and ends at the same position.
A manual pass along both Dev Range panels remains open.

## 2026-10-19 Dev Range rigid-body integration

- Main now consumes exact public engine `cca45a41aded8b13171943553e27f85071c76ed3`
  (integration Draft engine #19). Both ordinary/UI pins agree. This combines
  UI, proper camera, R2 and optional Jolt without private engine includes.
- Opt-in `--physics-props` adds six actual crate mesh instances to the existing
  range, driven by Jolt bodies. The resolved player capsule pushes props in one
  direction; props never inject motor velocity or enter predicted player state.
  Existing shots can apply a bounded prop-only impulse through a closest query
  including static occluders. Damage/ammo/cadence/score are unchanged.
- Player and rigid bodies share `buildGreyboxPhysicsWorld`; the original KCC
  overload remains. Reset invalidates body handles and restarts consecutive
  local ticks. The backend must exist before startup; there is no null-physics
  success. Actual existing crate bounds fit physical OBBs including rotation.
- Full Release game build with RmlUi/Project/IK and Jolt ON passes. New fixture
  tests pass settling, angular render transforms, actual bounded KCC walking /
  pushing, reset and static shot occlusion. Real headless GameApp physics smoke
  and spawn test pass (2/2,14.06s). Review corrected a test-only twelve-metre
  proxy teleport and guarded shots before the first static synchronization.
- The runtime smoke exposed a pre-existing spawn defect: transform used the
  requested position while MovementState started at zero. Commit `9fb67a5`
  initializes both from the spawn descriptor, with a regression assertion.
- New Jolt MSVC/Clang game CI supplements the default-off path. SDL-backed
  physics smoke is marked gpu/gui; --no-vulkan alone does not prevent a window.
  Full combined CPU/CI regression remains pending, and Ready hand-frustum
  authoring is still under correction. No GUI, GPU run or visual acceptance.
- Dynamic props do not yet block/support the KCC; they are local developer
  fixtures, without replicated rigid-body state, trigger events or ragdolls.

## 2026-10-19 Proper camera / physical grip integration candidate

- Enginef4d7c99 (Draft #16, on UI integration #15) preserves glTF chirality
  with a standard proper RH camera: physical view rows right/up/-forward and
  perspective W=-viewZ. Logical world yaw/pitch/forward remain unchanged.
  Actual asymmetric wrist/index/thumb fixtures reject the old551 camera with
  112 failures. Shared sky/world ray round trips and Vulkan depth remain valid.
- Main reviewed the six camera-math changes and independently rebuilt the full
  exact engine/server/sandbox:7/7 CPU suites pass5.06s. Complete SDL3/Vulkan
  static library builds and installs. Public headers and17 shader sources are
  identical to551; those modules already passed Vulkan1.0 SPIR-V validation.
  Both hosted MSVC/Clang checks pass, run39170676045.
- Game candidate source combines UI #28/#29, physical FR17 #30 and camera #31.
  Human-right input stays positive on the wire; applyLook converts it to world
  yaw, strafe follows physical camera-right, artistic camera offsets remain
  distinct from proper asset transforms, mesh roll counters camera roll. The
  offline Ready mount removes W1's screen-side compensation (+.11 -> -.11m),
  re-solving actual chr_project_male1 bones without changing skin topology.
  Positional recoil now agrees with unchanged authoritative world-yaw recoil.
- Both local candidate pins name exactf4d7c99; the full game+native-RmlUi+IK+
  Project build is running against its public library. This candidate pin will
  be published only after the local integration gate; main/defaults are not
  changed. The earlier local stop to raise compilation parallelism1->2 was
  scheduling, not a source/test failure. Graphical execution remains prohibited
  until a renewed explicit GUI grant. No visual or GPU performance acceptance.
- FP-1's first hosted Clang run passed44/45: the new geometry oracle assumed
  a single hand bone had >.75 weight. Actual Project palms blend hand/finger
  descendants (single hand max.572). The replacement uses the real source skin
  hand subtree, retains >.75 and the same geometric thresholds; R2591/L2553
  eligible vertices. Final FP-1/Cam CI is rerunning; no assertions disabled.

## 2026-10-19 Combined UI candidate dependency correction

- The first #29 native-UI CI jobs failed compiling DevRangeRenderScene.cpp:
  the isolated old UI pinfb33cb5 lacks RenderCamera3D::rollDegrees from R0.
  This is a real cross-branch API incompatibility, not a test to suppress.
- The optional UI candidate pin now uses combined engine5518818. Its full
  engine/server/sandbox CPU build and7/7 tests pass3.09s; full SDL3/Vulkan
  library build, all17 shaders/SPIR-V validation and hosted MSVC/Clang pass
  (engine #15, run39169931979). Combined game/native-UI CI/local acceptance
  follows. The ordinary engine pin3d673b7 is unchanged; no main merge occurred.

## 2026-10-18 Phase 5 orchestration checkpoint

- Actual main: game f15bc0e (#23 merged), engine 38e718b (#12/#13 merged).
  Game #25/#26/#27 remain Draft and have green hosted MSVC/Clang checks.
  Separate UI #28 and engine #14 remain Draft; #14 conflicts with engine main.
- Main locally combined engine main and UI #14 as5518818, preserving both
  CameraMath and VulkanUiRenderer plus their records; combined game source is
  143efac (#27 + main + #28). Engine/game CPU and Vulkan combination validation
  follows before any pin migration or claim of runtime compatibility.
- Three isolated specialist streams started as requested. Physical anatomical
  grip ownership is P0; existing screen-right and contact residual tests alone
  are insufficient. Physics audits/adopts a bounded solver without replacing
  KCC. Rendering continues R2 after existing R0/R1 and preserves UI resources.
- Main coordination and UI contracts: docs/coordination/PHASE5_INTEGRATION.md
  and UI_HANDOFF.md. UI remains owned by the separate UI chat; its branch and
  original dirty user worktrees are untouched. No automatic merges.
- Physical Escape still prohibits new GUI actions/graphical launches. Phase 4
  baseline-only evidence and the accidental post-stop launch remain recorded
  below; visual and GPU performance acceptance remain open.

## 2026-10-18 Phase 4 GUI Escape stop / limited evidence

- User explicitly renewed GUI permission for baseline/R0/R1 Hip/Look-down and
  sun/horizon comparison. Actual baseline native Vulkan capture was saved to
  F:/Coding/Project/recovery/phase4/visual/baseline_hip.jpg after P reset. Source
  manifest verifies identical W1 arms/body/rifle cooked hashes across baseline
  and R0/R1, same low-sun config and1280x720 client viewport. HUD time/tick was
  not frozen: this is qualitative evidence, not a pixel/performance benchmark.
- Baseline a687c88 ran on NVIDIA RTX3070Ti. Shutdown reports4685 samples/skins/
  vertex updates per subset, one logical pose owner, invalid0/unreachable0.
  M4 is visible on the right with the new W1 cook, but the open support fingers,
  wrist/arm silhouette and contact appearance remain below F01 quality. W1 is
  NOT visually accepted. These counters do not prove artist-quality contact.
- Physical Escape then stopped Computer Use. No further Computer Use API call
  followed. A root-agent orchestration mistake had chained the R0 Start-Process
  after the GUI close call without inspecting its stop result; R0 therefore
  still opened (PID100908). It was left unoperated; do not claim an R0 capture.
  No R0/R1 after images, Look-down, controlled sun/normal comparison or GPU
  timings were completed. Renew explicit GUI permission before any continuation.
- Exact hashes, paths, observations and stop are saved in visual/review-manifest.json.
  All13 reference images/local board remain in phase4/visual-references.
- Published Draft stack: game #25 -> #26 -> #27 (source2264e27, this followup
  documentation only), engine #12 -> #13. W1, game R0 and both engine PRs have
  green hosted MSVC/Clang CI. Game R1 hosted CI remains pending; its full local
  build and45/45 CPU tests passed156.03s, Vulkan link passed. No merges performed.
- Continue with W1 art/stock/finger acceptance, then geometry-specific FR17 W2;
  the remaining arsenal, class animation states and R2-R5 remain open as below.
## 2026-10-19 Ready transition measurement and offline correction

- Proper-camera runtime gate exposed three hip-side failures at Sprint-to-Idle
  ticks216-218, worst -.0554923m. All 288 contact checks still passed, maximum
  .000979131m; original unarmed ancestors turn beneath the Ready rotation mask.
  Added signed eye/chest/mount diagnostics while retaining strict positive side,
  1mm contact, anatomical skin and frustum assertions.
- Revised the existing offline solve from X=-.11,Z=.21 to X=-.16,Z=.17m;
  Y=1.54m and torso pose stay unchanged. Both physical chains remain reachable:
  Blender R/L residuals11.45um/.364um; original T/S deltas below7.37e-7m/1.13e-6.
  Pose SHA256 bc60ff4b2927764eaa702853a1dcea8c9331a7311c17fb38841df9f5e13b39eb.
  Physical-contact mutation checks pass. Runtime recook/288-tick gate and hosted
  CI are pending for this revised pose; no visual-quality result is claimed.
## 2026-10-19 Phase 5 Glock geometry source checkpoint

- Separate bounded branch stacks on FP/camera #30/#31. Existing Glock cook
  retained up but reversed physical front; its muzzle marker pointed behind.
  Per-asset Blender recipe [0,-90,0] and measured upper-handle/opposite-side
  pistol support/front-ring anchors correct the offline boundary. Source and
 187mm length remain unchanged; every cooked node determinant stays positive.
- R0, L(.0105303,.0051586,.0128965), muzzle(.0000144,.0536342,.1553505)m.
  Two Blender5.1 exports match SHA256 d5332e6b62fda44b1349bb82c22ada67fa28121ea02c175b601121fe60b9a326.
  Actual imported triangle tests check primary inside the handle, nearby pistol
  support on its opposite surface, barrel-ring center and physical up/forward.
- C++ full tests/CI are pending. No GPU review or Project pistol profile is
  claimed. Single rigid primitive has no separate slide/magazine animation;
  eject, fingers, ADS and class reload remain explicit followups.

## 2026-10-19 Phase 5 camera/presentation source checkpoint

- Pair with engine f4d7c99b0c522ae872ae05a6eb42818629b16607, Draft #16 on #15.
  Renderer audit confirmed the old camera reflected the actual glTF anatomy.
  This source preserves positive human-right input while using proper camera
  right/up/forward artistic offsets and separate asset-local socket transforms.
  No source mirror, L/R exchange, movement-policy or command-wire change.
- Restored the offline Ready mount X=-.11m and re-solved actual .R firing/.L
  support arms. Blender residuals24.7um/.31um; original local T/S preserved
  within8.3e-7m/1.6e-6. Pose JSON SHA256 f6fe115bb008e447ac52fcd9fc40728a8a631062f928e9d54570e0365933ec2b.
- Standalone GCC13.2 PlayerView, CameraRig and FirstPersonRig tests pass,
  including81 yaw/pitch/roll attachment cases and human-right input/sway checks.
  Full cross-repo build/tests and MSVC/Clang CI remain pending at this checkpoint.
  Integration lead owns pin migration; no GUI launch or default-path change.

## 2026-10-18 Phase 5 FP-1 implementation checkpoint

- Isolated branch starts at game2264e27 (#27); engine pin3d673b7 unchanged.
  M4 Ready already owns .R firing/.L support. Added cook-time rejection of
  exchanged contacts, false palm identity and reflected frames, plus actual
  weighted-skin/physical-grip regression coverage. Python2/2 checks pass.
- Corrected FR17 physical up/forward in the existing offline normalizer and
  recooked its own measured pistol/support/front-ring sockets. Two exports are
  byte-identical, cooked SHA256 8099362f8974b65c81fb3883e0739042b8521d08d2e840cc9b247731a4036130.
  Actual imported geometry tests cover stock/firing/support/muzzle order and
  contact surfaces. Source remains unchanged; no runtime axis/mirror fix.
- Existing legacy IK regression now tests actual M4/FR17 skin ownership through
  switch, ADS, recoil and movement. Default still uses old unconstrained A1;
  no completed Project arsenal/default migration is claimed. Source anatomical
  audit confirms correct Rigify identity; image-space chirality/pose needs review.
- C++ full build/tests and MSVC/Clang CI remain pending at this implementation
  checkpoint. No GUI started. Visual acceptance remains open after Escape.

## 2026-10-18 Phase 4 R1 exact runtime integration

- Separate renderer Draft https://github.com/YoungJibbit95/Novacore-Engine/pull/13
  stacks on R0 #12. Final pin3d673b7345d295588367b466a8877e84dee112a9;
  implementation a68ea79, final3d673b7 changes documentation only. This game
  branch stacks on R0 integration #26 (571d264), which stacks on W1 #25 and #23.
  No automatic merge, rewrite or original-checkout edit occurred.
- R1 transforms instance normals by R*inverse(S), matching position order
  Ry*Rx*Rz. Unit light directions and bounded factors are packed to preserve the
  existing128-byte push limit; no new buffers/descriptors/lifetime framework.
  Independent tests cover geometric tangent orthogonality,180-degree lighting,
  tiny/invalid scales, NaN/Inf/FE_INVALID and precision. Measured error maxima:
  direction0.00371697 degrees; factor7.62939e-06. All45 public headers match R0.
- Full engine Release build and7/7 CPU tests pass1.63s; separate complete Vulkan
  static-library build and install pass. All15 shaders compile and pass SPIR-V
  validation; member offsets match C++ and total128bytes. R0 shaders stay frozen.
- Complete game build/relink against the exact public R1 library and45/45 CPU
  CTest cases pass156.03s. Local validation reuses the byte-identical R0 public
  headers and overrides only the imported public library path, avoiding another
  full compile and preserving R0 packages. Normal source-pin/CI builds need no
  such local cache hint or engine-private headers. Pin updated only after this
  cross-repository validation. No tests disabled or tolerances relaxed.
- R0 game Vulkan build completed all73 steps. Preserved review executable:
  recovery/phase4/review-r0/nemisis_game.exe SHA256
  0208996a03da69acf9c0919cf8633a9d24bf2ad3fe2b3bc63e6065768ce644f8.
  The same game objects link successfully with the exact R1 Vulkan library;
  recovery/phase4/review-r1/nemisis_game.exe SHA256
  24414568ed2c10af703dca68a5c7b89707f1d9933aec9a2a2d93979127adb77e.
  These review copies retain their compiled asset root
  build/phase4-r0-vulkan/project-fps-candidate; preserve that directory. Runtime
  DLL imports were inspected. No GUI launch is inferred from a successful link.
- Manual launcher: tools/run_project_rifle_ready.ps1 -Executable
  F:/Coding/Project/recovery/phase4/review-r1/nemisis_game.exe (add -LookDown for
  body). Use game FOV55/74/105; engine-only CPU cases40/110 are not game settings.
  Matched capture metadata/observations belong in recovery/phase4/visual and PR
  bodies; at this technical checkpoint no renewed GUI permission or Phase4
  Vulkan image exists. Reference board and hashes remain in visual-references.
- W1 and engine R0 hosted Windows/MSVC + Ubuntu/Clang checks are green. Game R0
  and R1 hosted results are tracked in their PRs; R1 publication/CI follows this
  commit. Technical validation is separate from visual acceptance.
- R1 fixes render-instance normals only. The existing importer's linear baked
  nonuniform normal transform and fixed-view specular/rim approximation remain
  explicit followups. Dynamic shadow maps, real texture binding, BRDF/IBL and
  LOD/performance packages R2-R5 have not been implemented in this slice.
- Weapon continuation: W2 FR17 actual barrel/stock forward/up correction and
  asset-specific sockets before Project SMG Hip/ADS; then W3 Glock, W4 suitable
  shotgun source or explicitly approved proxy, class-specific animation/switching
  and W7 actual visual matrix. Current Ready is still a developer pose over old
  Walk/Run; no arsenal/ADS/reload/third-person completion is claimed.

## 2026-10-18 Phase 4 R0 integration and visual reference handoff

- W1 Draft https://github.com/YoungJibbit95/Nemisis/pull/25 at e2b0488 has green
  Windows/MSVC and Ubuntu/Clang CI, run39165450688. It depends on still-open #23;
  no merges performed. Its PR body includes explicit F01-F03 visual targets.
- Exactly one renderer agent implemented R0 in its own engine worktree. Draft
  https://github.com/YoungJibbit95/Novacore-Engine/pull/12 targets main d4eee3a.
  New game pin: fa37f17cb77649434ce4893acc25437dbc0bb910. Runtime f0c90b7 plus
  documentation-only followup fa37f17; inspected diff contains only two docs.
- R0 replaces fixed sky ray factors/opposite screen-Y with the world camera's
  actual FOV/aspect/projection and yaw/pitch/roll basis. Sun remains the shared
  world-space toward-light direction. Game forwards presented camera roll and
  config/fallbacks use azimuth25/elevation20 degrees instead of elevation62.7.
- Engine full dependency-light build and6/6 CPU tests pass1.49s. Vulkan backend
  and all15 shaders compile; SPIR-V validation passes, sky push block128bytes.
  Exact-public-package Nemisis full Release build and45/45 CPU tests pass133.77s.
  First integration run caught one test's zero-roll assumption after its fixture
  gained12-degree camera roll. Assert now checks the same5-degree import-roll
  tolerance relative to camera; complete suite rerun passes. No test disabled.
- Separate Vulkan game directory build/phase4-r0-vulkan is configured; binary
  compilation/real GPU acceptance are still pending at this checkpoint. Original
  Phase3 EXE/DLLs copied to recovery/phase4/baseline-vulkan, EXE SHA256
  4cd67d719e7d2c94bbb3c64534797d94e943d8b8b07957701b8ac0cf65aa7ebc.
  R0 shaders/packages are frozen separately from the following R1 work.
- User reference ZIP extracted to recovery/phase4/visual-references,13/13 external
  images downloaded, decoded/verified, source/rights/hashes in download-status.json;
  original board/README/JSON preserved, local board also available. Reference
  binaries stay outside Git/game assets. FIRST_PERSON_RECOVERY records concrete
  F/S/M/P/L criteria, historical-image limits and matched Vulkan capture metadata.
- No renewed GUI authorization after physical Escape: no Phase4 GUI actions,
  Vulkan screenshots or performance improvements claimed. R1 instance normals
  remains a separate engine branch/PR. Current stable weapon slice is W1 only;
  W2 begins with actual FR17 forward/up/socket corrections, not the old markers.

## 2026-10-18 Phase 4 W1: inventory and right-handed developer reference

- Fresh GitHub audit: #19, #20, #21, #22 and baseline #24 merged; #23 remains
  Draft against main. Both Windows/MSVC and Ubuntu/Clang checks at its final
  8dc9ce3 head passed (run 39157419733). W1 depends on #23; main cce7bec was
  merged into this isolated recovery branch. Original dirty checkouts untouched.
- Exact engine pin remains a687c8816fbcc8a7f4d313cf092c6dc17a59f8f7. Engine main
  d4eee3a differs from that runtime only in recovery documentation.
- FIRST_PERSON_RECOVERY records all four playable definitions, six source/cooked
  Project assets, evaluated sockets, class/profile gaps and explicit fallbacks.
  NCAR-as-shotgun is an unresolved content mismatch, not an approved proxy.
- Re-authored M4 developer Hip reference X=-.11 -> +.11 in Blender 5.1.0,
  preserving original anatomy, source meshes, positive scale and actual palm
  frames. Kept the reach-compatible torso; reversing it failed the real support
  arm reach check and was rejected. No runtime axis fix or mirror introduced.
- Permanent actual Ready tests verify primary-grip camera side over 288 movement/
  yaw ticks, forward hemisphere, positive scale and physical .R/.L parent bones.
  Independent contact/orientation and original binary/palette checks retained.
  Old Phase 3 left-pose fixture is rejected (285 side failures); new fixture passes.
- Full dependency-light Release build passes; 45/45 CPU CTest cases pass in
  105.47s. Actual Ready contact max 0.000999308m, minimum camera-forward dot
  0.643084 during original locomotion; both hand vertices in frustum (179 right /
  2275 left). These are not occlusion/pixel or artist-quality claims.
- Exactly one rendering subagent owns separate engine worktree/branch, R0 first;
  game files/pin remain main-agent owned. No GUI permission was renewed after
  physical Escape; no Phase 4 GUI input, screenshots or GPU acceptance claimed.
- Next: publish W1 Draft/CI, then FR17 geometry-specific offline cook and Project
  SMG integration. Separately validate exact R0 engine commit against Nemisis
  before updating its pin/config; R1 must remain a separate renderer PR.

## 2026-10-18 Phase 2D actual Project FPS runtime preview

- User has merged engine#11 and game#13â€“#17; current game main is
  58e55df. Candidate#18 remains open, now based on main, with green MSVC/Clang
  checks on45363f8. Runtime preview branch stacks on that exact candidate head.
  No engine pin change: a687c8816fbcc8a7f4d313cf092c6dc17a59f8f7.
- `--project-fps-preview` now mounts generated metadata into the existing asset
  registry and loads/animates the actual9,536-arm/40,532-body-vertex subsets.
  Own DynamicVertices resources player/local/fps_arms and player/local/fps_body
  initially submitted in ViewModel and World layers respectively; the corrected
  placement below uses World for both to share the same anatomical projection. No A1 GPU resource,
  fallback/proxy, or hidden full-world-body skin/update passes in FPS preview.
- Existing authored locomotion sampling, original weights/scales/hierarchy and
  shared final weapon snapshot are retained. Missing data fails explicitly.
  Project hand contact remains blocked and the incompatible A1 IK flag is
  rejected explicitly; no silent substitution or guessed bone-scale removal.
- Full local GCC13.2 Release build and40/40 CPU cases pass, including real mesh
  submission/animation and actual GameApp preview smoke. The candidate's source
  hash/topology/vertex parity checks remain intact. Invalid-metadata negative
  control fails before graphics startup. See FIRST_PERSON_RECOVERY.md for IDs,
  launch commands, staging, camera test pose and known release blockers.
- Isolated M4 correction336cf7346abd65b29062625d6d9a42a62e97b220 published as
  DRAFT https://github.com/YoungJibbit95/Nemisis/pull/19 against the newly merged
  main.37/37 IK and34/34 default-OFF CPU cases passed previously; corrected GPU
  approval remains open after Escape. Source GLB is unchanged.
- No current GUI permission is inferred from the Phase2D request. Prepare a
  combined preview+M4 graphical build, then request fresh permission for the two
  required images or use the documented manual commands. Runtime integration,
  visual acceptance and completed Project weapon rig remain separate milestones.
- User subsequently approved the two preview screenshots. First actual RTX3070Ti
  Vulkan run loaded/submitted both real subsets but rapid movement exposed
  overlapping-crossfade rejection in the existing game animator. Fixed by
  finishing the active short fade before applying the latest request; real
  Project regression covers repeated rapid transitions and settling to idle.
  Initial image is a failed finding, not visual acceptance; repeat images pending.
- User rejected d60ce1f GPU placement: character180degrees reversed, camera
  independent of skeleton, floating/high arms and no weapon contact. Preserve
  this as failed acceptance, despite4619 successful updates per real subset.
- Corrected preview cook adds a single offline canonical scene parent to separate
  runtime GLBs; both measured foot-to-toe vectors now face gameplay+Z and rig XZ
  pivot is centered. Baseline subset/source assets and binary/key/weight data
  stay unchanged. New bone-authored eye reference follows the sampled head.
  Camera position, body and arms now share the real player/body transform;
  detached camera-relative arms mount and mismatched arms projection are removed.
  No forced visible hand pose: missing weapon-ready clips/constraints remain an
  explicit acceptance blocker. Corrected GPU inspection remains required.
- Corrected placement passes full local GCC Release40/40 CPU cases. Canonical
  skinning/data/anatomy contracts and actual GameApp smoke pass. In the source's
  unarmed idle pose there are0 arm vertices in the hipfire frustum (body look-down
  has37242); hipfire arm visibility is therefore still **FAILED**, pending real
  weapon-ready posing/constraints. Do not restore the floating mount to hide it.
- Separate palm authoring draft#21 at75ce615 has green MSVC/Clang CI (40 cases).
  M4 draft#19 remains separate and green; runtime draft#20 is not promoted.

## 2026-10-18 Phase 2C candidate / visual and integration gates OPEN

- Published DRAFT https://github.com/YoungJibbit95/Nemisis/pull/18, implementation
  bdd03b3, review base #16. Hosted MSVC/Clang checks belong to that PR head.

- Reverified engine #10/#11 and game #12â€“#16. Game #12 was merged by the user:
  main f5399961da9e01c341b141785f116d76bc931731. Game #13/#14/#15/#16 remain
  open drafts with green MSVC/Clang checks. Engine #10 ready/#11 draft are open
  with green checks. User-created game #17 has also passed MSVC/Clang; it includes
  only the earlier frozen #12/#13/#14 integration, not #15/#16.
- Separate integration branch recovery/phase2c-integration, HEAD83d9d00fb48d81547e3b3cd3e69ed9f44384baa1,
  combines #16 and current main ancestry without conflicts. No duplicate
  integration PR or remote merge was created. Original dirty worktrees preserved.
- Exact engine pin remains a687c8816fbcc8a7f4d313cf092c6dc17a59f8f7. Engine5/5,
  fresh default-OFF34/34 and IK-ON37/37 CPU cases pass. Full SDL3/Vulkan graphical
  target compiles/links with HAS_SDL3/HAS_VULKAN and productive IK enabled.
- CLion selected nemisis_game Debug without IK arguments. Its cache still names
  F:/Coding/Project Nemisis/... and its EXE timestamp is2026-10-06. The recovery
  Phase2B Vulkan EXE was built17:15:53, after the supplied17:14 screenshots; those
  images cannot validate PR#16. Their exact source revision remains unknown.
  The nearby T-pose Project model matches a static showcase at(-7.55,0,-6.75),
  separate from the animated local player/local/body resource.
- User explicitly renewed GUI permission during Phase2C. Actual Vulkan on RTX3070Ti
  confirms the large legacy A1 geometry blocks the view; opt-in IK reduces its
  footprint but is not anatomically accepted. A separate read-only audit proved
  the M4 cook's source-up sign was wrong; the correction belongs in a separate
  focused asset PR. Held ADS/pitch/full movement acceptance remains open.
- New optional Project FPS cook/contracts and39/39 extended Release CPU cases
  pass. FIRST_PERSON_RECOVERY.md records exact reductions, public-engine subset
  parity, reproducible measurements and artist/IK blockers. Candidate files stay
  in build directories and are not registered in gameplay. No source asset,
  production rig, engine pin or legacy fallback is replaced/removed.
- Next: obtain artist-reviewed cut seams and palm frames, then a safe adaptation
  of the five-segment/nonuniform Project chains using existing ozz, followed by
  actual GPU hip/held ADS/pitch/reload/movement images. Technical candidate
  acceptance does not satisfy Visual Acceptance or Character Integration.

## 2026-10-18 Phase 2B productive constraints, opt-in / visual gate OPEN

- Published DRAFT https://github.com/YoungJibbit95/Nemisis/pull/16, implementation
  10610e7 (the following record-only commit changes no runtime). Review base #15;
  required hosted MSVC/Clang 37-case validation is attached to
  https://github.com/YoungJibbit95/Nemisis/pull/16/checks.

- Shared-pose PR https://github.com/YoungJibbit95/Nemisis/pull/15 is DRAFT,
  implementation 57835a0 (base frozen integration 5baab6137dc5e0a3a81a2b0e9ec62ac4f8a78fa0).
  Both hosted MSVC/Clang builds and 35 CPU cases pass:
  https://github.com/YoungJibbit95/Nemisis/actions/runs/39138283817.
- Branch recovery/09-production-hand-ik stacks on #15. New solver consumes the
  actual shared M4 grip matrices, accounts for authored socket translation AND
  rotation, applies independent arm-bone corrections before the single NovaCore
  skin and uses the existing dynamic arms resource. Final globals/socket access
  agree with final geometry. There is no second sampling/skeleton runtime.
- Exact ozz0.17.0 commit 744eb9d99f606eda849acb0b1204f7a3dc20bca1 and archive
  SHA256 are retained; shared CMake dependency and exact MIT notice serve game,
  integration test and probe. Capability defaults OFF; built capability still
  requires --first-person-hand-ik to activate. Ordinary launch keeps the baseline.
- Removed from the opt-in path: whole-mesh average correction and discontinuous
  ADS arm scale. The legacy default still uses its original averaging until
  visual acceptance. One existing artistic mount is retuned for reach, with
  no change to the final weapon, axes, GLBs or bone translations/scales.
- Fresh default-OFF complete GCC13.2/Ninja build and 34/34 CPU cases pass; no ozz
  population directory/targets. Uncompiled runtime flag rejects with exit2.
  Focused opt-in production tests pass actual bind/Idle/Aim, four M4 hip/ADS/
  combined poses, nine ADS steps, both hand orientations/contact, bone lengths,
  deformed weighted geometry, bounds, six invalid input categories and single
  sampling/skinning. All authored clip coverage is executed.
- Complete opt-in cross-repo build and 37/37 CPU cases pass with exact published
  engine a687c8816fbcc8a7f4d313cf092c6dc17a59f8f7. The pin was updated only after
  that validation. This includes all standard cases, ozz probe, actual-M4
  integration unit and the productive headless Dev Range smoke.
- Review exposed a real engine blocker: Vulkan dynamic updates only wrote one
  alternating frame slot, so a render frame without a fixed tick could draw
  older arms. A separate focused engine PR retains the latest payload until
  each safe frame slot consumes it. No game-side repeated skin/upload workaround.
  Engine draft https://github.com/YoungJibbit95/Novacore-Engine/pull/11 bases on
  engine #10 e22d397. Runtime fix a687c88 passes full local5/5 and hosted MSVC/
  Clang5/5: https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/39139271352.
  Both existing and new game PR dependencies remain open; none is auto-merged.
- Final default-OFF full build/34 CPU cases also pass against the new pin. After
  adding accepted vertex-update accounting, affected integration/headless tests
  pass again: applied=4, samples=4, skins=4, vertex_updates=4, invalid=0,
  unreachable=0. These are accepted renderer requests, not executed GPU frames.
- Full graphical GCC13.2/SDL3 3.2.22/Vulkan SDK1.4.350.0 target compiles/links,
  including the real conditional Vulkan backend and new IK. No graphical
  executable or GPU-labelled smoke was launched. `git diff --check`, CMake
  preset inventory, actionlint and copied MIT notice hash checks pass.

Reproduce local graphical build from this checkout (existing verified SDL source
cache, exact engine pin; no launch is part of these commands):

```powershell
cmake -S . -B build/phase2b-vulkan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=C:/Strawberry/c/bin/g++.exe -DNOVACORE_ENGINE_ROOT=F:/Coding/Project/recovery/phase2b/dynamic-mesh/Novacore-Engine -DNOVACORE_ENABLE_SDL3=ON -DNOVACORE_ENABLE_VULKAN=ON -DNOVACORE_FETCH_SDL3=ON -DFETCHCONTENT_SOURCE_DIR_SDL3=F:/Coding/Project/recovery/Nemisis/build/phase1-vulkan/_deps/sdl3-src -DSDL_SHARED=OFF -DSDL_STATIC=ON -DNEMISIS_COPY_RUNTIME_DATA=OFF -DNOVACORE_BUILD_SANDBOX=OFF -DNEMISIS_ENABLE_HAND_IK=ON -DNEMISIS_BUILD_OZZ_IK_PROBE=ON -DVulkan_INCLUDE_DIR=F:/VulkanSDK/1.4.350.0/Include -DVulkan_LIBRARY=F:/VulkanSDK/1.4.350.0/Lib/vulkan-1.lib -DVulkan_GLSLC_EXECUTABLE=F:/VulkanSDK/1.4.350.0/Bin/glslc.exe
cmake --build build/phase2b-vulkan --target nemisis_game --parallel 4
```

After actual GUI authorization/manual testing, run separately from source:
`./build/phase2b-vulkan/nemisis_game.exe --vulkan --dev-range` (legacy), then
`./build/phase2b-vulkan/nemisis_game.exe --vulkan --dev-range --first-person-hand-ik`.
These commands are provided for the next step, not reported as executed.

FIRST_PERSON_RECOVERY.md contains exact dataflow/timing, controls/manual Vulkan
commands, removal criterion and a precise deferred Project head-safe cooking
plan. No GUI authorization, graphical launch, images or GPU smoke is claimed.
The chosen character remains chr_project_male1; A1 arms remain temporary.

Next executable session step: recheck engine #10/#11 and game #12/#13/#14/#15/#16
heads, merge states and CI before any branch/pin changes. Engine #10 -> #11 and
game #12 -> #14, plus independent #13, precede shared pose #15 -> constraints #16.
The two new game PRs deliberately target integration/stacked branches, not main;
retarget only after upstream dependencies are integrated and the resulting diff
is reviewed. Do not auto-merge or rewrite history. Detached engine worktree
F:/Coding/Project/recovery/phase2b/Novacore-Engine stays exactly at the new pin;
verify its HEAD equals cmake/novacore-revision.txt for reproducible future builds.
Then obtain actual manual images/fresh GUI authorization for the documented
Vulkan matrix. Only that acceptance unlocks PR C legacy removal/default switch;
PR D Project head-safe cooking remains a separate plan. Preserve old/user trees.

## 2026-10-18 Phase 2B shared presentation pose

- Rechecked engine #10 e22d39708f09a80472c185ab52cc59b90a3f8c14 and game #12
  ab63baa72bf145798e2f7177a5666da8cc0519e3, #13
  8ba69f7a79dc087d3d829e7d83713ae0a3cdbf86, #14
  eab9c3966899f19f5f38388b5eaff89ac28c5faa: all OPEN, MSVC/Clang green;
  #13/#14 draft, #14 bases on #12. No PR/main merges or old-worktree edits.
- New frozen integration branch recovery/phase2b-integration at
  5baab6137dc5e0a3a81a2b0e9ec62ac4f8a78fa0 combines those exact game heads
  without conflicts (intermediate geometry merge retained in Git history).
  Fresh complete GCC13.2/Ninja build and 35/35 CPU cases pass, including real
  headless boot and ozz probe; 38 registered, three GPU-labelled cases excluded.
  NovaCore rerun: 5/5. Game built against detached exact engine pin
  15c1b684a430bb70235ea9407f78106d958812b6; engine #10's later change is docs only.
- PR A branch recovery/08-shared-weapon-pose bases on that integration, not main.
  Final weapon/muzzle/grip pose now has one pure evaluation and a fixed-tick
  cached owner. Renderer consumes its selected asset and instance unchanged;
  marker orientation is included. Camera is fixed-tick, with no interpolation.
  No extra animation advance, skinning or upload was introduced. Reset clears
  the snapshot; a loadout changed between ticks cannot change its weapon mesh.
- Legacy whole-arms averaging remains the baseline in this behavior-preserving
  extraction. Real M4 hip/ADS/combined camera/recoil and authored orientation
  tests cover the shared renderer/constraint input. Visual gate remains OPEN;
  no GUI launch, control or GPU-image claim is authorized by this work.
- Post-extraction complete local build and 35/35 CPU cases pass; focused real
  asset/shared pose suite passes. The missing-handle regression caught during
  extraction was corrected without weakening its existing assertion.

Next: publish/validate PR A, then stack production hand constraints after NovaCore
sampling and before its single skinning/upload. Bypass legacy averaging only in
the opt-in IK path; keep default off until manual/authorized GPU acceptance.

## 2026-10-18 Phase 2 selected character and authored hierarchy integration

- GitHub rechecked: engine #9 merged, main a727930; game #10/#11 merged, main
  741aeae2edeb2df67564ae0b2379ab06a3df5505. Older pending/unmerged notes are history.
  Original user checkouts and untracked configs/user/ in the old audit worktree
  remain untouched. New worktree: F:/Coding/Project/recovery/phase2/Nemisis.
- User explicitly chose chr_project_male1. FIRST_PERSON_RECOVERY.md records real
  dataflow/assets, proven shared transform failures, presentation duplicates,
  Rigify/clip/mask gaps, adoption decisions and remaining visual acceptance.
- Pin changed from dbdfc38 to exact published NovaCore
  15c1b684a430bb70235ea9407f78106d958812b6 (engine PR #10). That fixes authored
  socket locals and non-joint ancestry without per-asset Euler changes.
- New actual-assets test failed on old pin with 24 checks and bind drift up to
  2.00225 m; passes after the fix, including all required bind socket positions/
  directions, weighted bind geometry, actual animated deformation and updates.
- Project local body now gets its own dynamic player/local/body resource and
  external/world submission at metre scale / feet pivot. Static Project target/
  showcase handles stay separate. Missing pose does not substitute another model.
  Hidden full-body skinning/uploads are skipped while FPS camera rig is active.
- Fresh old-pin baseline full build / 34 CPU tests passed. Full changed-engine
  C++23 GCC 13.2/Ninja build and all 34/34 CPU tests pass. Engine full 5/5 local and
  hosted MSVC/Clang pass. Game hosted matrix also passes at e48c6e3:
  https://github.com/YoungJibbit95/Nemisis/actions/runs/39127318199.
- No GLBs/fixups, balance, movement/network simulation, renderer API or GPU test
  requirements changed. No GUI control / visual validation after Escape.
- This is a completed import/selected-world-body slice, not the complete FPS rig:
  authored head-safe Project FPS split and actual hand constraints remain open.
- Published PR https://github.com/YoungJibbit95/Nemisis/pull/12, implementation
  e48c6e38605a3c3abf971646ffd8901c63583c16. Engine PR #10 should integrate first;
  the exact published pin already works independently of the engine merge commit.
- Geometry PR #13 is independent and also hosted-green. Local review branch
  recovery/phase2-review combines both published implementations at259755f;
  complete CPU build/34 cases and SDL3 3.2.22/Vulkan SDK1.4.350.0 build pass.
  No GUI launch/inputs or GPU images: new authorization question remains pending.
  Optional ozz probe is being isolated from the productive game path.

Next: replace the whole-arms average translation with current-pose hand constraints
after final weapon/grip computation and before skinning; reviewed ozz TwoBoneIK
is the targeted library candidate. Separate presentation cleanup removes proven
extra geometry. Require a renewed authorized GPU image matrix before visual
acceptance or a binary asset migration. Do not merge automatically.

## 2026-10-18 optional ozz arm-IK adoption probe

- This separate branch is based on selected-character PR #12 (ab63baa), because
  it needs the exact authored-hierarchy engine pin15c1b68. No main/PR auto-merge.
- Added an opt-in CPU tool using ozz0.17.0, exact commit744eb9d and verified
  archive SHA256. Retained/copy MIT notice. Default game build remains free of
  the dependency; CI enables the option and runs35 CPU cases (plus3 excluded GPU
  entries). CMake3.30 is required only when opting in. No importer/tools/windowing.
- Uses NovaCore's existing skeleton, sampling and skinning plus IKTwoBoneJob
  quaternion corrections. Actual bind/Idle/Aim arms, both chains, three small
  reachable targets:18 solves. Tests preserve bone lengths, socket orientation/
  authored offsets, finite residuals below1mm, and actual weighted deformation.
  No productive dual animation runtime and no new custom IK solver.
- Full local GCC13.2/Ninja opt-in build and35 CPU tests pass. Final weighted-
  deformation assertions also pass the affected probe. Default-off configure has
  no ozz population/targets; actionlint and diff check pass. Source/hash/diagnostic
  build-size measurements and reproduction are in FIRST_PERSON_RECOVERY.md.
- This is a reproducible temporary adoption probe, not a solved M4/game hand rig.
  Whole-arms average translation still exists in production. The user's desired
  Project model still needs a safe authored FPS mask/split. GPU/UI permission
  remains pending; no further GUI launch/input/capture after the earlier stop.
- Published draft PR https://github.com/YoungJibbit95/Nemisis/pull/14, implementation
  c6a2d7e4dddeacb13c4a4a82024c056e740b2418, based on PR #12. Hosted full builds
  and35/35 CPU cases pass on Windows/MSVC and Ubuntu/Clang, including fresh
  hash-verified upstream archive fetching:
  https://github.com/YoungJibbit95/Nemisis/actions/runs/39128535291.
  Merge-tree check against independent geometry PR #13 is clean; no main merge.
  This final follow-up only records evidence. Engine/game original user checkouts
  still contain their original15/75 dirty entries; no files there were changed.

Next: with an authorized visual baseline, integrate one final weapon transform,
derive actual M4 grips in arms model space, apply the reviewed constraints after
base animation and before final skinning/upload. Then remove the average-shift
workaround and prove hip/ADS/reload/fire/movement contact with CPU + GPU evidence.
Do not turn this probe into a permanent second runtime/backend choice.

Historical Phase 1 start: GitHub verified PR #7, #8 and #9 merged; main was ff88eb0. The original
main checkout remains dirty with user work and must not be overwritten. Earlier
unmerged/pending notes below are historical. Phase 1 starts clean from this main;
the runtime pin was dbdfc38. Test audit and coordinate work used independent PRs.

## 2026-10-18 baseline and rules

- Published baseline: 6b0f411eab1a717656adfd7f70f10e2f76a5dcbf.
- Rules commit: d0f67b5; PR: https://github.com/YoungJibbit95/Nemisis/pull/7.
- Tested NovaCore: dbdfc38d092e018952ead43d9cb669333ebf70bc.
- Worktree: F:/Coding/Project/recovery/Nemisis. Original main has extensive user
  code/asset changes and untracked workflows; none were overwritten or imported.
- Executed: `cmake --preset local-debug-no-deps -DCMAKE_CXX_COMPILER=C:/Strawberry/c/bin/g++.exe -DNEMISIS_COPY_RUNTIME_DATA=OFF`,
  `cmake --build --preset local-debug-no-deps --parallel 4`,
  `ctest --test-dir build/local-debug-no-deps --output-on-failure --timeout 120`.
- Result: complete game/test build, 37/37 registered tests pass on GCC 13.2 /
  Ninja / Windows with SDL3/Vulkan disabled. Logs: build/baseline-*.log.
- Pre-existing validation gap: the three Vulkan-named smokes pass headlessly.
  They do not prove graphics behavior. Runtime copying was disabled only for
  this source-checkout validation; shipping staging has not been changed.
- Not run: Linux/Clang, Windows/MSVC, usable-GPU or playable visual validation.
  No local MSVC installation found. No baseline test failures on this toolchain.
- Removed: contradictory large-patch/silence rules and broad feature queues.
  No runtime code, assets or tests removed. GitHub push/PR succeeded; no merge.

Next: recovery/01-ci-baseline based on the rules PR; pin the tested NovaCore SHA,
add headless Windows/MSVC and Ubuntu/Clang CI, make hardware requirements explicit,
and run startup from source so missing staged configs cannot fake useful boot
coverage. Then classify tests and inspect the asset contract without touching
uncommitted source/GLB changes in the original checkout.

## 2026-11-20 Training range shot occlusion

The local fixed tick resolves the nearest live target or blocking greybox
before awarding training damage. Optional physics props receive a trace
limited to that distance. The selected distance also bounds the tracer.
The showcase backboard uses one visible 0.80 m-high collider from the
original spawn, leaving the four standard target lanes open.

The CPU target-range fixture exercises all four spawn sightlines, visible
cover before and behind a target, and the inclusive weapon range endpoint.
The scene tests retain exact world-box counts and the two pressure boxes.
Both expected totals decrease by one because the duplicate backboard is gone.
The spawn-view fixture verifies a single low rendered backboard.
Validation used engine `50eb84408f6c8e8401ff37967aee8561f419cf36`.
Loopback acknowledgements do not simulate shots. Independent multiplayer
hit verification remains outside this local training path.

## 2026-10-18 Phase 1 game test audit

- Inspected all 33 sources / 177 test functions, 37 CTest registrations and the
  runtime-smoke runner. TEST_AUDIT.md records invariants, categories, overlap,
  KEEP/REVIEW/MOVE candidates and removal risk at function/behavior-group level.
- Consolidated one identical WeaponRoot socket reference and two redundant zero
  assignments. Renamed five tests whose old names overstated pistol correction,
  shipped balance, nearest-hit ordering, physics immutability or asset scope.
  Every test function, assertion and CTest registration remains.
- Exact camera yaw/negative mesh pitch/full roll are valid coordinate contracts;
  stage counts remain review candidates, not automatically deleted scaffolding.
  Four pure physics cases are later MOVE candidates with distinct edge scenarios.
- Fresh baseline built against detached, exact pinned NovaCore dbdfc38: all
  34 CPU cases pass locally (GCC 13.2/Ninja). No engine pin/API/runtime change.
- Published implementation ccdfa63744c88ed4562876a2a5bfa6d92063e233 in independent
  PR https://github.com/YoungJibbit95/Nemisis/pull/10 (base: main ff88eb0).
- Post-change complete local build and 34/34 CPU cases pass on GCC 13.2/Ninja;
  all 177 functions/assertions remain. `git diff --check` passes.
- Hosted complete builds and 34/34 CPU cases pass on both Windows/MSVC and
  Ubuntu/Clang at that exact implementation commit:
  https://github.com/YoungJibbit95/Nemisis/actions/runs/39122629852.
- Independent NovaCore PR #9 adds its generic hierarchy contract. Independent
  Nemisis PR #11 documents coordinates and adds two game contract functions;
  neither introduces a runtime/API/pin dependency or asset migration.
- Separate graphical build: SDL3 3.2.22 / Vulkan SDK 1.4.350.0, active RTX 3070 Ti,
  36/36 ready mesh assets. One live hipfire image inspected; physical Escape
  stopped Computer Use. Held ADS, grip/muzzle placement and animation remain
  visually unverified. The three GPU CTest cases were not run or disabled.
- The interactive session created untracked configs/user/ in this recovery
  worktree. Preserve these user settings; they are excluded from this PR. Original
  dirty user checkouts remain untouched. This evidence follow-up changes docs only.
- Next: use the existing Dev Range to review the current/candidate M4A1 image
  matrix in ASSET_COORDINATE_CONTRACT.md (PR #11): hip/held ADS, forward/up,
  muzzle/grips, scale and procedural reload/recoil. Require passing CPU contracts
  and reviewed images before a separate cook/catalog migration. No automatic merge.

## 2026-10-18 CI baseline implementation

- Added shared `ci-headless` configure/build/test presets with Ubuntu/Clang and
  Windows/MSVC variants. Workflow pins NovaCore using the full SHA in
  cmake/novacore-revision.txt and verifies the checkout before configuration.
- Pin: dbdfc38d092e018952ead43d9cb669333ebf70bc. Local integration used the sibling
  engine at 28dca6f (rules/docs only beyond that identical published runtime).
- Workflows use read-only permissions, verified Action commit SHAs, bounded
  timeouts, PR cancellation and failure logs; no new secrets or dependency cache.
- Preserved all 37 tests. CPU CTest presets run 34; the three existing graphics
  smokes retain the explicit `gpu` label and require an active Vulkan backend.
  A small shared CMake runner also checks process exit, real catalog loading,
  missing config/asset diagnostics and completed shutdown. They run from source.
  This replaces the original exit-code-only smoke invocation, not game runtime.
- Executed: configure via `ci-headless` reusing build/local-debug-no-deps with
  GCC 13.2, complete incremental build, and all 34 CPU CTest cases (pass).
  New smoke loads 38 catalog entries / 36 cooked mesh assets with no rejected or
  missing mesh registrations. Actionlint, preset listing and diff checks pass.
- GPU negative control: nemisis_game_vulkan_smoke fails as expected in the
  no-SDL3/no-Vulkan build. Actual Vulkan rendering is not validated by this check.
- No runtime code, assets or tests deleted; no alignment corrections changed.
  Runtime copying is disabled only in CI presets; shipping staging remains open.
- Hosted fresh MSVC/Clang runs pending. Next: inspect/fix those runs, record final
  PRs/commits, then classify test contracts and inspect the canonical asset path.
  Do not delete weapon fixups until representative-asset visual validation exists.
- Initial hosted matrix is running. Switched Windows to the documented
  Windows-2022 / VS2022 runner after the engine's Windows-2025 job could not
  resolve a VS2022 instance. This changes the environment, not test coverage.

## Phase 0 validation complete

- Rules: d0f67b5 / tracking dd8c870, PR #7.
- CI: 6f0331b plus runner correction 25a314d, PR
  https://github.com/YoungJibbit95/Nemisis/pull/8 (base: recovery/00-agent-rules).
- Fresh hosted run at 25a314d passed:
  https://github.com/YoungJibbit95/Nemisis/actions/runs/39120132884.
  Windows 2022 / MSVC 19.44: full build, 34/34 CPU tests pass.
  Ubuntu 24.04 / Clang 18.1.3: full build, 34/34 CPU tests pass.
  Both independently checked out the exact pinned NovaCore dbdfc38 SHA.
- Local negative controls: Vulkan smoke rejects a null/headless backend;
  running the smoke runner from an empty data directory also fails despite the
  game returning exit code zero. Logs: build/*negative-control.log.
- Pre-existing warnings include unused engine buildSummary without SDL and the
  unhandled Ceiling switch value in GreyboxCollision.cpp; neither was hidden.
- Actionlint and the final diff whitespace check pass. No merge performed.
- All 37 tests remain registered; 3 graphics smokes require real GPU validation.
  No claim of visual correctness or complete two-player gameplay is made.

Next bounded step: remove the unused per-asset correction fields in
DevRangeRenderScene.cpp, whose four weapon and two arm definitions all pass
zero angles already. Retain the rig's generic pose defaults and socket behavior;
rename the misleading ImportAxisCorrections test without deleting its canonical
axis assertions. This is behavior-preserving cleanup, not an asset recook.
Then classify all test contracts and verify runtime axes/units/transform order
before migrating a representative weapon. Actual asset/fixup removal still
requires representative-asset visual/ADS/socket/animation validation.

## Phase 1 bounded cleanup: inactive mount correction slots

- Removed yaw/pitch/roll correction members from the two private per-asset mount
  structs in DevRangeRenderScene.cpp, plus 18 explicit zero initializer values
  and their forwarding. All four weapon and both arm definitions were already
  zero; the shared rig descriptor still supplies the same zero defaults.
- Used named initialization for the remaining weapon pose/recoil/reload data.
  Socket binding, hip/ADS offsets, scale, recoil/reload response, the generic rig
  API, fallback assets and cooked/source binaries are unchanged.
- Renamed testDevRangeRenderSceneUsesPerWeaponImportAxisCorrections to
  testDevRangeRenderSceneKeepsCookedWeaponAxes. The contract remains valid:
  cooked SMG/sidearm submission retains forward/upright axes and mount scale.
  Every assertion and test invocation is retained; no replacement test needed.
- Executed complete incremental game/test build and all 34 CPU CTest cases:
  pass on GCC 13.2 / Ninja. Source-tree headless asset boot also passes.
  Engine checkout: 15485df, runtime identical to pinned dbdfc38. Diff check passes.
- This is removal of inactive data, not recooking or changing asset orientation.
  GPU visual/ADS/socket/animation validation remains required before any actual
  alignment-fix or cooked-asset migration. Hosted MSVC/Clang follow-up pending.

Next: classify the full test portfolio and verify the actual coordinate/transform
contract, then select wpn_project_rifle_m4a1 as a representative migration only
after visual validation is available. Do not assume the recovery plan's historical
Euler fixes still exist: current weapon mount angles were already all zero.

### Hosted cleanup validation

- Implementation commit f38b3b4; PR:
  https://github.com/YoungJibbit95/Nemisis/pull/9 (base: recovery/01-ci-baseline).
- Fresh hosted Windows/MSVC and Ubuntu/Clang builds both pass all 34 CPU tests:
  https://github.com/YoungJibbit95/Nemisis/actions/runs/39120683593.
  Both use the exact published NovaCore pin dbdfc38d092e018952ead43d9cb669333ebf70bc.
- No active alignment change, asset migration, test deletion, or GPU validation.
  Final follow-up only records this evidence; implementation is already tested.

## 2026-10-18 canonical asset coordinate contract

- Independent branch from Nemisis main ff88eb0; no dependency on game test-audit
  PR #10. NovaCore runtime pin stays dbdfc38d092e018952ead43d9cb669333ebf70bc.
- ASSET_COORDINATE_CONTRACT.md traces source/import/cook, hierarchy, skinning,
  buffers, model/view/projection, mounts, ADS/recoil and static/animated sockets
  to concrete functions. Cooked GLB is the single canonical runtime boundary.
- Verified C(x,y,z)=(x,z,-y), model T*Ry*Rx*Rz*S, camera pitch sign and separate
  viewmodel projection. Documented that metadata dimensions use Blender order,
  axis reports describe grip-to-muzzle displacement, and static scene bindings
  ignore marker orientation. Animated bridge uses name hints/identity offsets;
  normal/lighting transforms have separate limitations. No workaround added.
- Chose wpn_project_rifle_m4a1 from the real catalog. Read source/cooked geometry,
  hierarchy and sockets, recorded hashes/bounds/origins and classified active
  offline fixups, neutral/removed runtime slots, art poses and report aliases.
  Both GLBs, metadata/fixups and runtime placement remain unchanged.
- Added two game contract functions: actual M4A1 metadata/required unique sockets,
  node frames, finite geometry, metre scale and +Z length; exact reconstructed
  muzzle/hand positions across rotated/recoiling hip and ADS submissions.
  Resulting game function count is 179, with 37 CTest entries / 34 CPU cases.
- The generic nested TRS/matrix/nonuniform-scale marker test belongs to NovaCore
  and is included in engine audit PR #9 using its existing tiny GLB writer.
- Local validation against exact detached dbdfc38: fresh complete C++23 build and
  all 34/34 CPU cases pass via ci-headless (GCC 13.2/Ninja). Final unique-name
  checks also pass in both affected test executables. No tests disabled/deleted.
- Separate graphical build succeeded with pinned engine, SDL3 release-3.2.22 and
  Vulkan SDK 1.4.350.0. Active RTX 3070 Ti backend and 36/36 ready mesh assets were
  logged; one live hipfire image was inspected. Physical Escape stopped Computer
  Use; no further UI actions/captures. Held ADS, grip/muzzle images and animation
  are not fully visually validated. Three GPU CTest smokes were not run here.
- Published implementation 65ea16e4986831003298197080487ca1caeea171 in independent
  PR https://github.com/YoungJibbit95/Nemisis/pull/11 (base: main ff88eb0).
- Hosted complete builds and all 34/34 CPU cases pass on Windows/MSVC and
  Ubuntu/Clang at that exact implementation commit:
  https://github.com/YoungJibbit95/Nemisis/actions/runs/39123958512.
  This final evidence follow-up changes docs only. `git diff --check` passes.
- Independent game audit PR #10 preserves all 177 baseline functions; the two
  new contract functions here give 179 when combined. A merge-tree check against
  audit f13f325 passes without conflicts; no actual merge was performed.
- The interactive visual session used the separate game-audit worktree and
  created untracked configs/user/ there. Preserve those user settings; they are
  excluded from both PRs. Both original dirty user checkouts remain untouched.

Next executable step: review the M4A1 current/candidate image matrix in the
existing Dev Range with a usable backend before any recook/catalog switch.
Acceptance: canonical CPU checks pass, hip/held ADS/muzzle/grips/scale and
procedural reload/recoil are visually reviewed, no game-test regression. Preserve
existing source/cooked binaries and active offline fixups until that gate passes.
A separate authored-animation socket-offset fixture/fix can be planned without
mixing it into the rigid-weapon migration. No automatic merges.

## 2026-10-18 Phase 2 first-person geometry selection

- Independent main 741aeae worktree: F:/Coding/Project/recovery/phase2/presentation/Nemisis.
  Engine pin stays dbdfc38; no dependency on selected-character game PR #12.
  Current engine PR #10 separately repairs authored sockets/non-joint ancestors.
- Confirmed extra geometry: arms GLB contains lod0_weapon_alignment_bar and
  lod1_blockout; all were submitted alongside skinned arms. Game bindings now
  exclude these two presentation primitives, retaining original source nodes,
  markers, metadata, all weighted arm vertices and the unchanged GLB.
- Real arm mesh suppresses duplicate procedural hands/forearms/torso by default.
  Explicit showFirstPersonRigDiagnostics enables proxy inspection; existing
  proxies remain as a safe missing-arms fallback. Socket statistics/weapon VFX
  stay live even when proxies are hidden. Proxies do not prove skinned hand contact.
- Removed whole-arm copies from wallrun/throw/mantle developer visuals. Existing
  boot glow, energy platform and mantle target effects remain. Exactly one
  viewmodel arm submission owns the normal first-person representation.
- Existing count assertions now reflect intentional proxy removal; no test
  function deleted. Grip reconstruction still runs with explicit diagnostics.
  Added actual-asset filtering/weighted-vertex protection and one-owner/VFX/
  missing-resource fallback coverage. 181 functions, still 37 entries/34 CPU cases.
- Complete fresh C++23 GCC13.2/Ninja build and all 34 CPU cases pass against exact
  old pin. Game/render behavior changes are CPU-submission validated only;
  no new GUI interaction or GPU images after Escape. Original user files intact.

Next: inspect hip/held ADS/look-down/slide/wallrun images after renewed GUI
authorization. Do not claim a completed Project first-person body: the user chose
chr_project_male1, whose head-safe FPS split and actual hand constraints remain
separate work. No GLB recook, new Euler repair, balance or simulation changes.

Published CPU evidence: implementation c98fa12120eed4c00acc418be9553009e41baf2d,
draft PR https://github.com/YoungJibbit95/Nemisis/pull/13. Fresh hosted complete
Windows/MSVC and Ubuntu/Clang builds / all34 CPU cases pass:
https://github.com/YoungJibbit95/Nemisis/actions/runs/39127413992.
Local review commit259755f combines published #12/#13 without conflict and passes
full CPU build/34 cases plus an SDL3/Vulkan build against exact engine15c1b68.
That review branch is unpublished and does not merge main. No new GUI launch or
images; the explicit new GUI-authorization question remains pending. Keep this
PR draft until its visual acceptance. This follow-up changes documentation only.

## 2026-10-18 Phase 3: affine Project hand adapter

The isolated review base `recovery/phase3-baseline` (78bf2b7) combines merged
#18 with the still-draft #19/#20/#21. It is a review dependency, not a merge into
main. NovaCore remains exactly a687c8816fbcc8a7f4d313cf092c6dc17a59f8f7.

The existing PlayerHandConstraints API now recognizes the actual Project chain:
upper_arm -> upper_arm.001 -> forearm -> forearm.001 -> hand, on each side.
It reuses ozz IKTwoBoneJob with bounded affine correction passes and a polar
wrist orientation solve. Source local translations/scales, weighted .001 joints,
fingers, inverse binds and weights remain unchanged. Final world-space socket
residuals decide success (1 mm position, 0.5 degrees orientation); ozz's reach
flag alone is insufficient. Invalid inputs roll back both arms transactionally;
unreachable inputs retain the best finite bounded pose and report its error.

This step uses #21's proposal sockets for technical tests. It does not approve
their physical contact depth/normal, author finger wrap, activate Project weapon
IK in GameApp, or claim an armed animation. The old explicit Project/legacy-IK
CLI rejection remains until an actual authored Ready variant is integrated.
No second skeleton runtime or engine/private-header dependency was added.
Two CMake calls now use the game's own MinGW runtime helper so the public
installed NovaCore package works as documented.

Validation: complete GCC13.2 Release build against the exact public engine
package; 42/42 CPU CTest cases passed in 99.54 s. The new adapter test covers
24 real bind/clip-phase/world-transform cases, including nonuniform model scale:
maximum measured world contact residual 0.000469843 m. Independent affine
orientation, real vertex deformation, all T/S and nonselected rotations,
malformed ancestry, unreachable targets and aliased invalid rollback are checked.
An earlier complete-suite attempt exhausted process memory in an existing scene
test while Blender authoring overlapped; the isolated scene and complete serial
suite subsequently pass, without changing tests or tolerances. GPU tests were
not run. Physical Escape authorization has not been renewed for Phase 3.

Status: Technically Integrated (adapter/test boundary only); Animation Complete:
no; Visually Accepted: no. Next executable step: finish the non-destructive
Blender Ready source variant, measure actual palm/M4 surfaces, and feed body and
arms from one logical pose before enabling the armed preview.
## 2026-10-18 Phase 3 developer Ready integration

- Read-only audit reconfirmed missing Rifle/ADS/Reload/Fire/backward/strafe clips;
  original Hard stand/Walk/Run/T_pose are retained, never renamed as substitutes.
- Technical prerequisite: draft PR #22, implementation
  733c1b5936097b853f4981a518dd9df0585fa37c. Full build and 42/42 CPU cases; hosted
  MSVC and Clang pass: https://github.com/YoungJibbit95/Nemisis/actions/runs/39154228416.
  Review base 78bf2b7 combines merged #18 with draft #19/#20/#21; no main merge.
- Ready follow-up branch recovery/phase3-armed-ready uses that prerequisite.
  One logical NovaCore pose/time, original separate palettes, animated eye/chest
  sockets, one shared M4 pose, Project palms/ozz constraints, then both skins and
  GPU updates. Hidden full world body remains skipped. Exact engine remains
  a687c8816fbcc8a7f4d313cf092c6dc17a59f8f7; no engine source changes.
- Non-destructive Blender 5.1.0 authoring generates 72 explicit upper-body
  rotation tracks and real palm/M4 surface calibrations. Original T/S, weighted
  intermediate bones, geometry, inverse binds and existing clip bytes survive.
  Ready developer finger curl is provisional. New GLBs/.blend stay build-only.
- Initial short-cycle suite passed 45/45; expanded full-cycle checks exposed
  static-mount and incomplete-mask failures, now repaired with sampled chest
  mounting and an explicit complete upper-body rotation mask. Final full-suite,
  hosted-CI and graphical-build evidence is recorded below when available.
- No Phase 3 game GUI control has been performed. Offline Blender evidence is
  not Vulkan acceptance. Technically Integrated applies to developer Ready only;
  Animation Complete and Visually Accepted remain NO. Directional/ADS/reload,
  advanced movement and complete world-model animation remain explicit work.

Next: run/review the explicit Ready executable via tools/run_project_rifle_ready.ps1,
with renewed GUI authorization after Escape. Inspect grip/fingers/shoulder and
look-down first; then author directional locomotion and ADS in separate steps.
Final local Ready evidence (GCC13.2 Release, exact public NovaCore package at the
pin above): complete build and 45/45 CPU CTest cases pass in 83.19 s. The Ready
end-to-end test covers 288 fixed ticks across complete Idle/Walk/Run/stop cycles,
yaw plus body pitch/roll, two render-only submissions per tick, original palette
sizes, immutable eye/chest mount across hand IK, no A1 fallback, actual M4
muzzle/contact reconstruction and exactly-once pose consumption. Maximum actual
Ready world contact error: 0.000979131 m; orientation <=0.5 degrees. Both hands
intersect the hip camera frustum (106 right / 2275 left weighted vertices); this
is not a pixel/occlusion check. Shared unarmed poses also match both independently
skinned original palettes. The separate 24 affine rig cases pass, maximum error
0.00099753 m. The final 72-track authoring JSON reproduces byte-for-byte under
Blender 5.1.0/adfe2921d5f3: SHA256
f6fe115bb008e447ac52fcd9fc40728a8a631062f928e9d54570e0365933ec2b.
No GPU test or in-game visual acceptance is inferred from these CPU results.
Published Ready follow-up: https://github.com/YoungJibbit95/Nemisis/pull/23,
implementation b06ec18, canonical source-newline fix
12de58466f2c883caae36f1f35a0eda16b009ba4; base is draft #22. No automatic merges.

Subsequent GUI evidence supersedes the earlier pre-GUI status above. The user
explicitly renewed Phase 3 Ready/Look-down/movement GUI authorization. The
separate Release Vulkan executable built successfully at
F:/Coding/Project/recovery/phase3/integration/Nemisis/build/phase3-vulkan/nemisis_game.exe,
SHA256 4cd67d719e7d2c94bbb3c64534797d94e943d8b8b07957701b8ac0cf65aa7ebc.
It uses the pinned public engine/SDL3 package and Vulkan SDK 1.4.350.0. The local
installed-engine export needs its public static SDL3 dependency supplied by the
build-only graphical-package-dependencies.cmake hint; the normal documented
pinned-source build does not require that local package hint.

The real NVIDIA GeForce RTX 3070 Ti backend and both Project subsets/new M4
variant were logged. An actual Ready game image was inspected and saved locally:
F:/Coding/Project/recovery/phase3/visual/ready_hip_vulkan.jpg. Bent, attached arms
and the M4 are visible. Finger/trigger/stock/shoulder quality and lateral weapon
placement remain provisional; this is not visual acceptance. Offline Blender
previews are a separate reference and use a different projection convention.

The user subsequently stopped Computer Use with the physical Escape key. All
further GUI input stopped immediately. Look-down and the controlled movement
comparison were not completed. No post-stop relaunch, GUI action or GPU-smoke
claim follows from this evidence. Renew explicit GUI permission before resuming.
Technically Integrated: developer Ready/shared pose/contact only. Animation
Complete: NO. Visually Accepted: NO. CI status at the published runtime head is
tracked on PR #23; this final evidence update is documentation only.

## 2026-10-18 UI foundation / native component showcase

User-requested UI work is isolated in `ui/00-technology-spike`. RmlUi 6.1 and
FreeType 2.13.3 replace bitmap typography for the new opt-in `--ui-showcase`.
Space Grotesk regular/bold and all license notices ship with the UI assets.
Existing GameMenu, settings, persistence, loadout and HUD remain intact.
The optional UI engine pin is fb33cb5502e6a4ea59ddc6183329529f25c0c279 (separate
engine draft PR #14); the ordinary engine pin is unchanged. No merge.

Full local GCC Release headless game build/34 CPU tests and Vulkan game build
pass; native document tests cover 720p/1080p/1440p geometry and controls/modal/
controller actions with stable idle resources. Authorized live 720p inspection
confirmed real typography, gradients/glow, button/modal/dropdown interaction and
Dev Range transition/back. Physical Escape stopped Computer Use; no subsequent
GUI actions were made. Larger-resolution visual/resize/GPU timing acceptance
remains open. See docs/ui/UI_ROADMAP.md and UI_DESIGN_SYSTEM.md for the bounded
milestone, reproducible launch and remaining phases.

## 2026-11-20 Dev Range world presentation

The world-presentation pass uses the existing procedural sky and greybox boxes:
a warm horizon against a cooler floor, lighter cover, teal traversal ramps and
warm range markers. No geometry, collision, light, shadow-map or asset count is
added. Game base c4eecc5; NovaCore pin 50eb84408f6c8e8401ff37967aee8561f419cf36.
The focused greybox world CPU test passed with GCC on Windows. The coordinated
full build, Vulkan visual comparison and GPU timing remain open; color and
visibility are not yet visually accepted. Compare at spawn facing the targets,
then inspect the side traversal area and the sky/horizon with the same settings.

Follow-up: one original procedural foliage cluster (one opaque GLB primitive,
168 triangles) is placed at (12, 0, -9), outside the central firing lanes and
wallrun panels. No physics collision or shadow is added; a simple box is used
if the GPU resource handle is unavailable. Arena mesh selection now excludes
its authored `col_` collision helpers, including the green wall at z=-8, while
greybox physics remains unchanged. The targeted render-scene, render-tuning and
dev-asset-bindings CTests pass (3/3) with GCC 13.2 and the pinned engine.
Vulkan visual and GPU timing validation remain pending.

## 2026-11-20 Outer Facility map foundation

An independently selectable 70 x 70 m facility adds a courtyard, two
walk-through buildings, visible/collidable cover, three target lanes, 24 batched
low-poly trees with collision, four undergrowth clusters, and one reusable
textured wall/path mesh. API, content budget and open graphical validation are
recorded in `OUTER_FACILITY.md`. Based on game 5c0ff6f and NovaCore
fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56. Focused world, scene and real asset
binding CPU tests and dependency-light game build pass. Graphical
appearance, target-device timing and playthrough remain open.

A follow-up adds a visibly marked west wallrun surface and eight 0.4 m steps
leading from the courtyard onto the west roof. The focused KCC test traverses
the steps continuously and reaches the roof, and checks wallrun contact; all
three world/scene/asset suites pass. Actual in-game movement feel remains open.

Facility mannequins now use separate, approximate floor-rooted leg, torso and
head hit zones instead of the range-only sphere, and no longer render the large
legacy target box. Tests cover both legs, torso, head, near misses, gaps,
range and closest cover/target order; existing spherical Range target suites
still pass. Target shapes are gameplay approximations, not per-triangle hits.

## 2026-11-20 Responsive deployment loading

Normal full-game deployments import the catalog, optional Project preview and
map meshes on a cooperatively stoppable CPU worker; renderer and animator
registration remain on the main thread, one ordinary mesh per frame. The menu
cannot enter gameplay until its selected map is ready. Cancelled imports retain
CPU data but register only assets required by the current destination. An
individual in-flight asset import and a single GPU registration remain bounded
only by their own work; shutdown waits for the current import to finish.

At game base 30aa9b1 and NovaCore fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56,
the dependency-light game build and four CPU suites passed: deployment smoke
(rendered worker frames, cancel/retarget, deferred unrelated meshes and both map
switches), existing synchronous game smoke, menu gating/Escape and real binding
retry/asset tests. CLion MinGW 13.1 passed a GameApp syntax check. Vulkan and
live loading responsiveness remain pending coordinated validation.

## 2026-11-22 Hosted matches

The dedicated host and game client share the match simulation. Outer Facility
and Dev Range support duel and team deathmatch. Rotation, port, team size, time
limit and score limit are configured at launch. See [Hosting](../HOSTING.md).
The public NovaCore transport is pinned to
`413f73997f6f498a6793fb999a104bd39f49c515` (NovaCore PR #33).

On Windows 11, Ryzen 5 5500, MSVC Release, twelve scripted clients moved and
fired for 1,200 ticks on Dev Range over a local IPv4 interface. Every client
agreed with the host on the terminal result. Tick work including network I/O
was 0.6 ms p50, 3.0 ms p95 and 7.4 ms p99. Seven ticks exceeded 16.67 ms and
the maximum was 36.406 ms on this occupied development machine. Outgoing
snapshot payload averaged 29,443 B/s per client, with a maximum datagram of
982 bytes. This is one local process workload. Independent WAN machines and
long-running public server traffic were outside this measurement.

The integration fixture also exercises same-port rotation into a duel, lobby
heartbeats and matched terminal state under repeatable loss and 60–72 ms
additional round-trip latency. A separate peer-departure check confirmed
terminal state delivery to the surviving client. That check exposed unbounded
test-only ACK trace output while a peer was missing; the host now caps it.

## Fixed-tick gameplay input

With Nemisis base `c4eecc581deda1f8d03c2127c161f97dbe8eee07` and NovaCore
`50eb84408f6c8e8401ff37967aee8561f419cf36`, 240 horizontal mouse counts over one
second followed by a 100 ms catch-up produced totals of 51.2, 26.0, 10.6 and 6.6
at 30, 60, 144 and 240 render frames per second. The fixed-tick input buffer
produces the expected 24.0 at each rate. The `nemisis_input_command_tests` target
also covers simultaneous mouse and stick input, physical right-button ADS and
short trigger presses. Run `ctest -R nemisis_input_command_tests --output-on-failure`
in the configured build directory to repeat these checks.

## 2026-11-27 public integration candidate

Merged the current public main history into foundation/latest-dev, retaining the hosted match, private bots and developer console alongside the published input correction, art handoffs and studio rules. Both engine pins refer to `f72b6a31ffe1ff3837df0adeffa9e776cee00aef`, which integrates NovaCore PRs #32 and #33 with the newer renderer changes. Adapted both gameplay command paths and the movement replay to the fixed-tick input buffer; preserved console input suppression. This is a conflict-resolution candidate, not a new local Vulkan acceptance. Fresh combined consumer CI and playable validation are required.

## 2026-12-02 · External technology consumer

The game and Studio reference pins both select NovaCore '09321128f39a7cb185065a10a141e6b2453587a0'. The Windows MSVC Release consumer passed all 46 non-GPU tests against this reachable revision, including hosted-match coverage. The existing game defaults retain the native sampler, KCC and rendering behavior. Optional Ozz/Rigify, offline asset cooks, Jolt comparison and bounded VMA staging are available through the engine contracts. First-person presentation, runtime material binding, further device families and matched long-running competitive sessions have separate adoption gates. See [physics probes](https://github.com/YoungJibbit95/Novacore-Engine/pull/110), [asset cooks](https://github.com/YoungJibbit95/Novacore-Engine/pull/111), [animation](https://github.com/YoungJibbit95/Novacore-Engine/pull/112), [VMA staging](https://github.com/YoungJibbit95/Novacore-Engine/pull/113) and the [registry](https://github.com/YoungJibbit95/Novacore-Engine/pull/115).

## Aurelia · Four districts and twelve pedestrian links · 15 December 2026

AUR05 and AST06 bring three [new house shells](visual/aurelia-seta.jpg)
into the existing market study. The [florist](visual/aurelia-fioraio.jpg)
is at the west entrance to the square. Edit the collision core with its
matching shell. The kit is closed, with no change to the interiors of
the earlier open buildings. The only modified old object is a movable
crate at the east exit. See the [recipe](../../tools/assets/aurelia/README.md#courtyard-houses).

The 46 new solid cores join the 522 previous boxes. Twelve authored
polylines clear all standing-height boxes with a conservative 0.68 m
horizontal margin. At 1.6 m above ground all twelve direct start-to-end
segments cross a solid screen. The previous map exposed five of those
segments. All 26 previous half-metre routing probes connected as well.
These tests do not model free movement on roofs or network play.

The 2,109-object study passed 70 non-GPU MSVC tests on the public e885600
engine. The local Vulkan capture with the e885600 runtime and isolated
STU07 editor changes showed no fallback draws or material budget refusals
at 1 GiB. Separate timing runs are required to assess the 165 FPS goal.
The first native run rejected a Unicode escape in a GLB name. The final
cooker uses ASCII names and the offline verifier checks this constraint.

## Aurelia · Gardens, shopfronts and the book arcade · 15 December 2026

AUR06, ART08–11 and AST08–11 use the material consumer from
[#173](https://github.com/YoungJibbit95/Nemisis/pull/173). Open the
[garden bridge](visual/aurelia-ponte.jpg), [book arcade](visual/aurelia-libri.jpg),
[Florist passage](visual/aurelia-vicolo.jpg) or [shopfront](visual/aurelia-bottega.jpg).
Editing and reproduction notes are in the [kit guide](../../tools/assets/aurelia/README.md).
The project now has 2,531 authored objects with 73 distinct asset references
in this study. The combined kit adds 27 registry entries. The old market
blocks use recessed windows and balconies and the upper café has seating.
The game animates the new pond. The Studio preview is static.

All 72 MSVC consumer tests passed. The independent layout review checked all 26 destinations on a 0.5 m
grid, the bridge, the 36 laundry mounts and the mesh supports. There are
568 solid boxes. For each of the 12 tested routes, average the horizontal
clearances across 180 directions at each segment midpoint at 1.6 m eye
height. The mean across routes went from 35.53 m before #172 to 17.39 m.
The share of directions open for 40 m went from 33.68% to 11.53%.
These box tests leave visual mesh details out of the calculation.

The private 1920 × 1080 Release replay used the #173 source with this
patch and NovaCore #159, a pixel-checked lighting optimization over the
f2eb36e pin. On an RTX 3070 Ti, FXAA and a 1 GiB texture budget, all
11,244 measured frames used the authored materials with zero budget
rejections. Peak tracked images were 1,033,450,496 bytes. Median interval
was 3.2791 ms, p99 5.9313 ms and maximum 9.5252 ms. 72 frames exceeded
6.06 ms. A CPU test suite was running during the measurement. Stable
165 FPS remains open. This package leaves the engine revisions unchanged.
