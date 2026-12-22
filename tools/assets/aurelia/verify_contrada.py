"""Audit Aurelia street-kit GLBs and catalog rows without art dependencies."""

import hashlib
import json
import math
import struct
import sys
from pathlib import Path

# Deliberately separate from regenerated metadata. Update at visual approval.
EXPECTED = {
    "bucato": (
        11328,
        [8.112, 2.80225, 1.32325],
        "7374b8f1104894a85d5fb8cd5eb3b1ecf7dc6372ac2e58490ccc6042ecabf2da",
    ),
    "carretto": (
        17700,
        [3.07525, 1.51929, 2.04091],
        "b16ff3319a29c65b7c5210db1e7f4fc91892d27188e44af4e991d23de07187c8",
    ),
    "spolia": (
        10310,
        [3.8571, 1.60683, 1.81029],
        "fbb61065f1945216f158cc947d7ad062ebae4d2a640febed734b23fc42851919",
    ),
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify_asset(root, style, row):
    name = "env_aur_contrada_" + style
    return verify_prop(root, name, row, EXPECTED[style], "tools/assets/aurelia/contrada.py")


def verify_prop(root, name, row, expected, source):
    faces, dims, digest = expected
    path = Path("assets/generated/aurelia") / (name + ".glb")
    data = (root / path).read_bytes()
    meta = json.loads((root / path.with_suffix(".metadata.json")).read_bytes())
    require(
        hashlib.sha256(data).hexdigest() == digest == meta["sha256"], name + " checksum"
    )
    require(
        row["id"] == meta["id"] == name
        and row["kind"] == "mesh"
        and row["cooked"] == meta["export"] == path.as_posix()
        and row["source"] == meta["source"] == source
        and row["estimated_bytes"] == len(data)
        and row["streamable"]
        and "pbr" in row["tags"],
        name + " catalog",
    )
    require(
        meta["origin"] == "base_center"
        and meta["runtime_up_axis"] == "Y"
        and meta["gameplay_forward_axis"] == "+Z"
        and meta["scale_meters"] is True
        and meta["dimensions_m"] == dims
        and meta["triangles"] == faces
        and meta["collision"] == "visual_only"
        and meta["texture_sizes"] == [[256, 256], [512, 512]]
        and meta["license"] == "Original Nemisis artwork",
        name + " metadata",
    )
    magic, version, length, size, kind = struct.unpack_from("<4sIII4s", data)
    require(
        (magic, version, length, kind) == (b"glTF", 2, len(data), b"JSON"),
        name + " GLB",
    )
    header = data[20 : 20 + size]
    require(header.isascii() and b"\\u" not in header, name + " names")
    doc = json.loads(header)
    binary = memoryview(data)[28 + size :]

    def view(index):
        v = doc["bufferViews"][index]
        start = v["byteOffset"]
        return binary[start : start + v["byteLength"]]

    def stream(index, fmt, kind, component=5126):
        a = doc["accessors"][index]
        values = list(struct.iter_unpack("<" + fmt, view(a["bufferView"])))
        require(
            a["componentType"] == component
            and a["type"] == kind
            and len(values) == a["count"],
            name + " stream",
        )
        return values

    (mesh,) = doc["meshes"]
    (prim,) = mesh["primitives"]
    (mat,) = doc["materials"]
    require(
        prim["material"] == 0 and mat.get("alphaMode", "OPAQUE") == "OPAQUE",
        name + " surface",
    )
    pbr = mat["pbrMetallicRoughness"]
    images = (
        pbr["baseColorTexture"],
        pbr["metallicRoughnessTexture"],
        mat["normalTexture"],
    )
    require(len(doc["images"]) == 3, name + " images")
    cost = 0
    for ref, side in zip(images, (512, 256, 256)):
        image = doc["images"][doc["textures"][ref["index"]]["source"]]
        png = view(image["bufferView"])
        require(
            image["mimeType"] == "image/png"
            and struct.unpack_from(">II", png, 16) == (side, side),
            name + " atlas",
        )
        while side:
            cost += 4 * side * side
            side //= 2
    attrs = prim["attributes"]
    pos = stream(attrs["POSITION"], "3f", "VEC3")
    norm = stream(attrs["NORMAL"], "3f", "VEC3")
    uv = stream(attrs["TEXCOORD_0"], "2f", "VEC2")
    tan = stream(attrs["TANGENT"], "4f", "VEC4")
    require(len(pos) == len(norm) == len(uv) == len(tan), name + " vertex count")
    for p, n, t, st in zip(pos, norm, tan, uv):
        require(
            all(math.isfinite(x) for x in p)
            and abs(math.hypot(*n) - 1) < 1e-5
            and abs(math.hypot(*t[:3]) - 1) < 1e-5
            and abs(t[3]) == 1
            and abs(sum(a * b for a, b in zip(n, t[:3]))) < 1e-5
            and all(0 < u < 1 for u in st),
            name + " vertex frame",
        )
    for axis, values in enumerate(zip(*pos)):
        lo, hi = min(values), max(values)
        require(
            abs(lo if axis == 1 else lo + hi) < 1e-5
            and abs(hi - lo - dims[axis]) < 1e-5,
            name + " pivot or extent",
        )
    indices = stream(prim["indices"], "H", "SCALAR", 5123)
    require(
        len(indices) == 3 * faces and max(indices)[0] < len(pos),
        name + " triangle indices",
    )
    it = iter(indices)
    for (i,), (j,), (k,) in zip(it, it, it):
        a, b, c = pos[i], pos[j], pos[k]
        x, y, z = (b[q] - a[q] for q in range(3))
        u, v, w = (c[q] - a[q] for q in range(3))
        require(
            math.hypot(y * w - z * v, z * u - x * w, x * v - y * u) > 1e-10,
            name + " zero-area triangle",
        )
    return cost


def verify_contrada(root):
    root = Path(root)
    # An isolated offline cook writes only its catalog fragment.
    if (root / "configs").exists():
        rows = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
            "assets"
        ]
    else:
        rows = json.loads((root / "contrada.json").read_bytes())
    cost = 0
    for style in EXPECTED:
        matches = [r for r in rows if r["id"] == "env_aur_contrada_" + style]
        require(len(matches) == 1, style + " must have one catalog row")
        cost += verify_asset(root, style, matches[0])
    require(cost <= 8 * 1024**2, "Contrada texture budget including mipmaps")
    print(
        f"Verified three Contrada meshes, {cost:,} bytes of RGBA8 textures with mipmaps"
    )


if __name__ == "__main__":
    verify_contrada(sys.argv[1])
