"""Reproduce the double-sided Aurelia bookcases and glazed ironwork roof bays."""

import argparse
import hashlib
import math
import random
from itertools import pairwise
from pathlib import Path

import numpy as np
from bottega import Mesh
from canopy import pack
from cook import KIT, load_cooker, write_json
from galleria_material import atlas, palette

SCRIPT = "tools/assets/aurelia/galleria.py"
KINDS = ("libreria", "archivio", "vault", "vault_breach")


class Assembly(Mesh):
    def __init__(self, kind):
        self.vertices = []
        self.faces = []
        self.tiles = {k: i for i, k in enumerate(palette(kind))}
        self.kind = kind

    def turn(self, first, radians):
        # Apply the same rigid rotation to positions and normals.
        c, s = math.cos(radians), math.sin(radians)
        data = np.asarray(self.vertices[first:])
        for col in (0, 3):
            data[:, col : col + 3] = data[:, col : col + 3] @ np.array(
                [[c, 0, -s], [0, 1, 0], [s, 0, c]]
            )
        self.vertices[first:] = list(data)

    def block(self, center, size, tile, *, angle=0.0, face=None, pages=False):
        """Six independent islands. A +Z cover or spine reads from top to bottom."""
        c, s = math.cos(angle), math.sin(angle)
        x, y, z = np.diag(np.multiply(size, 0.5)) @ np.array(
            [[c, s, 0], [-s, c, 0], [0, 0, 1]]
        )
        for i, (u, v, n) in enumerate(
            ((x, y, z), (z, y, -x), (z, -y, x), (x, -y, -z), (z, x, y), (x, z, -y))
        ):
            if pages and i == 3:
                # The back is always inside the continuous timber core.
                continue
            a = center + n
            pts = np.array([[a - u - v, a + u - v], [a - u + v, a + u + v]])
            mapped = tile
            if face and i == 0:
                mapped = face
            if pages and i in (4, 5):
                mapped = "paper"
            uv = np.array([[[0, 1], [1, 1]], [[0, 0], [1, 0]]])
            self.patch(pts, mapped, mapping=uv)


def volumes(m, rng, left, base, width, mode):
    """Place books within one opening, including loose leaned runs and piles."""
    if mode == "empty":
        return
    if mode == "pile":
        x = left + rng.uniform(0.25, width - 0.25)
        for i in range(rng.randrange(2, 6)):
            w, h = rng.uniform(0.26, 0.39), rng.uniform(0.03, 0.055)
            cover = f"book{rng.randrange(8)}"
            z = rng.uniform(0.534, 0.561)
            x += rng.uniform(-0.022, 0.022)
            m.block((x, base + h * 0.5, z - 0.04), (w, h, 0.08), cover, face="paper")
            for y in (base + 0.002, base + h - 0.002):
                m.block((x, y, z - 0.038), (w + 0.012, 0.0045, 0.085), cover)
            base += h + 0.0004
        return
    direction = rng.choice((-1, 1))
    angle = direction * rng.uniform(0.15, 0.43) if mode == "lean" else 0
    slope, cosine = math.sin(angle), math.cos(angle)
    x = left + 0.015 + max(0, slope * 0.32)
    stop = left + width - 0.015 + min(0, slope * 0.32)
    if mode == "lean":
        stop -= rng.uniform(0.13, 0.25)
    series = rng.randrange(8)
    support = None
    while True:
        w = rng.uniform(0.048, 0.108)
        h = rng.uniform(0.194, 0.326)
        if x + w / cosine > stop:
            break
        if rng.random() < 0.54:
            series = rng.randrange(8)
        front = rng.uniform(0.532, 0.568)
        center = (
            x + 0.5 * w / cosine - h * slope * 0.5,
            base + (h * cosine + w * abs(slope)) * 0.5,
            (front + 0.478) * 0.5,
        )
        m.block(center, (w, h, front - 0.478), f"book{series}", angle=angle, pages=True)
        if angle and (support is None or angle < 0):
            edge = center[0] - 0.5 * (h * slope + direction * w * cosine)
            support = (edge - direction * 0.006, h * cosine + 0.005)
        gap = rng.uniform(0.003, 0.012)
        x += w / cosine + (0.0001 if angle else gap)
    if support:
        # A brass stop catches the upper corner of the leaning run.
        edge, height = support
        m.block((edge, base + 0.5 * height, 0.513), (0.012, height, 0.07), "brass")


def bookcase(m):
    ruined = m.kind == "archivio"
    rng = random.Random(38403 if ruined else 5917)
    # Continuous carcase encloses the 7 x 2.1 x .96 m gameplay box.
    m.block((0, 1.055, 0), (7.014, 2.11, 0.976), "dark")
    m.board((0, 0.0845, 0), (7.034, 0.169, 1.101), "shadow", 0.019)
    m.board((0, 2.063, 0), (7.038, 0.134, 1.152), "wood", 0.018)
    m.board((0, 0.172, 0), (7.03, 0.044, 1.147), "wood")
    m.board((0, 1.977, 0), (7.028, 0.051, 1.132), "paint")
    for side in range(2):
        first = len(m.vertices)
        m.block((0, 0.117, 0.554), (7.025, 0.013, 0.011), "brass")
        m.block((0, 2.07, 0.577), (7.029, 0.025, 0.006), "brass")
        m.block((0, 1.869, 0.516), (6.95, 0.175, 0.064), "paint")
        m.board((0, 1.79, 0.537), (6.98, 0.038, 0.08), "wood")
        # Six fluted, gilt-ended pilasters on each long face.
        for j in range(6):
            x = (j - 2.5) * 1.372
            m.block((x, 1.076, 0.52), (0.095, 1.774, 0.071), "wood")
            for off in (-0.032, 0, 0.032):
                m.loft(
                    (x + off, 0.315, 0.554),
                    [(0, 0.013), (1.392, 0.013)],
                    "paint",
                    sides=6,
                    ends=False,
                )
            for y in (0.248, 1.75, 1.911):
                m.board((x, y, 0.527), (0.146, 0.119, 0.097), "wood", 0.013)
                m.block((x, y, 0.574), (0.137, 0.02, 0.01), "brass")
        for bay in range(5):
            x = (bay - 2) * 1.372
            m.block((x, 1.875, 0.55), (0.41, 0.121, 0.011), "shadow")
            m.block((x, 1.875, 0.558), (0.388, 0.099, 0.009), "brass")
            m.block((x, 1.875, 0.564), (0.351, 0.073, 0.008), "paint")
            for j in range(bay + 1):
                m.block(
                    (x + 0.036 * (j - bay * 0.5), 1.875, 0.569),
                    (0.012, 0.049, 0.004),
                    "brass",
                )
            fracture = ruined and (bay + 2 * side) % 3 == 0
            for row in range(4):
                base = 0.227 + row * 0.395
                broken = fracture and row == 2
                if broken:
                    # Two fractured halves turned down, with exposed inner wood.
                    for sign, length, tilt in ((-1, 0.61, -0.412), (1, 0.704, 0.259)):
                        angle = tilt
                        center = (
                            x + sign * (0.65 - 0.5 * length * math.cos(angle)),
                            base - 0.02 - sign * 0.5 * length * math.sin(angle),
                            0.522,
                        )
                        m.block(center, (length, 0.042, 0.089), "wood", angle=angle)
                        for i in range(4):
                            reach = length + rng.uniform(0.024, 0.121)
                            m.block(
                                (
                                    center[0] - sign * 0.5 * length * math.cos(angle),
                                    center[1] - sign * 0.5 * length * math.sin(angle),
                                    0.493 + i * 0.02,
                                ),
                                (2 * (reach - length), 0.02, 0.017),
                                "chip",
                                angle=angle + rng.uniform(-0.21, 0.21),
                            )
                    continue
                m.board((x, base - 0.023, 0.524), (1.294, 0.046, 0.09), "wood")
                m.block((x, base - 0.025, 0.57), (1.271, 0.01, 0.006), "brass")
                if fracture and row == 1:
                    continue
                options = (
                    ["full", "lean", "pile", "empty"]
                    if ruined
                    else ["full", "full", "full", "lean", "pile"]
                )
                for i in range(2):
                    volumes(
                        m, rng, x - 0.633 + 0.635 * i, base, 0.63, rng.choice(options)
                    )
        if side:
            m.turn(first, math.pi)
        # Cabinet ends face both the aisles and stairs.
        first = len(m.vertices)
        m.block((0, 1.067, 3.508), (0.96, 1.783, 0.004), "wood")
        m.block((0, 1.071, 3.511), (0.904, 1.714, 0.005), "brass")
        m.block((0, 1.071, 3.514), (0.871, 1.686, 0.004), "paint")
        m.block((0, 1.355, 3.517), (0.831, 0.831, 0.006), "paint", face="crest")
        m.block((0, 0.602, 3.517), (0.733, 0.505, 0.005), "wood")
        m.block((0, 0.602, 3.52), (0.69, 0.442, 0.002), "shadow")
        for j in range(-4, 5):
            m.block((j * 0.072, 0.602, 3.521), (0.041, 0.37, 0.002), "wood")
        m.turn(first, (side - 0.5) * math.pi)


def ellipse(t, z, drop=0):
    return np.stack(
        (6.81 * np.sin(t), 2.85 + 3.81 * np.cos(t) - drop, np.full_like(t, z)), axis=-1
    )


def lantern(m, z):
    # The pendant toe sets the base-centre pivot, 2.6 m below the beam seat.
    p = (0, 0, z)
    m.loft(
        p,
        [(0, 0.04), (0.13, 0.135), (0.25, 0.079), (0.30, 0.213), (0.39, 0.245)],
        "brass",
        sides=10,
    )
    m.loft(
        p, [(0.36, 0.196), (0.475, 0.389), (0.83, 0.56), (0.98, 0.57)], "milk", sides=12
    )
    m.loft(
        p,
        [(0.935, 0.58), (1.04, 0.666), (1.093, 0.622), (1.28, 0.307), (1.45, 0.132)],
        "iron",
        sides=12,
    )
    m.loft(p, [(1.033, 0.668), (1.08, 0.657)], "brass", sides=12, ends=False)
    m.loft(
        p,
        [(1.4, 0.15), (1.53, 0.168), (1.68, 0.065), (5.817, 0.049), (5.97, 0.196)],
        "edge",
        sides=8,
    )
    for t in np.arange(6) * math.pi / 3:
        cage = np.array(
            [
                [r * math.cos(t), y, z + r * math.sin(t)]
                for y, r in ((0.36, 0.22), (0.47, 0.404), (0.86, 0.59), (0.988, 0.598))
            ]
        )
        m.tube(cage, 0.024, "brass", sides=4)
    for sign in (-1, 1):
        m.tube(
            [(0, 2.4, z), (sign * 1.41, 4.14, z), (sign * 2.7, 5.63, z)],
            0.028,
            "iron",
            sides=4,
        )


def tracery(m, z):
    t = np.linspace(-math.pi / 2, math.pi / 2, 31)
    m.tube(ellipse(t, z), 0.168, "iron", sides=8)
    m.tube(ellipse(t, z, 0.725), 0.119, "edge", sides=6)
    m.tube(ellipse(t, z, 0.851), 0.041, "brass", sides=4)
    # Open spandrel lattice; meridian changes on the flatter part of the arch.
    for i in range(-9, 10):
        a = i * 0.142
        x, y, _ = ellipse(np.array(a), z, 0.3625)
        if i % 2 == 0:
            s = np.linspace(0, math.tau, 13)
            m.tube(
                np.column_stack(
                    (x + 0.313 * np.cos(s), y + 0.313 * np.sin(s), np.full_like(s, z))
                ),
                0.054,
                "brass",
                sides=4,
            )
        else:
            m.tube([(x, y - 0.358, z), (x, y + 0.358, z)], 0.062, "edge", sides=5)
    for sign in (-1, 1):
        x = sign * 6.87
        m.block((x, 2.455, z), (0.248, 1.226, 0.518), "iron")
        for y in (1.931, 2.84):
            m.board((x, y, z), (0.25, 0.122, 0.588), "brass", 0.022)
        # Scrolled haunch below the spine, with a cast boss on both faces.
        s = np.linspace(0, 1.81 * math.pi, 19)
        r = np.linspace(0.94, 0.15, len(s))
        vine = np.column_stack(
            (sign * (5.93 + r * np.cos(s)), 2.41 + r * np.sin(s), np.full_like(s, z))
        )
        m.tube(vine, 0.078, "edge", sides=5)
        m.loft(
            vine[-1],
            [(-0.201, 0.077), (-0.13, 0.157), (0.13, 0.157), (0.201, 0.077)],
            "brass",
            axis=(0, 0, 1),
            sides=8,
        )


def glaze(m, rng, a, b, z0, z1, tile, broken):
    # Ruptured panes retain a jagged edge anchored to the glazing bar.
    edge = np.array([1.0, 1.0])
    if broken:
        edge = np.array(
            [
                rng.uniform(0.32, 0.93) if i % 2 == 0 else rng.uniform(0.043, 0.29)
                for i in range(7)
            ]
        )
        if rng.random() < 0.5:
            z0, z1 = z1, z0
    curve = ellipse(np.linspace(a, b, len(edge)), z0)
    outer = curve.copy()
    outer[:, 2] += edge * (z1 - z0)
    points = np.stack((curve, outer))
    # Two distinct faces. The render path uses opaque opaline glass fragments.
    m.patch(points, tile, reverse=z1 < z0)
    m.patch(points + (0, 0.013, 0), tile, reverse=z1 > z0)


def vault(m):
    breach = m.kind == "vault_breach"
    rng = random.Random(4792 if breach else 2231)
    for x in (-6.81, 6.81):
        m.board((x, 2.758, 0), (0.202, 0.305, 22), "iron", 0.064)
    for z in (-5.5, 5.5):
        tracery(m, z)
    lantern(m, 5.5 if breach else -5.5)
    # Longitudinal rails are flush at module joins. Narrow secondary arches
    # stand just inside the ends to form paired roof seams.
    zs = (-10.91, -8.25, -5.5, -2.75, 0, 2.75, 5.5, 8.25, 10.91)
    angles = np.linspace(-math.pi / 2, math.pi / 2, 17)
    for z in zs:
        if abs(z) != 5.5:
            m.tube(ellipse(angles, z), 0.073, "edge", sides=5)
    for i, t in enumerate(angles[1:-1], 1):
        x, y, _ = ellipse(t, 0)
        if breach and i in (6, 7, 9, 10):
            # A single central rail remains across the blowout.
            m.block((x, y, -8.25), (0.074, 0.131, 5.5), "iron")
            m.block((x, y, 8.25), (0.074, 0.131, 5.5), "iron")
        else:
            m.block(
                (x, y, 0), (0.137, 0.235, 22) if i == 8 else (0.074, 0.121, 22), "edge"
            )
    for j, (z0, z1) in enumerate(pairwise(zs)):
        for i, (a, b) in enumerate(pairwise(angles)):
            rim = min(i, 15 - i)
            if breach and rim >= 5 and 2 <= j <= 5:
                continue
            if rim == 0:
                tile = "amber" if j % 2 else "sky"
            else:
                tile = "opal" if rng.random() < 0.84 else "sky"
            if rng.random() < (0.73 if rim < 2 else 0.25) * (0.61 if breach else 1):
                glaze(
                    m,
                    rng,
                    a,
                    b,
                    z0,
                    z1,
                    tile,
                    rng.random() < (0.64 if breach else 0.33),
                )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, required=True)
    root = parser.parse_args().output_root
    architecture = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    (root / KIT).mkdir(parents=True, exist_ok=True)
    records = []
    for kind in KINDS:
        name = "env_aur_galleria_" + kind
        mesh = Assembly(kind)
        is_roof = kind.startswith("vault")
        (vault if is_roof else bookcase)(mesh)
        payload, faces, dimensions, sizes = pack(
            architecture,
            name,
            atlas(kind),
            *mesh.arrays(),
            material_name=f"Aurelia Galleria {kind}",
            metallic_factor=1,
        )
        relative = KIT / f"{name}.glb"
        path = root / relative
        path.write_bytes(payload)
        write_json(
            path.with_suffix(".metadata.json"),
            {
                "id": name,
                "source": SCRIPT,
                "export": relative.as_posix(),
                "category": "environment",
                "scale_meters": True,
                "runtime_up_axis": "Y",
                "gameplay_forward_axis": "+Z",
                "origin": "base_center",
                "dimensions_m": dimensions,
                "collision": "visual_only",
                "sockets": [],
                "lods": [],
                "triangles": faces,
                "texture_sizes": sizes,
                "license": "Original Nemisis artwork",
                "sha256": hashlib.sha256(payload).hexdigest(),
            },
        )
        records.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": relative.as_posix(),
                "streamable": True,
                "priority": 40,
                "estimated_bytes": len(payload),
                "tags": [
                    "environment",
                    "aurelia",
                    "original",
                    "galleria",
                    "pbr",
                    "category:Architecture/Architecture"
                    if is_roof
                    else "category:Props/Furniture",
                ],
            }
        )
        print(name, faces, dimensions, len(payload), flush=True)
    write_json(root / "catalog-rows.json", records)


if __name__ == "__main__":
    main()
