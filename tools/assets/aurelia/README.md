# Aurelia study assets

## Riva

The bridge lookout uses a stone pad with a dedicated grass exclusion. The
bank is a separate editable mesh at the exact origin of the pond. Move
both together. The gravel profile follows the 256 outer vertices of the
water grid and falls below the ground at the bridge. Its three index
streams share one vertex buffer and the Rock garden textures from Selva.
The source and credit records stay embedded in the delivery metadata.

Rebuild offline from the repository root with
`py -3 -B -S tools/assets/aurelia/riva.py --output-root build/riva`.
Run `py -3 -B -S tools/assets/aurelia/test_riva.py` and the full verifier.
The native Aurelia walk includes the pergola shoulders and the side trip
to the overlook in both directions. The original pond remains independently
selectable as a water surface.

The Poly Haven subset in the shared Nemisis catalog contains eleven independently placeable GLBs and five
2K base colors for Studio box surfaces. The meshes retain their PBR images.
The five box materials use original sRGB JPEGs and two aligned linear 1K
PNGs per surface. Tangent normals keep the OpenGL green axis. ORM stores
ambient visibility, roughness and zero metallic. The maps affect light and
reflections. They add no displacement or collision geometry. Imported meshes
keep their authored data maps when a color override is applied.

The fourteen [Poly Haven](https://polyhaven.com) sources are
[CC0 1.0](https://polyhaven.com/license). [The source recipes](sources.json)
record the artist, asset page, license, individual file URLs, upstream MD5
and local SHA-256 digests. Preserve the 60 source files in a private cache
outside the tracked tree. Runtime and CI use only the committed outputs.

## Shared architectural surfaces

A further five original ambientCG tile models supply the black brick,
limestone, parquet, damaged plaster and gravel surfaces. Their catalog
JPEGs match their embedded color images byte for byte. The 512Â² normal
and ORM maps come from the same GLBs. Limestone retains neutral ambient
visibility because its source has no occlusion map. These companions add
3,683,848 bytes on disk and about 10 MiB of full mips with RG packing.
The [tile provenance](../../../assets/generated/ambientcg/textures/surface_layers.metadata.json)
lists source IDs and hashes. The extraction runs offline against tracked
GLBs. The second command checks the outputs and the five opt-in tags.

```powershell
py -3 -B tools/assets/ambientcg_surface_layers.py --cook --output-root build/tiles-check
py -3 -B tools/assets/ambientcg_surface_layers.py --output-root build/tiles-check --require-tag
```

## Market kit

Search for **aurelia** in the Content Browser. Filter by Architecture or Nature
to find the architectural parts and the planting kit.
The red and ochre fabric canopies share a crossbeam pivot. Each roof is a
single selectable GLB. The 24 roofs replace the old decorative stripe,
valance and roof boxes. Each row keeps its existing solid posts. The
20 orange crates and 12 lemon baskets are independent objects. Their
counters still provide collision.

| Model | Triangles | Embedded maps |
| --- | ---: | --- |
| Striped canopy, each dye | 4,968 | 1K color, 256Â² normal and packed roughness |
| Orange crate | 3,012 | 1K color, normal and packed roughness |
| Lemon basket | 6,960 | 1K color, normal and packed roughness |

These are original meshes and textures, with one opaque primitive per model.
The four new meshes have no additional LODs. For the offline cook use
Python 3.13 with NumPy 2.3.1 and Pillow 11.3.0. The independent verification
uses only the standard library.

```powershell
py -3 -B tools/assets/aurelia/canopy.py --output-root build/market-cook
py -3 -B tools/assets/aurelia/citrus.py --output-root build/market-cook
py -3 -S -B tools/assets/aurelia/verify.py
```

In the game, the map ID selects the afternoon lighting for local previews.
On engines with atmospheric effects, moving the corner rubble (obj-0848)
moves its small fire. The cracked paver (obj-0416) carries the dust volume.
Removing an anchor removes that effect. Weather, fog, shadows and reflection
settings still apply. The Studio viewport uses its own lighting presets.

## Verify the checked-in assets

Run from the Nemisis root with Python 3 and the standard library.

```powershell
py -3 -B tools/assets/aurelia/verify.py
```

This checks catalog paths and categories, provenance, sizes, digests, GLB
structure, triangle counts, embedded material bindings and market placement
clearances. It also checks the stone generator's import and isolated recook
in a temporary directory. It performs no downloads.

## Reproduce the exports

The verified Windows cook used Python 3.13, NumPy 2.3.1, Pillow 11.3.0,
Shapely 2.2.0 and opencv-python-headless 5.1.0.95. Choose a separate output
directory. Each source belongs under its source key within the cache, with
the relative filenames from the recipe. For an empty cache add the explicit
`--download` option to the cook command once. The existing cookers use curl
and validate the pinned sizes and SHA-256 digests before accepting a file.

```powershell
py -3 -B tools/assets/aurelia/cook.py --source-root build/aurelia-cache --output-root build/aurelia-check --records build/aurelia-check/records.json
py -3 -B tools/assets/aurelia/verify.py --root build/aurelia-check --catalog build/aurelia-check/records.json
```

The industrial importer applies the original rigid rotations and translations.
The architecture packer separates the cafÃ© furniture and bust. The botany
cooker clips each shrub against its alpha mask, preserving the silhouette
with opaque triangles. The terrain source verifier supplies the original
base colors. Every cooked payload must match its pinned hash before export.
The basic cook still emits usable color-only records. To reproduce the five
`surface-pbr` records in the shared catalog, add `--surface-layers` to
the cook command. Before running it, populate the same cache with the
fifteen additional CC0 JPEGs listed with source URLs and SHA-256 digests in
[the layer manifest](../../../assets/generated/aurelia/textures/surface_layers.metadata.json).
This optional step runs offline even when the basic cook uses `--download`.
A tag is only added after both sibling images have been written.
The catalog size remains the size of the cooked base file. The game accounts
for the whole encoded set once across repeats.

To rebuild just the ten PNGs and compare every output texel to the 2K inputs
use the following commands. For the shipped files the verifier also runs
without arguments using just the Python standard library.

```powershell
py -3 -B tools/assets/aurelia/surface_layers.py --source-root build/aurelia-cache --output-root build/aurelia-check
py -3 -B tools/assets/aurelia/verify_surface_layers.py --source-root build/aurelia-cache --output-root build/aurelia-check
```

The layer cook averages each aligned 2Ã—2 block and normalizes the filtered
directions before quantization. The ten PNGs occupy 16,498,136 bytes. Full
RGBA8 mip chains take 53.33 MiB before allocator padding. Lossless RG8 storage
for the five dielectric ORM maps reduces that estimate to 40 MiB.

One copy of each Poly Haven mesh totals 159,497 near triangles. The sixteen original runtime files occupy
41,050,980 bytes on disk. Neither value measures GPU residency or frame time.
The meshes use ground-level pivots and visual-only geometry. Author collision
in the level.

## Park and market details

The six new Poly Haven plants and both original shrubs have two lower index levels in each GLB.
The offline cooker reapplies the reviewed recipes in `parco_recipes` to
the exact near geometry. Recipes are tied to the SHA-256 of the entire
near GLB. The three levels share the same vertices, normals, UVs and
embedded PBR images. At full mip coverage the estimated RGBA8 cost is
12 MiB per new species with 1K base and normal maps and a 512Â² packed map.
The original shrubs retain their 2K textures and unchanged near vertices.
The two extra index streams reduce shrub A from 22,814 to 18,936 and 18,252
triangles and shrub C from 29,675 to 24,631 and 23,740 triangles.

For an optional rebuild of the two original recipes, export the near GLBs
from Nemisis bef29c6 to a separate root, preserving their project paths.
Run the command below with a new output directory. It removes the smallest
exposed triangles at clipped leaf edges, keeps the remaining triangle order
and validates the original binary prefix and silhouette overlap. Each tier
must retain at least 0.99 intersection over union across eight azimuths,
three elevations and both color and shadow switch sizes.

```powershell
py -3 -B tools/assets/aurelia/shrub_lods.py --near-root build/shrub-near --output build/shrub-review
```

The maple, birch and hydrangea reuse the existing Mint CC0 kit. They
retain vertex buffers, triangle indices and any existing index levels.
The derived maps use 1K color and 512Â² data channels. The two trees are
AI-generated originals from Mint. They have one geometry level each.
The source metadata and exact source GLB digest are in each sidecar.

The fluted column surrounds the existing pavilion support. The wooden trim
fits the three counter sizes using the per-instance scale. The masonry
surround projects beyond the sash, leaving the backing wall closed.
These parts have no additional geometry levels. To regenerate them and
the three compact plant variants in a separate directory, run

```powershell
py -3 -B tools/assets/aurelia/column.py --output-root build/park-check
py -3 -B tools/assets/aurelia/market_detail.py --output-root build/park-check
py -3 -B tools/assets/aurelia/window_reveal.py --output-root build/park-check
py -3 -B tools/assets/aurelia/garden_canopy.py --source-root . --output-root build/park-check
```

The park uses three selectable cypress habits on the same 30 sites. Each
includes the fluted trunk, eight exposed roots, tiered branches, leaf fans,
sedges and flowering ground cover in one opaque primitive. The root ends
extend 65 mm below the local origin, including the raised gravel beds.
Keep existing transforms when changing the habit. All have the same span
of 1.79839 × 8.60817 × 1.88756 m. No placement needs a collision proxy.

| Asset | Near | Medium | Far |
|---|---:|---:|---:|
| env_aur_cypress | 10,790 | 7,890 | 6,974 |
| env_aur_cypress_aria | 10,642 | 7,898 | 6,974 |
| env_aur_cypress_riva | 10,642 | 7,898 | 6,974 |
| env_aur_myrtle | 7,320 | 5,424 | 4,740 |

The lower levels keep whole sprays or myrtle leaves and share near vertices,
materials and textures. The cypress generator produces both near and runtime
GLBs. The vegetation cook independently attaches and checks the tiers against
the pinned near models at the color and shadow switch sizes. Use NumPy,
Pillow and OpenCV. Run from the Nemisis root with a new output directory.

```powershell
py -3 -B tools/assets/aurelia/cypress.py --tools-root tools/assets --output-root build/cypress-check
py -3 -B tools/assets/aurelia/myrtle.py --tools-root tools/assets --output-root build/myrtle-check
py -3 -B tools/assets/aurelia/vegetation_lods.py --source-root . --output-root build/vegetation-check
py -3 -B -S tools/assets/aurelia/test_cipressi.py
```

## Original stonework

The standard library generator reproduces the fountain, ribbed cupola and
modular arch in metres with Y up and a local base origin. Run an isolated
recook from the Nemisis root.

```powershell
py -3 -B tools/assets/aurelia/stone.py --output-root build/aurelia-stone-check
```

The GLBs and metadata are written under `assets/generated/aurelia` inside
the output root. Their metadata keeps the catalog's project-relative paths.
The generator reads the existing CC0 texture
[tex_acg_limestone_check_basecolor](../ambientcg_sources.json) and writes
the dimensions, source hash, mesh hash and triangle count beside each GLB.
The cupola starts at the column tops. Place consecutive arches eight metres
apart on the Z axis. The study keeps gameplay collision in separate boxes.

## South market facades

The three original modules have a base-centred pivot, Y up, and face âˆ’Z.
Each mesh has one primitive, a 1K base colour and 256 px normal and
metallic-roughness maps. The offline cook uses the same packer and
dependencies as the canopies. Reproduce the set outside the source tree.

```powershell
py -3 -B tools/assets/aurelia/palazzo.py --output-root build/facade-cook
py -3 -S -B tools/assets/aurelia/verify.py
```

| Module | Instances | Triangles per mesh |
| --- | ---: | ---: |
| Shuttered window | 34 | 468 |
| Painted iron balcony | 5 | 324 |
| Terracotta eave | 2 | 708 |

The window origin sits 13 cm in front of the supporting wall. Check
the full frame against the wall or lintel when moving a window. Use
the integrated sill in place of a separate sill box. Each detail is
selectable in Studio. The existing walls and floors retain collision.
These meshes have a single level of detail.

## Circular relief study

Open **NovaCore World Studio - Aurelia Relief Study** in CLion with
the playtest-vulkan preset. Select either mesh in the hierarchy. Search
for **crater** or **hill** under Environment / Terrain in the same asset
catalog as the city. Both tiles are 12 Ã— 12 m. The pivot lies at the
centre of the original ground plane. The crater reaches 1.8 m below it,
with a 0.65 m rim. The summit is 1.6 m above the original grade.

The five supporting boxes leave two square openings. Each of the 64 Ã— 64
cell surfaces has 4,225 vertices, 8,192 triangles and a 512 px CC0 base
colour. Sidecars identify the sources and hashes. The cooker needs Pillow
11.3.0 and the standalone novacore_terrain_mesh CLI introduced in NovaCore
[#153](https://github.com/YoungJibbit95/Novacore-Engine/pull/153).
Build the CLI in a standalone NovaCore checkout, then run these commands
from the game root with NOVACORE_TERRAIN_CLI set to the executable path.

```powershell
py -3 -B tools/assets/aurelia/relief.py --cli "$env:NOVACORE_TERRAIN_CLI" --source-root . --output-root build/relief
py -3 -B tools/assets/aurelia/verify_relief.py .
```

This is an authoring scene. The dedicated profile leaves Play Map disabled.
The game refuses interactive launch of this world ID, including via
another profile. CPU validation and the bounded Vulkan smoke remain
available. Neither surface has a terrain collider. Placing these mesh
assets in another world does not add one. Keep them outside playable
routes until the movement system and server agree on terrain contact.

## Courtyard houses

Use the Townhouses category in Architecture. Sienna, ochre and vino are
original Nemisis art. The weathered plaster, slats, terracotta roof,
mortar and sign textures are generated offline. No external images or
fonts are needed. Rebuild in a separate directory with the dependencies
used for the existing Aurelia kit.

~~~powershell
py -3 -B tools/assets/aurelia/isolato.py --output-root build/isolato-cook
py -3 -S -B tools/assets/aurelia/verify_isolato.py --root build/isolato-cook
py -3 -S -B tools/assets/aurelia/verify.py
~~~

Each GLB is a single opaque primitive centered at ground level. Negative
Z points out the entrance. The source widths, depths and eaves heights
are 14 Ã— 10 Ã— 15.25 m, 10 Ã— 9 Ã— 12.20 m and 10 Ã— 9 Ã— 9.15 m. The
three closed shells share the original facade layout. Keep the two
`novacoreIndexLods` when exporting. The middle and far streams use
subsets of the same indexed surfaces. The masonry, pitched roofs, balcony
edges, shutter angles and glazed attic bands remain across both switches.
The open Casa interiors continue to use the original elevation and atlas.
Copy only the three `estimated_bytes` fields from the generated
`isolato.json` into the catalog when recooking existing placements.

Use matching object IDs such as vic-serra and vic-serra-core. Move both
objects by the same amount. The box is independent. Keep quarter turns
and exchange the horizontal extents on a 90 degree turn. The verifier
checks the inset dimensions and the twelve paths in verify_vicoli.py.

## Aurelia Â· Garden, book arcade and market

Open the Aurelia study in World Studio. Search the hierarchy for
`aur-lago`, `aur-vetrina`, `aur-lib`, `aur-fili` or `aur-prato`.
The matching catalog entries live under the Architecture, Nature and
Props branches. The 27 new glTF assets use the existing registry.

* Move each bookcase with the original shelf box. Its ID is the suffix
  after `aur-lib-`. Exchange the horizontal extents when turning the shelf.
* The bridge consists of a deck, two rails, three existing supports and
  two narrow handrail colliders. Keep their transforms together.
* The bookshop windows are closed displays. The two terrace cafÃ©s, fruit
  trays, laundry, planters and plantings are visual dressing. The six
  damaged street props have separate solid cores.
* One shallow opaque surface replaces the pond strips. Its cooked edge
  sits 3 mm below the park surface. Game weather controls its ripple
  clock on supporting builds. Studio previews the static surface.

The arboreto.json manifest credits six CC0 Mint Modeler sources. These
are AI-generated originals. The pine, oak and jacaranda use new branch
and leaf geometry above the retained trunks. The three Prato mats use
Rico Cilliersâ€™ Grass Medium 02 from Poly Haven. The three Selva meshes
use the color, displacement, ARM and OpenGL normal images pinned in
selva_sources.json. Source URLs, individual hashes and licensing entries
stay in the manifests. Keep downloaded input files outside the catalog.
The Bottega, Contrada, Giardino, Galleria, Vetrate and Lago kits are
original game art.

Use Python, Pillow and NumPy for production. The tree process also needs OpenCV, Shapely and the meshoptimizer 1.1 library. Set $meshoptimizer to its local library path. Generate into separate
output directories and compare the results before replacing content.
Run the committed world, catalog, geometry, provenance and layout checks
offline with the standard library.

~~~powershell
py -3 -B tools/assets/aurelia/giardino.py --output-root build/giardino
py -3 -B tools/assets/aurelia/vetrate.py --output-root build/vetrate
py -3 -B tools/assets/aurelia/arboreto.py --source-root build/trees/source --output-root build/trees/export --meshoptimizer $meshoptimizer --evidence build/trees/evidence --catalog build/trees/rows.json
py -3 -B tools/assets/aurelia/selva.py --source-root build/selva/source --output-root build/selva/export
py -3 -B tools/assets/aurelia/prato.py --source-root build/prato/source --output-root build/prato/export --evidence build/prato/evidence
py -3 -S -B tools/assets/aurelia/verify.py
~~~

## Rione, the two open storefronts and park

Search for Passaggio in the World Editor. Each of the five florists has
three upper floors and each of the five osterias has two. Both ground-floor
doors open to the same stairwell. Fourteen separate street shells remain
closed. The shop GLBs contain their furniture and window trim. The authored
boxes are separate in Studio. Move a building and all its matching boxes
together, preserving the ID prefix. Check the metadata placement_recipe for
the local stairs, collision boxes and waypoints. The current smallest X/Z
scales are 0.90 and 0.8667. Recheck clearance after changing any scale.

The nemisis_aurelia_walk CTest takes the standing capsule through the shop
doors and up and down all 25 floor connections. It checks transactional
failure above the 8,192-object game limit. In the catalog, search for Passeggio to find
the benches, lamps, amphorae, striped awnings, climbing vines, reeds and
water lilies. In the World Editor search for Vicoli and Parco. Keep lily
pads just above the pond surface and keep each seat with its two boxes.

Search for Bosco for the mixed beds, willows, poplars, flowering shrubs
and hedge runs. The park uses a continuous Grass003 meadow beneath three
sizes of individual blade patches. The blocks named Parco | Sentiero use
short paving sections to avoid stretching the pattern. Mosaic inlays,
drainage edging, door aprons and the street balustrades remain separate
objects. Edit the path or its collision footprint before regenerating grass.
The 1 m exclusion grid protects the water margin, mapped routes and
ground-level solid boxes, tiled shop floors and the rotated Selciato paving.

The same CPU test walks the twelve street links, market, park, bridge and
both Galleria flights in both directions. Keep benches, their two solid
parts and the paving under them together. The main park lanes are 90 cm
either side of centre, with 78 cm on the narrower Belvedere terrace. Each
bridge approach has two limestone treads leading to the 24 cm deck. Each
gallery flight has nineteen 17.5 cm treads and a final rise to the landing.

After each walk the test checks the recorded lanes against the indexed
triangles of the imported near meshes, including foliage without collision.
The visual test uses a conservative rectangular envelope above 12 cm of
ground trim, or 30 cm for Casa stair noses. The movement sweeps use the
full 42 cm radius and 1.80 m standing height. The Casa string course must
wrap only the facade so that it leaves the first stairwell open. Regenerate
both Casa models and their metadata together after changing the shell.
Check the clearance fixtures separately with
`py -3 -S -B tools/assets/aurelia/test_sentieri.py`.

~~~powershell
py -3 -B tools/assets/aurelia/casa.py --output-root build/casa
py -3 -B tools/assets/aurelia/passeggio.py --output-root build/passeggio
py -3 -B tools/assets/aurelia/rione.py --output-root build/rione
py -3 -B tools/assets/aurelia/bosco.py --source-root build/bosco/source --output-root build/bosco/export --evidence build/bosco/evidence --catalog build/bosco/rows.json
py -3 -B tools/assets/aurelia/erba.py --source-root build/prato/source --output-root build/erba
py -3 -S -B tools/assets/aurelia/verify.py
~~~

Bosco uses the four pinned CC0 ambientCG sets in [bosco.json](bosco.json).
Use --download on the Bosco command to fill the source cache. The grass
reuses [Prato's pinned Poly Haven source](prato.json). Review rows.json
and objects.json from Erba against the current map before replacing
any placement. The offline checks verify the indexed house bounds,
transformed passage clearance, mesh and catalog identities, blade
tiers, and exact coverage of eligible cells.

## Approdo

The gravel trail on the northwestern shore leads between the willow and
the limestone outcrops to two low steps. The long point of the bronze
wind rose faces the bridge. The higher outcrop screens the park approach,
the lower one covers crouched players and the waterline shelf protects
only the lower legs. Keep the three meshes, their six placements and the
six matching solid boxes together. The near mesh is decorative. The boxes
support both the movement controller and the match obstruction queries.

The existing CC0 scans supply all three PBR texture sets. The dry trail
uses Poly Haven Rock garden by Amal Kumar, the shelf uses Poly Haven
hacked_concrete and the paving uses ambientCG Concrete046. Input digests
are pinned in approdo.py. The cook adjusts the exposed gravel and bakes
mineral seams and runoff on the outcrops. Each mesh has two lower index
LODs. NumPy and Pillow are needed only to cook.

~~~powershell
py -3 -B tools/assets/aurelia/approdo.py --output-root build/approdo
py -3 -B -S tools/assets/aurelia/verify.py
py -3 -B -S tools/assets/aurelia/test_approdo.py
~~~

Review the six output files and the catalog rows in approdo.json before
replacing them together. The offline checks intersect the exported GLBs
at every detail level. The native nemisis_aurelia_walk test runs three
standing capsule lanes to the landing and back, checks support to within
8 mm and requires a swept hit on all three rocks. Six adjacent grass
patches follow the solid footprints. Check the paving mask after moving
the landing.

### Scorcio

From the west promenade, follow the bend around the short wall to the
Approdo steps. The other fork runs back under the cork oak towards the bridge.
The low wall has a 0.90 m solid and a 2.8 m straight approach on either side.
The tall wall shields a standing player at 1.65 m. The existing park floor
supports the trail. The gravel skin and plants have no additional collision.

Run `python -B -S tools/assets/aurelia/test_scorcio.py` from the project root.
The test checks the committed PBR materials, three index LODs, route shoulders,
world placements and the gap between each cap and its collision box.
The `nemisis_aurelia_walk` test also walks both directions over the landing
and checks the actual geometry in the corridor.

To re-export into a separate directory, run
`python -B tools/assets/aurelia/scorcio.py --output-root <empty-directory>`.
The exporter uses NumPy and Pillow plus the same two pinned CC0 inputs
as Approdo (Rock garden and hacked_concrete). It writes three GLBs,
their source and license metadata, and the matching rows in `scorcio.json`.
The route footprints in `scorcio_geometry.masks` also drive grass verification.

### Fiera

The two woven Mercato signs span the approaches from the park. The new
assemblies sit over the existing roof posts, low movable cover and herb beds.
Each cloth bridge between two stalls depends on both roof anchors. The
assembly recipe uses the roofs actually present in the world. It never
reconstructs a deleted stand or changes a collision primitive.

Run `python -B -S tools/assets/aurelia/test_fiera.py` from the project root.
The standard-library tests use the real map and catalog, check the eight
wall anchors and all three detail levels, and reject orphaned assemblies,
shifted cover and duplicate collision. The extended Aurelia walk tests both
park approaches and the aisle between the shipping cases and the herb bed.

To re-export into a separate directory, run
`python -B tools/assets/aurelia/fiera.py --output-root <empty-directory>`.
The original textile, lettering and worn timber atlas is built from source
with NumPy and Pillow. No external images, fonts or models are needed.
Each GLB embeds the same three maps, one material and one indexed primitive.
The exporter writes the seven GLBs, their metadata and `fiera.json` catalog rows.

## Portici

Run `python -B tools/assets/aurelia/portici.py --source-root . --output-root <empty-directory>`
from the game root with NumPy and Pillow. The recipe uses the original Rione
curb, Fiera atlas and procedural plaster, shutter, glass and tile maps. It
writes twelve visual GLBs, metadata and `portici-rows.json`. Each GLB has a
single indexed primitive and three detail levels. Run `canopy.py` and
`bottega.py` with the same output directory to rebuild the market roofs and
produce. These two scripts take only `--output-root`.

Place the three large façades at street level on the original building
centre. Window stacks use the base of the wall under the glazing and face
local +Z. Curb runs span two to four consecutive four-metre modules centred
on their midpoint. Keep the existing collision boxes independent. The
geranium pots use the half-scale balcony planting anchors.

Run `python -B -S tools/assets/aurelia/test_portici.py` against the real map
and catalog. It checks all index streams, the two open arcades, foot contact
and asset identities. It requires only the standard library.

## Canneto

`python -B tools/assets/aurelia/canneto.py --source-root . --output-root <empty-directory>`
rebuilds the north shore from the Lago rim and the two licensed ground scans
already shipped with Selva. NumPy and Pillow are required only for the cook.
The single atlas contains the wet and dry gravel, stones, footpath and sedges.
The exporter writes the mesh, metadata with source credits and
`canneto-row.json`. The unrotated anchor is the original central planting
position on the north shore. Keep the low point at the end of the Scorcio
spur clear. The existing park floor supports the player.

`python -B -S tools/assets/aurelia/test_canneto.py` checks the three
index streams, source pins, shoreline, material and footpath contact in
the game map. The Aurelia walk traverses the added spur in both directions.

## Belvedere

The arcade, gravel and planter flank connect Scorcio to the Fiera loop.
Keep the six piers and the basin core paired with their meshes. All seven
gameplay boxes sit inside the visible stone. The three meshes have no
automatic collision. The footpath still uses the original walkable floor.

Rebuild each GLB and metadata from the project root with Python, Pillow
and NumPy. Use a separate output directory. The Strada and Riparo sources
pin the project's CC0 scans. Loggiato uses the procedural Portici atlas.

~~~text
python tools/assets/aurelia/loggiato.py --source-root . --output-root out/loggiato
python tools/assets/aurelia/strada.py --source-root . --output-root out/strada
python tools/assets/aurelia/riparo.py --source-root . --output-root out/riparo
python -B -S tools/assets/aurelia/verify.py --root .
~~~

Use the cooked files under each output's assets tree. The staged placement
deltas describe authoring changes to an earlier map and are not additive
updates to an already populated world. Run nemisis_aurelia_walk after
changing the trough, piers, paving, or the two grass patches.

## Fornace

The old Fornace instance and its core now identify the courtyard shell and
its back wall. Both stairs have eighteen exposed limestone box treads with
0.18 m rise and 0.40 m run. The two firing windows open into the loggia at
Y 3.24. Keep the two assemblies and all associated boxes registered together.

The courtyard paving shares the pottery atlas. The street carries the
ground floor. The tiled deck and two work counters finish within 8 mm of
their physical surfaces. Both cookers use original project artwork.

Use NumPy and Pillow to regenerate each GLB, metadata and authoring delta.
The placement delta is for the former solid Fornace. Avoid adding it twice.

~~~text
python tools/assets/aurelia/fornace.py --source-root . --output-root out/fornace
python tools/assets/aurelia/ceramica.py --source-root . --output-root out/ceramica
python -B -S tools/assets/aurelia/verify.py --root .
~~~

Run nemisis_aurelia_walk to exercise the street connection, both doorways,
the workshop flank, two stairs in three lanes each way, and cover contacts.
