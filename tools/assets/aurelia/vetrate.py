"""An original gilded bookseller's front for the Galleria, facing local +Z."""

import argparse
import hashlib
from math import cos, pi, sin, tau
from pathlib import Path
from random import Random

import numpy as np
from canopy import pack
from contrada_mesh import Model, X, Y, Z
from cook import KIT, load_cooker, write_json
from vetrate_material import SLOTS, atlas

NAME = "env_aur_vetrate_libreria"
SCRIPT = "tools/assets/aurelia/vetrate.py"


class Front(Model):
    def __init__(self):
        # Reuse the Contrada turned metal, curved wire and timber tools.
        self.positions, self.normals, self.uv, self.indices = [], [], [], []

    def vertex(self, point, normal, slot, u, v):
        k = SLOTS.index(slot)
        self.positions.append(point)
        self.normals.append(normal)
        self.uv.append(
            ((k % 3 * 256 + 8 + 240 * u) / 768, (k // 3 * 192 + 8 + 176 * v) / 768)
        )
        return len(self.positions) - 1

    def box(self, x, y, z, w, h, d, key):
        p = np.array([x, y, z])
        a, b, c = 0.5 * w * X, 0.5 * h * Y, 0.5 * d * Z
        for u, v, n in (
            (a, b, c),
            (-a, b, -c),
            (b, c, a),
            (-b, c, -a),
            (c, a, b),
            (-c, a, -b),
        ):
            self.quad([p + n - u + v, p + n - u - v, p + n + u - v, p + n + u + v], key)

    def panel(self, x, y, z, w, h, key):
        # Top of the atlas faces up on the display lettering and book spines.
        p = np.array([x, y, z])
        a, b = 0.5 * w * X, 0.5 * h * Y
        self.patch([[p - a + b, p + a + b], [p - a - b, p + a - b]], key, reverse=True)

    def frame(self, x, y, z, w, h, t, key):
        for s in (-1, 1):
            self.box(x + s * w / 2, y, z, t, h + t, 0.042, key)
            self.box(x, y + s * h / 2, z, w - t, t, 0.042, key)

    def ring(self, x, y, z, rx, ry, r, key, a=0, b=tau, n=24):
        self.cable(
            [
                np.array([x + rx * cos(t), y + ry * sin(t), z])
                for t in np.linspace(a, b, n + 1)
            ],
            r,
            key,
            6,
            caps=b - a < tau,
        )


def lettering(m):
    # Roman capitals in an upright 8 x 12 grid. Vary stem thickness and add
    # foot and head serifs. Each stroke is actual raised gilt on the signboard.
    for i, letter in enumerate("LIBRERIA"):
        center = (i - 3.5) * 0.505
        depth = 0.376

        def stroke(x, y, u, v, t=0.052, origin=center):
            nonlocal depth
            depth += 0.00055
            p = np.array([origin + (x - 4) * 0.044, 3.846 + 0.041 * y, depth])
            q = np.array([origin + (u - 4) * 0.044, 3.846 + 0.041 * v, depth])
            m.beam(p, q, t, 0.053, "gold")

        if letter == "A":
            stroke(0, 0, 4, 12, 0.039)
            stroke(4, 12, 8, 0, 0.068)
            stroke(1.35, 4, 6.6, 4, 0.034)
            for x in (0, 8):
                stroke(x - 1, 0, x + 1, 0, 0.031)
            continue
        x = 4 if letter == "I" else 0.85
        stroke(x, 0, x, 12, 0.065)
        for y in (0, 12):
            stroke(x - 1.42, y, x + 1.42, y, 0.032)
        if letter in "LE":
            stroke(0.85, 0, 7.8, 0, 0.041)
            stroke(7.8, 0, 7.8, 2, 0.04)
        if letter == "E":
            stroke(0.85, 12, 7.6, 12, 0.044)
            stroke(0.85, 6, 6, 6, 0.037)
            stroke(7.6, 12, 7.6, 10.2, 0.038)
            stroke(6, 5, 6, 7, 0.035)
        if letter in "BR":
            for y in (9, 3) if letter == "B" else (9,):
                for h in (y - 3, y + 3):
                    if h != 6 or y == 9:
                        stroke(0.85, h, 4.52, h, 0.042)
                m.ring(
                    center + 0.022,
                    3.846 + 0.041 * y,
                    0.384,
                    0.138,
                    0.123,
                    0.029,
                    "gold",
                    -pi / 2,
                    pi / 2,
                    11,
                )
        if letter == "R":
            stroke(4, 6, 8, 0, 0.061)
            stroke(7, 0, 9, 0, 0.032)


def medallion(m, x, y, z, r):
    m.turn(
        np.array([x, y, z]), Z, [(0, r), (0.028, r), (0.049, r * 0.86)], "bronze", 20
    )
    m.ring(x, y, z + 0.05, r * 0.84, r * 0.84, 0.012, "gold")
    for t in np.arange(8) * tau / 8:
        m.fruit(
            (x + r * 0.41 * cos(t), y + r * 0.41 * sin(t), z + 0.056),
            (r * 0.34, r * 0.115, 0.021),
            "gold",
            0,
            t,
            7,
            4,
        )
    m.turn(
        np.array([x, y, z + 0.052]), Z, [(0, r * 0.18), (0.028, r * 0.145)], "gold", 9
    )


def window(m, x, side):
    rng = Random(513 + side)
    m.box(x, 2.14, 0.129, 1.88, 2.84, 0.086, "glass")
    m.panel(x, 2.12, 0.173, 1.84, 2.79, "glass")
    for level, y in enumerate((0.922, 1.388, 1.856)):
        m.box(x, y - 0.034, 0.239, 1.849, 0.066, 0.235, "oak")
        m.box(x, y - 0.042, 0.358, 1.84, 0.016, 0.017, "bronze")
        for bay in (-1, 1):
            middle = x + 0.452 * bay
            if (level + side * bay) % 3 == 0:
                for j in range(5):
                    w = rng.uniform(0.31, 0.41)
                    cx = middle + rng.uniform(-0.041, 0.041)
                    m.box(
                        cx,
                        y + 0.031 + 0.061 * j,
                        0.248,
                        w,
                        0.059,
                        0.139,
                        "russet" if j % 2 else "blue",
                    )
                    m.panel(cx, y + 0.031 + 0.061 * j, 0.319, w - 0.024, 0.04, "paper")
                continue
            start = middle - 0.38
            for _ in range(9):
                w = rng.uniform(0.054, 0.112)
                h = rng.uniform(0.227, 0.371)
                if start + w > middle + 0.378:
                    break
                key = rng.choice(("blue", "russet", "ochre", "sea"))
                m.box(start + w / 2, y + h / 2, 0.253, w, h, 0.166, key)
                m.panel(start + w / 2, y + h / 2, 0.338, w, h, key)
                start += w + 0.006
    # Arched bronze transom with a sunrise grille over each display.
    m.ring(x, 2.68, 0.371, 0.842, 0.773, 0.032, "bronze", 0, pi)
    for t in np.linspace(0.22, pi - 0.22, 9):
        m.beam(
            np.array([x, 2.68, 0.378]),
            np.array([x + 0.835 * cos(t), 2.68 + 0.774 * sin(t), 0.378]),
            0.019,
            0.02,
            "gold",
        )
    m.box(x, 2.676, 0.387, 1.84, 0.082, 0.074, "teal")
    m.box(x, 1.777, 0.383, 0.062, 1.81, 0.064, "teal")
    m.box(x, 2.676, 0.428, 1.84, 0.016, 0.013, "gold")
    medallion(m, x, 2.676, 0.432, 0.118)
    m.box(x, 0.444, 0.228, 1.885, 0.753, 0.342, "teal")
    m.box(x, 0.448, 0.402, 1.642, 0.436, 0.034, "iron")
    m.frame(x, 0.448, 0.433, 1.668, 0.464, 0.036, "bronze")
    for j in range(-9, 10):
        m.box(x + 0.082 * j, 0.448, 0.439, 0.018, 0.429, 0.026, "bronze")
    m.box(x, 0.448, 0.456, 1.62, 0.023, 0.014, "bronze")
    m.box(x, 0.811, 0.28, 1.938, 0.107, 0.415, "sea")
    m.box(x, 0.761, 0.479, 1.936, 0.026, 0.034, "gold")


def door(m):
    m.box(0, 0.068, 0.279, 1.765, 0.136, 0.556, "stone")
    m.box(0, 0.169, 0.224, 1.655, 0.067, 0.435, "bronze")
    for s in (-1, 1):
        x = 0.39 * s
        m.box(x, 1.454, 0.138, 0.767, 2.506, 0.093, "oak")
        m.box(x, 0.575, 0.221, 0.577, 0.526, 0.102, "teal")
        m.frame(x, 0.575, 0.279, 0.563, 0.53, 0.035, "bronze")
        m.panel(x, 1.764, 0.199, 0.564, 1.628, "glass")
        m.frame(x, 1.764, 0.222, 0.584, 1.658, 0.05, "sea")
        for y in (1.398, 2.118):
            m.box(x, y, 0.224, 0.563, 0.028, 0.03, "bronze")
        m.box(x, 1.766, 0.226, 0.025, 1.642, 0.034, "bronze")
        m.box(0.083 * s, 1.265, 0.23, 0.079, 0.417, 0.086, "bronze")
        m.cable(
            [
                np.array([0.083 * s, 1.265 + 0.167 * sin(t), 0.264 + 0.103 * cos(t)])
                for t in np.linspace(-pi / 2, pi / 2, 11)
            ],
            0.021,
            "gold",
            8,
            X,
        )
    m.box(0, 3.145, 0.125, 1.66, 0.817, 0.115, "teal")
    arc = [
        np.array([0.739 * cos(t), 2.744 + 0.739 * sin(t), 0.189])
        for t in np.linspace(0, pi, 24)
    ]
    m.cap(arc + [arc[0]], Z, "glass")
    m.box(0, 2.723, 0.201, 1.66, 0.102, 0.127, "sea")
    for r, key in ((0.773, "bronze"), (0.716, "gold"), (0.356, "gold")):
        m.ring(0, 2.75, 0.234, r, r, 0.037 if key == "bronze" else 0.014, key, 0, pi)
    for t in np.linspace(0.305, pi - 0.305, 9):
        m.beam(
            np.array([0, 2.75, 0.225]),
            np.array([0.721 * cos(t), 2.75 + 0.721 * sin(t), 0.225]),
            0.018,
            0.021,
            "gold",
        )
    medallion(m, 0, 2.75, 0.249, 0.109)


def geometry():
    m = Front()
    m.box(0, 2.339, 0.057, 6.396, 4.678, 0.114, "teal")
    for side in (-1, 1):
        window(m, 1.985 * side, side)
        for x in (0.908 * side, 3.069 * side):
            m.box(x, 1.884, 0.221, 0.247, 3.38, 0.387, "sea")
            for offset in (-0.068, 0, 0.068):
                m.box(x + offset, 1.87, 0.418, 0.034, 2.628, 0.024, "teal")
            for y, w, h, d, key in (
                (0.22, 0.366, 0.44, 0.51, "teal"),
                (0.465, 0.341, 0.074, 0.481, "bronze"),
                (3.257, 0.303, 0.11, 0.448, "bronze"),
                (3.399, 0.366, 0.174, 0.487, "teal"),
                (3.504, 0.407, 0.056, 0.529, "gold"),
            ):
                m.box(x, y, d / 2, w, h, d, key)
            medallion(m, x, 3.395, 0.475, 0.088)
        medallion(m, 2.609 * side, 4.091, 0.352, 0.211)
    door(m)
    m.box(0, 4.082, 0.193, 6.407, 1.087, 0.31, "teal")
    m.frame(0, 4.094, 0.352, 6.153, 0.757, 0.036, "bronze")
    m.frame(0, 4.094, 0.356, 6.049, 0.683, 0.016, "gold")
    lettering(m)
    for y, width, h, d, key in (
        (3.598, 6.452, 0.102, 0.455, "sea"),
        (3.664, 6.498, 0.031, 0.475, "gold"),
        (4.534, 6.481, 0.092, 0.408, "bronze"),
        (4.667, 6.533, 0.189, 0.419, "teal"),
        (4.786, 6.596, 0.058, 0.482, "gold"),
        (4.871, 6.72, 0.138, 0.56, "sea"),
    ):
        m.box(0, y, d / 2, width, h, d, key)
    for j in range(-21, 22):
        m.box(j * 0.149, 4.674, 0.435, 0.081, 0.132, 0.093, "sea")
    return m.arrays()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, required=True)
    root = parser.parse_args().output_root
    art = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    payload, faces, dims, sizes = pack(
        art,
        NAME,
        atlas(),
        *geometry(),
        material_name="Libreria - Teal and gilt",
        metallic_factor=1,
    )
    path = KIT / (NAME + ".glb")
    (root / KIT).mkdir(parents=True, exist_ok=True)
    (root / path).write_bytes(payload)
    meta = {
        "id": NAME,
        "source": SCRIPT,
        "export": path.as_posix(),
        "category": "environment",
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "origin": "base_center",
        "collision": "visual_only",
        "sockets": [],
        "lods": [],
        "triangles": faces,
        "dimensions_m": dims,
        "texture_sizes": sizes,
        "license": "Original Nemisis artwork",
        "sha256": hashlib.sha256(payload).hexdigest(),
    }
    write_json((root / path).with_suffix(".metadata.json"), meta)
    write_json(
        root / "vetrate.json",
        [
            {
                "id": NAME,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": path.as_posix(),
                "streamable": True,
                "priority": 40,
                "estimated_bytes": len(payload),
                "tags": [
                    "environment",
                    "aurelia",
                    "original",
                    "pbr",
                    "galleria",
                    "shopfront",
                    "libreria",
                    "category:Architecture/Shopfronts",
                ],
            }
        ],
    )
    print(NAME, faces, dims, len(payload), meta["sha256"])


if __name__ == "__main__":
    main()
