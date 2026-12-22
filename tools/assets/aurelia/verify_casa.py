"""Audit the walk-through houses, including swept clearance and world-space boxes."""

import hashlib
import json
import math
import struct
import sys
from itertools import pairwise
from pathlib import Path

from verify_piano import verify_piano
from verify_rione import check_corridors
from verify_vicoli import intersects

EXPECTED = {
    "env_aur_casa_osteria": (
        "890d17c27c767daf5da622b68f4501802a1058337edff75082fd80a821ea9b8d",
        "49661b7101ce4e80a658c6ab26fa3888e1760ee357d27cb58c51eac7e512b757",
    ),
    "env_aur_casa_fioraio": (
        "e98698b63e73bf8036d87758cc59206b8d504429240e4551778cbc136a52f580",
        "ec1dbf98a7ff5d78d150c58d1dbbac3fabf334f67748fe328180b7ab9e65302c",
    ),
}


def require(ok, label):
    if not ok:
        raise ValueError(f"Aurelia townhouse: {label}")


def route(recipe, scale):
    sx, _, sz = scale
    walk = [(sx * x, sz * z) for x, z in recipe["path"]]
    require(min(scale) > 0 and all(math.isfinite(x) for x in scale), "invalid scale")
    paths = [walk, list(reversed(walk))]
    return [segment for path in paths for segment in pairwise(path)]


def clearance(boxes, segments, label):
    # Existing street surface supports the player. The decorative 16 mm tile
    # overlay is below the shoe allowance. Include trim on the overhead test.
    for left, right, bottom, top, front, back in boxes:
        if bottom >= 1.8 or top < 0.035:
            continue
        bounds = ((left, right), (front, back))
        for a, b in segments:
            if intersects(a, b, bounds, 0.68):
                raise ValueError(f"{label} intrudes into {a} -> {b}: {bounds}")


def verify_asset(root, row):
    name = row["id"]
    digest, recipe_digest = EXPECTED[name]
    rel = Path("assets/generated/aurelia") / (name + ".glb")
    data = (root / rel).read_bytes()
    meta = json.loads((root / rel.with_suffix(".metadata.json")).read_bytes())
    require(
        hashlib.sha256(data).hexdigest() == digest == meta["sha256"], name + " identity"
    )
    recipe = meta["placement_recipe"]
    require(
        hashlib.sha256(json.dumps(recipe, sort_keys=True).encode()).hexdigest()
        == recipe_digest,
        name + " placement",
    )
    require(
        row["id"] == meta["id"]
        and row["kind"] == "mesh"
        and row["cooked"] == meta["export"] == rel.as_posix()
        and row["source"] == meta["source"] == "tools/assets/aurelia/casa.py"
        and row["estimated_bytes"] == len(data)
        and "architecture" in row["tags"],
        name + " catalog",
    )
    require(
        meta["scale_meters"] is True
        and meta["origin"] == "base_center"
        and meta["runtime_up_axis"] == "Y"
        and meta["gameplay_forward_axis"] == "+Z"
        and meta["collision"] == "visual_only"
        and meta["texture_sizes"] == [[512, 512], [1024, 1024]]
        and meta["license"] == "Original Nemisis artwork",
        name + " metadata",
    )
    size = struct.unpack_from("<I", data, 12)[0]
    header = data[20 : 20 + size]
    require(header.isascii() and b"\\u" not in header, name + " names")
    doc = json.loads(header)
    binary = memoryview(data)[28 + size :]

    def stream(index, fmt, component=5126):
        a = doc["accessors"][index]
        view = doc["bufferViews"][a["bufferView"]]
        start = view["byteOffset"]
        values = list(
            struct.iter_unpack("<" + fmt, binary[start : start + view["byteLength"]])
        )
        require(
            a["componentType"] == component and len(values) == a["count"],
            name + " stream",
        )
        return values

    (mesh,) = doc["meshes"]
    (prim,) = mesh["primitives"]
    (mat,) = doc["materials"]
    require(
        prim["material"] == 0 and mat.get("alphaMode", "OPAQUE") == "OPAQUE",
        name + " surface",
    )
    pbr = mat["pbrMetallicRoughness"]
    images = (
        pbr["baseColorTexture"],
        pbr["metallicRoughnessTexture"],
        mat["normalTexture"],
    )
    require(
        {doc["textures"][r["index"]]["source"] for r in images} == {0, 1, 2},
        name + " PBR",
    )
    attrs = prim["attributes"]
    pos = stream(attrs["POSITION"], "3f")
    uv = stream(attrs["TEXCOORD_0"], "2f")
    normals = stream(attrs["NORMAL"], "3f")
    tangents = stream(attrs["TANGENT"], "4f")
    require(len(pos) == len(uv) == len(normals) == len(tangents), name + " attributes")
    for p, n, t, st in zip(pos, normals, tangents, uv):
        require(
            all(math.isfinite(x) for x in p)
            and abs(math.hypot(*n) - 1) < 1e-5
            and abs(math.hypot(*t[:3]) - 1) < 1e-5
            and abs(t[3]) == 1
            and abs(sum(a * b for a, b in zip(n, t[:3]))) < 1e-5
            and all(0 < u < 1 for u in st),
            name + " vertex frame",
        )
    for axis, values in enumerate(zip(*pos)):
        lo, hi = min(values), max(values)
        require(
            abs(lo if axis == 1 else lo + hi) < 1e-5
            and abs(hi - lo - meta["dimensions_m"][axis]) < 1e-5,
            name + " pivot",
        )
    indices = [i for (i,) in stream(prim["indices"], "H", 5123)]
    require(
        len(indices) == 3 * meta["triangles"] <= 150000 and max(indices) < len(pos),
        name + " indices",
    )
    # Curved flowers can have unused pole samples. Check the actual indexed
    # surface against the exported extent so missing roofs cannot pass.
    used = set(indices)
    for axis in range(3):
        visible = [pos[i][axis] for i in used]
        require(
            abs(max(visible) - min(visible) - meta["dimensions_m"][axis]) < 1e-5,
            name + " indexed bounds",
        )
    it = iter(indices)
    bounds = []
    for i, j, k in zip(it, it, it):
        a, b, c = pos[i], pos[j], pos[k]
        x, y, z = (b[q] - a[q] for q in range(3))
        u, v, w = (c[q] - a[q] for q in range(3))
        require(
            math.hypot(y * w - z * v, z * u - x * w, x * v - y * u) > 1e-10,
            name + " zero-area triangle",
        )
        if min(a[1], b[1], c[1]) < 2.8:
            box = tuple(
                value for axis in zip(a, b, c) for value in (min(axis), max(axis))
            )
            left, right, bottom, top, front, back = box
            if (left > 4.61 or right < -4.61) and front < 0.9 and back > -0.9:
                require(top < 1.07 or bottom > 2.42, name + " side window closed")
            bounds.append(box)
    return recipe, bounds


def verify_clearance(name, recipe, bounds, scale):
    paths = route(recipe, scale)
    obstacles = []
    for box in recipe["boxes"]:
        limits = []
        for x, h in zip(box["position"], box["halfExtents"]):
            limits.extend((x - h, x + h))
        obstacles.append(limits)
    for label, boxes in (("mesh", bounds), ("boxes", obstacles)):
        scaled = (tuple(v * scale[i // 2] for i, v in enumerate(box)) for box in boxes)
        clearance(scaled, paths, name + " " + label)


def transformed(house, local):
    pitch, yaw, roll = house["rotationDegrees"]
    require(pitch == roll == 0 and yaw % 90 == 0, house["id"] + " alignment")
    x, y, z = (a * s for a, s in zip(local["position"], house["scale"]))
    w, h, d = (a * s for a, s in zip(local["halfExtents"], house["scale"]))
    for _ in range(int(yaw % 360 / 90)):
        x, z = z, -x
        w, d = d, w
    a, b, c = house["position"]
    return (a + x, b + y, c + z, w, h, d)


def verify_casa(root):
    root = Path(root)
    integrated = (root / "configs").exists()
    if integrated:
        rows = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
            "assets"
        ]
        world = json.loads(
            (root / "configs/maps/aurelia-study.world.json").read_bytes()
        )["objects"]
    else:
        rows = json.loads((root / "casa.json").read_bytes())
        world = []
    solids = [
        (*o["position"], *o["halfExtents"])
        for o in world
        if o["kind"] == "box" and o["blocksMovement"]
    ]
    passages = {}
    stair_recipes = {}
    for name in EXPECTED:
        rows_here = [r for r in rows if r["id"] == name]
        require(len(rows_here) == 1, name + " catalog entry")
        recipe, bounds = verify_asset(root, rows_here[0])
        stair_recipes[name] = recipe
        # Keep the original kit clearance as well as today's narrowest house.
        verify_clearance(name, recipe, bounds, (0.72, 0.918, 0.8111))
        verify_clearance(name, recipe, bounds, (0.9, 0.918, 0.8667))
        houses = [o for o in world if o.get("assetId") == name]
        require(houses or not integrated, name + " placement")
        for house in houses:
            verify_clearance(house["id"], recipe, bounds, house["scale"])
            require(
                not any(o["id"] == house["id"] + "-core" for o in world),
                house["id"] + " solid core",
            )
            passages[house["id"]] = []
            for x, z in recipe["path"]:
                point = {"position": (x, 0, z), "halfExtents": (0, 0, 0)}
                a, _, b, *_ = transformed(house, point)
                passages[house["id"]].append((a, b))
            for box in recipe["boxes"]:
                expected = transformed(house, box)
                require(
                    any(math.dist(actual, expected) < 0.003 for actual in solids),
                    house["id"] + " " + box["id"],
                )
    if integrated:
        require(len(passages) == 10, "ten public passages")
        check_corridors(passages, world)
    verify_piano(stair_recipes)
    print("Verified open townhouse meshes, portals, furniture and both ground routes")


if __name__ == "__main__":
    verify_casa(sys.argv[1])
