# RND15 · Aurelia lighting and contact

Both consumers use [NovaCore #155](https://github.com/YoungJibbit95/Novacore-Engine/pull/155)
at ccbf8d8fcd747eecc21ac09c1387196abc8e7327. Keep this pair together for
Studio and game tests. The independent camera package is [#166](https://github.com/YoungJibbit95/Nemisis/pull/166).

## Art direction and controls

Use the Aurelia study map. Compare the market fountain, the park pavilion and
the inner arcade. The higher, lateral key lights the masonry and casts awning
shadows across the paving. Cooler fill and reduced haze separate the walls from
the sky. Aurelia requests 0.77 contact strength. Switching shadows to Sun or
Off disables GTAO. Contact and SunAndContact allow it even with atmospheric
particles disabled. Other maps retain their own light settings. The engine
skips this pass for incompatible depth or color formats. See
nemisis_render_tuning_tests for the settings matrix.

## Evidence and limits

The [engine record](https://github.com/YoungJibbit95/Novacore-Engine/blob/ccbf8d8fcd747eecc21ac09c1387196abc8e7327/docs/recovery/RND15.md)
lists the exact probe, content, pass costs, validation and frame distributions.
On the RTX 3070 Ti at native 1080p, 99.75–99.99% of frames in two candidate
runs finished within 1000/165 ms and 82.00–83.22% within 1000/300 ms. The
matched camera path spans 493.66 m. This measures a renderer route with
the local development catalog, excluding multiplayer load. There were
no rejected material allocations on this route. The camera test covers
[landing response](landing-rnd15.md) separately.

The pass attenuates already lit SDR world pixels. Check thin foliage and
bright edges when changing its radius. Materials, authored mesh tiers and
the outdoor reflection source are unchanged in the game data. Only 44 of
389 mesh instances on this map have authored detail tiers. Before increasing
the near-field polygon budget, measure coverage of those tiers, preserve
leaf area and compare the same viewpoints in motion. Test authored roughness
and normals on the paving, then local reflection probes in the arcade.
