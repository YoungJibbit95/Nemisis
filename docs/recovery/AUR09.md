# AUR09 · Sentieri

Aurelia's park has a continuous outer walk, paved turns from the bridge to the pergola and a west entrance from the Fontana. Four half-height steps connect the paths to the pavilion. The camera height is 1.65 m. The outer path widens around two staggered exhibits. Three offset boxwood islands and the exhibits shorten exposed sections. A flower, citrus, ceramics and portrait sequence breaks up the Galleria.

The map uses the existing Nemisis catalogue. Mesh placements and the masonry, paving, counters, steps and collision shapes remain individual Studio objects. The patch excludes personal Studio placements and the working catalogue. No runtime, controller, lighting or object limit changes.

## Reproduce the checks

- From the project root run `python -B tools/assets/aurelia/verify.py`. The shape checks sweep corridors with 0.68 m clearance and intersect the sight segments against solid boxes. Rendered alpha and moving opponents are outside that test.
- Run `python -B tools/assets/aurelia/test_studio_precision.py` to check column and step measurements and exact grass contact at a retaining wall. Saving both maps through the native NovaCore WorldJson reader and writer exposed false failures at these and other landmarks. The layout checks now compare at the stored float32 precision. A one-unit change in the last place still fails the landmark test and a wall moved that far into a grass cell blocks it.
- Build `nemisis_authored_world_tests` against the pinned engine and run `ctest --test-dir <build> -C Release -R "^nemisis_(authored_world_tests|aurelia_walk)$" --output-on-failure`. The walk uses horizontal increments no greater than 0.125 m in both directions. The normal player sweep supplies all vertical motion. It also checks the ten public houses and 25 upper storeys.
- The previous west wall stopped the capsule at X = −131.926, Z = 43. The extended sweep also exposed contact loss leaving the 0.36 m dais, just above the 0.35 m ground snap. Four 0.18 m steps bridge the transition without overriding physics.
- Grass coverage uses one-metre nominal cells and excludes reserved paths, solid footprints and the pond. Quarter-metre Studio adjustments must clear the masks at both the original and the shifted locations and stay inside the park. These counts do not measure blade density.

## Camera checks

| Location | X | Z | Yaw | Pitch |
| --- | ---: | ---: | ---: | ---: |
| Western cut | −138.6 | 43.6 | 93° | −4° |
| Return to the niche | −125 | 42.4 | −85° | −5° |
| Pavilion approach | −122.2 | 12.65 | 95° | −3° |
| North side of the bridge | −97 | −33.95 | 173° | −9° |
| New paving | −96.7 | −43.1 | 112° | −11° |
| Garden beds | −80 | −50.5 | 72° | −6° |
| Eastern promenade | −57.2 | 57 | −157° | −4° |
| Gallery | 61.45 | −21.95 | 42° | −3° |

Eye Y = 1.65 m, except the bridge at 1.96 m. Zero yaw faces +Z. Positive yaw turns towards +X.

## Validation and cost

The clean map has 5,951 objects including 2,165 solid boxes, 259 additional plants or mats across 16 mesh IDs and 15 new trees among them. It uses 588 Erba patches over 8,658 eligible cells. Thirty-six existing planting positions use a different shrub with a similar footprint. All ten movement routes and nine sight checks passed. The previous map blocked six of the routes and had no blocking shape on the nine sight probes.

The Windows MSVC Release walk ran against Nemisis fa89619 and NovaCore 0f672bf. It passed for the published candidate and the separate working variant. Reinstating old obstacles or deleting a selected step or screen failed the layout checks. The two existing hardcoded whole-map collision totals have moved into a single test of city solids, named shapes and paired hedges.

The contact sheet is from the public map SHA-256 `8f0f27d56e17b2a904732e0e1f5f124b6dd219402f07d7f53ca57234ef4190fe`, using the separate fixed-eye Vulkan camera executable `81978e16ca8ce04d687f0c4262625a131753defca392a1738b014d7ff34d7ce7`. Twenty-two eye positions were captured at 1920 × 1080. This camera build predates MOV25.

![Western passage, arch, path and planting in the public map](visual/aurelia-sentieri.jpg)

### Working-map measurements

These are single observations of the locally edited working variants on the frozen instrumentation build (Nemisis 6fed460, NovaCore 0f672bf), separate from the public map screenshots. The route runs from the market to the north, into the park, back north and to the arcade. It spans 493.66 m, with 720 warmup frames and 11,009 samples per variant including nine screenshot checkpoints. Each run uses the same RTX 3070 Ti, Vulkan 1080p, FXAA, reflections, bloom, 2048 shadows, 16× anisotropy and 1,536 MiB budget.

| Working map | Mean ms | p99 ms | Samples over 6.06 ms | Inbound park p99 ms | Mean inbound mesh indices |
| --- | ---: | ---: | ---: | ---: | ---: |
| Prior layout | 3.470 | 6.135 | 135 | 6.582 | 28.79 M |
| Dense trial | 4.007 | 8.103 | 1,057 | 8.461 | 35.01 M |
| Revised | 3.778 | 7.580 | 755 | 7.970 | 31.65 M |

The revised map removes 3.36 million mean inbound indices relative to the trial. A residual regression remains relative to the prior map. **Stable 165 FPS is unconfirmed** and the measured route misses its frame budget. All three runs report the same tracked peak (1,542,027,776 bytes), zero final budget rejects and zero material fallback frames. The camera route does not test player traversal. Use the movement test above for that purpose. Recheck the inbound park on the integrated renderer.

- Route SHA-256 `84da6744d5660ceb7699021668a8239c805fe0af3f04e0d7a64abb00265145da`
- Timing binary SHA-256 `85744a9edd45eb346d50dcf037b7b1404870bc1940c5d1fc8d5e3567991c8036`
