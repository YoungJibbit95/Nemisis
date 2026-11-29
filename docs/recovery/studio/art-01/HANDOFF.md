# ART-01 · Nysa field cryobank

**Playable ART-02 acceptance.** The deployed three-tier asset passed a 96-frame 640 × 360 Vulkan approach at 74° vertical FOV. Peak camera speed was 7.08 m/s, within the configured 7.4 m/s sprint speed. Every frame's backend world index savings matched the tier predicted by pixel coverage. The far tier saved 45,540 indices, medium saved 36,222 and near drew all 51,744. Frames 892/893 and 928/929 straddle the two changes. Drawer faces and the side panel remained visible at both boundaries. All four new 1280 × 720 close views at frames 781 and 846 matched the independently approved day/night images byte-for-byte in RGB. [Vulkan approach](playable-lod.jpg) · [Measured transitions and binary identity](playable-lod.json) · [Repeat the instrumented capture from the shared workspace](../../../../../recovery/studio-source-audit-20261127/art-02/check_route.py)

An original three-cell specimen vault replaces the visual blockout at the existing northwest Nysa sample freezer. The three insulated transfer drawers, amber release bail, temperature display and rear heat exchanger identify the unit at laboratory scale. The display and labels are static printed artwork. The brief and placement envelope came from the existing `sample_freezer` in `tools/assets/lore_maps/nysa_labs.py`.

**Current release (ART-03).** The editable source faces Blender −Y and the cooked facade faces game +Z. The Nysa placement carries its own 180° yaw. The canonical GLB SHA-256 is `25cc1da1cf1b23536defeefeb56004902ee74e1a8d97ef7206b8c6c55294d7a1`. The earlier milestone hashes below identify the preceding art reviews. [Canonical reimport](canonical-three-quarter.jpg)

![Reimported Nysa vault in three-quarter view](three-quarter.jpg)

[Front](front.jpg) · [Side](side.jpg) · [Rear](rear.jpg) · [Two bays at 1.65 m eye height](paired.jpg) · [Runtime triangle wireframe](wire.jpg) · [Reimport measurements](reimport.json)

## Original near-mesh sign-off

The table describes the ART-01 close-up review. ART-02 below supersedes the deployed file and retains every original vertex, triangle, material and image byte in the near tier.

| Item | Measured result |
| --- | --- |
| Editable source | [Blender source](../../../../assets/source/blender/environments/env_nysa_sample_vault_01.blend), 1,561,550 bytes. SHA-256 `8c69c420c6dabf55d5d7206904e8d91e9432f8c681d67ee742f3ed28a74c7cb7`. Named components retain bevels and packed local graphics. |
| Native asset | [Current cooked GLB](../../../../assets/generated/studio/env_nysa_sample_vault_01.glb) and [metadata](../../../../assets/generated/studio/env_nysa_sample_vault_01.metadata.json). Stable ID `env_nysa_sample_vault_01`. |
| Initial artifact identity | SHA-256 `a2d10608adb40861019aae900d2399583d7c1438a333ebbe6b713fa83f5fee10` matched the original near-only GLB, independent repeat cook and staged Vulkan copy at the ART-01 milestone. |
| Geometry | One mesh, one primitive, one material, 17,248 triangles and 44,347 split vertices. Position, normal, tangent, UV0 and index streams together use 2,232,144 bytes in the GLB. The coordinate and tangent attributes are finite. Normal lengths range from 0.99999994 to 1.0000001. |
| Textures | Three embedded 1024² PNGs. sRGB color, linear packed metal/roughness and tangent-space normal. Compressed payloads total 1,390,731 bytes. Three uncompressed RGBA8 textures would require 12 MiB for their base levels or about 16 MiB with complete mip chains. Actual driver residency requires a device measurement. |
| Initial LOD and file size | One near tier, GLB size 3,624,812 bytes. The adjacent-bay preview instances the same imported mesh. |
| Coordinates and collision | Floor-centred, glTF +Y up, front towards −Z. Blender reimport measured 1.9000001 m wide, 1.0000000 m deep and 2.5000000 m high. At a 1.90 m snap interval the measured width discrepancy is under 0.000001 m. The original cover envelope remains the collision reference. |

## Reproduction

Use Blender 5.1.0 (`adfe2921d5f3`) and host Python with NumPy and Pillow. Original atlas artwork is drawn locally from deterministic functions. The recipe bakes evaluated geometry into one material, triangulates before tangent calculation, and rounds bevel-interpolated UVs to 1/64 of an atlas texel. Two separate output roots produced the same GLB.

From the Nemisis repository:

```powershell
$blender = (Get-ChildItem ../recovery/tools -Filter blender.exe -Recurse | Select-Object -First 1).FullName
$atlas = 'build/studio-art-01/atlas'
python tools/blender/nysa_vault_surfaces.py $atlas
& $blender -t 1 --background --factory-startup --disable-autoexec --python-exit-code 1 --python tools/blender/make_nysa_sample_vault.py -- --textures $atlas --output-root build/studio-art-01/repeat
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python tools/blender/review_nysa_sample_vault.py -- assets/generated/studio/env_nysa_sample_vault_01.glb build/studio-art-01/review
Get-FileHash assets/generated/studio/env_nysa_sample_vault_01.glb,build/studio-art-01/repeat/assets/generated/studio/env_nysa_sample_vault_01.glb
```

[Procedural atlas](../../../../tools/blender/nysa_vault_surfaces.py) · [Blender authoring and cook](../../../../tools/blender/make_nysa_sample_vault.py) · [Fresh-scene reimport and camera setup](../../../../tools/blender/review_nysa_sample_vault.py)

## Review and remaining scope

The artist inspected the exported front, side, rear, three-quarter, eye-height pair and wireframe. The revision exposes previously buried side louvres, connects the rear return lines, adds a crown grille and reduces bevel tessellation from 24,312 to 17,248 triangles. Large panel labels and drawer indices read at close range. Screen microtype falls below legibility at distance.

A numerical pass found 48 triangles with cross-product magnitude below 1e−12 m² and 152 triangles with near-zero UV area at the same numeric threshold in UV space. These are recorded refinements for a geometry/LOD pass. The approved comparison artifact retains the digest above. WORLD-02 owns separate native import, spatial, Vulkan and independent visual acceptance on the actual placed bay.

## ART-02 · Distance-dependent index streams

The ART-02 GLB was **3,668,572 bytes**, SHA-256 `e5d4d86b07fb50ad35a336c9789f35ac827b85f45270842b6527af90f72c49ce`. Two unsigned-16 scalar index accessors are registered through `primitive.extras.novacoreIndexLods`. The full 3,622,876-byte original binary chunk remains the candidate's identical prefix. After removing the two added views/accessors and the extra list, the original document compares equal, including its material bindings and node transforms.

SHA-256 matched across the canonical asset, isolated full Blender recook and staged `build/playtest-vulkan` copy. A mismatch test supplied the already-tiered file as a near input and verified rejection before any destination bytes changed.

| Geometry tier | Triangles | Native indices | Reduction vs near | Worst silhouette IoU over eight views |
| --- | ---: | ---: | ---: | ---: |
| Near | 17,248 | 51,744 | — | Reference |
| Medium | 5,174 | 15,522 | 70.0% | 0.999461 at 165 px |
| Far | 2,068 | 6,204 | 88.0% | 0.993967 at 80 px |

The extra 43,760 file bytes include index data and glTF structure. NovaCore uploads these two streams as 32-bit indices, or 86,904 payload bytes before GPU allocation alignment. Both tiers reuse the original 44,347 vertices and three 1024² textures. Actual device time, memory residency and presentation timing depend on placement and workload.

![Near/medium and medium/far textured comparisons](tier-comparison.jpg)

Eight supersampled mask comparisons per tier used the production index accessors. Twelve CPU Cycles captures compared front, oblique and rear at both transitions under identical lighting. The viewport-scale panels, control spine and exchanger remain recognizable. Crop mean absolute RGB differences ranged from 1.18 to 2.15 on an 8-bit scale; JPEG compression and sampling noise contribute. The GPU station and player-route checks are separate. [Silhouette and preservation results](lod-validation.json) · [Textured crop measurements](atlas-comparison.json)

The original source geometry and editable Blender file are unchanged. The [source-bound index recipe](../../../../assets/source/blender/environments/env_nysa_sample_vault_01.indices.zlib) is 37,003 bytes, SHA-256 `1e1badc6647ec679ea203be9956e2eb995f4847ece802f255eb7f12be75a9d23`. Normal background cooks append the validated recipe using Python's standard library. An independent full Blender cook reproduced the delivered GLB byte for byte. The independent MinGW consumer and MSVC `novacore_asset_inspect` both loaded the actual game asset and reported one primitive, 51,744 near indices, 15,522 medium indices and 6,204 far indices.

To regenerate the recipe after changing the model, first export the revised reference with `--near-only` into a new output root. Run the following from Nemisis with the reference path in `$near` and a fresh scratch directory. This invokes the already installed meshoptimizer 1.1 C API (vcpkg 1.1.1) for attribute-aware, permissive simplification with normal and UV weights. A changed near hash causes normal cooking to fail until a matching recipe is reviewed.

```powershell
$scratch = 'build/studio-art-02-authoring'
New-Item -ItemType Directory -Force $scratch | Out-Null
$lib = 'build/windows-ninja-vcpkg-debug/vcpkg_installed/x64-windows/bin/meshoptimizer.dll'
python tools/blender/nysa_vault_lods.py $near "$scratch/candidate.glb" --recipe "$scratch/candidate.indices.zlib" --generate-with $lib --evidence $scratch
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python tools/blender/review_nysa_sample_vault.py -- "$scratch/candidate.glb" "$scratch/mid" --index-tier 1 --pixel-height 165 --views front three-quarter rear
& ../Novacore-Engine/build/windows-vs2022-no-deps-ci/Debug/novacore_asset_inspect.exe "$scratch/candidate.glb"
```

The importer, static upload, swapchain world submission and shadow submission support the same source-attached tiers. The Nysa renderer supplies the physical height of 2.50 m on this vault instance; zero-height props keep their previous submission behavior. The existing engine switches world tiers at projected heights of 165 and 80 px, with independent shadow thresholds of 240 and 115 px.

## ART-03 · Canonical forward

Readiness flagged the original asset-local −Z facade. The editable asset now has the drawers on Blender −Y with applied object transforms. The GLB keeps the original mesh space and applies the exact unit quaternion `[0, 1, 0, 0]` on the mesh node. Relative to ART-02, this rotation is the sole glTF document change. All 3,666,328 bytes of its binary chunk compare equal, including the base streams, both LOD accessors and all images. The asset and its independent recooks are 3,668,592 bytes. A SHA-256 check of the staged Vulkan asset matched the canonical release.

| Evidence | ART-03 result |
| --- | --- |
| Editable source | 1,560,131 bytes, SHA-256 `82ab5f3c8f3c8ab3c3a63e1a73c221466783b9df41ca6af41e218d58e4682fa9` |
| Near-only input | SHA-256 `dab4a4f5d493bf66a89a80a8f2b4716fd09ea676f842d7ee05e5550130e88bc5` |
| Source-bound recipe | 37,004 bytes, SHA-256 `53a04b6ffcf2d6bd8734c6c270ece53a669d070e653b4078e7adcf76807856bc`. The two index arrays are identical to ART-02. The recipe header binds them to the coordinate-correct near input. |
| Native landmark probe | After real `loadGltfMeshData`, the four first-drawer print vertices lie at Z +0.4468 m with normal Z +1. The rear service label lies at Z −0.459 m with normal Z −1. Restoring the single Nysa placement yaw gives zero maximum component difference over all 44,347 positions and their normals relative to ART-02. All three imported index arrays are equal. |
| Scan and recook | Focused Blender-source and GLB readiness returned `game_ready` with zero issues. Full-catalog before/after results changed only on this ID. Two isolated full cooks and a third default-recipe cook produced identical GLBs. |
| Offline review | The canonical GLB was reimported and rendered with the same physical three-quarter view and lights in canonical coordinates. The drawer faces, labels, side rails and exchanger crown match the approved view; mean absolute RGB difference is 1.026/255 including Cycles sampling and JPEG. |

The pre-correction artifacts and native landmark oracle are retained locally in `build/studio-art-03`. [Canonical reimport image](canonical-three-quarter.jpg)

The final Vulkan release repeated both tier boundaries on the same 96-frame route. The independent reviewer counted 17/15 changed pixels in the two daylight close views and 7/9 at night, each out of 921,600 and inside the cabinet outline. The matched views retain the three drawer gaskets, side panel, and instrument column. A fresh Blender map import and a separate map recook also passed with the canonical model and the authored 180° site yaw. [Final device report](canonical-lod.json) · [Final approach frames](canonical-lod.jpg) · [Independent sign-off](../VISUAL-REVIEW.md)
