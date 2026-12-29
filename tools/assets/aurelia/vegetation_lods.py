"""Cook additional index tiers for the original Aurelia plants (NumPy and OpenCV)."""

import argparse
import json
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
import zlib

KIT = Path("assets/generated/aurelia")
SCRIPT = "tools/assets/aurelia/vegetation_lods.py"
PLANTS = {
    "myrtle": ("6f480be08ad1a90858285e53f98fc331c7114619f7332d2c57540da028425ff5", 7320, (32, 14)),
    "cypress": ("e27debaeec9e71a37aa075b5d569cb82ab3ae7a6d183b2ce433e66fa2220df53", 10790, None),
    "cypress_aria": ("d81b9a4bda1fb2af1d60753b8ab5939ba50b06df6a01b21debade17d6353068f", 10642, None),
    "cypress_riva": ("7767371f60fcd7590906ccd048de1af3165b4071bec19ae80482242e09dbc1f6", 10642, None),
}


def vegetation_paths(plant):
    name = f"env_aur_{plant}.glb"
    return KIT / name, KIT / "vegetation" / name


def triangle_groups(plant, count, np):
    if count != PLANTS[plant][1]:
        raise ValueError(f"{plant}: unexpected near triangle count")
    if plant != "myrtle":
        raise ValueError(f"{plant}: not a flowering myrtle")
    groups = np.zeros(count, dtype=np.int32)
    cursor = 0
    for branch in range(90):
        cursor += 6  # twig
        # The four triangles on each double-sided leaf stay together.
        groups[cursor : cursor + 72] = np.repeat(1 + 18 * branch + np.arange(18), 4)
        cursor += 72 + (10 if branch % 3 == 0 else 0)  # paired flower faces
    return groups


def visibility_scores(vertices, triangles, groups, resolution, np, cv2):
    points = vertices[triangles]
    area = np.linalg.norm(np.cross(points[:, 1] - points[:, 0], points[:, 2] - points[:, 0]), axis=1)
    group_areas = np.bincount(groups, weights=area)
    centers = np.column_stack(
        [np.bincount(groups, weights=area * axis) / group_areas for axis in points.mean(1).T]
    )
    radius = np.linalg.norm(centers[:, (0, 2)], axis=1)
    importance = group_areas / group_areas[1:].mean() + 0.7 * radius / radius[1:].max()
    importance[0] = np.inf  # the wood and blossoms remain at both levels
    scores = np.zeros(len(importance), dtype=np.int32)
    # Prefer broad, outer foliage and bias toward the side facing each probe.
    # An ID raster estimates coverage only. The final validation rasterizes
    # the exported tiers independently at the game's color and shadow sizes.
    for yaw in range(0, 360, 30):
        for elevation in (-30, 0, 30):
            a, b = np.radians([yaw, elevation])
            direction = [np.sin(a) * np.cos(b), -np.sin(b), -np.cos(a) * np.cos(b)]
            axes = [
                [np.cos(a), 0, np.sin(a)],
                [np.sin(a) * np.sin(b), np.cos(b), -np.cos(a) * np.sin(b)],
            ]
            depth = centers @ direction
            order = np.argsort((importance + 0.5 * depth / np.ptp(depth))[groups], kind="stable")
            projected = vertices @ np.asarray(axes).T
            pixels = np.rint(
                (projected - projected.min(0)) * resolution / np.ptp(projected[:, 1]) + 2
            ).astype("i4")
            mask = np.zeros(tuple(pixels.max(0)[::-1] + 3), np.int32)
            for triangle, key in zip(pixels[triangles[order]], groups[order], strict=True):
                cv2.fillConvexPoly(mask, triangle, int(key))
            samples = np.bincount(mask.ravel(), minlength=len(scores))
            scores = np.maximum(scores, samples)
    return scores


def cook_plant(plant, root, output, work, lod, np, cv2):
    near, cooked = vegetation_paths(plant)
    source = root / near
    source_hash = lod.source_digest(source)
    expected_hash, _, thresholds = PLANTS[plant]
    if source_hash.hex() != expected_hash:
        raise ValueError(f"{plant}: source model changed, recheck plant topology and thresholds")
    doc, data = lod.open_glb(source)
    node, (primitive,) = lod.rigid_primitives(doc)
    vertices = lod.world_positions(lod.positions_from(doc, data, primitive), node)
    triangles = lod.indices_from(doc, data, primitive["indices"]).reshape(-1, 3)
    if triangles.max() >= 65536:
        raise ValueError(f"{plant}: expected 16-bit index data")
    if thresholds is None:
        from cipresso_geometry import geometry
        from cipresso_lods import levels

        tiers = levels(*geometry(plant))
        if len(tiers) != len(triangles) or len(tiers) != PLANTS[plant][1]:
            raise ValueError(f"{plant}: cypress topology changed")
        masks = (tiers >= 1, tiers >= 2)
    else:
        groups = triangle_groups(plant, len(triangles), np)
        medium = visibility_scores(vertices, triangles, groups, 480, np, cv2) >= thresholds[0]
        far = visibility_scores(vertices, triangles, groups, 230, np, cv2) >= thresholds[1]
        far[0] = True
        masks = ((medium | far)[groups], far[groups])
    streams = [triangles[keep].astype("<u2").ravel() for keep in masks]
    recipe = work / f"{plant}.indices.zlib"
    payload = lod.RECIPE_HEADER.pack(lod.MAGIC, source_hash, 1)
    payload += lod.PRIMITIVE_HEADER.pack(0, 5123, *(stream.size for stream in streams))
    recipe.write_bytes(zlib.compress(payload + b"".join(s.tobytes() for s in streams), 9))
    candidate = work / cooked.name
    lod.attach(source, candidate, recipe)
    report = lod.validate(source, candidate, output / f"{plant}.silhouette.json")
    metadata = json.loads(source.with_suffix(".metadata.json").read_bytes())
    metadata.update(
        source=SCRIPT, export=cooked.as_posix(), near_export=near.as_posix(),
        near_sha256=source_hash.hex(), sha256=report["candidate_sha256"],
        lods=[f"env_aur_{plant}_lod{i}" for i in range(3)],
        index_lod_triangles=report["triangles_total"],
    )
    dest = output / cooked
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(candidate.read_bytes())
    dest.with_suffix(".metadata.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    return {
        "id": metadata["id"], "source": SCRIPT, "cooked": cooked.as_posix(),
        "estimated_bytes": report["candidate_asset_bytes"],
    }


def verify_variant(plant, near_file, cooked_file):
    """Check that the smaller streams are original faces and the near GLB is intact."""
    def unpack(path):
        data = path.read_bytes()
        magic, version, size, json_size, json_type = struct.unpack_from("<4sIII4s", data)
        bin_start = 20 + json_size
        bin_size, bin_type = struct.unpack_from("<I4s", data, bin_start)
        if (magic, version, size, json_type, bin_type) != (b"glTF", 2, len(data), b"JSON", b"BIN\0"):
            raise ValueError(f"{plant}: invalid GLB header")
        if bin_start + 8 + bin_size != len(data):
            raise ValueError(f"{plant}: GLB binary chunk exceeds its declared range")
        return json.loads(data[20:bin_start]), data[bin_start + 8 :]

    def indices(doc, data, ref):
        accessor = doc["accessors"][ref]
        view = doc["bufferViews"][accessor["bufferView"]]
        if accessor["componentType"] != 5123 or accessor["type"] != "SCALAR":
            raise ValueError(f"{plant}: expected scalar unsigned-short index accessor")
        view_offset = view.get("byteOffset", 0)
        offset = accessor.get("byteOffset", 0)
        count = accessor["count"]
        if count <= 0 or count % 3:
            raise ValueError(f"{plant}: expected complete triangles")
        if (
            view.get("buffer", 0) != 0
            or "byteStride" in view
            or min(view_offset, offset) < 0
            or (view_offset + offset) % 2
            or offset + count * 2 > view["byteLength"]
            or view_offset + view["byteLength"] > doc["buffers"][0]["byteLength"]
            or doc["buffers"][0]["byteLength"] > len(data)
        ):
            raise ValueError(f"{plant}: invalid packed index buffer view range or stride")
        start = view_offset + offset
        return list(struct.iter_unpack("<3H", data[start : start + count * 2]))

    near, original = unpack(near_file)
    doc, data = unpack(cooked_file)
    (primitive,) = doc["meshes"][0]["primitives"]
    if plant == "myrtle":
        material = doc["materials"][primitive["material"]]
        count = doc["accessors"][primitive["attributes"]["POSITION"]]["count"]
        if material.get("doubleSided") is not True or count != 12240:
            raise ValueError("myrtle: expected double-sided leaves with six shared vertices")
    levels = primitive["extras"].pop("novacoreIndexLods")
    if not primitive["extras"]:
        del primitive["extras"]
    accessor_start = len(near["accessors"])
    view_start = len(near["bufferViews"])
    if (
        levels != [accessor_start, accessor_start + 1]
        or len(doc["accessors"]) != accessor_start + 2
        or len(doc["bufferViews"]) != view_start + 2
    ):
        raise ValueError(f"{plant}: expected two appended index accessors and buffer views")
    end = len(original)
    for level, view_index in zip(levels, range(view_start, view_start + 2), strict=True):
        accessor = doc["accessors"][level]
        offset = (end + 3) & ~3
        length = accessor["count"] * 2
        if (
            accessor != {"bufferView": view_index, "componentType": 5123, "count": length // 2, "type": "SCALAR"}
            or doc["bufferViews"][view_index]
            != {"buffer": 0, "byteOffset": offset, "byteLength": length, "target": 34963}
            or any(data[end:offset])
        ):
            raise ValueError(f"{plant}: invalid appended index accessor or packed buffer view")
        end = offset + length
    if doc["buffers"][0]["byteLength"] != end or len(data) != ((end + 3) & ~3) or any(data[end:]):
        raise ValueError(f"{plant}: invalid final index buffer range or padding")
    base = indices(near, original, primitive["indices"])
    streams = [indices(doc, data, ref) for ref in levels]
    if not 0 < len(streams[1]) < len(streams[0]) < len(base):
        raise ValueError(f"{plant}: expected two smaller index-only tiers")
    for larger, smaller in zip((base, streams[0]), streams, strict=True):
        preceding = iter(larger)
        if any(face not in preceding for face in smaller):
            raise ValueError(f"{plant}: LOD modifies triangle topology or draw order")
    del doc["accessors"][accessor_start:]
    del doc["bufferViews"][view_start:]
    doc["buffers"][0]["byteLength"] = near["buffers"][0]["byteLength"]
    if doc != near or not data.startswith(original):
        raise ValueError(f"{plant}: LOD cook altered the near geometry or material payload")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, default=Path("."))
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    import cv2
    import numpy as np

    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    import static_multi_prop_lods as lod

    args.output_root.mkdir(parents=True, exist_ok=False)
    with TemporaryDirectory(prefix="aur-vegetation-", dir=args.output_root) as tmp:
        rows = [cook_plant(p, args.source_root, args.output_root, Path(tmp), lod, np, cv2) for p in PLANTS]
        for plant in PLANTS:
            near, cooked = vegetation_paths(plant)
            verify_variant(plant, args.source_root / near, args.output_root / cooked)
    (args.output_root / "catalog-overrides.json").write_text(json.dumps(rows, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
