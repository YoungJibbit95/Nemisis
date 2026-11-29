# Independent visual review · 2026-11-27

| Item | Review decision | Scope |
| --- | --- | --- |
| ART-01 | Accept the reimported specimen vault for one Nysa placement. | Silhouette, modular fit, surfacing, native asset identity. |
| WORLD-02 | Accept the appearance of that placement at the sample-storage camera in both lighting states. | Two repeatable gameplay-camera distances, one static vault. Spatial QA owns controller clearance and the integration lead owns release acceptance. |
| ANI-01 | Accept the authored landing movement and native clip import for the A1 arms. | Armed contact and transition appearance in the running game still require review. |

## Final decisions for the integrated candidates

| Item | Final decision |
| --- | --- |
| ART-03, Nysa canonical vault | Accept this single placement. The four final near-view comparisons differ from WORLD-02 by 7–17 pixels per frame and preserve the approved appearance. |
| ANI-03, final A1 elbow correction | Accept prototype mount, landing, Aim interruption and sight clearance. Production hand shaping and finger articulation remain open. |
| NET-01, Helion duel | Accept the two-client visual life-state result on localhost. |

The stage decisions below document the earlier candidates. The final comparison and file identities are at the end of this report.

The independent reviewer first inspected the six exported-asset views, five landing samples and paired native day/night frames, then compared those observations with the artist's handoff and the numerical records. No assets or runtime inputs were changed during this review.

## ART-01 · offline and import

At eye height the three pale drawer faces, dark seals and repeated release handles identify separate storage cells. The upright control column differentiates the working face from the side. Side louvres and access-panel fasteners are visible. The two rear pipes meet their headers, and the separate heat exchanger and crown grille are legible from oblique angles. The paired reimport shows adjacent bumpers meeting without a visible gap or intersection. Both copies have the same C/07 marking, which would look repeated in a longer row. [Front](art-01/front.jpg) · [Side](art-01/side.jpg) · [Rear](art-01/rear.jpg) · [Three-quarter](art-01/three-quarter.jpg) · [Paired eye-height view](art-01/paired.jpg)

On the wire view the handles and grille carry much denser triangles than the large panels. The textured views show continuous visible panel surfaces. The artist's numeric audit reports 48 near-zero geometric-area candidates and 152 near-zero UV-area candidates using the thresholds in the handoff. The fresh-scene reimport measures 1.90 × 1.00 × 2.50 m with a width discrepancy below 0.000001 m at a 1.90 m snap interval. The native inspector returns one primitive, one material, UV0 and three texture bindings, with 44,347 split vertices and 51,744 indices (17,248 triangles). The readiness tool flags the manually documented orientation. The existing facade faces −Z at this site. [Wire](art-01/wire.jpg) · [Reimport](art-01/reimport.json) · [Artist's numeric audit](art-01/HANDOFF.md)

## WORLD-02 · Vulkan gameplay camera

Scene `nysa`, model `env_nysa_sample_vault_01` at (−37.1, 0, 46.8). The `sample_storage` station moves the eye from (−40.0, 1.65, 42.9) to (−38.15, 1.65, 43.75), looking at (−37.1, 1.32, 46.65). The matched captures use 1280 × 720, an RTX 3070 Ti and executable SHA-256 `882339db248ebde33b75f7f4896344472683ff616446b055d9f188c26e952421`. [Placed model](../../../assets/maps/prototypes/nysa.map) · [Survey camera](../../../game/include/nemisis/dev/LoreCameraSurvey.hpp) · [Capture manifest](world-02/captures.json) · [Day/night comparison](world-02/comparison.png)

From the entry angle the three drawers and their dark division lines read in place of the original two plain doors. The control column becomes apparent on approach. Both light states retain the surrounding wall silhouette, floor edge and visible aisle. The wall sign was already partially behind the freezer. Daylight gives flatter drawer faces and weaker contact shadows than the Blender review. At night the seals and light drawer faces still read, while fine display lettering falls below useful legibility. The display is static dressing. The station contains no actor crossing the fixture or transient effect.

| Presented frame | Day changed pixels | Night changed pixels | Bounds of every changed pixel, left/top inclusive to right/bottom exclusive |
| --- | ---: | ---: | --- |
| 781 | 54,647 | 54,643 | (550, 221)–(758, 519) |
| 846 | 130,722 | 130,710 | (481, 137)–(803, 606) |

Pixel comparison confirms the exterior of the fixture bounds is identical in each before/after pair. The far and near station views share one asset tier. An LOD transition therefore still needs a second mesh and a matched distance sweep before any claim about transition quality. The route validator recorded maximum side differences of 0.60 m at the gallery and 0.22 m at the forecourt, four shielded opposing pairs and two light cues. Geometry validation reports one vault and 23 fixtures. Those route records belong with spatial QA's independent controller result.

## ANI-01 · offline and import

In the fixed 74° eye view the forearms sit low in the frame. The side row shows compression at 83 and 125 ms and a return towards ready by 208 and 250 ms. In the five samples the bends remain continuous and the geometry stays connected. Forearms and hands are visibly faceted with little finger definition. The sheet contains arms only. Palm-to-grip contact, wrist alignment under a mounted weapon, ADS interruption and the final armed silhouette need the gameplay camera. These observations apply to the optional A1 rig. [Reimported samples](ani-01/landing-poses.png)

Native inspection resolves 24 nodes, 10 primitives, 480 vertices, 840 indices, four materials, seven skin joints, the existing Aim and Idle clips and the new 0.25 s Land clip with 21 channels. The independent readiness run reports the A1 arms game-ready. Sample the mounted A1 at contact, maximum compression, recovery and ADS interruption before closing armed visual acceptance.

## Verification and handoff

Skills applied were `blender-art-stage-review` (independent stage views, wire and reimport), `visual-quality-review` (separate source, import and in-game decisions), `modular-environment-production` (grid, adjacent seams and validated approach), `lighting-lod-pipeline` (matched camera and light states, actual tier count) and `vfx-pipeline` (look for masking of sightlines and cues in the available frames).

Commands used for independent checks were `Get-FileHash` on authored and staged binaries, `novacore_asset_inspect.exe <glb>` on the vault and arms, and the following from the game checkout.

```powershell
python -B tools/assets/asset_readiness_check.py --repo-root . --output build/studio-independent-vis-record.json --quiet
```

The vault's source-export and staged SHA-256 is `a2d10608adb40861019aae900d2399583d7c1438a333ebbe6b713fa83f5fee10`. The reviewed A1 GLB SHA-256 is `d4033b2acd2b447acc97473f645d9fde905e04adfab618f67da3ddadda814724`. RGB image differences were computed with Pillow `ImageChops.difference(before.convert("RGB"), after.convert("RGB"))`, `getbbox()` and the count of non-black pixels. CPU test, geometry and duel evidence is in the shared `recovery/studio-source-audit-20261127/world-02` directory. The review used dirty working trees based on Nemisis `e1d8801` and NovaCore `fbbbfb3`. Refer to the captured executable and asset hashes to identify the reviewed build.

## Subsequent independent review · ART-02, NET-01 and ANI-02

| Item | Decision |
| --- | --- |
| ART-02 | Accept both actual tier transitions on the 640 × 360 daytime approach. All four 1280 × 720 near day/night views retain the accepted WORLD-02 pixels. |
| NET-01 | Accept the two-client local duel evidence for actor 1's elimination and redeployment. Animation quality of the remote character's hands, body and muzzle flash remains ungraded at these distances. |
| ANI-02, original equipped build | Reject for armed visual use. Keep these seven original images as the regression baseline for ANI-03. |

**ART-02.** Independently opened the individual native frames and compared detail crops at 892→893 and 928→929. At the first change the three drawer faces and side panel remain in place against the wall label, and the cabinet remains seated on the floor. At the second the rounded end cap, side grille and drawer gaskets hold their silhouette through the approach. Some fine horizontal detail is only a few pixels wide on the distant tier. Neither pair shows a conspicuous contour jump or sudden opening in the unit. The camera moves between each pair. At the measured tier changes the fixture was approximately 81 and 166 pixels tall. The full 96-frame run reports 45,540 fewer submitted world indices at the far tier and 36,222 fewer at medium, relative to near. Peak camera speed was 7.08 m/s. An independent RGB difference check against the four earlier day/night close frames returned an empty bounding box in every case. These results close the single-tier gate for this scoped vault placement. [Comparison](art-01/playable-lod.jpg) · [Native far and medium frames](../../../../recovery/studio-source-audit-20261127/art-02/route-day) · [Measured tier selections and build identity](art-01/playable-lod.json)

**NET-01.** Both local first-person firing frames contain a small warm flash alongside the foreground weapon. The remote shooter is small in the outdoor lane and partly overlaps the sight or cover in these views. Fine pose and remote muzzle-flash timing cannot be distinguished reliably from an individual frame. The manifest associates client A's own and remote firing images with host ticks 248 and 298, and client B's with 292 and 254. At tick 440, client B shows 0 health and an orange redeploy countdown. At 530 it shows the indoor spawn, 150 health and 30 rounds. Client A remains outside with 38 health, 14 rounds and the 1–0 score. The new indoor location is occluded from A's camera. These images support the visible player outcome and the independent vantage points. The host and both clients agree on the 22 terminal values at tick 600. The eight original PNGs each matched their recorded SHA-256 under an independent Python check. [Client A originals](../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-a) · [Client B originals](../../../../recovery/studio-source-audit-20261127/net-01/duel-02/client-b) · [Per-event capture metadata](../../../../recovery/studio-source-audit-20261127/net-01/duel-02/summary.json) · [Network handoff](net-01/HANDOFF.md)

**ANI-02.** Reviewed ready, landing, compression, recovery, second landing, ADS interruption and settled ADS. A dark horizontal slab and two large blunt-ended solids dominate the lower-middle screen even at rest. At settled ADS the ends project either side of centre, and the front sight, grip and hand contacts remain unreadable. The issue is present before landing and persists after recovery. The A1 runtime measurements corroborate it with approximately 215 mm right and 286 mm left hand-origin to grip-origin gaps at rest. The native sequence demonstrates the clip and event timing, while its equipped presentation fails. Independent review of any corrected candidate must use the same route, mount and checkpoints. [Seven native frames and socket measurements](ani-01/equipped/summary.json) · [Ready](ani-01/equipped/ready.png) · [Compression](ani-01/equipped/compression.png) · [Settled ADS](ani-01/equipped/ads-settled.png)


## ANI-03 · corrected attachment, native Vulkan

**Accept the equipped landing and mount correction for the optional A1 prototype. Production hand and ADS art remain open.** The corrected 1280 × 720 Release has SHA-256 `90c97f43c7ecf31687716301e1cc691a07d850afde2a5918fe7bf7c4bc30ca01`. Compared each new frame directly to its original checkpoint. The rifle now has a visible lengthwise silhouette from the lower right at ready, pitches down with compression and returns towards its starting position at recovery. From second landing at tick 146 to Aim at 147 it retains the same equipment silhouette. At tick 179 the rifle sight is horizontally centred under the crosshair and the range target remains visible above it. The separate horizontal rectangular structure visible in both builds is a poor indicator of hand contact. The previous blunt-ended shapes blocking the weapon have disappeared. [Ready](ani-01/equipped-corrected/ready.png) · [Landing](ani-01/equipped-corrected/landing.png) · [Compression](ani-01/equipped-corrected/compression.png) · [Recovery](ani-01/equipped-corrected/recovered.png) · [Second landing](ani-01/equipped-corrected/second-landing.png) · [Aim interruption](ani-01/equipped-corrected/ads-interrupt.png) · [Settled ADS](ani-01/equipped-corrected/ads-settled.png)

Independently compared all 200 corresponding 60 Hz records in the plain run and captured run after removing interleaved SDK screenshot diagnostics. They match exactly. Per-side maximum measured hand-origin to grip-origin separation is 0.000978 mm right and 0.000246 mm left. The previous rest gaps were 215 and 286 mm. Those numbers validate the joint origins. In the corrected close views the hands still read as rigid faceted mitts with no visible fingers wrapping the grips. The large sleeve on screen right rises above the sight and masks peripheral space immediately to the right of the target during settled ADS. Improve the hand shapes and ADS arm silhouette before promoting this optional assembly as final character art. [Measurements and build identity](ani-01/equipped-corrected/summary.json) · [Plain route log](ani-01/equipped-corrected/route.log) · [Captured run](ani-01/equipped-corrected/capture.log)

## Final integrated candidates · ART-03 and ANI-03

The final native Release SHA-256 for these captures is `66b5e93240daaa3587fde610987a1ebfa4097b8d2d2b950fadc738ff73061850`. The canonical vault SHA-256 is `25cc1da1cf1b23536defeefeb56004902ee74e1a8d97ef7206b8c6c55294d7a1`.

**ART-03.** Reviewed the final 1280 × 720 crops against the original WORLD-02 captures. The rounded exterior, seals around each drawer, dark control column, lower grille, contact with the floor and surrounding wall sign hold their original appearance at both distances and in both light states. Independent Pillow RGB comparison found 17 and 15 changed pixels by day and 7 and 9 by night at frames 781 and 846 respectively. All changes fall inside the fixture. Each frame has 921,600 pixels. The earlier ART-02 96-frame sweep is reproduced in the final manifest with the same projected tier boundaries and submitted index savings. **Accept the canonical vault for this location.** [Final day frames and native log](../../../../recovery/studio-source-audit-20261127/art-03/close-day) · [Final night frames and native log](../../../../recovery/studio-source-audit-20261127/art-03/close-night) · [Final tier sweep](art-01/canonical-lod.json)

**ANI-03 final elbow adjustment.** Directly compared all seven paired images against the previous corrected mount. At ready and first landing the forearms now approach the rifle from lower in the frame. The rifle remains visible through compression, recovery, second landing and the immediate transition into Aim. At settled ADS the raised sleeve that previously hid the area beside the aim point has moved down. The sight remains centred under the target, and the blue target and bright green range object to its right are visible again. The persistent horizontal range wall is static scene geometry. Independently compared the plain and capture records after stripping interleaved screenshot messages. All 200 rows match, with maximum origin separations of 0.000623193 mm right and 0.000240274 mm left. **Accept the optional prototype's attachment, timed movement and sight clearance.** The visible hands still have solid faceted ends without individually readable contact at the fingers. Production hand art remains open. [Final checkpoint values](ani-01/equipped-final/summary.json) · [Before elbow correction](ani-01/equipped-corrected/ads-settled.png) · [Final ready](ani-01/equipped-final/ready.png) · [Compression](ani-01/equipped-final/compression.png) · [Aim interruption](ani-01/equipped-final/ads-interrupt.png) · [Final settled sight](ani-01/equipped-final/ads-settled.png)
