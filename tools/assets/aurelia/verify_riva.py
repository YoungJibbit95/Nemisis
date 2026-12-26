"""Verify the pond's stone band, the bridge overlook and the pergola shoulders."""
from hashlib import sha256
import json
import math
import struct

from riva import INPUTS, NAME, POND, SCRIPT, SOIL
from verify_giardino import KIT, parse_glb
from world_precision import same_scalar, same_vector


def require(value, message):
    if not value:
        raise ValueError(f"Riva: {message}")


def stream(doc, views, index, fmt):
    a = doc["accessors"][index]
    data = views[a["bufferView"]]
    kind = {"3f": "VEC3", "2f": "VEC2", "4f": "VEC4", "H": "SCALAR", "I": "SCALAR"}[fmt]
    require(a["componentType"] == {"I": 5125, "H": 5123}.get(fmt, 5126) and
            a["type"] == kind and a.get("byteOffset", 0) == 0 and
            len(data) == a["count"] * struct.calcsize("<"+fmt), f"stream {index}")
    return list(struct.iter_unpack("<"+fmt, data))


def verify_bank(data, meta, pond):
    doc, views = parse_glb(data)
    (mesh,) = doc["meshes"]
    (primitive,) = mesh["primitives"]
    attrs = primitive["attributes"]
    positions = stream(doc, views, attrs["POSITION"], "3f")
    normals = stream(doc, views, attrs["NORMAL"], "3f")
    uv = stream(doc, views, attrs["TEXCOORD_0"], "2f")
    tangents = stream(doc, views, attrs["TANGENT"], "4f")
    require(len(positions) == 256 * 7 and len(doc["images"]) == 3, "bank profile")
    for (x, y, z), n, (u, v), t in zip(positions, normals, uv, tangents, strict=True):
        require(abs(math.hypot(*n)-1) < 1e-5 and n[1] > .1 and abs(math.hypot(*t[:3])-1) < 1e-5
                and abs(sum(a*b for a, b in zip(n, t))) < 1e-5 and t[3] == -1, "tangent frame")
        require(abs(u*2.5-x) < 2e-6 and abs(v*2.5-z) < 2e-6, "world UV scale")
        require(-.17 < y < .095 and (x < 14.85 or y < 0), "raised bridge lip")
    water, grid = parse_glb(pond)
    points = stream(water, grid, water["meshes"][0]["primitives"][0]["attributes"]["POSITION"], "3f")
    edge = sorted((math.atan2(z, x), x, z) for i, (x, _, z) in enumerate(points)
                  if not 0 < i % 65 < 64 or not 0 < i // 65 < 64)
    require(len(edge) == 256, "water grid")
    for i in range(0, len(positions), 7):
        row = positions[i:i+7]
        _, x, z = edge[i//7]
        require(math.dist(row[2][::2], (x, z)) < .096 and
                math.dist(row[3][::2], (x, z)) < .081 and
                math.hypot(*row[2][::2]) < math.hypot(x, z) < math.hypot(*row[3][::2]),
                "shoreline detached from water")
        require(row[0][1] < 0 and row[-1][1] < 0, "exposed edge")
        if row[3][0] < 14:
            require(row[2][1] > .025 and row[3][1] > .018, "submerged crest")
    levels = [primitive["indices"], *primitive["extras"]["novacoreIndexLods"]]
    counts = []
    for level, index in enumerate(levels):
        values = [i for i, in stream(doc, views, index, "H" if level else "I")]
        require(values and len(values) % 3 == 0 and max(values) < len(positions), "index span")
        edges = set()
        for i in range(0, len(values), 3):
            ids = values[i:i+3]
            a, b, c = [positions[j] for j in ids]
            area = (b[2]-a[2])*(c[0]-a[0]) - (c[2]-a[2])*(b[0]-a[0])
            require(area > 1e-7, "degenerate or reversed face")
            for edge in zip(ids, ids[1:]+ids[:1]):
                require(edge not in edges, "duplicate face")
                edges.add(edge)
        # Only the innermost and outermost edges may remain unpaired.
        open_edges = [(i, j) for i, j in edges if (j, i) not in edges]
        require(len(open_edges) == 512 >> level and
                all(i % 7 == j % 7 and i % 7 in (0, 6) for i, j in open_edges), "crack in bank")
        counts.append(len(values)//3)
    require(counts == meta["index_lod_triangles"] == [3072, 1024, 384], "index LODs")


def verify_edges(scene, root, catalog):
    bank = scene["riva54-ghiaia"]
    pond = scene["aur-lago"]
    require(bank["assetId"] == NAME and pond["assetId"] == POND and
            same_vector(bank["position"], pond["position"]) and same_scalar(pond["position"][1], .019)
            and bank["scale"] == pond["scale"] == [1, 1, 1]
            and bank["rotationDegrees"] == pond["rotationDegrees"] == [0, 0, 0], "pond alignment")
    for side in (-1, 1):
        key = f"aur-giardino-terra{side}"
        planter = scene[key]
        require(planter["assetId"] == "env_aur_bottega_planter", key)
        doc, _ = parse_glb((root / catalog[planter["assetId"]]["cooked"]).read_bytes())
        bounds = doc["accessors"][doc["meshes"][0]["primitives"][0]["attributes"]["POSITION"]]
        x, y, z = planter["position"]
        sx, sy, sz = planter["scale"]
        angle = math.radians(planter["rotationDegrees"][1])
        extent = abs(math.cos(angle))*sx*bounds["max"][0] + abs(math.sin(angle))*sz*bounds["max"][2]
        require(2.12 < side*(x+80)-extent < 3.2 and abs(y-.021) < .002 and
                -45 < z < -44 and .7 < sy < 1.2, key+" off the planting bed")
    lookout = scene["riva54-affaccio"]
    require(lookout["assetId"] == "env_aur_rione_selciato" and
            same_vector(lookout["position"], (-99.825, .016, -39.5)) and
            same_vector(lookout["scale"], (.585, .94, .749)), "lookout paving")


def verify_riva(root, objects, catalog):
    row = catalog[NAME]
    path = root / KIT / (NAME+".glb")
    data = path.read_bytes()
    meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
    require(row["cooked"] == meta["export"] == path.relative_to(root).as_posix()
            and meta["id"] == NAME and row["source"] == meta["source"] == SCRIPT and
            row["estimated_bytes"] == len(data) <= 1200000 and "collision-box" not in row["tags"]
            and meta["collision"] == "visual_only", "catalog")
    require(sha256(data).hexdigest() == meta["sha256"] and meta["input_sha256"] == INPUTS, "digest")
    for key in (SOIL, POND):
        require(sha256((root / catalog[key]["cooked"]).read_bytes()).hexdigest() == INPUTS[key], key)
    source = root / catalog[SOIL]["cooked"]
    original = json.loads(source.with_suffix(".metadata.json").read_bytes())
    require(meta["license"] == original["license"] and meta["attribution"] == original["attribution"],
            "material credits")
    spec, buffers = parse_glb(data)
    ref, images = parse_glb(source.read_bytes())
    require(spec["materials"] == ref["materials"] and spec["textures"] == ref["textures"] and
            all(buffers[a["bufferView"]] == images[b["bufferView"]] for a, b in
                zip(spec["images"], ref["images"], strict=True)), "material mismatch")
    verify_bank(data, meta, (root / catalog[POND]["cooked"]).read_bytes())
    verify_edges({o["id"]: o for o in objects}, root, catalog)
    print("Riva verified 256 shoreline profiles, three closed rings and two clear pergola shoulders")
