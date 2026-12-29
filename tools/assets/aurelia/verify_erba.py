"""Verify Erba identities, blade geometry, masks and nominal cell coverage."""

import argparse
import hashlib
import itertools
import json
import math
import struct
from pathlib import Path

from scorcio import TRAIL
from scorcio_geometry import masks
from canneto import NAME as SHORE
from canneto_geometry import ANCHOR, ANGLE, SCALE, spur_mask
from verify_giardino import parse_glb
from verify_rione import GARDEN
from world_precision import same_scalar, same_vector

ROOT = Path(__file__).resolve().parents[3]
WORLD = ROOT / "configs/maps/aurelia-study.world.json"
ROUTES = tuple(GARDEN.values())

# Retain the original planting clearances after removal of the paving and
# hedge meshes. Source: aurelia-study.world.json at ffaea1d, metres in XZ
# (centre X, centre Z, half width, half depth). These are independent of
# the current grass placements and only apply to the full Erba layout.
PLANTING_CLEARANCES = {
    "rio-siepe-003-base": (-68, -36, 4.7, .45),
    "sosta-ingresso-caffe": (-60.6, -35, 1.6, 1.44),
    "sosta-ingresso-fioraio": (-60.6, -23.5, 1.6, 1.44),
    "sosta-ingresso-osteria": (-60.6, 6, 1.6, 1.44),
    "sosta-via-campana-belvedere": (-61.5, -43.75, 2.5, 1.75),
}


def grid_coordinate(value):
    # Recover exact edge contact on the authored 0.1 mm grid. For example,
    # Studio stores 18.7 + 4.3 as 18.7000008 + 4.30000019, just past cell 23.
    # Preserve any off-grid edit distinguishable in WorldDocument.
    snapped = round(value, 4)
    return snapped if same_scalar(value, snapped) else value


def box_masks(objects):
    boxes = []
    for o in objects:
        if o.get("assetId") == SHORE:
            assert same_vector(o["position"], ANCHOR)
            assert same_vector(o["scale"], SCALE)
            assert same_vector(o["rotationDegrees"], (0, ANGLE, 0))
            boxes.append(spur_mask())
            continue
        if o.get("assetId") == "env_aur_riparo_belvedere":
            assert same_vector(o["position"], (-83, 0, 15))
            assert same_vector(o["scale"], (1, 1, 1))
            assert same_vector(o["rotationDegrees"], (0, 0, 0))
            boxes.append((-83., 15.5, 2.5, 1.5, 1., 0.))
            continue
        if o.get("assetId") == TRAIL:
            boxes.extend(masks())
            continue
        # Mask the actual paving, not the movable furniture above it. Casa
        # footprints include open portals. The stone mats have a 4 m module.
        if o.get("assetId") in (
            "env_aur_casa_osteria", "env_aur_casa_fioraio", "env_aur_rione_selciato"
        ):
            x, _, z = o["position"]
            sx, _, sz = o["scale"]
            a = math.radians(o["rotationDegrees"][1])
            hx, hz = (2, 2) if o["assetId"] == "env_aur_rione_selciato" else (5, 4.5)
            boxes.append((x, z, hx * sx, hz * sz, math.cos(a), math.sin(a)))
            continue
        if o["kind"] != "box" or o["id"] in ("obj-0001", "obj-0006"):
            continue
        x, y, z = map(grid_coordinate, o["position"])
        ex, ey, ez = map(grid_coordinate, o["halfExtents"])
        if (
            y - ey > 0.122
            or y + ey < 0.022
            or not (
                o.get("blocksMovement")
                or "path" in o["name"].lower()
                or "sentiero" in o["name"].lower()
            )
        ):
            continue
        radius = math.hypot(ex, ez) + 2.0
        if x - radius > -51 or x + radius < -147 or abs(z) > 73 + radius:
            continue
        a = math.radians(o.get("rotationDegrees", [0, 0, 0])[1])
        boxes.append((x, z, ex, ez, math.cos(a), math.sin(a)))
    return boxes


def planting_masks(objects):
    boxes = box_masks(objects)
    boxes.extend((*footprint, 1., 0.) for footprint in PLANTING_CLEARANCES.values())
    return boxes


def safe_cell(i, j, boxes):
    x, z = -146.5 + i, -72.5 + j
    # Closest point of the cell to a slightly enlarged conservative pond ellipse.
    dx = max(abs(x + 114) - 0.5, 0)
    dz = max(abs(z + 29) - 0.5, 0)
    if (dx / 18.23) ** 2 + (dz / 10.63) ** 2 <= 1:
        return False
    for route in ROUTES:
        for (ax, az), (bx, bz) in itertools.pairwise(route):
            if (
                min(ax, bx) - 2.15 < x < max(ax, bx) + 2.15
                and min(az, bz) - 2.15 < z < max(az, bz) + 2.15
            ):
                return False
    for px, pz, ex, ez, c, s in boxes:
        dx, dz = x - px, z - pz
        # Separating-axis test between a cell and the ground footprint of a box.
        if (
            abs(dx) < 0.5 + abs(c) * ex + abs(s) * ez
            and abs(dz) < 0.5 + abs(s) * ex + abs(c) * ez
            and abs(c * dx - s * dz) < ex + 0.5 * (abs(c) + abs(s))
            and abs(s * dx + c * dz) < ez + 0.5 * (abs(c) + abs(s))
        ):
            return False
    return True


def verify_erba(root):
    root = Path(root)
    if (root / "configs/maps/aurelia-study.world.json").exists():
        rows = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
            "assets"
        ]
        rows = [r for r in rows if r["id"].startswith("env_aur_erba_")]
        placements = [
            o
            for o in json.loads(
                (root / "configs/maps/aurelia-study.world.json").read_bytes()
            )["objects"]
            if o["id"].startswith("aur-erba-")
        ]
    else:
        rows = json.loads((root / "rows.json").read_bytes())
        placements = json.loads((root / "objects.json").read_bytes())
    assert len(rows) == 3 and len({r["id"] for r in rows}) == 3
    for row in rows:
        data = (root / row["cooked"]).read_bytes()
        meta = json.loads(
            (root / row["cooked"]).with_suffix(".metadata.json").read_bytes()
        )
        assert (
            hashlib.sha256(data).hexdigest() == meta["sha256"]
            and len(data) == row["estimated_bytes"]
        )
        doc, views = parse_glb(data)
        prim = doc["meshes"][0]["primitives"][0]
        assert doc["materials"][0]["doubleSided"]
        a = doc["accessors"][prim["attributes"]["POSITION"]]
        pos = list(struct.iter_unpack("<3f", views[a["bufferView"]]))
        size = int(row["id"][-2])
        assert all(
            abs(v[0]) <= size / 2 + 1e-5 and abs(v[2]) <= size / 2 + 1e-5 and v[1] >= 0
            for v in pos
        )
        assert len(pos) % 7 == 0 and all(
            abs(pos[i][1]) < 1e-6 and abs(pos[i + 1][1]) < 1e-6 and pos[i + 6][1] > 0
            for i in range(0, len(pos), 7)
        )
        for level, (ix, count) in enumerate(
            zip(
                [prim["indices"], *prim["extras"]["novacoreIndexLods"]],
                meta["index_lod_triangles"],
            )
        ):
            acc = doc["accessors"][ix]
            indices = [v[0] for v in struct.iter_unpack("<H", views[acc["bufferView"]])]
            assert (
                len(indices) == count * 3
                and max(indices) < len(pos)
                and {7 * b + 6 for b in range(0, len(pos) // 7, 1 << level)}
                <= set(indices)
            )
            for i in range(0, len(indices), 3):
                ai, bi, ci = indices[i : i + 3]
                assert ai // 7 == bi // 7 == ci // 7
                a, b, c = pos[ai], pos[bi], pos[ci]
                u = [b[k] - a[k] for k in range(3)]
                v = [c[k] - a[k] for k in range(3)]
                assert (
                    math.hypot(
                        u[1] * v[2] - u[2] * v[1],
                        u[2] * v[0] - u[0] * v[2],
                        u[0] * v[1] - u[1] * v[0],
                    )
                    > 1e-10
                )
    world_path = root / "configs/maps/aurelia-study.world.json"
    world = json.loads((world_path if world_path.exists() else WORLD).read_bytes())
    cells = verify_placements(placements, world["objects"])
    print(
        f"Verified {len(rows)} GLBs and {len(placements)} placements covering all {len(cells)} eligible nominal 1 m cells. Blade density and mesh obstacle coverage are not measured."
    )


def verify_placements(placements, objects):
    if not __debug__:
        raise RuntimeError("Erba placement verification requires Python assertions")
    boxes = planting_masks(objects)
    occupied = set()
    ids = set()
    for o in placements:
        assert o["id"].startswith("aur-erba-") and o["id"] not in ids, o["id"]
        ids.add(o["id"])
        assert o["kind"] == "mesh" and not o.get("blocksMovement"), o["id"]
        assert o["assetId"] in ("env_aur_erba_1m", "env_aur_erba_2m", "env_aur_erba_4m"), o["id"]
        size = int(o["assetId"][-2])
        x, y, z = o["position"]
        sx, sy, sz = o["scale"]
        w = round(size * sx)
        d = round(size * sz)
        assert (
            w > 0 and d > 0
            and same_scalar(y, 0.022)
            and o["rotationDegrees"] == [0, 0, 0]
            and sy == 1
            and abs(w - size * sx) < 1e-8
            and abs(d - size * sz) < 1e-8
        )
        i = round(x + 147 - w / 2)
        j = round(z + 73 - d / 2)
        # A quarter-metre Studio snap still covers the same nominal cell centres.
        # Check shifted patches against the actual obstacles as well as the grid.
        offset_x = x - (-147 + i + w / 2)
        offset_z = z - (-73 + j + d / 2)
        assert all(delta in (-0.25, 0, 0.25) for delta in (offset_x, offset_z))
        assert -147 <= x - w / 2 and x + w / 2 <= -51
        assert -73 <= z - d / 2 and z + d / 2 <= 73
        for di in range(w):
            for dj in range(d):
                cell = (i + di, j + dj)
                assert cell not in occupied and 0 <= cell[0] < 96 and 0 <= cell[1] < 146
                assert safe_cell(*cell, boxes), f"{o['id']} enters excluded cell {cell}"
                if offset_x or offset_z:
                    assert safe_cell(cell[0] + offset_x, cell[1] + offset_z, boxes)
                occupied.add(cell)
    eligible = {(i, j) for i in range(96) for j in range(146) if safe_cell(i, j, boxes)}
    assert occupied == eligible, f"Missing {len(eligible - occupied)} eligible cells"
    return occupied


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("root", type=Path)
    args = p.parse_args()
    verify_erba(args.root)
