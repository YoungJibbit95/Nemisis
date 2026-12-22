"""Validate Aurelia market trims and window reveals without art dependencies."""

import hashlib
import json
import struct
from pathlib import Path


def require(value, message):
    if not value:
        raise ValueError(message)


def verify_market_detail(root):
    root = Path(root)
    world = json.loads((root / "configs/maps/aurelia-study.world.json").read_bytes())[
        "objects"
    ]
    catalog = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
        "assets"
    ]
    records = {r["id"]: r for r in catalog}
    objects = {o["id"]: o for o in world}
    require(len(objects) == len(world) and len(records) == len(catalog), "duplicate ID")
    for name, count in [
        ("env_aur_market_counter_trim", 24),
        ("env_aur_window_reveal", 34),
    ]:
        record = records[name]
        path = root / record["cooked"]
        payload = path.read_bytes()
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        require(
            payload[:4] == b"glTF"
            and len(payload)
            == struct.unpack_from("<I", payload, 8)[0]
            == record["estimated_bytes"],
            name + " size",
        )
        require(
            meta["sha256"] == hashlib.sha256(payload).hexdigest()
            and meta["id"] == name,
            name + " digest",
        )
        n = struct.unpack_from("<I", payload, 12)[0]
        doc = json.loads(payload[20 : 20 + n])
        require(
            {"POSITION", "NORMAL", "TEXCOORD_0", "TANGENT"}
            <= doc["meshes"][0]["primitives"][0]["attributes"].keys(),
            name + " attributes",
        )
        material = doc["materials"][0]
        require(
            "normalTexture" in material
            and "metallicRoughnessTexture" in material["pbrMetallicRoughness"],
            name + " PBR",
        )
        placed = [o for o in world if o.get("assetId") == name]
        require(len(placed) == count, name + " count")
        for obj in placed:
            if name.endswith("reveal"):
                base = objects[obj["id"].removeprefix("aur-reveal-")]
                require(
                    base.get("assetId") == "env_aur_palazzo_window"
                    and obj["position"] == base["position"]
                    and obj["scale"] == base["scale"],
                    "window placement",
                )
            else:
                base = objects[obj["id"].removeprefix("aur-counter-trim-")]
                require(
                    base.get("blocksMovement")
                    and obj["position"]
                    == [
                        base["position"][0],
                        round(base["position"][1] - base["halfExtents"][1], 4),
                        base["position"][2],
                    ],
                    "counter placement",
                )
    print("Verified 24 market trims and 34 dimensional window surrounds")


if __name__ == "__main__":
    import sys

    verify_market_detail(sys.argv[1])
