"""Ground routes and asset integrity for the Rione additions to Aurelia."""

import json
from hashlib import sha256
from itertools import pairwise

from verify_vicoli import intersects

GARDEN = {
    "ponte": [(-97, -23), (-97, -11), (-89, -11), (-89, 0), (-95, 0), (-95, 2)],
    "fontana": [(-96, 16), (-96, 29), (-109, 29), (-109, 43), (-101, 43)],
}


def check_corridors(paths, objects, margin=0.68):
    for obj in objects:
        if not obj.get("blocksMovement"):
            continue
        x, y, z = obj["position"]
        a, b, c = obj["halfExtents"]
        if y - b >= 1.8 or y + b <= 0.4:
            continue
        bounds = ((x - a, x + a), (z - c, z + c))
        for label, path in paths.items():
            for start, end in pairwise(path):
                if intersects(start, end, bounds, margin):
                    raise ValueError(f"{label} is blocked at {obj['id']}")


def verify_rione(root, objects, catalog, verify_mesh):
    check_corridors(GARDEN, objects)
    used = {o.get("assetId") for o in objects}
    for model in ("cordolo", "rosa", "selciato", "balaustra"):
        key = "env_aur_rione_" + model
        if key not in used:
            raise ValueError(f"Unplaced street kit {key}")
        row = catalog[key]
        path = root / row["cooked"]
        data = path.read_bytes()
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        if (
            row["estimated_bytes"] != len(data)
            or meta["sha256"] != sha256(data).hexdigest()
            or meta["id"] != key
            or meta["source"] != row["source"]
            or meta["export"] != row["cooked"]
            or meta["triangles"] > 4800
        ):
            raise ValueError(f"Invalid paving or balustrade {key}")
        verify_mesh(data, meta, key)

    for label, points in GARDEN.items():
        for index, _ in enumerate(pairwise(points)):
            key = f"rio-{label}-{index}"
            if not any(
                o["id"] == key and o["kind"] == "box" and not o["blocksMovement"]
                for o in objects
            ):
                raise ValueError(f"Missing path {key}")
