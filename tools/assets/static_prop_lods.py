"""Build source-bound index LODs for a batched rigid prop without changing its near mesh.

Ordinary cooks use a source-bound index recipe. Authoring a new recipe requires
the local meshoptimizer 1.1 C API. Validation compares the original streams and
renders silhouette masks from the candidate's actual index accessors.
"""

import argparse
import ctypes as c
import hashlib
import json
import math
from pathlib import Path
import struct
import tempfile
import zlib

from cook_operator_lods import open_glb, unpack_accessor

LEVELS = ((.30, .005), (.12, .010))

def static_primitive(doc, mesh_index=None):
    """The recipe is scoped to one indexed, rigid triangle batch."""
    if (mesh_index is None and len(doc["meshes"]) != 1) or len(doc["meshes"][mesh_index or 0]["primitives"]) != 1:
        raise ValueError("Expected a single batched mesh with one material primitive")
    primitive = doc["meshes"][mesh_index or 0]["primitives"][0]
    if doc.get("skins") or doc.get("animations") or primitive.get("targets"):
        raise ValueError("Deforming assets require silhouette and pose validation")
    if primitive.get("mode", 4) != 4 or "indices" not in primitive:
        raise ValueError("Expected indexed triangles")
    return primitive


def encode(doc, binary):
    doc["buffers"][0]["byteLength"] = len(binary)
    header = json.dumps(doc, separators=(",", ":")).encode()
    header += b" " * (-len(header) % 4)
    binary += b"\0" * (-len(binary) % 4)
    return (struct.pack("<4sIIII", b"glTF", 2, 28+len(header)+len(binary), len(header), 0x4e4f534a)
            + header + struct.pack("<II", len(binary), 0x004e4942) + binary)


def generate(source, recipe, library, levels=LEVELS, mesh_index=None):
    import numpy as np
    doc, data = open_glb(source)
    primitive = static_primitive(doc,mesh_index)
    attrs = primitive["attributes"]
    positions, normals, uv = [np.array(unpack_accessor(doc, data, attrs[key]), dtype="<f4")
                              for key in ("POSITION", "NORMAL", "TEXCOORD_0")]
    if len(positions) > 65536:
        raise ValueError("Static prop recipes support up to 65,536 near vertices")
    indices = np.array(unpack_accessor(doc, data, primitive["indices"]),dtype="<u4").ravel()
    attributes = np.column_stack((normals, uv)).astype("<f4")
    weights = np.array([.06,.06,.06,.20,.20],dtype="<f4")
    lib = c.CDLL(str(library.resolve()))
    simplify = lib.meshopt_simplifyWithAttributes
    ptr, size = c.c_void_p, c.c_size_t
    simplify.restype = size
    simplify.argtypes = [ptr,ptr,size,ptr,size,size,ptr,size,ptr,size,ptr,size,
                         c.c_float,c.c_uint,c.POINTER(c.c_float)]
    streams = []
    if (len(levels) != 2 or not 0 < levels[1][0] < levels[0][0] < 1
            or any(not math.isfinite(error) or error < 0 for _, error in levels)):
        raise ValueError("Expected decreasing medium and far fractions with finite nonnegative errors")
    for fraction, error_limit in levels:
        result = np.empty_like(indices)
        error = c.c_float()
        # The atlas has splits at adjacent planes. Measure normal/UV costs
        # during permissive seam collapse and retain the original vertex buffer.
        count = simplify(result.ctypes.data,indices.ctypes.data,len(indices),positions.ctypes.data,
                         len(positions),12,attributes.ctypes.data,20,weights.ctypes.data,5,None,
                         3*int(len(indices)*fraction/3),error_limit,1 << 5,c.byref(error))
        print(f"{count//3} triangles, reported relative error {error.value:.6f}")
        streams.append(result[:count].astype("<u2").tobytes())
    payload = (hashlib.sha256(source.read_bytes()).digest()
               + struct.pack("<II",*(len(stream)//2 for stream in streams)) + b"".join(streams))
    recipe.write_bytes(zlib.compress(payload,9))


def attach(source, destination, recipe, mesh_index=None):
    payload = zlib.decompress(recipe.read_bytes())
    if len(payload)<40 or hashlib.sha256(source.read_bytes()).digest()!=payload[:32]:
        raise ValueError("Index recipe does not match this near mesh; regenerate and review both tiers")
    counts = struct.unpack_from("<II",payload,32)
    doc, data = open_glb(source)
    data = bytearray(data)
    primitive = static_primitive(doc,mesh_index)
    if "novacoreIndexLods" in primitive.get("extras", {}):
        raise ValueError("Expected a near-only input")
    previous = doc["accessors"][primitive["indices"]]["count"]
    vertices = doc["accessors"][primitive["attributes"]["POSITION"]]["count"]
    cursor = 40
    levels = []
    for count in counts:
        indices = payload[cursor:cursor+2*count]
        if (not 0<count<previous or count%3 or len(indices)!=2*count
                or any(index>=vertices for index, in struct.iter_unpack("<H",indices))):
            raise ValueError("Invalid static prop index recipe")
        data.extend(b"\0" * (-len(data)%4))
        view = len(doc["bufferViews"])
        doc["bufferViews"].append({"buffer":0,"byteOffset":len(data),"byteLength":len(indices),"target":34963})
        data.extend(indices)
        levels.append(len(doc["accessors"]))
        doc["accessors"].append({"bufferView":view,"componentType":5123,"count":count,"type":"SCALAR"})
        cursor += len(indices)
        previous = count
    if cursor!=len(payload):
        raise ValueError("Unexpected trailing indices")
    primitive.setdefault("extras",{})["novacoreIndexLods"] = levels
    destination.write_bytes(encode(doc,data))
    return [count//3 for count in counts]


def validate(source, candidate, evidence):
    from PIL import Image, ImageChops, ImageDraw
    import numpy as np
    near_doc, near_data = open_glb(source)
    doc, data = open_glb(candidate)
    primitive = static_primitive(doc)
    levels = primitive["extras"]["novacoreIndexLods"]
    first_accessor = len(near_doc["accessors"])
    first_view = len(near_doc["bufferViews"])
    if levels != [first_accessor, first_accessor + 1]:
        raise ValueError("Both LOD levels must reference the appended index accessors")
    previous = near_doc["accessors"][primitive["indices"]]["count"]
    end = len(near_data)
    vertices = near_doc["accessors"][primitive["attributes"]["POSITION"]]["count"]
    for tier, level in enumerate(levels):
        accessor = doc["accessors"][level]
        count = accessor["count"]
        expected_view = first_view + tier
        if (accessor != {"bufferView": expected_view, "componentType": 5123, "count": count, "type": "SCALAR"}
                or not 0 < count < previous or count % 3):
            raise ValueError("Expected a smaller appended triangle index accessor for each level")
        offset = (end + 3) & ~3
        view = doc["bufferViews"][expected_view]
        if view != {"buffer": 0, "byteOffset": offset, "byteLength": count * 2, "target": 34963}:
            raise ValueError("Invalid appended triangle index buffer view")
        end = offset + count * 2
        if end > len(data) or any(i >= vertices for i, in struct.iter_unpack("<H", data[offset:end])):
            raise ValueError("LOD index stream exceeds buffer or near vertex bounds")
        previous = count
    # Strip only additive structure in a copy before checking all original
    # accessor descriptions, material bindings, images, nodes and scene data.
    import copy
    base = copy.deepcopy(doc)
    del base["meshes"][0]["primitives"][0]["extras"]["novacoreIndexLods"]
    if ("extras" not in near_doc["meshes"][0]["primitives"][0]
            and not base["meshes"][0]["primitives"][0]["extras"]):
        del base["meshes"][0]["primitives"][0]["extras"]
    del base["accessors"][-2:],base["bufferViews"][-2:]
    base["buffers"][0]["byteLength"] = near_doc["buffers"][0]["byteLength"]
    if base!=near_doc or data[:len(near_data)]!=near_data:
        raise ValueError("Near structure or bytes changed")
    # Measure the actual cooked silhouette, including an authored node rotation.
    # Translation drops out when centering each projected view.
    mesh_nodes = [i for i, node in enumerate(doc["nodes"]) if "mesh" in node]
    roots = doc["scenes"][doc.get("scene", 0)]["nodes"]
    if (len(mesh_nodes) != 1 or mesh_nodes[0] not in roots
            or any(mesh_nodes[0] in node.get("children", ()) for node in doc["nodes"])):
        raise ValueError("Bake the static batch to one root mesh before silhouette review")
    node = doc["nodes"][mesh_nodes[0]]
    if node["mesh"] != 0:
        raise ValueError("Expected mesh 0 for the single rigid batch")
    positions = np.asarray(unpack_accessor(doc,data,primitive["attributes"]["POSITION"]),dtype=np.float64)
    if "matrix" in node:
        transform = np.asarray(node["matrix"]).reshape((4,4), order="F")
        positions = positions @ transform[:3,:3].T
    else:
        xyzw = np.asarray(node.get("rotation", [0,0,0,1]), dtype=np.float64)
        xyz, w = xyzw[:3], xyzw[3]
        positions *= node.get("scale", [1,1,1])
        cross = 2 * np.cross(xyz, positions)
        positions += w * cross + np.cross(xyz, cross)
    if not np.isfinite(positions).all() or np.ptp(positions[:,1]) <= 0:
        raise ValueError("Non-finite or zero-height geometry")
    tiers = [[idx for idx, in unpack_accessor(doc,data,a)] for a in [primitive["indices"],*levels]]
    evidence.mkdir(parents=True,exist_ok=True)
    report = {"near_sha256":hashlib.sha256(source.read_bytes()).hexdigest(),
              "candidate_sha256":hashlib.sha256(candidate.read_bytes()).hexdigest(),
              "preserved_bin_prefix_bytes":len(near_data),"triangles":[len(t)//3 for t in tiers],"tiers":[]}
    for tier, pixels in ((1,165),(2,80)):
        ious = []
        for degrees in range(0,360,45):
            a = math.radians(degrees)
            scale = pixels / np.ptp(positions[:,1])
            projected = positions[:,0]*math.cos(a) + positions[:,2]*math.sin(a)
            width = int(math.ceil(np.ptp(projected)*scale)) + 8
            # Supersample masks so edge rounding does not conceal a small hole.
            points = list(zip(4*(4+(projected-projected.min())*scale),
                              4*(4+(positions[:,1].max()-positions[:,1])*scale)))
            masks = []
            for indices in (tiers[0],tiers[tier]):
                im = Image.new("1",(4*width,4*(pixels+8)))
                draw = ImageDraw.Draw(im)
                for i in range(0,len(indices),3):
                    draw.polygon([points[j] for j in indices[i:i+3]],fill=1)
                masks.append(im)
            inter = ImageChops.logical_and(*masks).histogram()[255]
            union = ImageChops.logical_or(*masks).histogram()[255]
            ious.append(round(inter/union,6))
        report["tiers"].append({"projected_height_px":pixels,"yaw_step_degrees":45,
                                "silhouette_iou":ious,"minimum_iou":min(ious)})
        if min(ious)<.99:
            raise ValueError(f"Silhouette IoU below .99: {ious}")
    (evidence/"lod-validation.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report))


def main(default_recipe=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path,help="Accepted near-only GLB")
    parser.add_argument("candidate",type=Path,help="New candidate output path")
    parser.add_argument("--recipe",type=Path,default=default_recipe,required=default_recipe is None)
    parser.add_argument("--generate-with",type=Path,help="Regenerate the recipe with a local meshoptimizer 1.1 library")
    parser.add_argument("--evidence",type=Path,required=True)
    args = parser.parse_args()
    if len({p.resolve() for p in (args.source, args.candidate, args.recipe)}) != 3:
        parser.error("Use separate paths for the near asset, LOD asset and recipe")
    args.candidate.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.candidate.parent) as scratch:
        candidate = Path(scratch) / "candidate.glb"
        recipe = args.recipe
        if args.generate_with:
            recipe = Path(scratch) / "candidate.indices.zlib"
            generate(args.source, recipe, args.generate_with)
        attach(args.source, candidate, recipe)
        validate(args.source, candidate, args.evidence)
        if args.generate_with:
            args.recipe.write_bytes(recipe.read_bytes())
        candidate.replace(args.candidate)


if __name__ == "__main__":
    main()
