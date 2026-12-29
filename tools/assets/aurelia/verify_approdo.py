"""Verify the shipped landing, including its world-space support, without art tools."""
from hashlib import sha256
import json
import math

import approdo
from verify_citrus import image_size
from verify_giardino import KIT, check_triangles, parse_glb
from verify_riva import stream
from world_precision import same_vector


def require(condition, label):
    if not condition:
        raise ValueError(f"Approdo: {label}")


def verify_material(key, doc, views, source, original, meta):
    ref, images = parse_glb(source)
    require(meta["license"] == original["license"] == "CC0-1.0"
            and (meta.get("attribution") or meta.get("external_assets"))
            and all(meta.get(k) == original.get(k) for k in
                    ("attribution", "external_assets", "license_url", "authors")), key+" credits")
    mat, src = doc["materials"][0], ref["materials"][0]
    pbr = mat["pbrMetallicRoughness"]
    require(len(doc["images"]) == 3 and mat.get("alphaMode", "OPAQUE") == "OPAQUE" and
            doc["textures"] == ref["textures"] and doc.get("samplers") == ref.get("samplers") and
            mat["normalTexture"] == src["normalTexture"] and
            mat.get("occlusionTexture") == src.get("occlusionTexture") and
            all(pbr[k] == src["pbrMetallicRoughness"][k]
                for k in ("baseColorTexture", "metallicRoughnessTexture")), key+" PBR bindings")
    for i, (image, baseline) in enumerate(zip(doc["images"], ref["images"], strict=True)):
        payload = views[image["bufferView"]]
        require("uri" not in image, key+" external image")
        if key == approdo.CAP:
            side = (1024, 512, 512)[i]
            require(image_size(bytes(payload), image["mimeType"]) == (side, side)
                    and meta["texture_sizes"][i] == [side, side], key+" runoff texture")
        elif key == approdo.BANK and i == 0:
            require(image["mimeType"] == "image/jpeg"
                    and image_size(bytes(payload), image["mimeType"]) == (1024, 1024)
                    and payload != images[baseline["bufferView"]], key+" worn gravel")
        else:
            require(image["mimeType"] == baseline["mimeType"]
                    and payload == images[baseline["bufferView"]], key+" texture mismatch")
    if key == approdo.DECK:
        bronze = doc["materials"][1]["pbrMetallicRoughness"]
        require(bronze["metallicFactor"] > .7 and 0 < bronze["roughnessFactor"] < .6,
                key+" bronze inlay")


def verify_mesh(root, key, catalog):
    source, kind, category = approdo.RECIPES[key]
    row = catalog[key]
    path = root / KIT / (key+".glb")
    data = path.read_bytes()
    meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
    tags = set(row["tags"])
    require(row["id"] == meta["id"] == key and row["kind"] == "mesh" and row["streamable"]
            and row["source"] == meta["source"] == approdo.SCRIPT
            and row["cooked"] == meta["export"] == path.relative_to(root).as_posix()
            and row["estimated_bytes"] == len(data) and "collision-box" not in tags
            and {"aurelia", "pbr", "cc0", "object:"+kind, "category:"+category} <= tags
            and meta["collision"] == "visual_only" and meta["runtime_up_axis"] == "Y"
            and meta["scale_meters"] and meta["origin"] == "local_ground", key+" catalog")
    src = root / source
    raw = src.read_bytes()
    credits = json.loads(src.with_suffix(".metadata.json").read_bytes())
    require(sha256(data).hexdigest() == meta["sha256"]
            and catalog[credits["id"]]["cooked"] == source
            and sha256(raw).hexdigest() == credits["sha256"] == approdo.INPUTS[source]
            and meta["input_sha256"] == {source: approdo.INPUTS[source]}, key+" digest")
    doc, views = parse_glb(data)
    (mesh,) = doc["meshes"]
    require(doc["scene"] == 0 and doc["scenes"] == [{"nodes": [0]}]
            and doc["nodes"] == [{"name": key, "mesh": 0}]
            and len(mesh["primitives"]) == len(doc["materials"]) == (2 if key == approdo.DECK else 1),
            key+" scene")
    verify_material(key, doc, views, raw, credits, meta)
    points, totals = [], [0, 0, 0]
    for slot, p in enumerate(mesh["primitives"]):
        require(p["material"] == slot and p.get("mode", 4) == 4, key+" primitive")
        attrs = p["attributes"]
        pos = stream(doc, views, attrs["POSITION"], "3f")
        normals = stream(doc, views, attrs["NORMAL"], "3f")
        uv = stream(doc, views, attrs["TEXCOORD_0"], "2f")
        tangents = stream(doc, views, attrs["TANGENT"], "4f")
        for xyz, n, pair, t in zip(pos, normals, uv, tangents, strict=True):
            require(all(map(math.isfinite, xyz+pair)) and abs(math.hypot(*n)-1) < 1e-5
                    and abs(math.hypot(*t[:3])-1) < 1e-5 and t[3] in (-1, 1)
                    and abs(sum(a*b for a, b in zip(n, t))) < 1e-5, key+" vertex frame")
        points.extend(pos)
        bounds = doc["accessors"][attrs["POSITION"]]
        require(all(same_vector(bounds[k], [op(axis) for axis in zip(*pos)])
                    for k, op in (("min", min), ("max", max))), key+" bounds")
        levels = [p["indices"], *p["extras"]["novacoreIndexLods"]]
        require(len(levels) == 3, key+" index LODs")
        lods = []
        for level, index in enumerate(levels):
            ids = [i for i, in stream(doc, views, index, "H")]
            require(ids and len(ids) % 3 == 0 and max(ids) < len(pos), key+" index range")
            check_triangles(pos, normals, ids, key)
            totals[level] += len(ids)//3
            lods.append(ids)
        if slot == 0:
            support = pos, lods
        else:
            # The wind rose must sit just above the paving, even at a distance.
            stone, levels = support
            for ids, base in zip(lods, levels, strict=True):
                for x, y, z in {pos[i] for i in ids}:
                    height = max(intersections(stone, base, x, z), default=-math.inf)
                    require(0 < y-height < .002, key+" detached or buried bronze")
    size = [max(axis)-min(axis) for axis in zip(*points)]
    require(math.dist(size, meta["dimensions_m"]) < 2e-6 and totals == meta["index_lod_triangles"]
            and meta["triangles"] == totals[0] > totals[1] > totals[2] > 0, key+" dimensions or LODs")
    return support


def intersections(points, ids, x, z):
    """Intersect a vertical line with the indexed faces, including undersides."""
    indices = iter(ids)
    for i, j, k in zip(indices, indices, indices, strict=True):
        a, b, c = points[i], points[j], points[k]
        if x < min(a[0], b[0], c[0]) or x > max(a[0], b[0], c[0]):
            continue
        bx, bz, cx, cz = b[0]-a[0], b[2]-a[2], c[0]-a[0], c[2]-a[2]
        area = bx*cz-bz*cx
        if abs(area) > 1e-10:
            dx, dz = x-a[0], z-a[2]
            u, v = (dx*cz-dz*cx)/area, (bx*dz-bz*dx)/area
            if min(u, v, 1-u-v) >= -1e-6:
                yield a[1]+u*(b[1]-a[1])+v*(c[1]-a[1])


def verify_support(item, core, geometry):
    pos, lods = geometry
    x, y, z = item["position"]
    sx, sy, sz = item["scale"]
    angle = math.radians(item["rotationDegrees"][1])
    c, s = math.cos(angle), math.sin(angle)
    points = [(x+c*sx*u+s*sz*w, y+sy*v, z-s*sx*u+c*sz*w) for u, v, w in pos]
    px, py, pz = core["position"]
    w, h, d = core["halfExtents"]
    name = item["id"]
    cover = item["assetId"] == approdo.CAP
    if cover:
        sites = [(px+i*w, pz+j*d) for i in (-1, 0, 1) for j in (-1, 0, 1)]
    else:
        # Use the same tread centres and lane offsets as checkApprodo.
        stops = {"approdo-greto": (-43.82, -40.66), "approdo-gradino": (-39.96,),
                 "approdo-rosa": (-38.37, -37.82)}
        sites = [(u, v) for u in (-128.28, -127.95, -127.69) for v in stops[name]]
        if item["assetId"] == approdo.BANK:
            sites += [(px+i*w, pz+j*d) for i in (-1, 1) for j in (-1, 0, 1)]
    worst = 0.
    for u, v in sites:
        require(abs(u-px) <= w+1e-6 and abs(v-pz) <= d+1e-6, name+" misses lane")
        for level, ids in enumerate(lods):
            hits = list(intersections(points, ids, u, v))
            label = f"{name} LOD{level} at {u:g}, {v:g}"
            require(hits, label+" hole")
            offset = max(hits)-(py+h)
            if cover:
                require(min(hits) < 0 and offset >= -.002, label+" exposed rock footing")
            else:
                require(0 < offset < .008, f"{label} tread offset {offset*1000:.2f} mm")
                worst = max(worst, abs(offset))
    return worst


def verify_approdo(root, objects, by_id):
    scene = {o["id"]: o for o in objects}
    require(len(scene) == len(objects) < 8192, "duplicate IDs or world capacity")
    require({k for k, row in by_id.items() if row.get("source") == approdo.SCRIPT}
            == set(approdo.RECIPES), "unexpected recipe catalog entries")
    expected = [*approdo.objects(), *approdo.footings()]
    require({o["id"] for o in expected} ==
            {k for k in scene if k.startswith("approdo-")}, "missing or extra placement")
    for ref in expected:
        item = scene[ref["id"]]
        for key, value in ref.items():
            if isinstance(value, list):
                require(same_vector(item.get(key, []), value), ref["id"]+" "+key)
            else:
                require(item.get(key) == value, ref["id"]+" "+key)
        if ref["kind"] == "mesh":
            require(not item.get("blocksMovement"), ref["id"]+" double collision")
        else:
            require(by_id[item["textureAssetId"]]["kind"] == "texture", ref["id"]+" texture")
    meshes = {key: verify_mesh(root, key, by_id) for key in approdo.RECIPES}
    worst = max(verify_support(scene[ref["id"]], scene[ref["id"]+"-core"], meshes[ref["assetId"]])
                for ref in approdo.objects())
    print("Approdo verified three CC0 meshes, three LODs, three lanes and three rock footings,"
          f" max tread offset {1000*worst:.2f} mm")
