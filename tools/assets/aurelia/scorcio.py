"""Rebuild the park to bridge connector with the shipped CC0 surface scans."""
import argparse
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path

from approdo import INPUTS, ROCK, SOIL, pack
from scorcio_geometry import ORIGIN, masonry, path
from verify_giardino import KIT, parse_glb

SCRIPT = "tools/assets/aurelia/scorcio.py"
TRAIL = "env_aur_scorcio_traccia"
LOW = "env_aur_scorcio_muretto"
HIGH = "env_aur_scorcio_pilastro"
RECIPES = {
    TRAIL: (SOIL, "Terrain", "Nature/Ground"),
    LOW: (ROCK, "Walls", "Architecture/Walls"),
    HIGH: (ROCK, "Walls", "Architecture/Walls"),
}
WALLS = {
    # asset, x, z, half width, half depth, height
    "muretto": (LOW, -134.8, -45.3, .45, 1.05, .90),
    "pilastro": (HIGH, -131.9, -47.55, .475, .875, 1.95),
}
PLANTS = (
    ("cypress", -132.55, -49.17, .87, 67),
    ("cypress_aria", -131.27, -49.38, .65, 123),
    ("bosco_oleandro", -132.66, -48.42, .83, 45),
    ("myrtle", -131.12, -48.46, .71, 62),
    ("bosco_ginestra", -134.78, -46.97, .87, 227),
    ("myrtle", -135.59, -47.08, .73, 158),
    ("bosco_ginestra", -136.17, -47.34, .54, 95),
    ("myrtle", -134.76, -43.99, .44, 35),
    ("bosco_ginestra", -130.84, -47.06, .65, 310),
    ("bosco_oleandro", -129.38, -47.87, .87, 16),
    ("myrtle", -128.44, -47.71, .66, 269),
    ("bosco_ginestra", -126.85, -47.45, .73, 208),
    ("cypress", -111.08, -47.39, .79, 205),
    ("myrtle", -110.56, -46.94, .78, 42),
    ("bosco_ginestra", -109.91, -47.09, .74, 164),
    ("bosco_ginestra", -101.96, -46.58, .71, 226),
    ("myrtle", -101.17, -46.43, .64, 194),
)


def objects():
    def mesh(key, asset, position, yaw=0, scale=1):
        return dict(id="scorcio-"+key, name="Scorcio | "+key, kind="mesh", assetId=asset,
                    position=list(position), rotationDegrees=[0, yaw, 0], scale=[scale]*3)
    yield mesh("traccia", TRAIL, ORIGIN)
    for key, (asset, x, z, w, d, h) in WALLS.items():
        yield mesh(key, asset, (x, 0, z))
        yield dict(id="scorcio-"+key+"-core", name="Scorcio | Muratura "+key, kind="box",
                   position=[x, h/2, z], halfExtents=[w, h/2, d], blocksMovement=True,
                   textureAssetId="tex_acg_limestone_check_basecolor", textureTiling=2)
    for i, (species, x, z, scale, yaw) in enumerate(PLANTS):
        yield mesh(f"aiuola-{i:02}", "env_aur_"+species, (x, .018, z), (yaw+180) % 360-180, scale)


def cook(root, key):
    source, kind, category = RECIPES[key]
    original = root/source
    data = original.read_bytes()
    if sha256(data).hexdigest() != INPUTS[source]:
        raise ValueError(f"unrecognised input {source}")
    doc, images = parse_glb(data)
    if key == TRAIL:
        from approdo_surface import shingle
        images = shingle(doc, images)
        surfaces = path()
        colors = ((.99, .86, .71), (.66, .64, .57))
    else:
        from approdo_surface import bake
        images = bake(doc, images)
        surfaces = masonry(key == HIGH)
        colors = ((.87, .77, .596), (.70, .531, .366), (.49, .405, .325))
    template, = doc["materials"]
    doc["materials"] = []
    for i, color in enumerate(colors):
        mat = deepcopy(template)
        mat["name"] = f"Scorcio {key} {i}"
        mat["pbrMetallicRoughness"].update(baseColorFactor=[*color, 1], metallicFactor=0)
        doc["materials"].append(mat)
    data, dimensions = pack(key, doc, images, surfaces)
    credits = json.loads(original.with_suffix(".metadata.json").read_bytes())
    meta = {k: credits[k] for k in ("scale_meters", "runtime_up_axis", "gameplay_forward_axis",
                                     "sockets", "texture_sizes", "license", "attribution", "external_assets",
                                     "license_url", "authors", "surface_pixels") if k in credits}
    if key != TRAIL:
        meta["surface_pixels"] = [1024, 1024]
        meta["texture_sizes"] = [[1024, 1024], [512, 512], [512, 512]]
    counts = [sum(len(surface.levels[i]) for surface in surfaces) for i in range(3)]
    meta.update(id=key, source=SCRIPT, export=(KIT/(key+".glb")).as_posix(), origin="local_ground",
                dimensions_m=dimensions, triangles=counts[0], collision="visual_only", category=category,
                index_lod_triangles=counts, lods=[key+f"_lod{i}" for i in range(3)],
                input_sha256={source: INPUTS[source]}, sha256=sha256(data).hexdigest())
    tags = ["environment", "aurelia", "pbr", "cc0", "object:"+kind, "category:"+category]
    row = dict(id=key, kind="mesh", source=SCRIPT, cooked=meta["export"], streamable=True,
               priority=40, estimated_bytes=len(data), tags=tags)
    return data, meta, row


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    records = []
    for key in RECIPES:
        data, meta, row = cook(args.root, key)
        output = args.output_root/meta["export"]
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(data)
        output.with_suffix(".metadata.json").write_bytes((json.dumps(meta, indent=2)+"\n").encode())
        records.append(row)
    (args.output_root/"scorcio.json").write_bytes((json.dumps(records, indent=2)+"\n").encode())
