"""Cook the Iris presentation variant from the ready weapon and its source sight.

All placements are authored in the existing weapon frame (metres, +Y up,
+Z forward). The clips animate rigid decorative leaves about local +X.
"""

import copy
import hashlib
import json
import math
import struct
import zlib
from pathlib import Path

from asset_readiness_check import gltf_node_local_matrix, mat4_multiply
from cook_project_fps_candidate import elements, require, values

SOURCE_SHA256 = "d98e2952191f34e64a13d38040227c937208da2ba73bc20fde0462a6ece5781e"
OPTIC = "Iris_Optic"
REAR_HINGE = "Iris_Rear_Hinge"
FRONT_HINGE = "Iris_Front_Hinge"
FOLD = "Iris_Fold"
UNFOLD = "Iris_Unfold"
ADS_SOCKET = "socket_ads_sight"

# The source optic points along +X and has its mounting shoe centred at
# local Z = -.005 m in the source scene. Rotate it onto the ready receiver.
OPTIC_SCALE = 0.95
OPTIC_PLACEMENT = [-0.00475, 0.1184, 0.11027]


def append_view(doc, binary, data):
    binary.extend(b"\0" * (-len(binary) % 4))
    view = len(doc["bufferViews"])
    doc["bufferViews"].append(
        {"buffer": 0, "byteOffset": len(binary), "byteLength": len(data)}
    )
    binary.extend(data)
    return view


def append_accessor(doc, binary, descriptor, data):
    view = append_view(doc, binary, data)
    index = len(doc["accessors"])
    doc["accessors"].append(dict(descriptor, bufferView=view))
    return index


def append_indices(doc, binary, descriptor, indices):
    item = {
        "type": "SCALAR",
        "componentType": descriptor["componentType"],
        "count": len(indices),
    }
    fmt = {5121: "B", 5123: "H", 5125: "I"}[item["componentType"]]
    return append_accessor(
        doc, binary, item, struct.pack(f"<{len(indices)}{fmt}", *indices)
    )


def append_node(doc, node, siblings):
    index = len(doc["nodes"])
    doc["nodes"].append(node)
    siblings.append(index)
    return index


def load_optic(asset_path):
    data = Path(asset_path).read_bytes()
    require(
        hashlib.sha256(data).hexdigest() == SOURCE_SHA256,
        "Iris sight source changed. Review the asset fit.",
    )
    size = struct.unpack_from("<I", data, 12)[0]
    return json.loads(data[20 : 20 + size]), data[28 + size :]


def add_optic_roughness(doc, binary):
    """Share one 16×16 tile of low-contrast surface grain across the optic."""

    def chunk(kind, contents):
        return (
            struct.pack(">I", len(contents))
            + kind
            + contents
            + struct.pack(">I", zlib.crc32(kind + contents))
        )

    size = 16
    rows = bytearray()
    for y in range(size):
        rows.append(0)  # PNG None filter.
        for x in range(size):
            grain = 247 + (3 * (x // 2) + 5 * y + (x ^ y)) % 9
            # G modulates roughness by 0.969–1.0; B leaves metallic unchanged.
            rows.extend((255, grain, 255))
    png = (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(rows, level=0))
        + chunk(b"IEND", b"")
    )
    image = len(doc["images"])
    doc["images"].append(
        {
            "name": "Iris_Roughness_Grain",
            "mimeType": "image/png",
            "bufferView": append_view(doc, binary, png),
        }
    )
    sampler = len(doc["samplers"])
    doc["samplers"].append(
        {"minFilter": 9987, "magFilter": 9729, "wrapS": 10497, "wrapT": 10497}
    )
    texture = len(doc["textures"])
    doc["textures"].append({"source": image, "sampler": sampler})
    return texture


def add_optic_uvs(doc, binary, position_accessor):
    # Oblique projection in source model metres keeps continuous grain on
    # bevels and across the principal sides without splitting vertices.
    positions = values(doc, binary, position_accessor)
    tile = 0.018
    uv = b"".join(
        struct.pack(
            "<2f", (0.8 * x + 0.6 * z) / tile, (0.3 * x + 0.866 * y - 0.4 * z) / tile
        )
        for x, y, z in positions
    )
    return append_accessor(
        doc,
        binary,
        {"type": "VEC2", "componentType": 5126, "count": len(positions)},
        uv,
    )


def add_optic(doc, binary, source, source_bin, roots):
    source_node = source["nodes"][source["scenes"][0]["nodes"][0]]

    def copy_accessor(index):
        item = {
            k: v
            for k, v in source["accessors"][index].items()
            if k not in ("bufferView", "byteOffset")
        }
        return append_accessor(
            doc, binary, item, b"".join(elements(source, source_bin, index))
        )

    roughness = add_optic_roughness(doc, binary)
    primitives = []
    for primitive in source["meshes"][source_node["mesh"]]["primitives"]:
        material = copy.deepcopy(source["materials"][primitive["material"]])
        # Two translucent slabs fill the entire viewing window. The game's
        # opaque presentation keeps the source hollow housing and red emitter.
        if material["name"] == "Glass":
            continue
        if material["name"] == "Reticle_Red":
            material["doubleSided"] = True
        material["pbrMetallicRoughness"]["metallicRoughnessTexture"] = {
            "index": roughness
        }
        material_index = len(doc["materials"])
        doc["materials"].append(material)
        attrs = {
            name: copy_accessor(index)
            for name, index in primitive["attributes"].items()
        }
        attrs["TEXCOORD_0"] = add_optic_uvs(doc, binary, attrs["POSITION"])
        primitives.append(
            {
                "attributes": attrs,
                "indices": copy_accessor(primitive["indices"]),
                "material": material_index,
                "mode": 4,
            }
        )

    mesh_index = len(doc["meshes"])
    doc["meshes"].append({"name": OPTIC, "primitives": primitives})
    mounted_source_node = {
        "name": "Iris_Optic_Geometry",
        "mesh": mesh_index,
        "translation": source_node["translation"],
    }
    placement = {
        "name": OPTIC,
        "translation": OPTIC_PLACEMENT.copy(),
        "rotation": [0, -math.sqrt(0.5), 0, math.sqrt(0.5)],
        "scale": [OPTIC_SCALE] * 3,
        "children": [],
    }
    append_node(doc, placement, roots)
    append_node(doc, mounted_source_node, placement["children"])
    return mat4_multiply(
        gltf_node_local_matrix(placement), gltf_node_local_matrix(mounted_source_node)
    )


def transform_point(matrix, point):
    return [sum(a * b for a, b in zip(row, (*point, 1))) for row in matrix[:3]]


def split_front_post(doc, binary, front_index, front_world):
    front_mesh = doc["meshes"][doc["nodes"][front_index]["mesh"]]
    (primitive,) = front_mesh["primitives"]
    position = values(doc, binary, primitive["attributes"]["POSITION"])
    world = [transform_point(front_world, point) for point in position]
    # This small detached island is the existing central post. The outer
    # shroud and all parts around it retain their original triangle ordering.
    post = {
        i
        for i, (x, y, z) in enumerate(world)
        if abs(x) < 0.0008 and y > 0.145 and 0.4233 < z < 0.425
    }
    descriptor = doc["accessors"][primitive["indices"]]
    fixed_indices, post_indices = [], []
    indices = [index for (index,) in values(doc, binary, primitive["indices"])]
    for offset in range(0, len(indices), 3):
        tri = indices[offset : offset + 3]
        count = sum(index in post for index in tri)
        require(count in (0, 3), "Iris post must remain a detached triangle island")
        (post_indices if count else fixed_indices).extend(tri)
    require(
        len(post) == 36 and len(post_indices) == 108,
        "Iris front-post source topology changed",
    )

    # Retain exact source elements, including the original shading normals,
    # while compacting the post into an independent indexed primitive.
    order = sorted(post)
    lookup = {source: embedded for embedded, source in enumerate(order)}
    attrs = {}
    for name, index in primitive["attributes"].items():
        rows = elements(doc, binary, index)
        item = {
            k: v
            for k, v in doc["accessors"][index].items()
            if k not in ("bufferView", "byteOffset", "min", "max")
        }
        item["count"] = len(order)
        if name == "POSITION":
            axes = list(zip(*(position[i] for i in order)))
            item.update(
                min=[min(axis) for axis in axes], max=[max(axis) for axis in axes]
            )
        attrs[name] = append_accessor(
            doc, binary, item, b"".join(rows[i] for i in order)
        )
    post_primitive = dict(
        primitive,
        attributes=attrs,
        indices=append_indices(
            doc, binary, descriptor, [lookup[i] for i in post_indices]
        ),
    )
    primitive["indices"] = append_indices(doc, binary, descriptor, fixed_indices)
    mesh_index = len(doc["meshes"])
    doc["meshes"].append({"name": "Iris_Front_Post", "primitives": [post_primitive]})
    return mesh_index


def add_hinge(doc, roots, name, child, child_world, pivot, folded_angle):
    hinge = {
        "name": name,
        "translation": pivot,
        "rotation": rotation_x(folded_angle),
        "children": [child],
    }
    local = [row.copy() for row in child_world]
    for i, point in enumerate(pivot):
        local[i][3] -= point
    node = doc["nodes"][child]
    for key in ("rotation", "scale", "translation"):
        node.pop(key, None)
    node["matrix"] = [local[row][col] for col in range(4) for row in range(4)]
    return append_node(doc, hinge, roots)


def rotation_x(angle):
    half_angle = math.radians(angle) / 2
    return [math.sin(half_angle), 0, 0, math.cos(half_angle)]


def append_fold_clips(doc, binary, hinges):
    duration = 0.32
    times = (0.0, 0.08, 0.16, 0.24, duration)
    time = append_accessor(
        doc,
        binary,
        {
            "type": "SCALAR",
            "componentType": 5126,
            "count": len(times),
            "min": [0.0],
            "max": [duration],
        },
        struct.pack("<5f", *times),
    )
    progress = (0.0, 0.15625, 0.5, 0.84375, 1.0)
    for name, key_progress in ((FOLD, progress), (UNFOLD, progress[::-1])):
        clip = {"name": name, "channels": [], "samplers": []}
        for node, angle in hinges:
            keys = b"".join(
                struct.pack("<4f", *rotation_x(angle * t)) for t in key_progress
            )
            output = append_accessor(
                doc,
                binary,
                {"type": "VEC4", "componentType": 5126, "count": len(times)},
                keys,
            )
            clip["channels"].append(
                {
                    "sampler": len(clip["samplers"]),
                    "target": {"node": node, "path": "rotation"},
                }
            )
            clip["samplers"].append(
                {"input": time, "output": output, "interpolation": "LINEAR"}
            )
        doc.setdefault("animations", []).append(clip)


def add_iris(doc, binary, asset_path):
    """Modify a separate parsed ready variant in place and return presentation metadata."""
    optic, optic_binary = load_optic(asset_path)
    # Keep credit with the derived GLB even outside the project catalog.
    doc["asset"].setdefault("extras", {})["iris"] = {
        **optic["asset"]["extras"],
        "changes": "Adapted in Nemisis, pane omitted, UVs and roughness grain added",
        "url": "https://vinish.dev/free-3d-models/ammo-scopes-and-attachments",
    }
    nodes = doc["nodes"]
    names = {node.get("name"): i for i, node in enumerate(nodes)}
    require(
        OPTIC not in names and len(names) == len(nodes),
        "Expected the original Ready weapon node set",
    )
    parents = {
        child: i for i, node in enumerate(nodes) for child in node.get("children", [])
    }

    def world(index):
        local = gltf_node_local_matrix(nodes[index])
        return (
            mat4_multiply(world(parents[index]), local) if index in parents else local
        )

    roots = doc["scenes"][doc.get("scene", 0)]["nodes"]
    marker = nodes[names[ADS_SOCKET]]
    require(
        names[ADS_SOCKET] in roots and "matrix" in marker,
        "Expected the original ADS marker",
    )
    rear, front = names["Sight_2"], names["wpn_project_rifle_m4a1_lod0"]
    rear_world, front_world = world(rear), world(front)
    post = split_front_post(doc, binary, front, front_world)
    nodes[parents[rear]]["children"].remove(rear)
    rear_angle, front_angle = -88, -82
    rear_hinge = add_hinge(
        doc, roots, REAR_HINGE, rear, rear_world, [0.0, 0.1307, 0.010], rear_angle
    )
    front_leaf = len(nodes)
    nodes.append({"name": "Iris_Front_Post", "mesh": post})
    front_hinge = add_hinge(
        doc,
        roots,
        FRONT_HINGE,
        front_leaf,
        front_world,
        [0.0, 0.1469, 0.42414],
        front_angle,
    )
    append_fold_clips(
        doc, binary, ((rear_hinge, rear_angle), (front_hinge, front_angle))
    )

    optic_world = add_optic(doc, binary, optic, optic_binary, roots)
    # Anchor the visual aim marker on the emitter. The eye line passes through
    # the open window just high enough to frame the fixed forward shroud
    # below the reticle in the first-person camera.
    reticle_center = transform_point(optic_world, [-0.0108, 0.048, 0.0])
    del marker["matrix"]
    marker["translation"] = reticle_center
    marker["rotation"] = rotation_x(-2.4)
    doc["buffers"][0]["byteLength"] = len(binary)
    return {
        "optic_node": OPTIC,
        "ads_socket": ADS_SOCKET,
        "default_sight_pose": "folded",
        "sight_fold_clips": [FOLD, UNFOLD],
        "source_sha256": SOURCE_SHA256,
    }
