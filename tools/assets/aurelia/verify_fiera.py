"""Verify Fiera placements and asset integrity without NumPy, Pillow or the cooker."""
from hashlib import sha256
import json
import math

import fiera
from verify_citrus import image_size
from verify_giardino import KIT, parse_glb, check_triangles
from verify_riva import stream
from world_precision import same_scalar, same_vector


def require(ok, label):
    if not ok:
        raise ValueError(f"Fiera {label}")


def check_part(root, part, by_id, verify_mesh):
    key = fiera.PREFIX+part
    row = by_id[key]
    file = root/KIT/(key+".glb")
    data = file.read_bytes()
    meta = json.loads(file.with_suffix(".metadata.json").read_bytes())
    require(meta["id"] == row["id"] == key and meta["source"] == row["source"] == fiera.SCRIPT
            and row["cooked"] == meta["export"] == file.relative_to(root).as_posix()
            and row["estimated_bytes"] == len(data) and meta["sha256"] == sha256(data).hexdigest()
            and meta["license"] == "Original Nemisis artwork" and meta["external_assets"] == []
            and row["kind"] == "mesh" and row["streamable"] and "collision-box" not in row["tags"],
            key+" catalog")
    verify_mesh(data, meta, key)
    doc, views = parse_glb(data)
    require(doc["nodes"] == [{"name": key, "mesh": 0}] and len(doc["materials"]) == 1
            and doc["materials"][0]["doubleSided"], key+" material or pivot")
    images = []
    for image, size in zip(doc["images"], (1024, 256, 256), strict=True):
        blob = views[image["bufferView"]]
        require(image_size(bytes(blob), image["mimeType"]) == (size, size), key+" atlas")
        images.append(sha256(blob).hexdigest())
    p, = doc["meshes"][0]["primitives"]
    attrs = p["attributes"]
    points = stream(doc, views, attrs["POSITION"], "3f")
    normals = stream(doc, views, attrs["NORMAL"], "3f")
    coords = stream(doc, views, attrs["TEXCOORD_0"], "2f")
    tangent = stream(doc, views, attrs["TANGENT"], "4f")
    for pos, n, uv, t in zip(points, normals, coords, tangent, strict=True):
        require(all(map(math.isfinite, pos)) and all(0 <= v <= 1 for v in uv)
                and abs(math.hypot(*n)-1) < 1e-5 and abs(math.hypot(*t[:3])-1) < 1e-5
                and t[3] in (-1, 1) and abs(sum(a*b for a, b in zip(n, t))) < 1e-5, key+" frame")
    bounds = [max(axis)-min(axis) for axis in zip(*points)]
    require(math.dist(bounds, meta["dimensions_m"]) < 2e-6, key+" bounds")
    for index in (p["indices"], *p["extras"]["novacoreIndexLods"]):
        ids = [i for i, in stream(doc, views, index, "H")]
        require(max(ids) < len(points), key+" indices")
        check_triangles(points, normals, ids, key)
        floor = min(points[i][1] for i in ids)
        top = max(points[i][1] for i in ids)
        if part == "porta":
            require(floor > 3.9 and top > 5.57, key+" headroom")
        elif part == "vela":
            require(floor > 2.85 and top > 4, key+" low sail")
        elif part in fiera.COUNTERS:
            w, d, _, post, _, roof, _, _, _ = fiera.COUNTERS[part]
            require(-.01 < floor <= .002 and top > roof, key+" feet or ridge")
            for side in (-1, 1):
                require(any(abs(points[i][0]-post*side) < .12 and abs(points[i][1]-roof) < .01
                            and abs(points[i][2]) < .12 for i in ids), key+" sleeve")
            require(all(abs(points[i][0]) < w+.095 and abs(points[i][2]) < d+.2
                        for i in ids if points[i][1] < 1.8), key+" aisle")
        else:
            require(-.01 < floor <= .024 and .94 < top < 1.4, key+" low cover")
    return tuple(images)


def check_scene(objects):
    scene = {o["id"]: o for o in objects}
    require(len(scene) == len(objects) < 8192, "capacity or duplicate ID")
    expected = {o["id"]: o for o in fiera.objects(objects)}
    actual = {k for k, o in scene.items() if k.startswith("fiera-")
              or o.get("assetId", "").startswith(fiera.PREFIX)}
    require(actual == expected.keys(), "orphan or missing assembly")
    for key, ref in expected.items():
        o = scene[key]
        require(not o.get("blocksMovement") and o["kind"] == "mesh" and o["assetId"] == ref["assetId"]
                and all(same_vector(o[k], ref[k]) for k in ("position", "rotationDegrees", "scale")),
                key+" placement")
    require({o["assetId"] for o in expected.values()} == {fiera.PREFIX+p for p in fiera.PARTS},
            "kit coverage")
    for key in ("fiera-fioraio", "fiera-osteria"):
        portal = scene[key]
        x, _, z = portal["position"]
        for dx in (-.908, .908):
            for dz in (-3.265, 3.265):
                anchor = (x+dx, 5.536, z+dz*portal["scale"][2])
                require(any(all(abs(a-p) <= h+tol for a, p, h, tol in
                                zip(anchor, o["position"], o["halfExtents"], (.05, .02, .10)))
                            for o in objects if o["kind"] == "box" and o.get("blocksMovement")),
                        key+" unsupported anchor")
    for o in objects:
        if o["name"] in ("Market movable cover", "Mercato | Herb bed"):
            require(same_scalar(o["position"][1], o["halfExtents"][1]), o["id"]+" raised cover")
    return len(expected)


def verify_fiera(root, objects, by_id, verify_mesh):
    count = check_scene(objects)
    require({k for k, row in by_id.items() if row.get("source") == fiera.SCRIPT}
            == {fiera.PREFIX+p for p in fiera.PARTS}, "kit catalog")
    images = {check_part(root, part, by_id, verify_mesh) for part in fiera.PARTS}
    require(len(images) == 1, "inconsistent atlas")
    print(f"Fiera verified {count} assemblies, 7 single-primitive GLBs, 21 LODs and 8 wall anchors")
