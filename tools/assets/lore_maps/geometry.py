"""Batched, Y-up environment mesh. All authoring coordinates and UV repeats are metric."""

from math import cos, sin, tau
from itertools import product
import json
import struct
import numpy as np
from cook_outer_facility_trim import YardMesh, axis, cross, minus
from surfaces import (
    HULL,
    GROUND,
    STRIP,
    SIGNAL,
    STONE,
    LEAF,
    FROND,
    SIGN,
    DECK,
    SKY,
    BARK,
    FRAME,
    ALLOY,
    GLASS,
    WARM_LENS,
    COOL_LENS,
    EQUIPMENT_PLATE,
    WET_MUD,
    GRAVEL,
    PUDDLE,
    RAIN_CONCRETE,
    RAIN_SPRAY,
    CANOPY,
    FOREST_STAND,
    END_GRAIN,
    PANEL,
    WHITE,
)


class Mesh(YardMesh):
    def __init__(self, bevels=True):
        self.batches = [([], [], [], []) for _ in range(END_GRAIN + 1)]
        self.bevels = bevels

    def box(self, m, x, y, z, w, h, d):
        if (
            self.bevels
            and m in (HULL, FRAME, SIGNAL, ALLOY, PANEL, WHITE)
            and min(w, h, d) > 0.18
            and max(w, h, d) < 12
        ):
            self.chamfered_box(
                m, (x, y, z), (w / 2, h / 2, d / 2), min(0.038, min(w, h, d) * 0.095)
            )
            return
        self.shell(m, x - w / 2, x + w / 2, y - h / 2, y + h / 2, z - d / 2, z + d / 2)
        self.quad(
            m,
            (x - w / 2, y - h / 2, z - d / 2),
            (x + w / 2, y - h / 2, z - d / 2),
            (x + w / 2, y - h / 2, z + d / 2),
            (x - w / 2, y - h / 2, z + d / 2),
        )

    def chamfered_box(self, m, center, half, r):
        """A small machined chamfer catches grazing light without altering footprint."""

        def vertex(signs, face):
            return tuple(
                center[a] + signs[a] * (half[a] - (0 if a == face else r))
                for a in range(3)
            )

        def face(points):
            n = cross(minus(points[1], points[0]), minus(points[2], points[0]))
            if sum(n[a] * (points[0][a] - center[a]) for a in range(3)) < 0:
                points = points[::-1]
            (self.quad if len(points) == 4 else self.triangle)(m, *points)

        for a in range(3):
            b, c = (a + 1) % 3, (a + 2) % 3
            for sign in (-1, 1):
                points = []
                for j, k in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    s = [0, 0, 0]
                    s[a], s[b], s[c] = sign, j, k
                    points.append(vertex(s, a))
                face(points)
            for j, k in product((-1, 1), repeat=2):
                s = [0, 0, 0]
                s[b], s[c] = j, k
                s[a] = -1
                p, q = vertex(s, b), vertex(s, c)
                s[a] = 1
                face([p, q, vertex(s, c), vertex(s, b)])
        for s in product((-1, 1), repeat=3):
            face([vertex(s, a) for a in range(3)])

    def lathe(self, m, x, y, z, profile, sides=24, stretch=1, tilt=0):
        rings = [
            [
                (
                    x + r * cos(tau * j / sides) + a * tilt,
                    y + a,
                    z + stretch * r * sin(tau * j / sides),
                )
                for j in range(sides)
            ]
            for a, r in profile
        ]
        for band, (lo, hi) in enumerate(zip(rings, rings[1:])):
            for j in range(sides):
                k = (j + 1) % sides
                u = j / sides * max(1, profile[band][1])
                v = (
                    k / sides * max(1, profile[band][1])
                    if k
                    else max(1, profile[band][1])
                )
                self.quad(
                    m, lo[j], hi[j], hi[k], lo[k], ((u, 1), (u, 0), (v, 0), (v, 1))
                )
                if sides >= 16:
                    dy = profile[band + 1][0] - profile[band][0]
                    dr = profile[band][1] - profile[band + 1][1]

                    def radial_normal(index):
                        angle = tau * index / sides
                        return axis(
                            (
                                dy * cos(angle),
                                dr - tilt * dy * cos(angle),
                                dy * sin(angle) / stretch,
                            )
                        )

                    nj, nk = radial_normal(j), radial_normal(k)
                    self.batches[m][1][-4:] = [nj, nj, nk, nk]
        # Convex profiles close with a triangle fan.
        for ring, top in ((rings[0], False), (rings[-1], True)):
            for j in range(1, sides - 1):
                a, b, c = ring[0], ring[j], ring[j + 1]
                if top:
                    b, c = c, b
                self.triangle(m, a, b, c)

    def triangle(self, m, a, b, c):
        points, normals, uvs, indices = self.batches[m]
        first = len(points)
        normal = axis(cross(minus(b, a), minus(c, a)))
        points.extend((a, b, c))
        normals.extend((normal,) * 3)
        uvs.extend(((0, 0), (0, 1), (1, 1)))
        indices.extend(range(first, first + 3))

    def plate(self, x, y, z, width, row):
        ht = width / 8
        a, b = (row + 0.015) / 4, (row + 0.985) / 4
        self.quad(
            SIGN,
            (x + width / 2, y, z),
            (x - width / 2, y, z),
            (x - width / 2, y + ht, z),
            (x + width / 2, y + ht, z),
            ((0, b), (1, b), (1, a), (0, a)),
        )


def make_materials(spec):
    hull = tuple(c / 255 for c in spec["hull"])
    soil = tuple(c / 255 for c in spec["soil"])
    paint = tuple(c / 255 for c in spec["paint"])
    light = tuple(c / 255 for c in spec["light"])
    choices = [
        ("cladding", hull, 0.35, 0.54),
        ("substrate", soil, 0.12, 0.72),
        ("frame", (0.18, 0.21, 0.22), 0.65, 0.49),
        ("guide-light", light, 0.08, 0.32),
        ("industrial-enamel", paint, 0.28, 0.48),
        ("optical-glass", (0.24, 0.42, 0.49), 0.72, 0.19),
        ("bedrock", tuple(min(c * 1.12, 1) for c in soil), 0.14, 0.76),
        ("leaf-shadow", (0.12, 0.25, 0.13), 0.02, 0.70),
        ("leaf-tip", (0.34, 0.49, 0.20), 0.02, 0.58),
        ("machined-edge", (0.60, 0.64, 0.63), 0.82, 0.32),
        ("rubber", (0.11, 0.14, 0.15), 0.04, 0.79),
        ("ceramic", (0.81, 0.82, 0.74), 0.12, 0.56),
        ("identification", (0.9, 0.9, 0.9), 0, 0.62),
        ("copper", (0.54, 0.32, 0.18), 0.72, 0.46),
        ("service-floor", (0.43, 0.46, 0.46), 0.38, 0.55),
        ("horizon", (1, 1, 1), 0, 1),
        ("bark", (0.38, 0.31, 0.21), 0, 0.75),
        ("work-lamp-amber", (1, 0.66, 0.40), 0, 0.31),
        ("work-lamp-blue", (0.69, 0.85, 1), 0, 0.31),
        ("equipment-data-plate", (1, 1, 1), 1, 1),
        ("wet-mud", (0.30, 0.31, 0.24), 0, 0.46),
        ("forest-gravel", (0.42, 0.43, 0.38), 0, 0.85),
        ("rain-puddle", (0.20, 0.25, 0.24), 0.02, 0.10),
        ("rain-concrete", (0.47, 0.48, 0.43), 0, 0.74),
        ("rain-leaf-spray", (0.25, 0.40, 0.17), 0, 0.58),
        ("forest-canopy", (0.24, 0.33, 0.14), 0, 0.81),
        ("forest-stand", (0.18, 0.33, 0.15), 0, 0.73),
        ("exposed-heartwood", (0.46, 0.33, 0.20), 0, 0.84),
    ]
    return choices


def write_mesh(path, mesh, spec, maps, *, occlusion_surfaces=frozenset()):
    data = bytearray()
    views, access, prims, materials, images = [], [], [], [], []

    def view(raw, target=None):
        data.extend(bytes(-len(data) % 4))
        desc = {"buffer": 0, "byteOffset": len(data), "byteLength": len(raw)}
        if target:
            desc["target"] = target
        views.append(desc)
        data.extend(raw)
        return len(views) - 1

    def texture(pair):
        payload, mime = pair
        images.append({"bufferView": view(payload), "mimeType": mime})
        return {"index": len(images) - 1}

    machinery = path.stem.endswith(("_near", "_far", "_core", "_atmos", "_interceptor"))
    texture_cache = {}
    for m, (points, normals, uvs, indices) in enumerate(mesh.batches):
        if not indices:
            continue
        name, col, metal, rough = make_materials(spec)[m]
        pbr = {
            "baseColorFactor": [*(c**2.2 for c in col), 1],
            "metallicFactor": metal,
            "roughnessFactor": rough,
        }
        material = {"name": name, "pbrMetallicRoughness": pbr}
        if m == GLASS and spec["slug"] == "khepra":
            pbr.update(
                metallicFactor=0.96,
                roughnessFactor=0.13,
                baseColorFactor=[0.83, 0.86, 0.87, 1],
            )
        if m in (HULL, GROUND, STONE, DECK, BARK, END_GRAIN, FROND, LEAF, EQUIPMENT_PLATE, WET_MUD, GRAVEL, PUDDLE, RAIN_CONCRETE, RAIN_SPRAY, CANOPY, FOREST_STAND) or (
            m in (SIGNAL, ALLOY, FRAME) and machinery
        ):
            surface_key = {STONE: GROUND, FROND: LEAF, FRAME: ALLOY}.get(m, m)
            if surface_key not in texture_cache:
                texture_cache[surface_key] = [
                    texture(item) for item in maps[surface_key]
                ]
            base, normal, roughness = texture_cache[surface_key]
            pbr.update(
                baseColorFactor=[1, 1, 1, 1],
                baseColorTexture=base,
                metallicFactor=1,
                roughnessFactor=1,
                metallicRoughnessTexture=roughness,
            )
            material["normalTexture"] = normal
            if surface_key in occlusion_surfaces:
                material["occlusionTexture"] = roughness
            if m == LEAF:
                pbr["baseColorFactor"] = [0.68, 0.82, 0.66, 1]
            if m == FRAME:
                pbr["baseColorFactor"] = [0.27, 0.31, 0.34, 1]
        if m in (WARM_LENS, COOL_LENS):
            material["emissiveFactor"] = list(col)
            material["extensions"] = {
                "KHR_materials_emissive_strength": {"emissiveStrength": 3.0}
            }
        if m == STRIP:
            material["emissiveFactor"] = [min(1, c * 0.88) for c in col]
        if m == SIGN:
            image = texture(maps[SIGN])
            pbr.update(baseColorTexture=image, baseColorFactor=[1, 1, 1, 1])
            material.update(emissiveTexture=image, emissiveFactor=[0.35] * 3)
        if m == SKY:
            image = texture(maps[SKY])
            pbr.update(
                baseColorTexture=image,
                baseColorFactor=[0.15, 0.15, 0.15, 1],
                metallicFactor=0,
                roughnessFactor=1,
            )
            material.update(
                emissiveTexture=image, emissiveFactor=[0.90] * 3, doubleSided=True
            )
        if m in (LEAF, FROND, RAIN_SPRAY, FOREST_STAND):
            material["doubleSided"] = True
        prim = {"material": len(materials), "attributes": {}}
        materials.append(material)
        for key, rows, width in [
            ("POSITION", points, 3),
            ("NORMAL", normals, 3),
            ("TEXCOORD_0", uvs, 2),
        ]:
            ar = np.asarray(rows, dtype="<f4")
            desc = {
                "bufferView": view(ar.tobytes(), 34962),
                "componentType": 5126,
                "count": len(rows),
                "type": f"VEC{width}",
            }
            if key == "POSITION":
                desc.update(min=ar.min(axis=0).tolist(), max=ar.max(axis=0).tolist())
            prim["attributes"][key] = len(access)
            access.append(desc)
        large = len(points) > 65535
        prim["indices"] = len(access)
        access.append(
            {
                "bufferView": view(
                    np.array(indices, dtype="<u4" if large else "<u2").tobytes(), 34963
                ),
                "componentType": 5125 if large else 5123,
                "count": len(indices),
                "type": "SCALAR",
            }
        )
        prims.append(prim)
    doc = {
        "asset": {"version": "2.0", "generator": "Nemisis lore map cook"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"name": path.stem, "mesh": 0}],
        "meshes": [{"name": path.stem, "primitives": prims}],
        "materials": materials,
        "buffers": [{"byteLength": len(data)}],
        "bufferViews": views,
        "accessors": access,
    }
    if any("extensions" in mat for mat in materials):
        doc["extensionsUsed"] = ["KHR_materials_emissive_strength"]
    if images:
        doc.update(
            images=images,
            textures=[{"source": i, "sampler": 0} for i in range(len(images))],
            samplers=[
                {
                    "magFilter": 9729,
                    "minFilter": 9987,
                    "wrapS": 10497,
                    "wrapT": 33071 if SKY in maps else 10497,
                }
            ],
        )
    js = json.dumps(doc, separators=(",", ":")).encode()
    js += b" " * (-len(js) % 4)
    data.extend(bytes(-len(data) % 4))
    path.write_bytes(
        struct.pack("<III", 0x46546C67, 2, len(js) + len(data) + 28)
        + struct.pack("<II", len(js), 0x4E4F534A)
        + js
        + struct.pack("<II", len(data), 0x004E4942)
        + data
    )
    return sum(len(b[3]) // 3 for b in mesh.batches)
