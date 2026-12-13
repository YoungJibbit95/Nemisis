"""Cook the two CC0 SceneCrate buildings with the ambientCG surface kit.

Place forest-cabin.zip and desert-outpost.zip from the pinned source URLs
in --cache. No example scripts are extracted or run. Requires NumPy and Pillow.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import struct
import zipfile

import numpy as np
from PIL import Image

from bake_studio_thumbnails import transform

ROOT = Path(__file__).resolve().parents[2]
KIT = Path("assets/generated/scenecrate")
SOURCE = "tools/assets/cook_scenecrate.py"
SURFACES = {
    "wood_parquet": ("timber", "plank", "cedar"),
    "pale_concrete": ("stone", "plaster", "paving", "terracotta"),
    "rusted_plates": ("roof", "weathered copper", "wrought iron"),
}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_glb(data):
    magic, version, size, length, kind = struct.unpack_from("<5I", data)
    if (magic, version, size, kind) != (0x46546C67, 2, len(data), 0x4E4F534A):
        raise ValueError("Malformed input GLB")
    return json.loads(data[20:20+length]), data[28+length:]


def write_glb(path, doc, raw):
    doc["buffers"] = [{"byteLength": len(raw)}]
    payload = json.dumps(doc, separators=(",", ":"), allow_nan=False).encode()
    payload += b" " * (-len(payload) % 4)
    raw.extend(bytes(-len(raw) % 4))
    header = struct.pack("<5I", 0x46546C67, 2, 28 + len(payload) + len(raw), len(payload), 0x4E4F534A)
    path.write_bytes(header + payload + struct.pack("<II", len(raw), 0x004E4942) + raw)


def chunk(doc, raw, index):
    view = doc["bufferViews"][index]
    offset = view.get("byteOffset", 0)
    return raw[offset:offset+view["byteLength"]]


def surface_maps(root, slug, expected):
    data = (root / f"env_acg_{slug}_tile_2m.glb").read_bytes()
    if sha(data) != expected:
        raise ValueError(f"{slug} changed, review before cooking")
    doc, raw = read_glb(data)
    color, normal, orm = [chunk(doc, raw, image["bufferView"]) for image in doc["images"]]
    # Keep the authored cedar, sandstone and patina tints. Use luminance
    # variation from each texture as a neutral detail map over those linear factors.
    with Image.open(io.BytesIO(color)) as image:
        luma = np.asarray(image.convert("L"), dtype=float)
    detail = Image.fromarray(np.uint8(np.clip(200. + (luma - luma.mean()) * 1.15, 0, 255)))
    output = io.BytesIO()
    detail.convert("RGB").save(output, "JPEG", quality=91, subsampling=0)
    return [(output.getvalue(), "image/jpeg"), (normal, "image/jpeg"), (orm, "image/png")]


def project(points):
    # Per-face planar UVs in metre space also cover the source's UV-less pieces.
    edges = points[:, 1:] - points[:, :1]
    normal = np.cross(edges[:, 0], edges[:, 1])
    axis = np.argmax(abs(normal), axis=1)
    uv = np.empty((*points.shape[:2], 2))
    for i, axes in enumerate(((2, 1), (0, 2), (0, 1))):
        mask = axis == i
        uv[mask] = points[mask][:, :, axes]
        uv[mask, :, 0] *= np.where(normal[mask, i] < 0, -1, 1)[:, None]
    uv[axis == 0, :, 0] *= -1
    uv[axis != 1, :, 1] *= -1
    return uv * .5


def merged_primitives(model, source):
    def read(index):
        acc = model["accessors"][index]
        data = chunk(model, source, acc["bufferView"])
        dtype = {5123: "<u2", 5125: "<u4", 5126: "<f4"}[acc["componentType"]]
        return np.frombuffer(data, dtype).reshape(acc["count"], -1)

    batches = [[] for _ in model["materials"]]
    for node in model["nodes"]:
        if node.get("children") or "skin" in node:
            raise ValueError("Expected static flat building")
        matrix = transform(node)
        linear = matrix[:3, :3]
        for prim in model["meshes"][node["mesh"]]["primitives"]:
            attrs = prim["attributes"]
            faces = read(prim["indices"]).reshape(-1, 3)
            xyz = read(attrs["POSITION"])[faces] @ linear.T + matrix[:3, 3]
            # Remove coincident cap vertices on the outpost dome and windows
            # after rounding to the same precision used by the glTF accessor.
            xyz = xyz.astype("<f4")
            edges = xyz[:, 1:] - xyz[:, :1]
            keep = np.linalg.norm(np.cross(edges[:, 0], edges[:, 1]), axis=1) > 1e-10
            faces, xyz = faces[keep], xyz[keep]
            normals = read(attrs["NORMAL"])[faces] @ np.linalg.inv(linear)
            normals /= np.linalg.norm(normals, axis=2, keepdims=True)
            batches[prim["material"]].append(np.concatenate((xyz, normals, project(xyz)), axis=2))
    for index, batch in enumerate(batches):
        values = np.concatenate(batch).reshape(-1, 8).astype("<f4")
        if not np.isfinite(values).all():
            raise ValueError("Nonfinite geometry")
        vertices, ids = np.unique(values, axis=0, return_inverse=True)
        yield index, vertices, ids.astype("<u2" if len(vertices) < 65536 else "<u4").reshape(-1)


def cook_mesh(path, original, maps):
    model, source = read_glb(original)
    raw = bytearray()
    primitives = []
    doc = dict(asset=dict(version="2.0", generator="Nemisis SceneCrate cook"), scene=0,
               scenes=[dict(nodes=[0])], nodes=[dict(name=path.stem, mesh=0)],
               meshes=[dict(primitives=primitives)], materials=model["materials"], bufferViews=[],
               accessors=[], images=[], textures=[])

    def view(data):
        raw.extend(bytes(-len(raw) % 4))
        doc["bufferViews"].append(dict(buffer=0, byteOffset=len(raw), byteLength=len(data)))
        raw.extend(data)
        return len(doc["bufferViews"]) - 1

    def attribute(data, kind, component=5126):
        acc = dict(bufferView=view(data.tobytes()), type=kind, componentType=component, count=len(data))
        if kind == "VEC3":
            acc.update(min=data.min(axis=0).tolist(), max=data.max(axis=0).tolist())
        doc["accessors"].append(acc)
        return len(doc["accessors"]) - 1

    for slug, names in SURFACES.items():
        first = len(doc["textures"])
        for data, mime in maps[slug]:
            doc["textures"].append(dict(source=len(doc["images"])))
            doc["images"].append(dict(bufferView=view(data), mimeType=mime))
        for mat in doc["materials"]:
            if any(name in mat["name"].lower() for name in names):
                pbr = mat["pbrMetallicRoughness"]
                pbr["baseColorTexture"] = dict(index=first)
                pbr["baseColorFactor"][:3] = [min(1., c * 1.44) for c in pbr["baseColorFactor"][:3]]
                pbr["metallicRoughnessTexture"] = dict(index=first+2)
                pbr["roughnessFactor"] = 1
                mat["normalTexture"] = dict(index=first+1, scale=.7)
                mat["occlusionTexture"] = dict(index=first+2)
    for index, vertices, ids in merged_primitives(model, source):
        attrs = dict(POSITION=attribute(vertices[:, :3], "VEC3"),
                     NORMAL=attribute(vertices[:, 3:6], "VEC3"),
                     TEXCOORD_0=attribute(vertices[:, 6:], "VEC2"))
        indices = attribute(ids, "SCALAR", 5123 if ids.itemsize == 2 else 5125)
        primitives.append(dict(attributes=attrs, material=index, indices=indices))
    write_glb(path, doc, raw)


def world(scene, name, ident):
    walk = scene["walk"]
    # Schema 3 boxes are visible. Use actual project textures for the
    # reference colliders and recess the ground to avoid coplanar faces.
    is_cabin = name == "cedarwatch-cabin"
    ground = "mossy_forest" if is_cabin else "brown_soil"
    # PlayerView starts along +Z. Turn the whole example around Y so the
    # entrance faces the player. A half-turn preserves the box extents.
    spawn_x, spawn_z = walk["spawn"]
    if spawn_z <= 0:
        raise ValueError(f"{name}: expected the approach on the positive Z side")
    objects = [
        dict(id="spawn", name="Approach", kind="marker", markerType="spawn",
             position=[-spawn_x, -.01, -9.4]),
        dict(id="ground", name="Walkable ground", kind="box", position=[0, -.11, 0],
             halfExtents=[10, .1, 10], blocksMovement=True,
             textureAssetId=f"tex_acg_{ground}_basecolor", textureTiling=10),
        dict(id="building", name=scene["name"], kind="mesh", assetId=ident,
             position=[0, 0, 0], rotationDegrees=[0, 180, 0], scale=[1, 1, 1]),
    ]
    for i, box in enumerate(walk["boxes"]):
        lo, hi = np.array(box["min"]), np.array(box["max"])
        timber = is_cabin or any(key in box["name"] for key in ("counter", "bench", "timber"))
        surface = "wood_parquet" if timber else "pale_concrete"
        objects.append(dict(id=f"solid-{i:02}", name=box["name"], kind="box",
                            textureAssetId=f"tex_acg_{surface}_basecolor", textureTiling=1,
                            position=(((lo+hi)/2) * [-1, 1, -1]).round(6).tolist(),
                            halfExtents=((hi-lo)/2).round(6).tolist(), blocksMovement=True))
    return dict(schemaVersion=3, id=name, objects=objects)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--materials", type=Path, default=ROOT / "assets/generated/ambientcg")
    parser.add_argument("--output-root", type=Path, default=ROOT)
    parser.add_argument("--records", type=Path)
    args = parser.parse_args()
    manifest = json.loads(Path(__file__).with_name("scenecrate_sources.json").read_text(encoding="utf-8"))
    maps = {slug: surface_maps(args.materials, slug, digest)
            for slug, digest in manifest["ambientcg_tiles"].items()}
    output = args.output_root / KIT
    output.mkdir(parents=True, exist_ok=True)
    worlds = args.output_root / "configs/maps"
    worlds.mkdir(parents=True, exist_ok=True)
    records = []
    for item in manifest["sources"]:
        path = args.cache / (item["slug"] + ".zip")
        if sha(path.read_bytes()) != item["sha256"]:
            raise ValueError(f"{path}: source checksum differs")
        with zipfile.ZipFile(path) as archive:
            model = archive.read("models/standard.glb")
            scene = json.loads(archive.read("scene.json"))
        name = item["name"]
        ident = "env_sc_" + name.replace("-", "_")
        glb = output / (ident + ".glb")
        cook_mesh(glb, model, maps)
        doc = world(scene, name, ident)
        (worlds / (name + ".world.json")).write_text(json.dumps(doc, indent=2) + "\n", encoding="utf-8", newline="\n")
        records.append(dict(id=ident, kind="mesh", source=SOURCE, cooked=(KIT / glb.name).as_posix(),
                            streamable=True, priority=44, estimated_bytes=glb.stat().st_size,
                            tags=["environment", "building", "architecture", "cc0", *name.split("-")]))
        print(ident, glb.stat().st_size, sha(glb.read_bytes()))
    if args.records:
        args.records.write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
