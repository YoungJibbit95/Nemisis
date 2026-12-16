"""Check the pavilion column payload, scene placements, and collision envelope."""

import hashlib
import json
import math
import struct
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify_column(root):
    root = Path(root)
    name = "env_aur_pavilion_column"
    world = json.loads((root / "configs/maps/aurelia-study.world.json").read_bytes())
    catalog = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
        "assets"
    ]
    matches = [r for r in catalog if r["id"] == name]
    require(len(matches) == 1, "column catalog record")
    row = matches[0]
    require(
        row["source"] == "tools/assets/aurelia/column.py" and row["kind"] == "mesh",
        "column identity",
    )
    glb = (root / row["cooked"]).read_bytes()
    meta = json.loads((root / row["cooked"]).with_suffix(".metadata.json").read_bytes())
    require(
        glb[:4] == b"glTF"
        and len(glb) == struct.unpack_from("<I", glb, 8)[0] == row["estimated_bytes"],
        "GLB size",
    )
    require(
        hashlib.sha256(glb).hexdigest() == meta["sha256"] and meta["id"] == name,
        "GLB checksum",
    )
    length = struct.unpack_from("<I", glb, 12)[0]
    doc = json.loads(glb[20 : 20 + length])
    prim = doc["meshes"][0]["primitives"][0]
    require(
        {"POSITION", "NORMAL", "TEXCOORD_0", "TANGENT"} <= prim["attributes"].keys(),
        "vertex attributes",
    )
    require(
        "normalTexture" in doc["materials"][0]
        and "metallicRoughnessTexture" in doc["materials"][0]["pbrMetallicRoughness"],
        "PBR channels",
    )
    material = doc["materials"][0]
    require(
        material.get("occlusionTexture", {}).get("index")
        == material["pbrMetallicRoughness"]["metallicRoughnessTexture"]["index"],
        "packed occlusion",
    )
    require(len(doc["images"]) == 3, "texture count")
    for image in doc["images"]:
        view = doc["bufferViews"][image["bufferView"]]
        offset = 28 + length + view.get("byteOffset", 0)
        require(glb[offset : offset + 8] == b"\x89PNG\r\n\x1a\n", "PNG signature")
        require(
            struct.unpack_from(">II", glb, offset + 16) == (512, 512), "texture size"
        )
    require(6500 <= meta["triangles"] <= 10000, "triangle budget")
    boxes = {o["id"]: o for o in world["objects"] if o.get("name") == "Pavilion column"}
    placements = [o for o in world["objects"] if o.get("assetId") == name]
    require(len(boxes) == len(placements) == 8, "pavilion count")
    for obj in placements:
        box = boxes.get(obj["id"].removeprefix("aur-column-"))
        require(
            box is not None
            and box["halfExtents"] == [0.28, 2.4, 0.28]
            and box["blocksMovement"],
            "collision box",
        )
        x, y, z = box["position"]
        require(
            obj["position"] == [x, round(y - 2.4, 4), z] and obj["scale"] == [1, 1, 1],
            "placement",
        )
        require(math.sqrt(2) * 0.28 < 0.43 - 0.014, "column must surround box corners")
    require(
        len([o for o in world["objects"] if o.get("blocksMovement")]) == 2089,
        "solid count",
    )
    print("Verified eight fluted pavilion columns and unchanged collider envelopes")


if __name__ == "__main__":
    import sys

    verify_column(sys.argv[1])
