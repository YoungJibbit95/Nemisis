"""Validate Aurelia facade models and placements using the standard library."""

import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

EXPECTED = {"window": 34, "eave": 2, "balcony": 5}
SOURCE = "tools/assets/aurelia/palazzo.py"
INSULA_WINDOWS = {
    f"aur-{i:04d}"
    for i in (*range(359, 382, 2), *range(386, 397, 2), *range(401, 408, 2))
}
WINDOW_IDS = INSULA_WINDOWS | {
    f"obj-{i:04d}" for i in (*range(485, 500, 2), *range(511, 518, 2))
}
REMOVED_SILLS = {f"aur-{int(key[4:]) + 1:04d}" for key in INSULA_WINDOWS}


def verify_support(obj, walls):
    """The centered window's back plane must meet masonry above the full opening."""
    x, y, z = obj["position"]
    for wall in walls:
        cx, cy, cz = wall["position"]
        dx, dy, dz = wall["halfExtents"]
        if (
            abs(x - cx) + 0.84 <= dx
            and y >= cy - dy
            and y + 1.89 <= cy + dy
            and 0 <= z + 0.13375 - (cz - dz) <= 0.01
        ):
            return
    raise ValueError(f"{obj['id']} needs a solid wall behind the frame")


def require(condition, message):
    if not condition:
        raise ValueError(f"Invalid Palazzo asset: {message}")


def verify_palazzo(root):
    root = Path(root)
    world = json.loads((root / "configs/maps/aurelia-study.world.json").read_bytes())
    objects = world["objects"]
    require(world["id"] == "aurelia-study", "unexpected world")
    ids = [o["id"] for o in objects]
    require(len(ids) == len(set(ids)), "duplicate world object ID")
    require(not REMOVED_SILLS.intersection(ids), "replaced sill remains in world")
    solids = [
        o for o in objects if o["kind"] == "box" and o.get("blocksMovement", True)
    ]
    # Preserve the 608 solids outside the ten shop interiors. The two
    # staircase kits replace their old proxies and the street furniture adds 91.
    expected = 608 + 5 * (115 + 163) + 91
    require(len(solids) == expected, f"expected {expected} Aurelia collision boxes")
    by_id = {o["id"]: o for o in objects}
    hero = by_id.get("aur-0398", {})
    require(
        hero.get("kind") == "box"
        and hero.get("position") == [1, 4.5, 53]
        and hero.get("halfExtents") == [4.5, 4.5, 4.5]
        and hero.get("blocksMovement") is True,
        "hero building collision changed",
    )
    catalog = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
        "assets"
    ]
    records = {r["id"]: r for r in catalog}
    require(len(records) == len(catalog), "duplicate catalog ID")
    for suffix, count in EXPECTED.items():
        name = "env_aur_palazzo_" + suffix
        record = records.get(name)
        require(record is not None, f"{name} missing from catalog")
        relative = f"assets/generated/aurelia/{name}.glb"
        require(
            record["kind"] == "mesh"
            and record["source"] == SOURCE
            and record["cooked"] == relative,
            f"{name} catalog identity",
        )
        p = root / relative
        data = p.read_bytes()
        require(
            len(data) >= 28
            and data[:4] == b"glTF"
            and struct.unpack_from("<I", data, 8)[0] == len(data),
            f"{name} GLB header",
        )
        require(record["estimated_bytes"] == len(data), f"{name} catalog byte count")
        head = struct.unpack_from("<I", data, 12)[0]
        require(data[16:20] == b"JSON" and 28 + head <= len(data), f"{name} JSON chunk")
        doc = json.loads(data[20 : 20 + head])
        bin_length, bin_type = struct.unpack_from("<I4s", data, 20 + head)
        require(
            bin_type == b"BIN\0" and bin_length == len(data) - 28 - head,
            f"{name} BIN chunk",
        )
        require(
            len(doc["images"]) == 3
            and len(doc["meshes"]) == 1
            and len(doc["meshes"][0]["primitives"]) == 1,
            f"{name} material image or primitive count",
        )
        primitive = doc["meshes"][0]["primitives"][0]
        attrs = primitive["attributes"]
        require(
            {"POSITION", "NORMAL", "TEXCOORD_0", "TANGENT"} <= attrs.keys(),
            f"{name} vertex attributes",
        )
        material = doc["materials"][primitive["material"]]
        require(
            "normalTexture" in material
            and "metallicRoughnessTexture" in material["pbrMetallicRoughness"],
            f"{name} PBR bindings",
        )
        accessor = doc["accessors"][attrs["NORMAL"]]
        view = doc["bufferViews"][accessor["bufferView"]]
        require(
            accessor["componentType"] == 5126 and accessor["type"] == "VEC3",
            f"{name} normal format",
        )
        stride = view.get("byteStride", 12)
        offset = 28 + head + view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
        end = offset + max(0, accessor["count"] - 1) * stride + 12
        require(
            stride >= 12 and accessor["count"] > 0 and end <= 28 + head + bin_length,
            f"{name} normal bounds",
        )
        for i in range(accessor["count"]):
            normal = struct.unpack_from("<3f", data, offset + i * stride)
            require(
                all(math.isfinite(x) for x in normal)
                and abs(sum(x * x for x in normal) - 1) < 0.002,
                f"{name} invalid normal at vertex {i}",
            )
        meta = json.loads(p.with_suffix(".metadata.json").read_bytes())
        require(
            meta["id"] == name
            and meta["source"] == SOURCE
            and meta["export"] == relative,
            f"{name} metadata identity",
        )
        require(meta["sha256"] == hashlib.sha256(data).hexdigest(), f"{name} digest")
        require(
            meta["collision"] == "visual_only"
            and meta["scale_meters"]
            and meta["runtime_up_axis"] == "Y",
            f"{name} coordinate metadata",
        )
        placed = [o for o in objects if o.get("assetId") == name]
        require(
            len(placed) == count and all(o["kind"] == "mesh" for o in placed),
            f"{name} placements",
        )
        if suffix == "window":
            require({o["id"] for o in placed} == WINDOW_IDS, "window IDs")
        for obj in placed:
            if suffix == "window":
                verify_support(obj, solids)
            require(
                obj.get("rotationDegrees") == [0, 0, 0]
                and obj.get("scale") == [1, 1, 1],
                f"{obj['id']} orientation or scale",
            )
            require(
                len(obj["position"]) == 3
                and all(math.isfinite(x) for x in obj["position"]),
                f"{obj['id']} position",
            )
    require(
        by_id["aur-palazzo-eave-01"]["position"] == [1, 9.34, 48.35], "eave placement"
    )
    require(
        by_id["aur-palazzo-balcony-01"]["position"] == [2.5, 4.8, 48.35],
        "balcony placement",
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    verify_palazzo(parser.parse_args().root)
    print("Verified Palazzo meshes, placements, collision landmarks and catalog")
