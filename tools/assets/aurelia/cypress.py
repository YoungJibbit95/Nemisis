"""Cook the three original Italian cypress habits in ground-local coordinates."""

import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct
import sys

import numpy as np
from canopy import pack
from cipresso_geometry import SPECIES, geometry
from cipresso_surface import atlas
from cipresso_lods import levels
from cook import load_cooker, write_json
from vegetation_lods import SCRIPT, vegetation_paths, verify_variant


def document(payload):
    length = struct.unpack_from("<I", payload, 12)[0]
    return json.loads(payload[20:20+length]), bytearray(payload[28+length:])


def grounded(payload):
    # The architecture cook normally aligns the lowest vertex to the ground.
    # Bury the ends of the roots, including at the raised 18 mm gravel beds.
    from static_prop_lods import encode
    doc, binary = document(payload)
    prim = doc["meshes"][0]["primitives"][0]
    pos = doc["accessors"][prim["attributes"]["POSITION"]]
    pts = np.frombuffer(binary, "<f4", pos["count"] * 3,
                        doc["bufferViews"][pos["bufferView"]]["byteOffset"]).reshape(-1, 3)
    pts[:, 1] -= .065
    pos.update(min=pts.min(0).tolist(), max=pts.max(0).tolist())
    del pts
    return encode(doc, binary)


def attach(near, tiers):
    from static_prop_lods import encode
    doc, binary = document(near)
    p = doc["meshes"][0]["primitives"][0]
    a = doc["accessors"][p["indices"]]
    if a["componentType"] != 5123 or a["count"] != 3 * len(tiers):
        raise ValueError("Unexpected tangent split or degenerate cypress face")
    offset = doc["bufferViews"][a["bufferView"]]["byteOffset"]
    indices = np.frombuffer(bytes(binary), "<u2", a["count"], offset).reshape(-1, 3)
    levels = []
    counts = [len(indices)]
    for level in (1, 2):
        faces = indices[tiers >= level]
        levels.append(len(doc["accessors"]))
        counts.append(len(faces))
        binary.extend(bytes(-len(binary) % 4))
        doc["accessors"].append(dict(bufferView=len(doc["bufferViews"]), componentType=5123,
                                     count=faces.size, type="SCALAR"))
        doc["bufferViews"].append(dict(buffer=0, byteOffset=len(binary), byteLength=faces.nbytes,
                                       target=34963))
        binary.extend(faces.tobytes())
    p["extras"] = dict(novacoreIndexLods=levels)
    if any(n > limit for n, limit in zip(counts, (11016, 7992, 7056), strict=True)):
        raise ValueError(f"Cypress tier budget exceeded: {counts}")
    return encode(doc, binary), counts


def cook(tools, root):
    sys.path.insert(0, str(tools.resolve()))
    architecture = load_cooker(tools, "architecture")
    rows = []
    for style, plant in enumerate(SPECIES):
        name = "env_aur_" + plant
        vertices, faces, priority, groups = geometry(plant)
        tiers = levels(vertices, faces, priority, groups)
        raw, tris, dims, sizes = pack(
            architecture, name, atlas(style), vertices, faces,
            material_name="Cupressus sempervirens | " + plant, double_sided=True,
        )
        near, cooked = vegetation_paths(plant)
        (root / cooked).parent.mkdir(exist_ok=True, parents=True)
        data = grounded(raw)
        (root / near).write_bytes(data)
        meta = dict(id=name, source="tools/assets/aurelia/cypress.py", export=near.as_posix(),
                    category="environment", scale_meters=True, runtime_up_axis="Y",
                    gameplay_forward_axis="+Z", origin="base_center", dimensions_m=dims,
                    collision="visual_only", sockets=[], lods=[], triangles=tris, texture_sizes=sizes,
                    license="Original Nemisis artwork", sha256=sha256(data).hexdigest())
        write_json((root / near).with_suffix(".metadata.json"), meta)
        final, counts = attach(data, tiers)
        (root / cooked).write_bytes(final)
        desc = dict(meta, source=SCRIPT, export=cooked.as_posix(), near_export=near.as_posix(),
                    near_sha256=meta["sha256"], sha256=sha256(final).hexdigest(),
                    index_lod_triangles=counts, lods=[f"{name}_lod{i}" for i in range(3)])
        write_json((root / cooked).with_suffix(".metadata.json"), desc)
        verify_variant(plant, root/near, root/cooked)
        rows.append(dict(id=name, kind="mesh", source=SCRIPT, cooked=cooked.as_posix(),
                         streamable=True, priority=42, estimated_bytes=len(final),
                         tags=["environment", "aurelia", "original", "vegetation", "tree",
                               "cypress", "object:Trees", "category:Nature/Trees"]))
        print(plant, counts, dims, len(final), meta["sha256"])
    (root / "stage").mkdir(exist_ok=True)
    write_json(root / "stage/catalog-rows.json", rows)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tools-root", type=Path, required=True)
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    cook(args.tools_root, args.output_root)
