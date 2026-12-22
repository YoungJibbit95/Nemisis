"""Verify the original park meshes from their shipped GLBs with Python 3.10+."""

import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import struct
import zlib


KIT = Path("assets/generated/aurelia")
SOURCE = "tools/assets/aurelia/giardino.py"
FILES = {
    "bridge_deck": ((3.66, 3.68), (0.25, 0.27), (12.03, 12.05), 7500),
    "bridge_rail": ((0.46, 0.47), (1.33, 1.35), (11.45, 11.46), 16000),
    "pergola": ((5.80, 6.05), (3.75, 3.80), (7.85, 8.20), 34000),
}
GPU_BUDGET = 8 * 1024**2


def require(condition, message):
    if not condition:
        raise ValueError(f"Invalid giardino GLB: {message}")


def parse_glb(data):
    require(len(data) >= 28, "header size")
    require(struct.unpack_from("<4sII", data) == (b"glTF", 2, len(data)), "header")
    size, kind = struct.unpack_from("<I4s", data, 12)
    require(kind == b"JSON" and size % 4 == 0 and size + 28 <= len(data), "JSON chunk")
    spec = json.loads(data[20 : 20 + size].decode("ascii"))
    require(b"\\u" not in data[20 : 20 + size], "JSON escape unsupported by the runtime")
    binary_size, kind = struct.unpack_from("<I4s", data, 20 + size)
    require(kind == b"BIN\0" and binary_size == len(data) - size - 28, "BIN chunk")
    buffers = spec["buffers"]
    require(
        len(buffers) == 1 and set(buffers[0]) == {"byteLength"}
        and 0 <= binary_size - buffers[0]["byteLength"] < 4,
        "embedded buffer",
    )
    views = []
    binary = memoryview(data)[size + 28 :]
    for view in spec["bufferViews"]:
        start = view.get("byteOffset", 0)
        end = start + view["byteLength"]
        require(
            view["buffer"] == 0 and "byteStride" not in view
            and start % 4 == 0 and 0 <= start < end <= buffers[0]["byteLength"],
            "buffer view",
        )
        views.append(binary[start:end])
    return spec, views


def png_size(view):
    require(view[:8] == b"\x89PNG\r\n\x1a\n", "PNG signature")
    offset = 8
    width = height = 0
    chunks = []
    found_end = False
    while offset + 12 <= len(view):
        length, kind = struct.unpack_from(">I4s", view, offset)
        end = offset + length + 8
        require(end + 4 <= len(view), "PNG chunk length")
        crc = struct.unpack_from(">I", view, end)[0]
        require(zlib.crc32(view[offset + 4 : end]) == crc, "PNG checksum")
        payload = view[offset + 8 : end]
        if kind == b"IHDR":
            require(offset == 8 and length == 13, "PNG header")
            width, height, depth, color, compression, filtering, interlace = struct.unpack(
                ">IIBBBBB", payload
            )
            require((depth, color, compression, filtering, interlace) == (8, 2, 0, 0, 0), "opaque RGB PNG")
            require(width == height and width in (256, 512), "texture dimensions")
        elif kind == b"IDAT":
            chunks.append(payload)
        elif kind == b"IEND":
            require(length == 0 and end + 4 == len(view), "PNG terminator")
            found_end = True
            break
        offset = end + 4
    require(width and chunks and found_end, "complete embedded PNG")
    stride = 3 * width + 1
    rows = zlib.decompress(b"".join(chunks))
    require(len(rows) == stride * height and max(rows[::stride]) <= 4, "PNG scanlines")
    return width


def mip_bytes(size):
    total = 0
    while size:
        total += size * size * 4
        size //= 2
    return total


def attributes(spec, views, primitive):
    def read(key, kind, component, encoding):
        require(0 <= key < len(spec["accessors"]), "accessor reference")
        accessor = spec["accessors"][key]
        view = accessor["bufferView"]
        start = accessor.get("byteOffset", 0)
        require(
            accessor["type"] == kind and accessor["componentType"] == component
            and not accessor.get("normalized") and "sparse" not in accessor
            and 0 <= view < len(views) and start >= 0,
            f"{kind} accessor encoding",
        )
        contents = views[view][start:]
        require(len(contents) == struct.calcsize(encoding) * accessor["count"], f"{kind} accessor span")
        return list(struct.iter_unpack(encoding, contents))

    fields = primitive["attributes"]
    require(set(fields) == {"POSITION", "NORMAL", "TEXCOORD_0", "TANGENT"}, "mesh attributes")
    pos = read(fields["POSITION"], "VEC3", 5126, "<3f")
    normals = read(fields["NORMAL"], "VEC3", 5126, "<3f")
    uv = read(fields["TEXCOORD_0"], "VEC2", 5126, "<2f")
    tangents = read(fields["TANGENT"], "VEC4", 5126, "<4f")
    index = spec["accessors"][primitive["indices"]]["componentType"]
    require(index in (5123, 5125), "index type")
    indices = [
        row[0] for row in read(primitive["indices"], "SCALAR", index, "<H" if index == 5123 else "<I")
    ]
    require(len(pos) == len(normals) == len(uv) == len(tangents) > 0, "aligned attributes")
    require(indices and len(indices) % 3 == 0 and max(indices) < len(pos), "triangle indices")
    require(all(math.isfinite(x) for vertex in pos for x in vertex), "finite positions")
    for normal, tangent, pair in zip(normals, tangents, uv, strict=True):
        require(
            abs(math.hypot(*normal) - 1) < 1e-4 and abs(math.hypot(*tangent[:3]) - 1) < 1e-4
            and abs(sum(n * t for n, t in zip(normal, tangent))) < 1e-4
            and tangent[3] in (-1, 1),
            "unit normal and tangent basis",
        )
        require(all(0 < axis < 1 for axis in pair), "UV inside padded atlas")
    return pos, normals, indices


def check_triangles(pos, normals, indices, key):
    seen = set()
    for i in range(0, len(indices), 3):
        ids = indices[i : i + 3]
        a, b, c = [pos[n] for n in ids]
        u, v, w = (j - k for j, k in zip(b, a))
        x, y, z = (j - k for j, k in zip(c, a))
        cross = (v * z - w * y, w * x - u * z, u * y - v * x)
        area = math.hypot(*cross)
        require(area > 1e-9, f"{key} degenerate triangle {i // 3}")
        shade = tuple(sum(axis) for axis in zip(*(normals[n] for n in ids)))
        require(sum(j * k for j, k in zip(cross, shade)) > 1e-10, f"{key} inward triangle {i // 3}")
        face = tuple(sorted((a, b, c)))
        require(face not in seen, f"{key} coincident triangle {i // 3}")
        seen.add(face)
        if key == "pergola":
            # Keep the central 3.3 m lane clear up to standing head height.
            require(
                min(a[1], b[1], c[1]) >= 2.16
                or min(a[0], b[0], c[0]) >= 1.65
                or max(a[0], b[0], c[0]) <= -1.65,
                f"pergola crossing enters the walk aperture at triangle {i // 3}",
            )


def verify_giardino(root):
    root = Path(root)
    decoded = 0
    for key, limits in FILES.items():
        asset_id = f"env_aur_giardino_{key}"
        cooked = KIT / f"{asset_id}.glb"
        data = (root / cooked).read_bytes()
        meta = json.loads((root / cooked.with_suffix(".metadata.json")).read_text(encoding="utf-8"))
        require(
            meta["sha256"] == sha256(data).hexdigest() and meta["id"] == asset_id
            and meta["source"] == SOURCE and meta["export"] == cooked.as_posix()
            and meta["origin"] == "base_center" and meta["runtime_up_axis"] == "Y"
            and meta["gameplay_forward_axis"] == "+Z" and meta["scale_meters"] is True
            and meta["collision"] == "visual_only" and meta["license"] == "Original Nemisis artwork",
            f"{asset_id} metadata identity",
        )
        spec, views = parse_glb(data)
        require(
            spec["asset"]["version"] == "2.0" and spec["scene"] == 0 and spec["scenes"] == [{"nodes": [0]}]
            and spec["nodes"] == [{"name": asset_id, "mesh": 0}],
            f"{asset_id} scene and transform",
        )
        meshes = spec["meshes"]
        require(len(meshes) == 1 and len(meshes[0]["primitives"]) == 1, "one primitive")
        primitive = meshes[0]["primitives"][0]
        require(primitive.get("mode", 4) == 4 and primitive["material"] == 0, "primitive mode")
        materials = spec["materials"]
        require(len(materials) == 1, "one material")
        m = materials[0]
        require(
            m.get("alphaMode", "OPAQUE") == "OPAQUE" and not m.get("doubleSided")
            and "extensions" not in m,
            "opaque single-sided material",
        )
        pbr = m["pbrMetallicRoughness"]
        images = spec["images"]
        textures = spec["textures"]
        require(len(images) == len(textures) == 3, "three maps")
        channels = (pbr["baseColorTexture"], pbr["metallicRoughnessTexture"], m["normalTexture"])
        texture_ids = [channel["index"] for channel in channels]
        require(sorted(texture_ids) == [0, 1, 2], "distinct texture references")
        image_ids = [textures[i]["source"] for i in texture_ids]
        require(sorted(image_ids) == [0, 1, 2], "distinct image references")
        sizes = []
        for i in image_ids:
            image = images[i]
            require(image["mimeType"] == "image/png" and "uri" not in image, "embedded PNG")
            sizes.append(png_size(views[image["bufferView"]]))
        require(
            sizes == [512, 256, 256] and meta["texture_sizes"] == [[256, 256], [512, 512]],
            "base color, ORM and normal texture resolutions",
        )
        decoded += sum(mip_bytes(s) for s in sizes)
        pos, normals, indices = attributes(spec, views, primitive)
        triangle_count = len(indices) // 3
        require(0 < triangle_count <= limits[3] and meta["triangles"] == triangle_count, "triangle budget")
        lo, hi = zip(*[(min(axis), max(axis)) for axis in zip(*pos)])
        require(lo[1] == 0 and abs(lo[0] + hi[0]) < 1e-5 and abs(lo[2] + hi[2]) < 1e-5, "base-centred pivot")
        for a, b, expected, (minimum, maximum) in zip(lo, hi, meta["dimensions_m"], limits[:3], strict=True):
            size = b - a
            require(minimum < size < maximum and abs(size - expected) < 1e-5, "mesh dimensions")
        check_triangles(pos, normals, indices, key)
    require(decoded <= GPU_BUDGET, "decoded RGBA8 budget including full mip chain")
    return decoded


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    args = parser.parse_args()
    print(f"Giardino verified with {verify_giardino(args.root):,} decoded texture bytes including mips")
