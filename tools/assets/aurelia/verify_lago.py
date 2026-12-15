"""Validate the cooked pond independently of image and geometry packages."""

import hashlib
import json
import struct
from pathlib import Path


def verify_lago(root):
    root = Path(root)
    name = "env_aur_lago_acqua"
    rows = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
        "assets"
    ]
    (row,) = [r for r in rows if r["id"] == name]
    path = root / row["cooked"]
    data = path.read_bytes()
    meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
    assert meta["id"] == name and meta["export"] == row["cooked"]
    assert (
        row["estimated_bytes"] == len(data)
        and hashlib.sha256(data).hexdigest() == meta["sha256"]
    )
    magic, version, length, chunklen, chunk_type = struct.unpack_from("<4sIIII", data)
    assert (magic, version, length, chunk_type) == (b"glTF", 2, len(data), 0x4E4F534A)
    assert b"\\u" not in data[20 : 20 + chunklen]
    gltf = json.loads(data[20 : 20 + chunklen])
    assert len(gltf["meshes"]) == 1 and len(gltf["meshes"][0]["primitives"]) == 1
    (primitive,) = gltf["meshes"][0]["primitives"]
    assert gltf["accessors"][primitive["indices"]]["count"] == 8192 * 3
    assert len(gltf["materials"]) == 1 and len(gltf["images"]) == 3
    assert gltf["materials"][0].get("alphaMode", "OPAQUE") == "OPAQUE"
    x, y, z = meta["dimensions_m"]
    assert 35.8 < x < 36.2 and 20.8 < z < 21.2 and 0.025 < y < 0.04
    assert meta["collision"] == "visual_only"
    print("Verified opaque editable pond and catalog record")
