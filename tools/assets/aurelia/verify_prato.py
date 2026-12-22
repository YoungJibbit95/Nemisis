"""Audit Prato source pins, PBR meshes, blade roots and LODs using only stdlib."""

import hashlib
import json
import math
import struct
import sys
from pathlib import Path

EXPECTED = {
    "riva": (
        [7830, 6170, 5316],
        "5e469c78fc64f058ad1811776f4492a3c5f55554a143ea690fbed04c51b8f873",
    ),
    "sentiero": (
        [10350, 7810, 6404],
        "61edeca4ffb8edd3bd96d6852d4c4bd843de1c89e098b52ba2de4fab35c92f4a",
    ),
    "raduno": (
        [7470, 5724, 4772],
        "4ef5eb7aafb24aa0b87297356da90a59c0d9de76f3981aac9aced6f99924e206",
    ),
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify_asset(root, row, source, style):
    levels, digest = EXPECTED[style]
    name = "env_aur_prato_" + style
    path = Path("assets/generated/aurelia") / (name + ".glb")
    data = (root / path).read_bytes()
    meta = json.loads((root / path.with_suffix(".metadata.json")).read_bytes())
    require(
        hashlib.sha256(data).hexdigest() == digest == meta["sha256"], name + " identity"
    )
    require(
        row["id"] == meta["id"] == name
        and row["kind"] == "mesh"
        and row["cooked"] == meta["export"] == path.as_posix()
        and row["source"] == meta["source"] == "tools/assets/aurelia/prato.py"
        and row["estimated_bytes"] == len(data)
        and {"grass", "cc0", "pbr"} <= set(row["tags"]),
        name + " catalog",
    )
    require(
        meta["license"] == source["license"] == "CC0-1.0"
        and meta["authors"] == source["authors"] == {"Rico Cilliers": "All"}
        and meta["external_assets"]
        == [source["page"]]
        == ["https://polyhaven.com/a/grass_medium_02"]
        and meta["license_url"]
        == source["license_url"]
        == "https://polyhaven.com/license"
        and meta["source_manifest"] == "tools/assets/aurelia/prato.json",
        name + " provenance",
    )
    require(
        meta["scale_meters"] is True
        and meta["origin"] == "base_center"
        and meta["runtime_up_axis"] == "Y"
        and meta["collision"] == "visual_only"
        and meta["triangles"] == levels[0]
        and meta["index_lod_triangles"] == levels
        and meta["texture_sizes"] == [[256, 256], [512, 512]],
        name + " metadata",
    )
    magic, version, length, size, kind = struct.unpack_from("<4sIII4s", data)
    header = data[20 : 20 + size]
    require(
        (magic, version, length, kind) == (b"glTF", 2, len(data), b"JSON")
        and header.isascii()
        and b"\\u" not in header,
        name + " GLB",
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
        require(
            a["componentType"] == component and len(values) == a["count"],
            name + " stream",
        )
        return values

    (mesh,) = doc["meshes"]
    (prim,) = mesh["primitives"]
    (mat,) = doc["materials"]
    require(
        prim["material"] == 0
        and mat["doubleSided"]
        and mat.get("alphaMode", "OPAQUE") == "OPAQUE",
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
    pos = stream(attrs["POSITION"], "3f")
    uv = stream(attrs["TEXCOORD_0"], "2f")
    normals = stream(attrs["NORMAL"], "3f")
    tangents = stream(attrs["TANGENT"], "4f")
    blade_count = levels[0] // 5
    require(
        len(pos) == len(uv) == len(normals) == len(tangents) == blade_count * 7,
        name + " stations",
    )
    for p, n, t, st in zip(pos, normals, tangents, uv):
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
            and abs(hi - lo - meta["dimensions_m"][axis]) < 1e-5,
            name + " pivot",
        )
    for i in range(0, len(pos), 7):
        require(
            pos[i][1] == pos[i + 1][1] == 0 and pos[i + 6][1] > 0,
            name + " ungrounded blade",
        )
    streams = [prim["indices"], *prim["extras"]["novacoreIndexLods"]]
    require(len(streams) == 3, name + " LOD count")
    for index, count in zip(streams, levels):
        indices = [i for (i,) in stream(index, "H", 5123)]
        require(
            len(indices) == 3 * count
            and max(indices) < len(pos)
            and set(range(6, len(pos), 7)) <= set(indices),
            name + " missing blade tip",
        )
        it = iter(indices)
        for i, j, k in zip(it, it, it):
            require(i // 7 == j // 7 == k // 7, name + " joined blades")
            a, b, c = pos[i], pos[j], pos[k]
            x, y, z = (b[q] - a[q] for q in range(3))
            u, v, w = (c[q] - a[q] for q in range(3))
            require(
                math.hypot(y * w - z * v, z * u - x * w, x * v - y * u) > 1e-10,
                name + " zero-area triangle",
            )
    return cost


def verify_prato(root):
    root = Path(root)
    manifest = Path(__file__).with_name("prato.json").read_bytes()
    require(
        hashlib.sha256(manifest.replace(b"\r\n", b"\n")).hexdigest()
        == "60a1642f6726ceef11924d05a7aad3b6c438795065eb6888e5aa23c388ebfad8",
        "Prato source pins changed",
    )
    source = json.loads(manifest)
    if (root / "configs").exists():
        rows = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
            "assets"
        ]
    else:
        rows = json.loads((root / "prato.json").read_bytes())
    cost = 0
    for style in EXPECTED:
        choices = [r for r in rows if r["id"] == "env_aur_prato_" + style]
        require(len(choices) == 1, style + " must have one catalog row")
        cost += verify_asset(root, choices[0], source, style)
    require(cost <= 10 * 1024**2, "Prato texture budget")
    print(
        f"Verified three Prato grass mats, three LODs each, {cost:,} bytes of RGBA8 textures with mipmaps"
    )


if __name__ == "__main__":
    verify_prato(sys.argv[1])
