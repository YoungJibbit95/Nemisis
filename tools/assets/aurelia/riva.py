"""Fit an irregular stone beach to Aurelia's cooked pond. Standard library only."""

import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import struct

from verify_giardino import KIT, parse_glb

NAME = "env_aur_riva_ghiaia"
SCRIPT = "tools/assets/aurelia/riva.py"
SOIL = "env_aur_selva_rocky_terrain_02"
POND = "env_aur_lago_acqua"
INPUTS = {
    SOIL: "99153848451c3b6a0f5151a3cfb6cd13e855b1df4b6b5dc466f0623d474e7431",
    POND: "dd6c07ed9e749b4ba85b712d0fe3bf66322825a6917f01535638c1633678ba0a",
}


def geometry(water):
    # Follow the outer vertices of the cooked 65 x 65 water grid. Each radial
    # section starts under water and ends under the grass, without a skirt.
    edge = sorted((math.atan2(z, x), x, z) for i, (x, _, z) in enumerate(water)
                  if i % 65 in (0, 64) or i // 65 in (0, 64))
    vertices = []
    for angle, x, z in edge:
        # Narrow stony cuts alternate with the broader deposits at the bends.
        shoal = .5 + .31*math.sin(5*angle+.3) + .19*math.sin(13*angle-.8)
        rough = math.sin(29*angle+.8)*math.cos(17*angle)
        width = .34 + .80*shoal + .11*rough
        crest = .032 + .036*shoal + .011*rough
        height = (-.036, .005, .029, crest, .028+.31*crest, .022+.01*rough, -.018)
        # XZ texture coordinates stay in metres independent of bank width.
        for offset, y in zip((-.46, -.26, -.095, .08, .47*width, .82*width, width), height):
            px = x + offset*math.cos(angle)
            pz = z + offset*math.sin(angle)
            # Feather out completely under the bridge's western parapet.
            y -= max(0, min(1, (px-14.0)/.85))*.125
            vertices.append(tuple(round(v, 6) for v in (px, y, pz)))

    def faces(stride, columns):
        for i in range(0, len(edge), stride):
            a, b = 7*i, 7*((i+stride) % len(edge))
            for u, v in zip(columns, columns[1:]):
                yield a+u, b+u, a+v
                yield a+v, b+u, b+v

    levels = [list(faces(n, columns)) for n, columns in (
        (1, range(7)), (2, (0, 2, 3, 5, 6)), (4, (0, 2, 4, 6)))]
    return vertices, levels


def surface_frames(points, triangles):
    normals = [[0., 0., 0.] for _ in points]
    for a, b, c in triangles:
        u, v = [[x-y for x, y in zip(points[i], points[a])] for i in (b, c)]
        cross = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
        for i in (a, b, c):
            for j in range(3):
                normals[i][j] += cross[j]
    for x, y, z in normals:
        length = math.hypot(x, y, z)
        side = math.hypot(x, y)
        yield (x/length, y/length, z/length), (y/side, -x/side, 0., -1.)


def cook(root):
    def read(key):
        data = (root/KIT/(key+".glb")).read_bytes()
        if sha256(data).hexdigest() != INPUTS[key]:
            raise ValueError(f"Unexpected shoreline source {key}")
        return parse_glb(data)

    water, grid = read(POND)
    soil, images = read(SOIL)
    points, levels = geometry(struct.iter_unpack("<3f", grid[water["accessors"][0]["bufferView"]]))
    normals, tangents = zip(*surface_frames(points, levels[0]))
    doc = {"asset": {"version": "2.0", "generator": "Nemisis Riva"},
           "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": NAME}],
           "materials": soil["materials"], "textures": soil["textures"], "images": [],
           "bufferViews": [], "accessors": []}
    binary = bytearray()

    def view(data):
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(binary), "byteLength": len(data)})
        binary.extend(data)
        binary.extend(bytes(-len(binary) % 4))
        return len(doc["bufferViews"])-1

    def stream(rows, width, scalar="f"):
        pack = struct.Struct(f"<{width}{scalar}").pack
        index = view(b"".join(pack(*row) for row in rows))
        kind = {"f": 5126, "I": 5125, "H": 5123}[scalar]
        doc["accessors"].append({"bufferView": index, "componentType": kind,
                                 "type": "SCALAR" if width == 1 else f"VEC{width}", "count": len(rows)})
        return len(doc["accessors"])-1

    attrs = {"POSITION": stream(points, 3), "NORMAL": stream(normals, 3),
             "TEXCOORD_0": stream([(x/2.5, z/2.5) for x, _, z in points], 2),
             "TANGENT": stream(tangents, 4)}
    lo, hi = [[op(axis) for axis in zip(*points)] for op in (min, max)]
    doc["accessors"][0].update(min=lo, max=hi)
    indices = [stream([(v,) for tri in tris for v in tri], 1, code)
               for tris, code in zip(levels, ("I", "H", "H"))]
    primitive = {"attributes": attrs, "indices": indices[0], "material": 0,
                 "extras": {"novacoreIndexLods": indices[1:]}}
    doc["meshes"] = [{"name": NAME, "primitives": [primitive]}]
    for image in soil["images"]:
        doc["images"].append(dict(image, bufferView=view(images[image["bufferView"]])))
    doc["buffers"] = [{"byteLength": len(binary)}]
    raw = json.dumps(doc, separators=(",", ":")).encode("ascii")
    raw += b" " * (-len(raw) % 4)
    data = (struct.pack("<4sIII4s", b"glTF", 2, 28+len(raw)+len(binary), len(raw), b"JSON")
            + raw + struct.pack("<I4s", len(binary), b"BIN\0") + binary)
    original = json.loads((root/KIT/(SOIL+".metadata.json")).read_bytes())
    meta = {k: original[k] for k in ("category", "scale_meters", "runtime_up_axis", "gameplay_forward_axis",
                                     "collision", "sockets", "texture_sizes", "license", "attribution")}
    meta.update(id=NAME, source=SCRIPT, export=(KIT/(NAME+".glb")).as_posix(), origin="pond_origin",
                dimensions_m=[round(b-a, 6) for a, b in zip(lo, hi)], triangles=len(levels[0]),
                index_lod_triangles=list(map(len, levels)), lods=[NAME+f"_lod{i}" for i in range(3)],
                input_sha256=INPUTS, sha256=sha256(data).hexdigest())
    return data, meta


def export(root, output):
    data, meta = cook(root)
    path = output/meta["export"]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    path.with_suffix(".metadata.json").write_bytes((json.dumps(meta, indent=2)+"\n").encode())
    print(NAME, meta["index_lod_triangles"], len(data), meta["sha256"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    export(args.root, args.output_root)
