"""Verify the Scorcio route and both cover profiles without the offline cooker."""
from collections import defaultdict
from hashlib import sha256
from itertools import pairwise
import json
import math

import approdo
import scorcio
from scorcio_geometry import ORIGIN, TRACKS
from verify_approdo import intersections, verify_material
from verify_giardino import KIT, check_triangles, parse_glb
from verify_riva import stream
from world_precision import same_vector


def require(ok, label):
    if not ok:
        raise ValueError(f"Scorcio {label}")


def profile(points, indices):
    # Limit vertical queries to triangles intersecting the same metre-wide strip.
    strips = defaultdict(list)
    it = iter(indices)
    for tri in zip(it, it, it, strict=True):
        x = [math.floor(points[i][0]) for i in tri]
        for cell in range(min(x), max(x)+1):
            strips[cell].extend(tri)
    return lambda x, z: max(intersections(points, strips[math.floor(x)], x, z), default=-math.inf)


def check_path(height):
    ox, _, oz = ORIGIN
    for path, _ in TRACKS:
        for (x, z), (u, v) in pairwise(path):
            length = math.hypot(u-x, v-z)
            steps = math.ceil(length/.125)
            for i in range(steps+1):
                for lateral in (-.32, 0, .32):
                    a = x+(u-x)*i/steps+(v-z)*lateral/length
                    b = z+(v-z)*i/steps-(u-x)*lateral/length
                    y = height(a-ox, b-oz)
                    require(.022 < y < .044, f"trail gap at {a:.3f}, {b:.3f}, y={y:.4f}")


def check_mesh(root, key, catalog):
    source, kind, category = scorcio.RECIPES[key]
    row = catalog[key]
    file = root/KIT/(key+".glb")
    data = file.read_bytes()
    meta = json.loads(file.with_suffix(".metadata.json").read_bytes())
    raw = (root/source).read_bytes()
    credits = json.loads((root/source).with_suffix(".metadata.json").read_bytes())
    require(row["cooked"] == meta["export"] == file.relative_to(root).as_posix()
            and row["source"] == meta["source"] == scorcio.SCRIPT and meta["id"] == key
            and row["estimated_bytes"] == len(data) and row["streamable"] and row["kind"] == "mesh"
            and meta["collision"] == "visual_only" and "collision-box" not in row["tags"]
            and {"cc0", "pbr", "object:"+kind, "category:"+category} <= set(row["tags"]), key+" catalog")
    require(sha256(data).hexdigest() == meta["sha256"]
            and sha256(raw).hexdigest() == credits["sha256"] == approdo.INPUTS[source]
            and meta["input_sha256"] == {source: approdo.INPUTS[source]}, key+" digest")
    doc, views = parse_glb(data)
    mesh, = doc["meshes"]
    require(doc["nodes"] == [{"name": key, "mesh": 0}]
            and len(mesh["primitives"]) == len(doc["materials"]) == (2 if key == scorcio.TRAIL else 3),
            key+" scene")
    verify_material(approdo.BANK if key == scorcio.TRAIL else approdo.CAP, doc, views, raw, credits, meta)
    counts = [0, 0, 0]
    positions = []
    levels = [[], [], []]
    for slot, p in enumerate(mesh["primitives"]):
        require(p["material"] == slot, key+" material")
        attrs = p["attributes"]
        pos = stream(doc, views, attrs["POSITION"], "3f")
        normals = stream(doc, views, attrs["NORMAL"], "3f")
        uv = stream(doc, views, attrs["TEXCOORD_0"], "2f")
        tangents = stream(doc, views, attrs["TANGENT"], "4f")
        for xyz, n, pair, t in zip(pos, normals, uv, tangents, strict=True):
            require(all(map(math.isfinite, xyz+pair)) and abs(math.hypot(*n)-1) < 1e-5
                    and abs(math.hypot(*t[:3])-1) < 1e-5 and t[3] in (-1, 1)
                    and abs(sum(a*b for a, b in zip(n, t))) < 1e-5, key+" vertex frame")
        lods = [p["indices"], *p["extras"]["novacoreIndexLods"]]
        require(len(lods) == 3, key+" LODs")
        for level, index in enumerate(lods):
            ids = [i for i, in stream(doc, views, index, "H")]
            require(ids and len(ids) % 3 == 0 and max(ids) < len(pos), key+" indices")
            check_triangles(pos, normals, ids, key)
            counts[level] += len(ids)//3
            if key != scorcio.TRAIL or not slot:
                levels[level].extend(len(positions)+i for i in ids)
        positions.extend(pos)
    size = [max(axis)-min(axis) for axis in zip(*positions)]
    require(math.dist(size, meta["dimensions_m"]) < 2e-6 and counts == meta["index_lod_triangles"]
            and meta["triangles"] == counts[0] > counts[1] > counts[2] > 0, key+" dimensions or LODs")
    for ids in levels:
        height = profile(positions, ids)
        if key == scorcio.TRAIL:
            check_path(height)
        else:
            _, _, _, w, d, h = next(w for w in scorcio.WALLS.values() if w[0] == key)
            for i in range(-2, 3):
                for j in range(-4, 5):
                    require(0 < height(i*w/2, j*d/4)-h < .008, key+" exposed or raised cap")
            require(min(positions[i][1] for i in ids) < 0, key+" detached base")


def verify_scorcio(root, objects, by_id):
    scene = {o["id"]: o for o in objects}
    require(len(scene) == len(objects) < 8192, "duplicate IDs or world capacity")
    require({k for k, row in by_id.items() if row.get("source") == scorcio.SCRIPT}
            == set(scorcio.RECIPES), "unexpected recipe catalog entries")
    expected = list(scorcio.objects())
    require({o["id"] for o in expected} == {k for k in scene if k.startswith("scorcio-")},
            "missing or extra placement")
    for ref in expected:
        item = scene[ref["id"]]
        for key, value in ref.items():
            if isinstance(value, list):
                require(same_vector(item.get(key, []), value), ref["id"]+" "+key)
            else:
                require(item.get(key) == value, ref["id"]+" "+key)
        if ref["kind"] == "mesh":
            require(not item.get("blocksMovement") and "collision-box" not in by_id[item["assetId"]]["tags"],
                    ref["id"]+" extra collision")
        else:
            require(by_id[item["textureAssetId"]]["kind"] == "texture", ref["id"]+" texture")
    for key in scorcio.RECIPES:
        check_mesh(root, key, by_id)
    print("Scorcio verified three CC0 meshes at three LODs, track centre and shoulders, two cover profiles")
