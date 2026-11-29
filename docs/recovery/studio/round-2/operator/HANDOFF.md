# A1 full-body field operator

The original A1 rig now carries the Nysa field suit. Its trouser and sleeve profiles follow the skeleton through the hips, elbows and knees. The artwork includes a sealed ceramic helmet and smoked wraparound visor, cheek vents, a supported field gauge, stamped breastplates, knitted collar, belted pouches, boot closures and a rear equipment pack. The suit shares the first-person gloves' packed twill normal and material family. [Front, rear and walking views](operator-turnaround.jpg) · [Helmet and posed shoulder detail](operator-details.jpg)

The first reimport exposed coincident shell surfaces at the crown and sleeve intersections through both shoulder caps. A continuous dome and fitted cap centres with mixed shoulder/spine weights resolved those defects. The final macro shows a slight notch along the outer cap edge. The subdued Dev Range light reduces fabric contrast. The existing A1 gallery shows the new art from two player-eye camera positions. The production multiplayer observer and first-person hands have their own asset identities. [Independent visual decision](../REVIEW.md) · [Raw Vulkan view](../../../../../../recovery/studio-round-2/showcase/both-trial/a1_operator_three_quarter.png)

## Assets and contract

| Metric | Previous | Integrated |
| --- | ---: | ---: |
| Visible batches | 30 | 7 |
| Imported visible vertices | 2,196 | 31,177 |
| Visible triangles | 1,148 | 26,918 |
| Deform joints / sockets | 17 / 8 | 17 / 8 |
| Authored clips / sampled channels | 3 / 153 | 3 / 153 |
| Cooked GLB bytes | 211,280 | 1,851,348 |

The original head, chest and pelvis guides plus collision capsule are present in the cook. The asset binding keeps them out of the visible draw. NovaCore imported 11 primitives including those four guides. Each of the seven visible batches is skinned, with at most two positive joint influences and maximum weight-sum error of 2.98 × 10⁻⁸. All inverse bind matrices, joint and socket rest transforms, action times and action sample values match the archived operator exactly. The locally reimported walk pose uses a 0.42 radian thigh rotation and 0.22 radian contralateral upper-arm rotation. [Rig, clip and mesh audit](contract.json) · [Native inspector](../../../../../build/r2-operator/native-v3.txt)

The canonical Blender source is SHA-256 `2eb179004c063564416287e02860d3e5a2711621da1ae851878051ab0875572c`. Two isolated generator sessions and a fresh export of the saved source produced the same GLB, SHA-256 `06af077d782d6f7c2fbc11a1de3507b12d2f9301bc2595c0177da1750d516cce`. Blender 5.1 can enumerate the UV-sphere head guide's oriented triangles in different orders. The final cook sorts only those oriented triplets. All visible vertex, index and material data match the accepted v3 trial. [Editable scene](../../../../../assets/source/blender/characters/chr_a1_stylized_operator_01.blend) · [Cook](../../../../../assets/export/gltf/characters/chr_a1_stylized_operator_01.glb) · [Generator](../../../../../tools/blender/a1_field_operator.py)

## Validation

The character and rigging checks compared all three exported poses, cleaned the candidate in a fresh GLB import and inspected shoulders in the actual authored walk. The camera and game-feel procedures compared the normal gallery position and close approach with the existing animation, view and movement contracts. The source and cook passed the project readiness scanner with Blender enabled, status `game_ready`, zero issues. Six targeted CTests covered movement replay, animation, skeletal animator, character binding, view and camera rig. [Readiness](../../../../../build/r2-operator/readiness.json) · [CTest log](../../../../../build/r2-operator/related-tests.log)

From Nemisis, two CPU threads suffice to generate an isolated source, GLB and metadata. The source contains the seven garment material meshes, armature, editable weights, three original actions and tools-only guides. The current ticket covers full-body gallery rendering and existing action deformation. Displayed skinning cost and pose-specific LODs for replacing a network actor are separate production gates.

```powershell
$blender = '../recovery/tools/blender-5.1.0-portable/blender-5.1.0-windows-x64/blender.exe'
& $blender -b -t 2 --factory-startup --disable-autoexec --python-exit-code 1 --python tools/blender/make_a1_prototype_pack.py -- --only operator --output-root build/r2-operator/reproduce
& ../Novacore-Engine/build/windows-vs2022-no-deps-ci/Debug/novacore_asset_inspect.exe build/r2-operator/reproduce/assets/export/gltf/characters/chr_a1_stylized_operator_01.glb
```
