"""Check the Galleria GLBs, cover fits and roof seats with Python 3.10+."""

import hashlib
import json
import math
import struct
import sys
from itertools import pairwise
from pathlib import Path

from world_precision import same_vector

PREFIX = "env_aur_galleria_"
SOURCE = "tools/assets/aurelia/galleria.py"
SHELVES = {"libreria", "archivio"}
VAULTS = {"vault", "vault_breach"}


def require(ok, message):
    if not ok:
        raise ValueError(f"Galleria: {message}")


def check_asset(path, record, kind):
    name = PREFIX + kind
    payload = path.read_bytes()
    meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
    require(meta["sha256"] == hashlib.sha256(payload).hexdigest(), name + " digest")
    require(
        meta["id"] == record["id"] == name
        and meta["source"] == record["source"] == SOURCE
        and meta["export"] == record["cooked"] == f"assets/generated/aurelia/{name}.glb"
        and record["kind"] == "mesh"
        and record["estimated_bytes"] == len(payload),
        name + " catalog",
    )
    require(
        meta["origin"] == "base_center"
        and meta["scale_meters"] is True
        and meta["runtime_up_axis"] == "Y"
        and meta["gameplay_forward_axis"] == "+Z"
        and meta["collision"] == "visual_only",
        name + " placement contract",
    )

    magic, version, size, head, tag = struct.unpack_from("<4sIII4s", payload)
    require(
        (magic, version, size, tag) == (b"glTF", 2, len(payload), b"JSON"),
        name + " GLB",
    )
    doc = json.loads(payload[20 : 20 + head])
    length, tag = struct.unpack_from("<I4s", payload, 20 + head)
    binary = memoryview(payload)[28 + head :]
    (buf,) = doc["buffers"]
    require(
        tag == b"BIN\0"
        and length == len(binary)
        and 0 <= length - buf["byteLength"] <= 3,
        name + " BIN",
    )

    def view(index):
        v = doc["bufferViews"][index]
        start = v.get("byteOffset", 0)
        end = start + v["byteLength"]
        require(
            v["buffer"] == 0
            and 0 <= start < end <= buf["byteLength"]
            and start % 4 == 0
            and "byteStride" not in v,
            name + " tight view",
        )
        return binary[start:end]

    def stream(index, shape, fmt):
        a = doc["accessors"][index]
        require(
            a["componentType"] == (5123 if fmt == "H" else 5126)
            and a["type"] == shape
            and not a.get("byteOffset")
            and "sparse" not in a,
            name + " attribute format",
        )
        data = view(a["bufferView"])
        require(
            len(data) == a["count"] * struct.calcsize("<" + fmt),
            name + " accessor size",
        )
        return list(struct.iter_unpack("<" + fmt, data))

    (mesh,) = doc["meshes"]
    (p,) = mesh["primitives"]
    (mat,) = doc["materials"]
    require(
        doc["nodes"] == [{"name": name, "mesh": 0}]
        and p.get("mode", 4) == 4
        and p["material"] == 0
        and mat.get("alphaMode", "OPAQUE") == "OPAQUE",
        name + " one opaque draw",
    )
    attr = p["attributes"]
    pos = stream(attr["POSITION"], "VEC3", "3f")
    uv = stream(attr["TEXCOORD_0"], "VEC2", "2f")
    normals = stream(attr["NORMAL"], "VEC3", "3f")
    tangents = stream(attr["TANGENT"], "VEC4", "4f")
    require(
        len(pos) == len(uv) == len(normals) == len(tangents)
        and all(math.isfinite(v) for pt in pos for v in pt),
        name + " vertex count and positions",
    )
    minimum = list(map(min, zip(*pos)))
    maximum = list(map(max, zip(*pos)))
    bounds = doc["accessors"][attr["POSITION"]]
    require(
        bounds["min"] == minimum and bounds["max"] == maximum, name + " mesh bounds"
    )
    dimensions = [7.044, 2.13, 1.16] if kind in SHELVES else [13.99, 6.828, 22]
    w, h, d = dimensions
    require(
        meta["dimensions_m"] == dimensions
        and math.dist(minimum, (-w / 2, 0, -d / 2)) < 1e-5
        and math.dist(maximum, (w / 2, h, d / 2)) < 1e-5,
        name + " base pivot and dimensions",
    )
    for n, t, (u, v) in zip(normals, tangents, uv, strict=True):
        require(
            abs(math.hypot(*n) - 1) < 1e-5
            and abs(math.hypot(*t[:3]) - 1) < 1e-5
            and abs(t[3]) == 1
            and abs(sum(a * b for a, b in zip(n, t[:3]))) < 1e-5
            and 0 < u < 1
            and 0 < v < 1,
            name + " tangent frame and atlas",
        )

    indices = stream(p["indices"], "SCALAR", "H")
    require(
        len(indices) == 3 * meta["triangles"] and 0 < meta["triangles"] <= 12000,
        name + " triangles",
    )
    iterator = (k for (k,) in indices)
    for i, j, k in zip(iterator, iterator, iterator, strict=True):
        require(max(i, j, k) < len(pos), name + " index range")
        a, b, c = pos[i], pos[j], pos[k]
        x, y, z = (v - u for u, v in zip(a, b))
        r, s, t = (v - u for u, v in zip(a, c))
        normal = (y * t - z * s, z * r - x * t, x * s - y * r)
        alignment = sum(
            v * (normals[i][d] + normals[j][d] + normals[k][d])
            for d, v in enumerate(normal)
        )
        require(
            math.hypot(*normal) > 1e-10 and alignment > 0,
            name + " winding or degenerate triangle",
        )
        (u, v), (x, y), (r, s) = uv[i], uv[j], uv[k]
        require(
            abs((x - u) * (s - v) - (r - u) * (y - v)) > 1e-12, name + " UV triangle"
        )

    pbr = mat["pbrMetallicRoughness"]
    refs = (
        pbr["baseColorTexture"],
        pbr["metallicRoughnessTexture"],
        mat["normalTexture"],
    )
    require(
        len(doc["images"]) == len(doc["textures"]) == 3
        and {doc["textures"][r["index"]]["source"] for r in refs} == {0, 1, 2}
        and meta["texture_sizes"] == [[256, 256], [512, 512]],
        name + " PBR images",
    )
    decoded = 0
    for ref, side in zip(refs, (512, 256, 256), strict=True):
        image = doc["images"][doc["textures"][ref["index"]]["source"]]
        png = view(image["bufferView"])
        require(
            image["mimeType"] == "image/png"
            and png[:8] == b"\x89PNG\r\n\x1a\n"
            and struct.unpack_from(">II", png, 16) == (side, side),
            name + " embedded texture",
        )
        decoded += 4 * sum((side >> k) ** 2 for k in range(side.bit_length()))
    return decoded


def check_placements(world):
    objects = {o["id"]: o for o in world}
    kit = [o for o in world if o.get("assetId", "").startswith(PREFIX)]
    require(
        len(objects) == len(world)
        and {o["assetId"] for o in kit} == {PREFIX + k for k in SHELVES | VAULTS},
        "unique IDs and four variants",
    )
    shelves = set()
    roofs = []
    for o in kit:
        require(
            o["kind"] == "mesh" and not o.get("blocksMovement"),
            o["id"] + " visual only",
        )
        pitch, yaw, roll = o.get("rotationDegrees", (0, 0, 0))
        require(pitch == roll == 0 and yaw % 90 == 0, o["id"] + " alignment")
        if o["assetId"].removeprefix(PREFIX) in VAULTS:
            require(yaw % 180 == 0, o["id"] + " vault yaw")
            roofs.append(o)
            continue
        key = o["id"].removeprefix("aur-lib-")
        box = objects[key]
        x, y, z = box["position"]
        expected = [3.5, 1.05, 0.48] if yaw % 180 == 0 else [0.48, 1.05, 3.5]
        require(
            key not in shelves
            and box["kind"] == "box"
            and box["blocksMovement"]
            and same_vector(box["halfExtents"], expected)
            and math.dist(o["position"], (x, y - 1.05, z)) < 1e-5
            and o["scale"] == [1, 1, 1],
            key + " cover fit",
        )
        shelves.add(key)
    require(shelves == {f"obj-{i:04d}" for i in range(952, 984)}, "32 paired covers")
    beams = [objects[f"obj-{i:04d}"] for i in range(946, 952)]
    for beam in beams:
        require(
            beam["kind"] == "box"
            and beam["blocksMovement"]
            and beam["position"][1:] == [10, 0]
            and same_vector(beam["halfExtents"], [0.23, 0.23, 44]),
            "roof beam",
        )
    require(len(roofs) == 20, "roof count")
    for a, b in pairwise(beams):
        x1, x2 = a["position"][0], b["position"][0]
        for z in (-33, -11, 11, 33):
            require(
                sum(
                    math.dist(o["position"], ((x1 + x2) / 2, 7.6, z)) < 1e-5
                    and math.dist(o["scale"], ((x2 - x1) / 14, 1, 1)) < 1e-5
                    for o in roofs
                )
                == 1,
                "one vault per beam bay",
            )


def verify_galleria(root):
    root = Path(root)
    rows = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
        "assets"
    ]
    records = {r["id"]: r for r in rows if r["id"].startswith(PREFIX)}
    require(
        len(records) == 4 and len(rows) == len({r["id"] for r in rows}),
        "unique catalog IDs",
    )
    decoded = 0
    for kind in sorted(SHELVES | VAULTS):
        row = records[PREFIX + kind]
        decoded += check_asset(root / row["cooked"], row, kind)
    require(decoded <= 13 * 1024**2, "decoded RGBA8 and mip budget")
    check_placements(
        json.loads((root / "configs/maps/aurelia-study.world.json").read_bytes())[
            "objects"
        ]
    )
    print(
        f"Verified 32 bookcases, 20 ironwork bays and {decoded} texture bytes with mips"
    )


if __name__ == "__main__":
    verify_galleria(sys.argv[1])
