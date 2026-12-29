"""Audit cooked Aurelia houses independently, including overlapping street faces."""

import argparse
import hashlib
import json
import math
import struct
from collections import defaultdict
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(f"Invalid isolato: {message}")


def separated(first, second):
    """Test the separating axes of first. An edge contact is allowed."""
    for i, (x, y) in enumerate(first):
        dx, dy = first[i - 1][0] - x, first[i - 1][1] - y

        def project(p, dx=dx, dy=dy, x=x, y=y):
            return dx * (p[1] - y) - dy * (p[0] - x)

        sign = math.copysign(1, project(first[(i + 1) % 3]))
        if max(sign * project(p) for p in second) <= 1e-8:
            return True
    return False


def check_planes(planes):
    # Sweep on the first coordinate and reject positive-area overlap only.
    for plane, group in planes.items():
        active = []
        for low, high, bottom, top, face in sorted(group):
            active = [item for item in active if item[0] > low]
            for _, y0, y1, other in active:
                if y0 < top and bottom < y1:
                    require(
                        separated(face, other) or separated(other, face),
                        f"overlap on plane {plane}: {face} {other}",
                    )
            active.append((high, bottom, top, face))


def geometry(positions, normals, indices, width, depth, height):
    limits = [(min(a), max(a)) for a in zip(*positions)]
    expected = [width * 0.5 + 0.43, 0, depth * 0.5 + 0.79]
    for axis in (0, 2):
        require(
            all(abs(abs(e) - expected[axis]) < 1e-5 for e in limits[axis]),
            "pivot or overhang",
        )
    require(
        limits[1][0] == 0 and height + 2 < limits[1][1] < height + 3.4,
        "grounding or roof profile",
    )
    planes = defaultdict(list)
    projected = defaultdict(float)
    require(0 < len(indices) <= 15000 * 3 and len(indices) % 3 == 0, "triangle count")
    for start in range(0, len(indices), 3):
        triangle = indices[start : start + 3]
        p, q, r = [positions[i] for i in triangle]
        n = normals[triangle[0]]
        a, b, c = (v - u for u, v in zip(p, q))
        d, e, f = (v - u for u, v in zip(p, r))
        cross = (b * f - c * e, c * d - a * f, a * e - b * d)
        require(
            sum(x * y for x, y in zip(cross, n)) > 1e-10,
            "degenerate or reversed triangle",
        )
        for axis in range(3):
            if p[axis] == q[axis] == r[axis]:
                sign = 1 if n[axis] > 0 else -1
                face = [(v[(axis + 1) % 3], v[(axis + 2) % 3]) for v in (p, q, r)]
                xs, ys = zip(*face)
                planes[axis, p[axis], sign].append(
                    (min(xs), max(xs), min(ys), max(ys), face)
                )
                if axis != 1:
                    out = p[axis] * sign - (width if axis == 0 else depth) / 2
                    if min(abs(out), abs(out + 0.18)) < 1e-5:
                        projected[axis, sign] += abs(cross[axis]) * 0.5
    check_planes(planes)
    # The wall plane plus the glazing and door planes must cover every
    # square metre, hiding the collision proxy even in the vaults.
    for axis, span in ((0, depth), (2, width)):
        for sign in (-1, 1):
            area = projected[axis, sign]
            require(
                abs(area - height * span) < 0.0001,
                f"incomplete wall {axis, sign}, area {area}",
            )
    return [round(hi - lo, 5) for lo, hi in limits]


def verify(root, style, width, depth, height):
    name = "env_aur_isolato_" + style
    relative = f"assets/generated/aurelia/{name}.glb"
    path = root / relative
    data = path.read_bytes()
    meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
    require(
        meta["id"] == name
        and meta["export"] == relative
        and meta["source"] == "tools/assets/aurelia/isolato.py",
        "identity",
    )
    require(hashlib.sha256(data).hexdigest() == meta["sha256"], "digest")
    require(
        meta["collision"] == "visual_only"
        and meta["scale_meters"]
        and meta["runtime_up_axis"] == "Y"
        and meta["origin"] == "base_center",
        "metadata",
    )
    magic, version, size, length, kind = struct.unpack_from("<4sIII4s", data)
    require(
        (magic, version, size, kind) == (b"glTF", 2, len(data), b"JSON"), "GLB header"
    )
    require(b"\\u" not in data[20 : 20 + length], "runtime JSON escape")
    doc = json.loads(data[20 : 20 + length])
    require(
        struct.unpack_from("<I4s", data, 20 + length)
        == (len(data) - 28 - length, b"BIN\0"),
        "binary chunk",
    )
    binary = memoryview(data)[28 + length :]

    def stream(index):
        view = doc["bufferViews"][index]
        offset = view.get("byteOffset", 0)
        end = offset + view["byteLength"]
        require(
            0 <= offset < end <= len(binary) and "byteStride" not in view, "view range"
        )
        return binary[offset:end]

    def values(index, kind, fmt):
        a = doc["accessors"][index]
        require(
            a["componentType"] == (5123 if kind == "SCALAR" else 5126)
            and a["type"] == kind,
            "accessor format",
        )
        rows = list(struct.iter_unpack("<" + fmt, stream(a["bufferView"])))
        require(
            a["count"] == len(rows)
            and all(math.isfinite(x) for row in rows for x in row),
            "accessor values",
        )
        return rows

    require(
        len(doc["meshes"])
        == len(doc["materials"])
        == len(doc["meshes"][0]["primitives"])
        == 1,
        "draw count",
    )
    material = doc["materials"][0]
    pbr = material["pbrMetallicRoughness"]
    require(
        material.get("alphaMode", "OPAQUE") == "OPAQUE"
        and [
            v["index"]
            for v in (
                pbr["baseColorTexture"],
                pbr["metallicRoughnessTexture"],
                material["normalTexture"],
            )
        ]
        == [0, 1, 2],
        "PBR material",
    )
    require(
        len(doc["images"]) == 3 and meta["texture_sizes"] == [[512, 512], [1024, 1024]],
        "atlas",
    )
    for i, image in enumerate(doc["images"]):
        raw = stream(image["bufferView"])
        require(doc["textures"][i]["source"] == i, "image binding")
        if i:
            require(
                raw[:8] == b"\x89PNG\r\n\x1a\n"
                and struct.unpack_from(">II", raw, 16) == (512, 512),
                "PBR texture",
            )
        else:
            require(
                raw[:2] == b"\xff\xd8"
                and b"\xff\xc0\x00\x11\x08\x04\x00\x04\x00" in bytes(raw[:512]),
                "albedo texture",
            )
    primitive = doc["meshes"][0]["primitives"][0]
    attrs = primitive["attributes"]
    positions = values(attrs["POSITION"], "VEC3", "3f")
    normals = values(attrs["NORMAL"], "VEC3", "3f")
    tangents = values(attrs["TANGENT"], "VEC4", "4f")
    texcoords = values(attrs["TEXCOORD_0"], "VEC2", "2f")
    for n, t, uv in zip(normals, tangents, texcoords, strict=True):
        require(
            abs(math.hypot(*n) - 1) < 1e-5
            and abs(math.hypot(*t[:3]) - 1) < 1e-5
            and abs(t[3]) == 1
            and abs(sum(x * y for x, y in zip(n, t[:3]))) < 1e-5,
            "tangent frame",
        )
        require(all(0 < x < 1 for x in uv), "UV")
    indices = [i for (i,) in values(primitive["indices"], "SCALAR", "H")]
    require(
        len(normals) == len(positions)
        and max(indices) < len(positions)
        and len(indices) == 3 * meta["triangles"],
        "indices",
    )
    dimensions = geometry(positions, normals, indices, width, depth, height)
    require(dimensions == meta["dimensions_m"], "dimensions")
    levels = primitive.get("extras", {}).get("novacoreIndexLods", [])
    require(len(levels) == 2, "missing medium or far index stream")
    require(meta["lods"] == [f"{name}_lod{i}" for i in range(3)], "tier names")
    counts = [len(indices) // 3]
    limits = {"sienna": 14014, "ochre": 8802, "vino": 8031}
    require(counts[0] <= limits[style], "street house triangle budget")

    def faces(ids):
        return {tuple(ids[i:i + 3]) for i in range(0, len(ids), 3)}

    def profile(facets):
        # Roof, chimney caps and the outer edge of the balcony stay exact.
        return {t for t in facets if any(positions[i][1] > height or
                abs(positions[i][2]) > depth / 2 + 0.77 for i in t)}

    previous = faces(indices)
    for level in levels:
        ids = [i for (i,) in values(level, "SCALAR", "H")]
        current = faces(ids)
        require(len(current) * 3 == len(ids) and current < previous, "non-nested faces")
        require(profile(previous) == profile(current), "silhouette lost")
        require(geometry(positions, normals, ids, width, depth, height) == dimensions, "wall or roof")
        counts.append(len(current))
        previous = current
    require(meta["index_lod_triangles"] == counts, "tier counts")
    print(name, counts, "triangles", dimensions, meta["sha256"])


def verify_isolato(root):
    root = Path(root)
    verify(root, "sienna", 14, 10, 15.25)
    verify(root, "ochre", 10, 9, 12.20)
    verify(root, "vino", 10, 9, 9.15)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, type=Path)
    verify_isolato(parser.parse_args().root)
