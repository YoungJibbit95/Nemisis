"""Cook the northwest landing from pinned, already shipped CC0 materials."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct

from approdo_geometry import bluff, gravel, landing, windrose
from verify_giardino import KIT, parse_glb

SCRIPT = "tools/assets/aurelia/approdo.py"
STONE = "assets/generated/ambientcg/env_acg_pale_concrete_tile_2m.glb"
ROCK = "assets/generated/terrain_hd/env_thd_weathered_concrete.glb"
SOIL = (KIT/"env_aur_selva_rocky_terrain_02.glb").as_posix()
INPUTS = {
    STONE: "338e8b3601ad47d0c99c08bce5b24ce1240e433b764681003a47dcd80842bb53",
    ROCK: "835085defd3c7eebd8aab7100cb8d179b1c2502537c83ee6cc838efad649b75e",
    SOIL: "99153848451c3b6a0f5151a3cfb6cd13e855b1df4b6b5dc466f0623d474e7431",
}
BANK = "env_aur_approdo_greto"
CAP = "env_aur_approdo_strati"
DECK = "env_aur_approdo_rosa"
RECIPES = {
    BANK: (SOIL, "Terrain", "Nature/Ground"),
    CAP: (ROCK, "Rocks", "Nature/Rocks"),
    DECK: (STONE, "Paving", "Surfaces/Paving"),
}
# The middle plane of the landing points at the bridge. The same stonework,
# bedded deeper, exposes only the first tread at the approach.
PLACEMENTS = (
    ("greto", "Ghiaia e deposito", BANK, (-127.95, 0, -40), 0, (1, 1, 1)),
    ("tramontana", "Scaglia alta", CAP, (-129.93, 0, -43.38), 0, (1, 1, 1)),
    ("levante", "Scaglia bassa", CAP, (-125.63, 0, -39.4), 180, (.73, .66, .79)),
    ("risacca", "Scoglio sommerso", CAP, (-124.92, -.197, -37.9), 90, (.68, .39, .73)),
    ("gradino", "Primo gradino", DECK, (-127.95, -.208, -39.07), 0, (.657, 1, 1)),
    ("rosa", "Rosa dei venti", DECK, (-127.95, 0, -38.34), 0, (.701, 1, 1)),
)


def objects():
    for key, label, asset, position, yaw, scale in PLACEMENTS:
        yield dict(id="approdo-"+key, name="Approdo | "+label, kind="mesh", assetId=asset,
                   position=list(position), rotationDegrees=[0, yaw, 0], scale=list(scale))


# StaticWorldMesh in the playtest imports decorative GLBs. Only these six
# buried world solids support characters and shots on both host and client.
SUPPORT = {
    # local object key: (world centre x,z, half widths x,z, support height)
    # Leave a capsule radius of park ground before the first step onto gravel.
    "greto": (-127.95, -42.025, .94, 2.025, .031),
    "tramontana": (-129.93, -43.38, .55, .758, 1.70),
    "levante": (-125.63, -39.4, .392, .605, 1.11),
    "risacca": (-124.92, -37.9, .55, .37, .451),
    "gradino": (-127.95, -39.67, .652, .338, .186),
    "rosa": (-127.95, -38.36, .675, .90, .392),
}


def footings():
    for key, (x, z, w, d, h) in SUPPORT.items():
        surface = "tex_acg_dark_gravel_basecolor" if key == "greto" else "tex_acg_limestone_check_basecolor"
        yield dict(id="approdo-"+key+"-core", name="Approdo | Letto "+key, kind="box",
                   position=[x, h/2, z], halfExtents=[w, h/2, d], blocksMovement=True,
                   textureAssetId=surface, textureTiling=2)


def pack(key, original, images, surfaces):
    doc = {"asset": {"version": "2.0", "generator": "Nemisis Approdo"},
           "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": key}],
           "materials": original["materials"], "textures": original["textures"], "images": [],
           "bufferViews": [], "accessors": []}
    if "samplers" in original:
        doc["samplers"] = original["samplers"]
    binary = bytearray()

    def view(data):
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(binary), "byteLength": len(data)})
        binary.extend(data)
        binary.extend(bytes(-len(binary) % 4))
        return len(doc["bufferViews"])-1

    def stream(values, width, scalar="f"):
        encode = struct.Struct(f"<{width}{scalar}").pack
        index = view(b"".join(encode(*row) for row in values))
        doc["accessors"].append({"bufferView": index, "componentType": 5126 if scalar == "f" else 5123,
                                 "type": "SCALAR" if width == 1 else f"VEC{width}", "count": len(values)})
        return len(doc["accessors"])-1

    if key in (DECK, CAP):
        stone = doc["materials"][0]
        stone["name"] = "Approdo | Warm weathered stone"
        pbr = stone["pbrMetallicRoughness"]
        pbr["baseColorFactor"] = [.73, .634, .50, 1] if key == DECK else [.58, .50, .40, 1]
        pbr["metallicFactor"] = 0
    if key == DECK:
        doc["materials"].append({"name": "Approdo | Bronze",
                                 "pbrMetallicRoughness": {"baseColorFactor": [.289, .104, .037, 1],
                                                          "roughnessFactor": .39, "metallicFactor": .82}})
    for image in original["images"]:
        doc["images"].append(dict(image, bufferView=view(images[image["bufferView"]])))
    primitives = []
    points = []
    for material, mesh in enumerate(surfaces):
        pos, normal, uv, tangent = zip(*mesh.vertices)
        attrs = {"POSITION": stream(pos, 3), "NORMAL": stream(normal, 3),
                 "TEXCOORD_0": stream(uv, 2), "TANGENT": stream(tangent, 4)}
        points.extend(pos)
        low, high = [[op(axis) for axis in zip(*pos)] for op in (min, max)]
        doc["accessors"][attrs["POSITION"]].update(min=low, max=high)
        indices = [stream([(v,) for tri in tris for v in tri], 1, "H") for tris in mesh.levels]
        primitives.append({"attributes": attrs, "indices": indices[0], "material": material,
                           "extras": {"novacoreIndexLods": indices[1:]}})
    doc["meshes"] = [{"name": key, "primitives": primitives}]
    doc["buffers"] = [{"byteLength": len(binary)}]
    raw = json.dumps(doc, separators=(",", ":")).encode("ascii")
    raw += b" " * (-len(raw) % 4)
    data = (struct.pack("<4sIII4s", b"glTF", 2, 28+len(raw)+len(binary), len(raw), b"JSON")
            + raw + struct.pack("<I4s", len(binary), b"BIN\0") + binary)
    return data, [round(max(axis)-min(axis), 6) for axis in zip(*points)]


def cook(root, key):
    source, kind, category = RECIPES[key]
    path = root/source
    data = path.read_bytes()
    if sha256(data).hexdigest() != INPUTS[source]:
        raise ValueError(f"unrecognised input {source}")
    doc, images = parse_glb(data)
    if key == BANK:
        from approdo_surface import shingle
        images = shingle(doc, images)
        surfaces = [gravel()]
    elif key == CAP:
        from approdo_surface import bake
        images = bake(doc, images)
        surfaces = [bluff()]
    else:
        surfaces = [landing(), windrose()]
    data, dimensions = pack(key, doc, images, surfaces)
    credits = json.loads(path.with_suffix(".metadata.json").read_bytes())
    meta = {k: credits[k] for k in ("category", "scale_meters", "runtime_up_axis", "gameplay_forward_axis",
                                     "sockets", "texture_sizes", "license", "attribution", "external_assets",
                                     "license_url", "authors", "surface_pixels") if k in credits}
    if key == CAP:
        meta["surface_pixels"] = [1024, 1024]
        meta["texture_sizes"] = [[1024, 1024], [512, 512], [512, 512]]
    counts = [sum(len(surface.levels[i]) for surface in surfaces) for i in range(3)]
    meta.update(id=key, source=SCRIPT, export=(KIT/(key+".glb")).as_posix(), origin="local_ground",
                dimensions_m=dimensions, triangles=counts[0], collision="visual_only",
                index_lod_triangles=counts, lods=[key+f"_lod{i}" for i in range(3)],
                input_sha256={source: INPUTS[source]}, sha256=sha256(data).hexdigest())
    tags = ["environment", "aurelia", "pbr", "cc0", "object:"+kind, "category:"+category]
    row = dict(id=key, kind="mesh", source=SCRIPT, cooked=meta["export"], streamable=True,
               priority=40, estimated_bytes=len(data), tags=tags)
    return data, meta, row


def export(root, output):
    rows = []
    for key in RECIPES:
        data, meta, row = cook(root, key)
        path = output/meta["export"]
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        path.with_suffix(".metadata.json").write_bytes((json.dumps(meta, indent=2)+"\n").encode())
        print(key, meta["index_lod_triangles"], len(data), meta["sha256"])
        rows.append(row)
    (output/"approdo.json").write_bytes((json.dumps(rows, indent=2)+"\n").encode())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    export(args.root, args.output_root)
