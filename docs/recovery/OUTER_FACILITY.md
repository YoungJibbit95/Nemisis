# Outer Facility — Helion freight yard

`createOuterFacilityWorld()` and `makeOuterFacilityTargets()` provide a second,
independent playable training map. The player starts at (0, 0, -26), facing +Z.
The 70 x 70 m bounded site has an open central courtyard, a west operations
building and an east shelter. Each building has doors through both end walls;
low courtyard cover and interior consoles provide alternate routes and cover.
A cyan stripe marks the west exterior wallrun face. Eight 0.4 m steps on the
courtyard side ascend to a clear west-roof landing at 3.2 m.
The three targets are located in the court, west exit and east entry. Their
facility-only hit zones approximate both legs, torso and head of the floor-rooted
0.92-scale mannequin; they share one damage value and the nearest zone competes
with the nearest cover. Dev Range targets retain their original sphere trace.

The world primitives are the source of movement and shot collision, and the
same boxes are rendered. Four decorative grove instances each contain six trees;
24 separate collision boxes match their trunks. When the grove resource is valid,
these collision boxes are not separately drawn; if it is missing they are shown
as solid fallback trunks. Four existing low foliage clusters add undergrowth.
Vegetation is kept at the outer edges and at the sides of the spawn, away from
building entrances and the central sightline.

The broken orbital docking ring and crane bridge mark the northern horizon.
Warm entry lamps lead to customs. Blue lamps identify the transit shelter.
Floor paint branches off the freight lane, raised strips outline the stairs,
and two solid equipment housings provide rooftop cover. Look for the company’s
manifest control sign on the customs facade and the bonded Kairon crates below.
The ring and its structural supports sit beyond the north boundary.

The packaged yard uses two 512 × 512 repeating tile sets, each with base color,
normal and metallic/roughness maps. The 1024 × 512 lightbox atlas uses the
project's Space Grotesk typeface. All seven images are embedded and mipmapped.
The full-game launcher enables material textures. Recook from the game repository
with `python tools/assets/cook_outer_facility_trim.py` and Pillow 11.3.

## Content budget and validation

- 37 world boxes and 24 matching tree colliders. Target meshes are separate.
  One yard mesh groups 2,626 triangles by seven materials in a 284,636-byte GLB.
  Four grove instances contain 216 triangles each and four undergrowth instances
  contain 168 each.
- The dock uses a map-specific procedural twilight sky, directional key and
  ambient fill. Cladding receives optional world shadows. Dock lamps and signs
  use emissive materials. CPU asset tests enforce seven material draws, 3,000
  triangles and the presence of all surface maps.
- CPU checks exercise the real KCC adapter through both building doorways,
  the spawn and interior routes, a continuous swept stair-to-roof ascent, the
  marked wallrun contact, all tree trunks, limb and head hit zones, visible cover, target line of
  sight, packaged material/texture data, scene selection and resource fallbacks.
  Vulkan appearance, textured draw counts, timing and a complete playthrough
  require separate in-game validation on the target hardware.
