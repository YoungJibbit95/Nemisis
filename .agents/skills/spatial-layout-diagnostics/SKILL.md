---
name: spatial-layout-diagnostics
description: Measure arena route travel, clearance and cover against the actual capsule and traversal controller.
---

# Spatial Layout Diagnostics

Use this on a named arena change or a reported failed route. Nemisis owns layout, collision metadata and playtest inputs. NovaCore owns the KCC. Start with the approved top-down route and spawn pair, movement config, `game/src/dev/OuterFacility.cpp`, and the [spatial reference](references/spatial-layout.md). Its example dimensions and timing bands are hypotheses. Use measured game values.

1. Mark start/end, intended move, alternatives, entry speed, stance, height/width and obstruction. Reproduce the passage in both directions using actual fixed-tick input. Compare success and travel time over repeated equal input sequences.
2. Run `python -B tools/assets/validate_lore_duels.py` for the supported lore arenas and `ctest --test-dir build/playtest-vulkan -R "greybox_collision|movement_replay|outer_facility" --no-tests=error --output-on-failure` for controller regressions. Use the actual map's fixture for the claimed change.
3. Compare spawn-to-first-choice and spawn-to-first-contact for both sides. Record the worst gap, alternate exits, accessible vertical route and sightline obstruction from each spawn. Check visual and collision geometry independently in a player-camera pass.
4. Return route coordinates, tick sequence, map revision, per-side measurements and captures to level design. Obtain traversal approval before environment art dresses the changed passage.

The additional upstream match-3 reference is bundled to retain the source package; it serves no role in arena measurements.

Adapted for Nemisis on 2026-11-27. [Upstream skill](https://github.com/bindaksu/gamedev-skills/tree/1ec60d3ba6585021c8d16a5c6db77c8c14425d9e/skills/gamedev-level-layout-designer) · [license](../../licenses/bindaksu--gamedev-skills/LICENSE).
