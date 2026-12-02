"""Bake the service finish and OpenGL tangent normals for the first-person rifle."""

import io
import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from asset_readiness_check import gltf_node_local_matrix
from cook_project_fps_candidate import values


def clipped_face(face, axis, bound, above):
    """Clip UV/world vertices together so a painted edge crosses triangles continuously."""
    clipped = []
    for a, b in zip(face, face[1:] + face[:1]):
        a_in, b_in = (a[axis] >= bound) == above, (b[axis] >= bound) == above
        if a_in:
            clipped.append(a)
        if a_in != b_in:
            clipped.append(a + (b - a) * ((bound - a[axis]) / (b[axis] - a[axis])))
    return clipped


def service_coating(doc, body, base):
    """Paint the existing UV islands so splits and LODs share the same finish."""
    height, width = base.shape[:2]
    # Graphite furniture, satin titanium receiver enamel and anodised violet fittings.
    # UV outlines extend through the gutter so filtered edges retain their colour.
    palette = np.array([(57, 64, 67), (113, 109, 125), (105, 66, 144),
                        (76, 77, 88), (181, 181, 190)], dtype=np.float32) / 255
    labels = Image.new("L", (width, height))
    colors = {"Base": 1, "Magazine": 3, "Charging_Handle": 2, "Ejector_Lid": 2,
              "Switch1": 2, "Switch2": 2}
    # Apply markings in the cooked prop's metre coordinates. The two bands
    # continue around the shroud across separate islands in the original atlas.
    markings = {"wpn_project_rifle_m4a1_lod0": [(2, .28, .306, 4), (2, .315, .324, 2)],
                "Magazine": [(1, -.14, -.077, 2)], "Base": [(1, -.09, .016, 0)]}
    parents = {child: i for i, node in enumerate(doc["nodes"]) for child in node.get("children", [])}
    def world(index):
        local = np.asarray(gltf_node_local_matrix(doc["nodes"][index]))
        return world(parents[index]) @ local if index in parents else local
    for index, node in enumerate(doc["nodes"]):
        name = node.get("name")
        if name not in colors and name not in markings:
            continue
        fields = markings.get(name, [])
        inks = [colors.get(name, 0)] + [entry[3] for entry in fields]
        masks = [Image.new("L", labels.size) for _ in inks]
        pens = [ImageDraw.Draw(mask) for mask in masks]
        for primitive in doc["meshes"][node["mesh"]]["primitives"]:
            coords = values(doc, body, primitive["attributes"]["TEXCOORD_0"])
            local = np.array(values(doc, body, primitive["attributes"]["POSITION"]))
            pos = np.c_[local, np.ones(len(local))] @ world(index).T
            vertices = np.c_[pos[:, :3], np.array(coords) * [width, height]]
            indices = [index for index, in values(doc, body, primitive["indices"])]
            for i in range(0, len(indices), 3):
                face = [vertices[j] for j in indices[i:i + 3]]
                pens[0].polygon([tuple(p[3:]) for p in face], fill=255)
                for pen, (axis, low, high, _) in zip(pens[1:], fields):
                    section = clipped_face(clipped_face(face, axis, low, True), axis, high, False)
                    if len(section) >= 3:
                        pen.polygon([tuple(p[3:]) for p in section], fill=255)
        for ink, mask in zip(inks, masks):
            labels.paste(ink, mask=mask.filter(ImageFilter.MaxFilter(3)))
    # Preserve the source panel lines, grain and bright worn edges within each island.
    light = np.mean(base, axis=2, keepdims=True)
    wear = np.clip((light - 0.30) * 1.6, 0, 0.65)
    painted = palette[np.asarray(labels)] * (0.53 + 1.55 * np.sqrt(light))
    return painted * (1 - wear) + wear * np.array([0.75, 0.77, 0.75])


def bake():
    root = Path(__file__).resolve().parents[2]
    source = root / "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb"
    output = root / "assets/generated/helion_rifle"
    output.mkdir(parents=True, exist_ok=True)
    data = source.read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20 : 20 + size])
    body = memoryview(data)[28 + size :]

    def image(name):
        descriptor = next(entry for entry in doc["images"] if entry["name"] == name)
        view = doc["bufferViews"][descriptor["bufferView"]]
        start = view.get("byteOffset", 0)
        return Image.open(io.BytesIO(body[start : start + view["byteLength"]]))

    # The original asset references a one-channel height scan in the glTF normal slot.
    height = image("M4A1_Height").convert("L").resize((1024, 1024), Image.Resampling.LANCZOS)
    dy, dx = np.gradient(np.asarray(height, dtype=np.float32) / 255.0)
    normal = np.stack((-3.0 * dx, 3.0 * dy, np.ones_like(height, dtype=np.float32)), axis=-1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    Image.fromarray(np.rint((normal + 1.0) * 127.5).astype(np.uint8)).save(output / "rifle_normal.png")

    # Helion's graphite coating retains the authored grain, grooves and edge wear.
    base = np.asarray(image("M4A1_Base_Color").convert("RGB"), dtype=np.float32) / 255.0
    graphite = service_coating(doc, body, base)
    Image.fromarray(np.rint(255 * np.clip(graphite, 0, 1)).astype(np.uint8)).save(
        output / "rifle_graphite.jpg", quality=93, subsampling=0)


if __name__ == "__main__":
    bake()
