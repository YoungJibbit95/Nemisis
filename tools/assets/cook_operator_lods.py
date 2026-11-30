"""Author and consume index-only LODs for the Project observer.

Ordinary cooking reads checked-in offline results. Regeneration needs the C API
from meshoptimizer v0.25 (6daea4695c48338363b08022d2fb15deaef6ac09, MIT).
Build src/simplifier.cpp and src/allocator.cpp into a shared library exporting
meshopt_simplifyWithAttributes and meshopt_simplifyScale, then pass its path here.
"""

from __future__ import annotations

import argparse
from collections import Counter
import ctypes as c
import hashlib
import json
import math
from pathlib import Path
import struct
import zlib


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "assets/processed/normalized/project_assets/chr_project_male1.glb"
METADATA = ROOT / "assets/metadata/project_observer_index_lods.json"
PAYLOAD = ROOT / "assets/metadata/project_observer_index_lods.bin.zlib"
SIMPLIFIER = "meshoptimizer v0.25 (6daea4695c48338363b08022d2fb15deaef6ac09)"
COMPONENTS = {5121: "B", 5123: "H", 5125: "I", 5126: "f"}
WIDTH = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}


def unpack_accessor(doc, binary, index):
    accessor = doc["accessors"][index]
    view = doc["bufferViews"][accessor["bufferView"]]
    if view.get("buffer", 0) != 0 or "sparse" in accessor:
        raise ValueError("Observer accessors must use the primary binary buffer")
    components = WIDTH[accessor["type"]]
    decode = struct.Struct("<" + COMPONENTS[accessor["componentType"]] * components)
    start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    stride = view.get("byteStride", decode.size)
    return [decode.unpack_from(binary, start + i * stride) for i in range(accessor["count"])]


def open_glb(path):
    data = path.read_bytes()
    json_size = struct.unpack_from("<I", data, 12)[0]
    return json.loads(data[20:20 + json_size]), data[28 + json_size:]


def sha256_file(path):
    digest = hashlib.sha256()
    with path.open("rb") as input_file:
        for chunk in iter(lambda: input_file.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def simplify(library, source_indices, positions, normals, texcoords, joints, weights, fraction, error, options=0):
    count = len(positions)
    strongest = Counter()
    for ids, amounts in zip(joints, weights, strict=True):
        for joint, amount in zip(ids, amounts, strict=True):
            strongest[joint] += amount
    protected = [joint for joint, _ in strongest.most_common(16)]
    attributes = []
    for normal, uv, ids, amounts in zip(normals, texcoords, joints, weights, strict=True):
        values = Counter()
        for joint, amount in zip(ids, amounts, strict=True):
            values[joint] += amount
        attributes.extend((*normal, *uv, *(values.get(joint, 0.0) for joint in protected)))
    attribute_scales = [0.12] * 3 + [0.10] * 2 + [0.26] * len(protected)

    position_buffer = (c.c_float * (3 * count))(*(v for row in positions for v in row))
    attribute_buffer = (c.c_float * len(attributes))(*attributes)
    scale_buffer = (c.c_float * len(attribute_scales))(*attribute_scales)
    indices = (c.c_uint * len(source_indices))(*source_indices)
    output = (c.c_uint * len(source_indices))()
    actual = c.c_float()
    result_count = library.meshopt_simplifyWithAttributes(
        output, indices, len(indices), position_buffer, count, 12, attribute_buffer,
        4 * len(attribute_scales), scale_buffer, len(attribute_scales), None,
        max(3, int(len(indices) * fraction) // 3 * 3), error, options, c.byref(actual),
    )
    return list(output[:result_count]), actual.value, library.meshopt_simplifyScale(position_buffer, count, 12)


def regenerate(library_path, *, source=SOURCE, metadata=METADATA, payload_file=PAYLOAD,
               skinned_only=False, simplifier=SIMPLIFIER, options=0, targets=((0.38, 0.014), (0.13, 0.035))):
    library = c.CDLL(str(library_path.resolve()))
    library.meshopt_simplifyWithAttributes.restype = c.c_size_t
    library.meshopt_simplifyWithAttributes.argtypes = [
        c.POINTER(c.c_uint), c.POINTER(c.c_uint), c.c_size_t, c.POINTER(c.c_float), c.c_size_t, c.c_size_t,
        c.POINTER(c.c_float), c.c_size_t, c.POINTER(c.c_float), c.c_size_t, c.c_void_p,
        c.c_size_t, c.c_float, c.c_uint, c.POINTER(c.c_float),
    ]
    library.meshopt_simplifyScale.restype = c.c_float
    library.meshopt_simplifyScale.argtypes = [c.POINTER(c.c_float), c.c_size_t, c.c_size_t]
    doc, binary = open_glb(source)
    payload = bytearray()
    records = []
    for mesh_index, mesh in enumerate(doc["meshes"]):
        for primitive_index, primitive in enumerate(mesh["primitives"]):
            attrs = primitive["attributes"]
            if skinned_only and "JOINTS_0" not in attrs:
                continue
            original = [row[0] for row in unpack_accessor(doc, binary, primitive["indices"])]
            position, normals, uv, joints, weights = [unpack_accessor(doc, binary, attrs[field]) for field in
                ("POSITION", "NORMAL", "TEXCOORD_0", "JOINTS_0", "WEIGHTS_0")]
            material = doc["materials"][primitive["material"]]["name"]
            levels = []
            previous_count = len(original)
            for fraction, error_limit in targets:
                simplified, error, extent = simplify(library, original, position, normals, uv, joints, weights,
                                                     fraction, error_limit, options)
                if not 0 < len(simplified) < previous_count:
                    break
                packed = struct.pack(f"<{len(simplified)}H", *simplified)
                levels.append({"offset": len(payload), "indices": len(simplified), "weighted_error": round(error, 7),
                               "max_weighted_error": error_limit, "bind_extent": round(extent, 7)})
                payload.extend(packed)
                previous_count = len(simplified)
            records.append({"mesh": mesh_index, "primitive": primitive_index, "material": material,
                            "vertices": len(position), "original_indices": len(original), "levels": levels})
            print(material, len(original), [level["indices"] for level in levels])
    compressed = zlib.compress(payload, 9)
    payload_file.write_bytes(compressed)
    metadata.write_text(json.dumps({"source_sha256": sha256_file(source),
        "payload_sha256": hashlib.sha256(compressed).hexdigest(), "simplifier": simplifier, "primitives": records},
        indent=2) + "\n", encoding="utf-8")


def append_observer_lods(doc, binary, source=SOURCE, metadata_file=METADATA, payload_file=PAYLOAD):
    """Append accessory accessors for the original rig and source drawing materials."""
    metadata = json.loads(metadata_file.read_text(encoding="utf-8"))
    if sha256_file(source) != metadata["source_sha256"]:
        raise ValueError("Observer source changed; regenerate its index LODs against the new bind mesh")
    compressed = payload_file.read_bytes()
    if hashlib.sha256(compressed).hexdigest() != metadata["payload_sha256"]:
        raise ValueError("Observer index LOD payload checksum mismatch")
    payload = zlib.decompress(compressed)
    for entry in metadata["primitives"]:
        primitive = doc["meshes"][entry["mesh"]]["primitives"][entry["primitive"]]
        count = doc["accessors"][primitive["attributes"]["POSITION"]]["count"]
        index_count = doc["accessors"][primitive["indices"]]["count"]
        material = doc["materials"][primitive["material"]]["name"]
        if (count, index_count, material) != (entry["vertices"], entry["original_indices"], entry["material"]):
            raise ValueError("Observer index LODs no longer match the cooked primitive")
        levels = []
        for level in entry["levels"]:
            reduced = level["indices"]
            offset = level["offset"]
            packed = payload[offset:offset + reduced * 2]
            if not 0 < reduced < index_count or reduced % 3 or len(packed) != reduced * 2 or any(
                    value >= count for (value,) in struct.iter_unpack("<H", packed)):
                raise ValueError("Invalid observer index LOD stream")
            binary.extend(b"\0" * (-len(binary) % 4))
            view = len(doc["bufferViews"])
            doc["bufferViews"].append({"buffer": 0, "byteOffset": len(binary), "byteLength": len(packed), "target": 34963})
            binary.extend(packed)
            levels.append(len(doc["accessors"]))
            doc["accessors"].append({"bufferView": view, "componentType": 5123, "count": reduced, "type": "SCALAR"})
            index_count = reduced
        if levels:
            primitive.setdefault("extras", {})["novacoreIndexLods"] = levels


def validate_silhouette(cooked):
    """Compare the cooked bind-mesh silhouette at the upper size of each tier."""
    from PIL import Image, ImageChops, ImageDraw

    doc, binary = open_glb(cooked)
    source_doc, source_binary = open_glb(SOURCE)
    geometry = []
    for mesh, original_mesh in zip(doc["meshes"], source_doc["meshes"], strict=True):
        for primitive, original in zip(mesh["primitives"], original_mesh["primitives"], strict=True):
            if primitive["material"] != original["material"]:
                raise ValueError("Observer cook changed material partitioning")
            pos = unpack_accessor(doc, binary, primitive["attributes"]["POSITION"])
            indexes = unpack_accessor(doc, binary, primitive["indices"])
            if indexes != unpack_accessor(source_doc, source_binary, original["indices"]):
                raise ValueError("Observer cook changed near geometry")
            lods = primitive["extras"]["novacoreIndexLods"]
            geometry.append((pos, [indexes, *(unpack_accessor(doc, binary, lod) for lod in lods)]))

    all_positions = [p for positions, _ in geometry for p in positions]
    min_y = min(p[1] for p in all_positions)
    max_y = max(p[1] for p in all_positions)
    center_x = (min(p[0] for p in all_positions) + max(p[0] for p in all_positions)) * 0.5
    center_z = (min(p[2] for p in all_positions) + max(p[2] for p in all_positions)) * 0.5
    result = {}
    for level, height in ((1, 164), (2, 79)):
        scale = height / (max_y - min_y)
        areas = []
        for degrees in range(0, 360, 45):
            angle = math.radians(degrees)
            sine, cosine = math.sin(angle), math.cos(angle)
            masks = [Image.new("1", (height * 2 + 8, height + 8)) for _ in range(2)]
            draws = [ImageDraw.Draw(mask) for mask in masks]
            for positions, indices in geometry:
                points = [(height + 4 + ((x - center_x) * cosine + (z - center_z) * sine) * scale,
                           4 + (max_y - y) * scale) for x, y, z in positions]
                for draw, tier in zip(draws, (0, level), strict=True):
                    triangles = indices[tier]
                    for i in range(0, len(triangles), 3):
                        draw.polygon([points[triangles[i + j][0]] for j in range(3)], fill=1)
            overlap = ImageChops.logical_and(*masks).histogram()[255]
            union = ImageChops.logical_or(*masks).histogram()[255]
            areas.append(overlap / union)
        result[str(level)] = {"height_pixels": height, "views": len(areas), "minimum_iou": round(min(areas), 5),
                              "mean_iou": round(sum(areas) / len(areas), 5)}
    print(json.dumps(result, indent=2))
    if min(level["minimum_iou"] for level in result.values()) < 0.95:
        raise ValueError("Observer LOD silhouette coverage fell below 95 percent intersection over union")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--meshoptimizer-library", type=Path)
    action.add_argument("--validate-silhouette", type=Path, help="Optional Pillow check against a cooked observer_ready.glb")
    arguments = parser.parse_args()
    if arguments.meshoptimizer_library:
        regenerate(arguments.meshoptimizer_library)
    else:
        validate_silhouette(arguments.validate_silhouette)
