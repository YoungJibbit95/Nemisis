"""Verify the shipped Aurelia arboretum without a DCC install, network or GPU."""

import hashlib
import json
import math
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent


def require(condition, label):
    if not condition:
        raise ValueError(f"Arboreto validation failed for {label}")


def verify_glb(raw, meta, source):
    name = meta["id"]
    magic, version, total, size, kind = struct.unpack_from("<4sIII4s", raw)
    require((magic, version, total, kind) == (b"glTF", 2, len(raw), b"JSON"), name)
    doc = json.loads(raw[20 : 20 + size])
    binary = memoryview(raw)[28 + size :]
    require(struct.unpack_from("<I4s", raw, 20 + size) == (len(binary), b"BIN\0"), name)
    require(
        doc["nodes"] == [{"name": name, "mesh": 0}] and len(doc["meshes"]) == 1, name
    )
    (primitive,) = doc["meshes"][0]["primitives"]
    (material,) = doc["materials"]
    require(primitive["material"] == 0 and material["alphaMode"] == "OPAQUE", name)
    pbr = material["pbrMetallicRoughness"]
    slots = [
        pbr["baseColorTexture"],
        material["normalTexture"],
        pbr["metallicRoughnessTexture"],
    ]
    require(
        pbr["metallicFactor"] == 0 and material["occlusionTexture"] == slots[2], name
    )

    def view(index):
        info = doc["bufferViews"][index]
        start = info.get("byteOffset", 0)
        end = start + info["byteLength"]
        require(info["buffer"] == 0 and 0 <= start < end <= len(binary), name)
        return binary[start:end]

    footprint = 0
    require(len(doc["images"]) == len(doc["textures"]) == 3, name)
    for slot, channel, side in zip(
        slots, ["diffuse", "normal", "orm"], [source["texture_side"], 256, 256]
    ):
        img = doc["images"][doc["textures"][slot["index"]]["source"]]
        require(img["name"] == channel and img["mimeType"] == "image/jpeg", name)
        jpeg = view(img["bufferView"]).tobytes()
        frame = jpeg.index(b"\xff\xc0")
        require(
            jpeg.startswith(b"\xff\xd8")
            and struct.unpack_from(">HHB", jpeg, frame + 5) == (side, side, 3),
            name,
        )
        require(meta["texture_dimensions"][channel + ".jpg"] == [side, side], name)
        while side:
            footprint += 4 * side * side
            side //= 2

    def rows(index, shape, component, fmt):
        a = doc["accessors"][index]
        data = view(a["bufferView"])
        require(
            a["componentType"] == component
            and a["type"] == shape
            and len(data) == a["count"] * struct.calcsize(fmt),
            name,
        )
        return struct.iter_unpack(fmt, data)

    attrs = primitive["attributes"]
    points = list(rows(attrs["POSITION"], "VEC3", 5126, "<3f"))
    normals = rows(attrs["NORMAL"], "VEC3", 5126, "<3f")
    uv = rows(attrs["TEXCOORD_0"], "VEC2", 5126, "<2f")
    for p, n, t in zip(points, normals, uv, strict=True):
        require(all(map(math.isfinite, p + t)) and abs(math.hypot(*n) - 1) < 1e-4, name)
    for axis, values in enumerate(zip(*points)):
        lo, hi = min(values), max(values)
        require(
            abs(lo if axis == 1 else lo + hi) < 1e-5
            and abs(hi - lo - meta["dimensions_m"][axis]) < 1e-5,
            name,
        )
    require(
        abs(meta["dimensions_m"][source["scale_axis"]] - source["span_m"]) < 1e-5, name
    )
    counts = []
    for i, index in enumerate(
        [primitive["indices"], *primitive["extras"]["novacoreIndexLods"]]
    ):
        stream = rows(index, "SCALAR", 5123 if i else 5125, "<H" if i else "<I")
        indices = [v for (v,) in stream]
        require(len(indices) % 3 == 0 and max(indices) < len(points), name)
        counts.append(len(indices) // 3)
    near, mid, far = counts
    require(
        meta["near_triangles"] == near
        and near > mid > far > 0
        and counts == meta["index_lod_triangles"],
        name,
    )
    require(0.99 <= meta["minimum_silhouette_iou"] <= 1, name)
    return footprint


def verify_arboreto(root):
    kit = json.loads((HERE / "arboreto.json").read_bytes())
    sources = kit["sources"]
    require(
        len(sources)
        == len({s["sha256"] for s in sources})
        == len({s["id"] for s in sources})
        == 6,
        "source set",
    )
    footprint = 0
    for s in sources:
        name = s["id"]
        asset = Path("assets/generated/aurelia") / (name + ".glb")
        path = Path(root) / asset
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        raw = path.read_bytes()
        require(
            meta["id"] == name
            and meta["export"] == asset.as_posix()
            and meta["bytes"] == len(raw),
            name,
        )
        require(
            hashlib.sha256(raw).hexdigest() == s["cooked_sha256"] == meta["sha256"],
            name,
        )
        require(
            meta["runtime_up_axis"] == "Y" and meta["collision"] == "visual_only", name
        )
        require(
            meta["license"] == kit["license"] == "CC0-1.0"
            and meta["authors"] == kit["authors"],
            name,
        )
        require(
            meta["source_sha256"] == s["sha256"]
            and meta["external_assets"] == [s["page"]],
            name,
        )
        footprint += verify_glb(raw, meta, s)
    require(footprint <= 20 * 2**20, "texture budget")
    print(
        f"Arboreto verified 6 GLBs, 18 index streams, {footprint / 2**20:.2f} MiB RGBA8 full mips"
    )


if __name__ == "__main__":
    verify_arboreto(HERE.parents[2])
