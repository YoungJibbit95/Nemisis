"""Deterministic original Aurelia stone models. Units are metres, Y is up.

Run with Python 3. Reuses the tracked ambientCG limestone base color.
Materials are embedded glTF metallic/roughness factors authored for this set.
"""

import argparse
import hashlib
import json
import math
import pathlib
import struct

ROOT = pathlib.Path(__file__).resolve().parents[3]
KIT = pathlib.Path("assets/generated/aurelia")


class Shape:
    def __init__(self):
        self.pos = []
        self.norm = []
        self.uv = []
        self.idx = []

    def vertex(self, p, n, uv):
        i = len(self.pos)
        self.pos.append(p)
        self.norm.append(n)
        self.uv.append(uv)
        return i

    def tri(self, a, b, c):
        p, q, r = (self.pos[i] for i in (a, b, c))
        u = tuple(q[i] - p[i] for i in range(3))
        v = tuple(r[i] - p[i] for i in range(3))
        cross = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        if sum(x * x for x in cross) < 1e-18:
            return
        if sum(cross[i] * self.norm[a][i] for i in range(3)) < 0:
            b, c = c, b
        self.idx.extend((a, b, c))

    def lathe(self, profile, segments=64, rib=0):
        start = len(self.pos)
        for j, (r, y) in enumerate(profile):
            prev = profile[max(0, j - 1)]
            nxt = profile[min(len(profile) - 1, j + 1)]
            dr = nxt[0] - prev[0]
            dy = nxt[1] - prev[1]
            d = math.hypot(dr, dy) or 1
            for i in range(segments + 1):
                t = math.tau * i / segments
                rr = r * (1 + rib * math.cos(16 * t))
                c = math.cos(t)
                s = math.sin(t)
                self.vertex(
                    (rr * c, y, rr * s),
                    (dy / d * c, -dr / d, dy / d * s),
                    (i / segments, j / max(1, len(profile) - 1)),
                )
        for j in range(len(profile) - 1):
            for i in range(segments):
                a = start + j * (segments + 1) + i
                b = a + 1
                c = a + segments + 1
                d = c + 1
                self.tri(a, c, b)
                self.tri(b, c, d)

    def quad(self, points, normal):
        a = [self.vertex(p, normal, uv) for p, uv in zip(points, [(0, 0), (1, 0), (1, 1), (0, 1)])]
        self.tri(a[0], a[1], a[2])
        self.tri(a[0], a[2], a[3])


def export(output_root, name, parts):
    buf = bytearray()
    views = []
    accessors = []
    primitives = []

    def add(blob, target=None):
        while len(buf) % 4:
            buf.append(0)
        off = len(buf)
        buf.extend(blob)
        v = {"buffer": 0, "byteOffset": off, "byteLength": len(blob)}
        if target:
            v["target"] = target
        views.append(v)
        return len(views) - 1

    def accessor(v, component, count, typ, **kw):
        accessors.append(
            {"bufferView": v, "componentType": component, "count": count, "type": typ, **kw}
        )
        return len(accessors) - 1

    for shape, material in parts:
        assert len(shape.pos) == len(shape.norm) == len(shape.uv) and len(shape.idx) % 3 == 0
        assert all(math.isfinite(x) for v in shape.pos + shape.norm + shape.uv for x in v)
        pos = accessor(
            add(b"".join(struct.pack("<3f", *p) for p in shape.pos), 34962),
            5126,
            len(shape.pos),
            "VEC3",
            min=[min(p[i] for p in shape.pos) for i in range(3)],
            max=[max(p[i] for p in shape.pos) for i in range(3)],
        )
        norm = accessor(
            add(b"".join(struct.pack("<3f", *p) for p in shape.norm), 34962),
            5126,
            len(shape.norm),
            "VEC3",
        )
        uv = accessor(
            add(b"".join(struct.pack("<2f", *p) for p in shape.uv), 34962), 5126, len(shape.uv), "VEC2"
        )
        ind = accessor(
            add(struct.pack(f"<{len(shape.idx)}I", *shape.idx), 34963), 5125, len(shape.idx), "SCALAR"
        )
        primitives.append(
            {
                "attributes": {"POSITION": pos, "NORMAL": norm, "TEXCOORD_0": uv},
                "indices": ind,
                "material": material,
            }
        )
    gltf = {
        "asset": {"version": "2.0", "generator": "Nemisis Aurelia stone.py"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0}],
        "meshes": [{"name": name, "primitives": primitives}],
        "materials": [
            {
                "name": "Travertine",
                "pbrMetallicRoughness": {
                    "baseColorFactor": [0.69, 0.63, 0.53, 1],
                    "metallicFactor": 0,
                    "roughnessFactor": 0.86,
                },
            },
            {
                "name": "Oxidised bronze",
                "pbrMetallicRoughness": {
                    "baseColorFactor": [0.16, 0.28, 0.23, 1],
                    "metallicFactor": 0.5,
                    "roughnessFactor": 0.7,
                },
            },
        ],
        "buffers": [{"byteLength": len(buf)}],
        "bufferViews": views,
        "accessors": accessors,
    }
    # Embed the cataloged limestone so native import works with no external URI.
    surface = "assets/generated/ambientcg/textures/tex_acg_limestone_check_basecolor.jpg"
    surface_data = (ROOT / surface).read_bytes()
    view = add(surface_data)
    gltf["buffers"][0]["byteLength"] = len(buf)
    gltf["images"] = [{"bufferView": view, "mimeType": "image/jpeg"}]
    gltf["textures"] = [{"source": 0}]
    for mat in gltf["materials"]:
        mat["pbrMetallicRoughness"]["baseColorTexture"] = {"index": 0}
    js = json.dumps(gltf, separators=(",", ":")).encode()
    js += b" " * ((-len(js)) % 4)
    buf += b"\0" * ((-len(buf)) % 4)
    data = (
        struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(js) + 8 + len(buf))
        + struct.pack("<I4s", len(js), b"JSON")
        + js
        + struct.pack("<I4s", len(buf), b"BIN\0")
        + buf
    )
    relative = KIT / (name + ".glb")
    path = output_root / relative
    path.write_bytes(data)
    points = [p for shape, _ in parts for p in shape.pos]
    dimensions = [round(max(axis) - min(axis), 6) for axis in zip(*points)]
    meta = {
        "id": name,
        "export": relative.as_posix(),
        "source": "tools/assets/aurelia/stone.py",
        "category": "environment",
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "origin": "base_center",
        "dimensions_m": dimensions,
        "collision": "visual_only",
        "sockets": [],
        "lods": [],
        "triangles": sum(len(shape.idx) // 3 for shape, _ in parts),
        "geometry": "Original Nemisis procedural geometry",
        "material_asset": "tex_acg_limestone_check_basecolor",
        "material_license": "CC0-1.0",
        "material_sha256": hashlib.sha256(surface_data).hexdigest(),
        "sha256": hashlib.sha256(data).hexdigest(),
    }
    path.with_suffix(".metadata.json").write_bytes((json.dumps(meta, indent=2) + "\n").encode())
    print(name, len(data), "vertices", sum(len(s.pos) for s, _ in parts))


def cook(output_root):
    (output_root / KIT).mkdir(parents=True, exist_ok=True)

    f = Shape()
    f.lathe(
        [
            (0, 0),
            (2.6, 0),
            (2.85, 0.10),
            (2.85, 0.20),
            (2.68, 0.22),
            (2.68, 0.30),
            (2.5, 0.32),
            (2.5, 0.41),
            (2.75, 0.42),
            (2.82, 0.48),
            (2.82, 0.60),
            (2.74, 0.65),
            (2.48, 0.65),
            (2.40, 0.53),
            (2.20, 0.50),
            (0.75, 0.50),
            (0.65, 0.55),
            (0.65, 0.66),
            (0.86, 0.69),
            (0.86, 0.78),
            (0.70, 0.82),
            (0.52, 0.92),
            (0.42, 1.08),
            (0.44, 1.28),
            (0.56, 1.45),
            (0.62, 1.52),
            (0.54, 1.58),
            (0.48, 1.65),
            (0.75, 1.69),
            (0.90, 1.78),
            (1.05, 1.91),
            (1.10, 2.01),
            (1.04, 2.10),
            (0.91, 2.11),
            (0.82, 2.01),
            (0.69, 1.97),
            (0.25, 1.97),
            (0.22, 2.05),
            (0.26, 2.18),
            (0.37, 2.35),
            (0.34, 2.56),
            (0.22, 2.71),
            (0.28, 2.76),
            (0.28, 2.85),
            (0.15, 2.9),
            (0.14, 3.10),
            (0.22, 3.18),
            (0.18, 3.28),
            (0.08, 3.42),
            (0, 3.47),
        ],
        96,
    )
    export(output_root, "env_aur_fountain", [(f, 0)])

    stone = Shape()
    stone.lathe(
        [
            (0, 0),
            (6.0, 0),
            (6.2, 0.08),
            (6.35, 0.15),
            (6.35, 0.28),
            (6.2, 0.31),
            (6.2, 0.38),
            (6.32, 0.42),
            (6.32, 0.52),
            (6.0, 0.57),
            (5.9, 0.65),
            (0, 0.65),
        ],
        96,
    )
    dome = Shape()
    dome.lathe(
        [
            (5.82, 0.63),
            (5.82, 0.72),
            (5.72, 0.8),
            (5.58, 1.03),
            (5.35, 1.32),
            (5.0, 1.62),
            (4.5, 1.96),
            (3.8, 2.28),
            (3, 2.55),
            (2.2, 2.75),
            (1.4, 2.87),
            (0.58, 2.93),
            (0.34, 2.99),
            (0.34, 3.14),
            (0.21, 3.18),
            (0.22, 3.35),
            (0.10, 3.48),
            (0, 3.52),
        ],
        128,
        0.012,
    )
    export(output_root, "env_aur_cupola", [(stone, 0), (dome, 1)])

    arch = Shape()
    N = 48
    for i in range(N):
        t0 = math.pi * i / N
        t1 = math.pi * (i + 1) / N

        def pt(t, outer, x):
            return (x, (4.30 if outer else 3.70) * math.sin(t), (4.58 if outer else 3.42) * math.cos(t))

        # Surfaces are separately normaled for crisp masonry edges.
        for x, flip in [(0.62, False), (-0.62, True)]:
            points = [pt(t0, False, x), pt(t0, True, x), pt(t1, True, x), pt(t1, False, x)]
            if flip:
                points.reverse()
            arch.quad(points, (1 if x > 0 else -1, 0, 0))
        mid = (t0 + t1) / 2
        arch.quad(
            [pt(t0, True, -0.62), pt(t0, True, 0.62), pt(t1, True, 0.62), pt(t1, True, -0.62)],
            (0, math.sin(mid), math.cos(mid)),
        )
        arch.quad(
            [pt(t1, False, -0.62), pt(t1, False, 0.62), pt(t0, False, 0.62), pt(t0, False, -0.62)],
            (0, -math.sin(mid), -math.cos(mid)),
        )
    export(output_root, "env_aur_arch", [(arch, 0)])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output-root", type=pathlib.Path, default=ROOT,
        help="Root for assets/generated/aurelia (defaults to the Nemisis checkout)",
    )
    cook(parser.parse_args().output_root)


if __name__ == "__main__":
    main()
