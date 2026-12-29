"""Create nested mesh-only visibility inputs, independent of WorldDocument limits."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import random
import struct

from scene import ROOT, REFERENCE, CATALOG

COUNTS = (10_000, 50_000, 100_000)
RECORD = struct.Struct("<I7f")
PLANTS = ("env_aur_oxalis", "env_aur_vinca", "env_aur_taraxacum", "env_botany_grass_medium_02_a",
          "env_botany_grass_medium_02_c", "env_botany_celandine_01_c")
SEED = 620029


def digest(data):
    return hashlib.sha256(data).hexdigest()


def describe(key, source):
    glb = source.read_bytes()
    magic, version, length, size, kind = struct.unpack_from("<4sIII4s", glb)
    if (magic, version, length, kind) != (b"glTF", 2, len(glb), b"JSON"):
        raise ValueError(f"{key} must be a cooked glTF binary")
    doc = json.loads(glb[20:20+size])
    node, = doc["nodes"]
    if node["mesh"] != 0 or set(node).intersection(("translation", "rotation", "matrix", "scale")):
        raise ValueError(f"{key} must use baked mesh space")
    primitives = []
    for p in doc["meshes"][0]["primitives"]:
        accessor = doc["accessors"][p["attributes"]["POSITION"]]
        levels = [p["indices"], *p.get("extras", {}).get("novacoreIndexLods", [])]
        counts = [doc["accessors"][i]["count"] for i in levels]
        if p.get("mode", 4) != 4 or any(n % 3 or not n for n in counts):
            raise ValueError(f"Invalid triangle stream in {key}")
        primitives.append(dict(lo=accessor["min"], hi=accessor["max"], material=p["material"],
                               triangles=[n//3 for n in counts]))
    return dict(assetId=key, sha256=digest(glb), bytes=len(glb), primitives=primitives)


def roots(meshes):
    """Sample real turf footprints on a global grid. Keep overlapping mats disjoint."""
    cells = {}
    for o in meshes:
        key = o["assetId"]
        if not key.startswith("env_aur_erba_") or o["scale"][1] < .4:
            continue
        x, y, z = o["position"]
        sx, _, sz = o["scale"]
        yaw = o["rotationDegrees"][1]
        if yaw % 90:
            continue
        if yaw % 180:
            sx, sz = sz, sx
        size = int(key[-2])
        rx, rz = sx*size*.5-.16, sz*size*.5-.16
        for ix in range(math.ceil(4*(x-rx)), math.floor(4*(x+rx))+1):
            for iz in range(math.ceil(4*(z-rz)), math.floor(4*(z+rz))+1):
                cells.setdefault((ix, iz), y)
    return cells


def generate(root, out):
    raw = (root/REFERENCE).read_bytes()
    meshes = [q for q in json.loads(raw)["objects"] if q["kind"] == "mesh"]
    catalog = {o["id"]:o for o in json.loads((root/CATALOG).read_bytes())["assets"]}
    keys = sorted({q["assetId"] for q in meshes}.union(PLANTS))
    index = {k:i for i,k in enumerate(keys)}
    assets = [describe(k, root/catalog[k]["cooked"]) for k in keys]
    data = bytearray()
    for o in meshes:
        rx, yaw, rz = o["rotationDegrees"]
        if rx or rz:
            raise ValueError(f"Unsupported tilted mesh {o['id']}")
        data.extend(RECORD.pack(index[o["assetId"]], *o["position"], yaw, *o["scale"]))
    cells = roots(meshes)
    pool = sorted(cells)
    rng = random.Random(SEED)
    rng.shuffle(pool)
    required = max(COUNTS)-len(meshes)
    if required > len(pool) or min(COUNTS) < len(meshes):
        raise ValueError("Insufficient independent planting sites or excessive base scene")
    for ix, iz in pool[:required]:
        x, z = ix*.25+rng.uniform(-.052,.052), iz*.25+rng.uniform(-.052,.052)
        # Cluster local species, with a second species occasionally breaking up the patch.
        species = ((ix//8)*23 ^ (iz//8)*113) % len(PLANTS)
        if rng.random() < .32:
            species = rng.randrange(len(PLANTS))
        scale = rng.uniform(.72, 1.18)
        data.extend(RECORD.pack(index[PLANTS[species]], x, cells[ix,iz], z,
                                rng.uniform(-180,180), scale, scale*rng.uniform(.85,1.12), scale))
    out.mkdir(parents=True, exist_ok=True)
    cases = []
    for count in COUNTS:
        chunk = data[:RECORD.size*count]
        filename = f"mesh-{count}.bin"
        (out/filename).write_bytes(chunk)
        cases.append(dict(file=filename, count=count, bytes=len(chunk), sha256=digest(chunk)))
    manifest = dict(version=1, mapSha256=digest(raw), seed=SEED, meshPrefix=len(meshes),
                    format=RECORD.format, stride=RECORD.size,
                    fields=["assetIndex","x","y","z","yawDegrees","scaleX","scaleY","scaleZ"],
                    assets=assets, cases=cases)
    (out/"manifest.json").write_text(json.dumps(manifest, indent=2)+"\n", encoding="utf-8")
    print(len(meshes), "map meshes,", len(pool), "planting cells,", len(keys), "assets")
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    generate(args.root, args.out)
