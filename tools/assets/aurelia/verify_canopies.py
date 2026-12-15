"""Offline checks for the market awnings, run by verify.py."""

import hashlib
import json
import struct
from math import isclose


def verify_canopies(root, objects, by_id, verify_mesh):
    source = "tools/assets/aurelia/canopy.py"
    names = {"env_aur_canopy_red", "env_aur_canopy_ochre"}
    roofs = [o for o in objects if o.get("assetId") in names]
    if len(roofs) != 24 or {o["assetId"] for o in roofs} != names:
        raise ValueError("Expected 24 individually placed roofs using both fabrics")
    if names != {key for key, entry in by_id.items() if entry.get("source") == source}:
        raise ValueError("Incomplete market canopy catalog")

    # The local base is the underside of the timber crossbeam. The three
    # stand sizes have different post spacing and height.
    post_names = {"Market stall post", "Additional canopy post", "Mercato | Oak post"}
    posts = {o["id"]: o for o in objects if o["name"] in post_names}
    for roof in roofs:
        x, y, z = roof["position"]
        sx, _, _ = roof["scale"]
        if roof.get("rotationDegrees", [0, 0, 0]) != [0, 0, 0] or y < 2.5:
            raise ValueError(f"{roof['id']} needs upright orientation and walking clearance")
        for side in (-1, 1):
            matches = [
                key
                for key, post in posts.items()
                if abs(post["position"][0] - x - side * sx * 1.75) < 0.06
                and isclose(post["position"][2], z, abs_tol=0.01)
                and isclose(post["position"][1] + post["halfExtents"][1], y, abs_tol=0.002)
            ]
            if len(matches) != 1:
                raise ValueError(f"{roof['id']} does not meet its supporting posts")
            del posts[matches[0]]
    if posts:
        raise ValueError("Uncovered market posts")

    for name in sorted(names):
        entry = by_id[name]
        path = root / entry["cooked"]
        data = path.read_bytes()
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        if (
            entry["kind"] != "mesh"
            or entry["estimated_bytes"] != len(data)
            or meta["id"] != name
            or meta["source"] != source
            or meta["export"] != entry["cooked"]
            or meta["sha256"] != hashlib.sha256(data).hexdigest()
        ):
            raise ValueError(f"Inconsistent catalog or metadata for {name}")
        verify_mesh(data, meta, name)
        head = struct.unpack_from("<I", data, 12)[0]
        doc = json.loads(data[20 : 20 + head])
        primitives = doc["meshes"][0]["primitives"]
        if len(primitives) != 1 or "TANGENT" not in primitives[0]["attributes"]:
            raise ValueError(f"{name} must use a single opaque primitive with tangent frames")
        positions = doc["accessors"][primitives[0]["attributes"]["POSITION"]]
        if abs(positions["min"][1]) > 1e-5 or positions["max"][1] < 0.3:
            raise ValueError(f"{name} lacks the base pivot or raised ridge")
        if sum(i["mimeType"] == "image/png" for i in doc["images"]) < 2:
            raise ValueError(f"{name} requires lossless data textures")
