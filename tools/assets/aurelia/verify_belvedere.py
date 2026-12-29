"""Verify the playable path between the pavilion and the Mercato."""
from hashlib import sha256
import json

from verify_approdo import intersections
from verify_giardino import KIT, parse_glb, check_triangles
from verify_loggiato import verify_loggiato, verify_loggiato_scene
from verify_riva import stream
from world_precision import same_vector


def require(ok, label):
    if not ok:
        raise ValueError("Belvedere " + label)


def verify_passage(objects):
    expected = verify_loggiato_scene(objects)
    items = {o["id"]: o for o in objects}
    for model, centre in (("strada", (-73.975, 0, 12)), ("riparo", (-83, 0, 15))):
        key = model + "-belvedere"
        obj = items.get(key, {})
        require(obj.get("kind") == "mesh" and not obj.get("blocksMovement")
                and obj.get("assetId") == "env_aur_" + model + "_belvedere"
                and same_vector(obj["position"], centre)
                and same_vector(obj["scale"], (1, 1, 1))
                and same_vector(obj["rotationDegrees"], (0, 0, 0)), key)
    core = "riparo-belvedere-core"
    body = items.get(core, {})
    require(body.get("kind") == "box" and body.get("blocksMovement") is True
            and same_vector(body["position"], (-83, .707, 14.92))
            and same_vector(body["halfExtents"], (1.22, .707, .43))
            and same_vector(body.get("rotationDegrees", (0, 0, 0)), (0, 0, 0)), core)
    support = items["obj-0070"]
    require(support["kind"] == "box" and same_vector(support["position"], (-99, .0482, 12))
            and same_vector(support["halfExtents"], (39, .012, 2)), "path support")
    return expected | {core}


def check_surface(model, positions, indices):
    def height(x, z):
        hits = list(intersections(positions, indices, x, z))
        require(hits, model + " missing surface")
        return max(hits)

    if model == "strada":
        for x in (-11, -6.5, 0, 4, 8, 11):
            for z in (-.6, 0, .6):
                require(.0602 < height(x, z) < .0623, "gravel reveal")
        for x in (-13.925, 13.925):
            require(height(x, 0) < .0602, "exposed gravel end")
    else:
        # Bound the transition from the road and both entrances to the rear lane.
        for x in (-1.9, 1.9):
            for z in (-1.01, -.6, 0, .6, 1.05):
                require(.038 < height(x, z) < .065, "flank paving")
        for x in (-1, 0, 1):
            require(.038 < height(x, 1.05) < .055, "rear paving")
            require(height(x, -.08) >= 1.424, "exposed core")
        for x in (-1.22, 1.22):
            for z in (-.51, .35):
                require(1.42 < height(x, z) < 1.47, "coping")


def verify_belvedere(root, objects, catalog, verify_mesh):
    verify_passage(objects)
    verify_loggiato(root, objects, catalog, verify_mesh)
    for model in ("strada", "riparo"):
        name = "env_aur_" + model + "_belvedere"
        row = catalog[name]
        path = root / KIT / (name + ".glb")
        raw = path.read_bytes()
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        require(meta["id"] == row["id"] == name and row["estimated_bytes"] == len(raw)
                and row["cooked"] == meta["export"] == path.relative_to(root).as_posix()
                and row["source"] == meta["source"] == "tools/assets/aurelia/" + model + ".py"
                and sha256(raw).hexdigest() == meta["sha256"]
                and "collision-box" not in row["tags"], name)
        require(meta["license"] == "CC0-1.0" and meta["external_assets"] and meta["attribution"],
                name + " provenance")
        for key, pin in meta["input_sha256"].items():
            file = root / key if key.endswith(".glb") else root / KIT / (key + ".glb")
            require(sha256(file.read_bytes()).hexdigest() == pin and
                    json.loads(file.with_suffix(".metadata.json").read_bytes())["license"] == "CC0-1.0",
                    name + " source " + key)
        verify_mesh(raw, meta, name)
        doc, views = parse_glb(raw)
        primitive, = doc["meshes"][0]["primitives"]
        positions = stream(doc, views, primitive["attributes"]["POSITION"], "3f")
        normals = stream(doc, views, primitive["attributes"]["NORMAL"], "3f")
        for ref in (primitive["indices"], *primitive["extras"]["novacoreIndexLods"]):
            indices = [i for i, in stream(doc, views, ref, "H")]
            check_triangles(positions, normals, indices, name)
            check_surface(model, positions, indices)
    print("Belvedere gravel, low cover and two paved entrances verified at all three LODs")
