"""Audit the Galleria bookseller's front with the standard library only."""

import hashlib
import json
import math
import struct
import sys
from pathlib import Path

NAME = "env_aur_vetrate_libreria"
DIGEST = "265780afde81cbdb60e461f623c0db4adc154fd602e2c5076642c7930582c94c"
DIMS = [6.72, 4.94, 0.56]


def require(ok, label):
    if not ok:
        raise ValueError(f"{NAME}: {label}")


def verify_vetrate(root):
    root = Path(root)
    if (root / "configs").exists():
        rows = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
            "assets"
        ]
    else:
        rows = json.loads((root / "vetrate.json").read_bytes())
    matches = [r for r in rows if r["id"] == NAME]
    require(len(matches) == 1, "one catalog row")
    row = matches[0]
    path = Path("assets/generated/aurelia") / (NAME + ".glb")
    data = (root / path).read_bytes()
    meta = json.loads((root / path.with_suffix(".metadata.json")).read_bytes())
    require(hashlib.sha256(data).hexdigest() == DIGEST == meta["sha256"], "digest")
    require(
        row["id"] == meta["id"]
        and row["kind"] == "mesh"
        and row["cooked"] == meta["export"] == path.as_posix()
        and row["source"] == meta["source"] == "tools/assets/aurelia/vetrate.py"
        and row["estimated_bytes"] == len(data)
        and "pbr" in row["tags"],
        "catalog",
    )
    require(
        meta["scale_meters"] is True
        and meta["origin"] == "base_center"
        and meta["runtime_up_axis"] == "Y"
        and meta["gameplay_forward_axis"] == "+Z"
        and meta["collision"] == "visual_only"
        and meta["dimensions_m"] == DIMS
        and meta["texture_sizes"] == [[384, 384], [768, 768]]
        and meta["license"] == "Original Nemisis artwork",
        "metadata",
    )
    magic, version, length, size, kind = struct.unpack_from("<4sIII4s", data)
    header = data[20 : 20 + size]
    require(
        (magic, version, length, kind) == (b"glTF", 2, len(data), b"JSON")
        and header.isascii()
        and b"\\u" not in header,
        "GLB",
    )
    doc = json.loads(header)
    binary = memoryview(data)[28 + size :]

    def view(index):
        v = doc["bufferViews"][index]
        start = v["byteOffset"]
        return binary[start : start + v["byteLength"]]

    def stream(index, fmt, component=5126):
        a = doc["accessors"][index]
        values = list(struct.iter_unpack("<" + fmt, view(a["bufferView"])))
        require(a["componentType"] == component and len(values) == a["count"], "stream")
        return values

    (mesh,) = doc["meshes"]
    (prim,) = mesh["primitives"]
    (mat,) = doc["materials"]
    require(
        prim["material"] == 0 and mat.get("alphaMode", "OPAQUE") == "OPAQUE", "surface"
    )
    pbr = mat["pbrMetallicRoughness"]
    images = (
        pbr["baseColorTexture"],
        pbr["metallicRoughnessTexture"],
        mat["normalTexture"],
    )
    require(len(doc["images"]) == 3, "images")
    cost = 0
    for ref, side in zip(images, (768, 384, 384)):
        image = doc["images"][doc["textures"][ref["index"]]["source"]]
        png = view(image["bufferView"])
        require(
            image["mimeType"] == "image/png"
            and struct.unpack_from(">II", png, 16) == (side, side),
            "atlas",
        )
        while side:
            cost += 4 * side * side
            side //= 2
    require(cost < 6 * 1024**2, "texture budget")

    attrs = prim["attributes"]
    pos = stream(attrs["POSITION"], "3f")
    uv = stream(attrs["TEXCOORD_0"], "2f")
    normals = stream(attrs["NORMAL"], "3f")
    tangents = stream(attrs["TANGENT"], "4f")
    require(len(pos) == len(uv) == len(normals) == len(tangents), "attributes")
    for p, n, t, st in zip(pos, normals, tangents, uv):
        require(
            all(math.isfinite(x) for x in p)
            and abs(math.hypot(*n) - 1) < 1e-5
            and abs(math.hypot(*t[:3]) - 1) < 1e-5
            and abs(t[3]) == 1
            and abs(sum(a * b for a, b in zip(n, t[:3]))) < 1e-5
            and all(0 < u < 1 for u in st),
            "vertex frame",
        )
    for axis, values in enumerate(zip(*pos)):
        lo, hi = min(values), max(values)
        require(
            abs(lo if axis == 1 else lo + hi) < 1e-5
            and abs(hi - lo - DIMS[axis]) < 1e-5,
            "placement",
        )
    indices = [i for (i,) in stream(prim["indices"], "H", 5123)]
    require(
        len(indices) == 3 * meta["triangles"] == 3 * 15122 and max(indices) < len(pos),
        "indices",
    )
    it = iter(indices)
    for i, j, k in zip(it, it, it):
        a, b, c = pos[i], pos[j], pos[k]
        x, y, z = (b[q] - a[q] for q in range(3))
        u, v, w = (c[q] - a[q] for q in range(3))
        require(
            math.hypot(y * w - z * v, z * u - x * w, x * v - y * u) > 1e-10,
            "zero-area triangle",
        )
    print(
        f"Verified the Galleria shopfront, {cost:,} bytes of RGBA8 textures with mipmaps"
    )


if __name__ == "__main__":
    verify_vetrate(sys.argv[1])
