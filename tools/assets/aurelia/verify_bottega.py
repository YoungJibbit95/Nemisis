"""Verify independently cooked Aurelia merchant assets, including binary geometry."""

import argparse
import hashlib
import io
import json
import struct
from pathlib import Path

import numpy as np
from bottega import KINDS, SCRIPT
from cook import KIT
from PIL import Image

DTYPES = {5123: "<u2", 5125: "<u4", 5126: "<f4"}
WIDTHS = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}
# Generous bounds permit normal recipe adjustments while detecting axis
# changes and expenses that would invalidate the placement or texture budget.
DIMENSION_RANGES = {
    "market": ((1.24, 0.26, 0.72), (1.34, 0.43, 0.84)),
    "planter": ((1.44, 0.64, 0.62), (1.62, 0.83, 0.84)),
    "sign": ((1.02, 0.60, 0.75), (1.22, 0.76, 0.93)),
}
TEXTURE_BUDGET = 6 * 1024**2


def check(condition, message):
    if not condition:
        raise ValueError(message)


def verify_asset(data, meta, kind):
    magic, version, byte_length, json_length, json_type = struct.unpack_from(
        "<4sIIII", data
    )
    check(
        (magic, version, byte_length, json_type) == (b"glTF", 2, len(data), 0x4E4F534A),
        "GLB header",
    )
    check(json_length % 4 == 0, "GLB JSON alignment")
    doc = json.loads(data[20 : 20 + json_length])
    bin_start = 20 + json_length
    bin_length, bin_type = struct.unpack_from("<II", data, bin_start)
    buf = memoryview(data)[bin_start + 8 :]
    check(
        bin_type == 0x004E4942 and bin_length == len(buf) and bin_length % 4 == 0,
        "GLB BIN chunk",
    )
    check(
        len(doc["buffers"]) == 1
        and 0 <= bin_length - doc["buffers"][0]["byteLength"] < 4,
        "buffer length",
    )
    check(
        doc["nodes"] == [{"name": meta["id"], "mesh": 0}],
        "baked placement and stable model ID",
    )

    def get_view(index):
        v = doc["bufferViews"][index]
        offset = v.get("byteOffset", 0)
        size = v["byteLength"]
        check(
            v["buffer"] == 0 and "byteStride" not in v and offset % 4 == 0,
            "tight aligned buffer view",
        )
        check(
            0 <= offset < offset + size <= doc["buffers"][0]["byteLength"],
            "buffer view range",
        )
        return buf[offset : offset + size]

    def array(index, shape, types):
        a = doc["accessors"][index]
        check(
            a["type"] == shape and a["componentType"] in types and "sparse" not in a,
            "accessor format",
        )
        raw = get_view(a["bufferView"])
        dtype = np.dtype(DTYPES[a["componentType"]])
        offset = a.get("byteOffset", 0)
        count = a["count"] * WIDTHS[shape]
        check(
            0 <= offset < offset + count * dtype.itemsize <= len(raw),
            "accessor inside buffer view",
        )
        result = np.frombuffer(raw, dtype=dtype, count=count, offset=offset).reshape(
            -1, WIDTHS[shape]
        )
        check(np.isfinite(result).all(), "finite accessor")
        return result

    check(
        len(doc["meshes"]) == 1 and len(doc["meshes"][0]["primitives"]) == 1,
        "single editable draw",
    )
    (p,) = doc["meshes"][0]["primitives"]
    check(
        p.get("mode", 4) == 4 and len(doc["materials"]) == 1 and p["material"] == 0,
        "one opaque triangle draw",
    )
    attributes = p["attributes"]
    position = array(attributes["POSITION"], "VEC3", (5126,))
    normal = array(attributes["NORMAL"], "VEC3", (5126,))
    uv = array(attributes["TEXCOORD_0"], "VEC2", (5126,))
    tangent = array(attributes["TANGENT"], "VEC4", (5126,))
    check(
        len(position) == len(normal) == len(uv) == len(tangent),
        "consistent vertex counts",
    )
    check(
        np.allclose(np.linalg.norm(normal, axis=1), 1, atol=1e-5),
        "unit normals",
    )
    check(
        np.allclose(np.linalg.norm(tangent[:, :3], axis=1), 1, atol=1e-5),
        "unit tangents",
    )
    check(
        np.allclose(np.sum(normal * tangent[:, :3], axis=1), 0, atol=1e-5),
        "orthogonal tangents",
    )
    check(
        np.isin(tangent[:, 3], [-1, 1]).all() and np.all((uv > 0) & (uv < 1)),
        "tangent signs and atlas UVs",
    )

    low, high = position.min(axis=0), position.max(axis=0)
    access = doc["accessors"][attributes["POSITION"]]
    check(
        np.array_equal(access["min"], low) and np.array_equal(access["max"], high),
        "accessor bounds",
    )
    actual = high - low
    check(
        np.allclose(actual, meta["dimensions_m"], atol=5.1e-6, rtol=0),
        "metadata bounds",
    )
    check(
        np.all(actual > DIMENSION_RANGES[kind][0])
        and np.all(actual < DIMENSION_RANGES[kind][1]),
        "metre footprint",
    )
    check(
        abs(low[1]) < 1e-6 and np.allclose((low + high)[[0, 2]], 0, atol=1e-6),
        "base-centre origin",
    )

    indices = array(p["indices"], "SCALAR", (5123, 5125)).ravel()
    check(
        len(indices) == 3 * meta["triangles"] and indices.max() < len(position),
        "triangle indices and count",
    )
    faces = indices.reshape(-1, 3)
    a, b, c = np.moveaxis(position[faces], 1, 0)
    cross = np.cross(b - a, c - a)
    area = np.linalg.norm(cross, axis=1)
    check(np.all(area > 1e-10), "nondegenerate triangles")
    alignment = np.sum(cross * normal[faces].mean(axis=1), axis=1) / area
    check(
        np.all(alignment > 0),
        f"{np.count_nonzero(alignment <= 0)} triangles disagree with normal winding",
    )
    flat_uv = uv[faces]
    d, e = flat_uv[:, 1] - flat_uv[:, 0], flat_uv[:, 2] - flat_uv[:, 0]
    check(
        np.all(np.abs(d[:, 0] * e[:, 1] - d[:, 1] * e[:, 0]) > 1e-12),
        "nondegenerate texture mapping",
    )
    check(
        len(set(map(tuple, np.sort(faces, axis=1)))) == len(faces),
        "duplicate indexed faces",
    )

    (mat,) = doc["materials"]
    pbr = mat["pbrMetallicRoughness"]
    check(
        mat.get("alphaMode", "OPAQUE") == "OPAQUE" and pbr["metallicFactor"] == 1,
        "opaque packed PBR",
    )
    refs = (
        pbr["baseColorTexture"],
        pbr["metallicRoughnessTexture"],
        mat["normalTexture"],
    )
    check(
        len(doc["images"]) == len(doc["textures"]) == len(refs),
        "three embedded PBR images",
    )
    sizes, decoded = [], 0
    for ref, resolution in zip(refs, (1024, 256, 256)):
        embedded = doc["images"][doc["textures"][ref["index"]]["source"]]
        with Image.open(
            io.BytesIO(get_view(embedded["bufferView"])), formats=("PNG", "JPEG")
        ) as img:
            img.load()
            check(
                img.size == (resolution, resolution) and img.mode == "RGB",
                "PBR atlas dimensions",
            )
            check(Image.MIME[img.format] == embedded["mimeType"], "PBR image type")
            sizes.append(list(img.size))
            # Conservative RGBA8 residency. Sum each actual mip including 1x1.
            decoded += 4 * sum(
                (resolution >> level) ** 2 for level in range(resolution.bit_length())
            )
    check(
        sorted({tuple(size) for size in sizes})
        == list(map(tuple, meta["texture_sizes"])),
        "metadata atlas dimensions",
    )
    check(decoded <= TEXTURE_BUDGET, "decoded RGBA8 plus mip budget")
    return decoded, float(alignment.min())


def verify(first, second):
    file = "catalog-rows.json"
    manifest = (first / file).read_bytes()
    check(manifest == (second / file).read_bytes(), "deterministic catalog rows")
    records = json.loads(manifest)
    check(len(records) == len(KINDS), "exact bottega catalog row count")
    for kind, row in zip(KINDS, records):
        name = f"env_aur_bottega_{kind}"
        relative = KIT / f"{name}.glb"
        check(
            row["id"] == name
            and row["cooked"] == relative.as_posix()
            and row["source"] == SCRIPT,
            f"{name} catalog identity",
        )
        a, b = first / relative, second / relative
        data = a.read_bytes()
        meta_data = a.with_suffix(".metadata.json").read_bytes()
        check(
            data == b.read_bytes()
            and meta_data == b.with_suffix(".metadata.json").read_bytes(),
            f"{name} deterministic GLB and metadata",
        )
        meta = json.loads(meta_data)
        check(
            meta["sha256"] == hashlib.sha256(data).hexdigest()
            and row["estimated_bytes"] == len(data),
            f"{name} digest and catalog size",
        )
        check(
            meta["id"] == name
            and meta["export"] == row["cooked"]
            and meta["source"] == SCRIPT,
            f"{name} metadata identity",
        )
        check(
            (
                meta["scale_meters"],
                meta["runtime_up_axis"],
                meta["gameplay_forward_axis"],
                meta["origin"],
                meta["collision"],
            )
            == (True, "Y", "+Z", "base_center", "visual_only"),
            f"{name} placement contract",
        )
        try:
            decoded, winding = verify_asset(data, meta, kind)
        except (ValueError, KeyError) as error:
            raise ValueError(f"{name}: {error}") from error
        print(
            name,
            meta["triangles"],
            meta["dimensions_m"],
            decoded,
            f"winding={winding:.3f}",
            meta["sha256"],
        )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first", type=Path)
    parser.add_argument("second", type=Path)
    args = parser.parse_args()
    verify(args.first, args.second)
