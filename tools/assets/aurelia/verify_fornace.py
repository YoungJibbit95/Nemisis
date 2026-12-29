"""Fornace geometry, support and exact, linked collision in schema 3."""
from hashlib import sha256
import json

import ceramica
import fornace
from verify_approdo import intersections
from verify_giardino import KIT, parse_glb, check_triangles
from verify_riva import stream
from world_precision import same_scalar, same_vector


def require(ok, label):
    if not ok:
        raise ValueError("Fornace " + label)


def verify_court(objects):
    expected = {o["id"]: o for o in (*fornace.objects(), *ceramica.objects())}
    items = {o["id"]: o for o in objects
             if o["id"].startswith(("fornace-", "ceramica-", "vic-fornace"))}
    require(items.keys() == expected.keys(), "missing or extra components")
    for key, ref in expected.items():
        actual = items[key]
        for field in ("kind", "assetId", "textureAssetId", "textureTiling", "blocksMovement"):
            require(actual.get(field) == ref.get(field), key + " " + field)
        for field in ("position", "rotationDegrees", "scale", "halfExtents"):
            default = (0, 0, 0) if field == "rotationDegrees" else ()
            require(same_vector(actual.get(field, default), ref.get(field, default)), key + " " + field)

    # Independent of the recipe, retain two full 7.2 m runs at 180 mm per rise.
    for side, x in (("w", -44.58), ("e", -35.42)):
        for i in range(18):
            step = items[f"fornace-scala-{side}-{i+1:02}"]
            require(same_vector(step["position"], (x, (i+1)*.09, -13.2-i*.4))
                    and same_vector(step["halfExtents"], (1.26, (i+1)*.09, .2))
                    and step["textureAssetId"] == "tex_acg_limestone_check_basecolor",
                    step["id"] + " bearing")
    for key, y, h in (("fornace-loggia", 3.24, .1425),
                      ("ceramica-banco-core", 1.18, .59), ("ceramica-loggia-core", 4.42, .59)):
        item = items[key]
        require(same_scalar(item["halfExtents"][1], h) and same_scalar(item["position"][1], y-h),
                key + " height")
    # The previously solid Fornace already contributed one core to the city count.
    return {k for k, o in items.items() if o["kind"] == "box"} - {"vic-fornace-core"}


def verify_contacts(key, vertices, ids):
    def hits(x, z):
        return list(intersections(vertices, ids, x+40, z+17))

    if key == fornace.NAME:
        for x in (-44.30, -42, -40, -38, -35.70):
            heights = hits(x, -21.45)
            require(any(abs(y-3.24) < .008 for y in heights), "upper floor")
            require(any(5.8 < y < 6.6 for y in heights), "missing upper shelter")
            require(not any(3.25 < y < 5.04 for y in heights), "upper passage")
        for x, z in ((-40, -9.45), (-33.99, -11.2), (-40, -21.45)):
            require(not any(.12 < y < 1.8 for y in hits(x, z)), "closed entrance or arcade")
        require(not any(y > 2.4 for y in hits(-40, -17.5)), "covered skylight")
    else:
        for x, z in ((-41.95, -16), (-38.05, -18.2), (-40, -21.7),
                     (-40, -9.5), (-33.9, -11.2)):
            require(any(0 < y < .008 for y in hits(x, z)), "missing paving")
        for x, z, top in ((-40, -15.8, 1.18), (-40, -22.94, 4.42), (-39, -23.19, .93)):
            require(any(abs(y-top) < .008 for y in hits(x, z)), "uncovered solid")


def verify_fornace(root, objects, catalog, verify_mesh):
    additional = verify_court(objects)
    totals = [12 * (1 + len(additional))] * 3
    for model in (fornace, ceramica):
        key = model.NAME
        row = catalog[key]
        path = root / KIT / (key + ".glb")
        raw = path.read_bytes()
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        require(row["id"] == meta["id"] == key and row["estimated_bytes"] == len(raw)
                and row["source"] == meta["source"] == model.SCRIPT
                and row["cooked"] == meta["export"] == path.relative_to(root).as_posix()
                and meta["sha256"] == sha256(raw).hexdigest()
                and meta["license"] == "Original Nemisis artwork" and meta["external_assets"] == []
                and "collision-box" not in row["tags"], key + " catalog")
        verify_mesh(raw, meta, key)
        doc, views = parse_glb(raw)
        primitive, = doc["meshes"][0]["primitives"]
        positions = stream(doc, views, primitive["attributes"]["POSITION"], "3f")
        normals = stream(doc, views, primitive["attributes"]["NORMAL"], "3f")
        for lod, ref in enumerate((primitive["indices"], *primitive["extras"]["novacoreIndexLods"])):
            ids = [i for i, in stream(doc, views, ref, "H")]
            check_triangles(positions, normals, ids, key)
            verify_contacts(key, positions, ids)
            totals[lod] += len(ids)//3
    require(all(v <= cap for v, cap in zip(totals, (28000, 17500, 5948))), "tier budget")
    print("Fornace 36 treads, both entrances, skylight and solid cover. Triangles with boxes", totals)
