"""Original park and street furniture in metres, Y up, +Z front."""

import argparse
from hashlib import sha256
from math import cos, pi, sin
from pathlib import Path

import numpy as np
from canopy import pack
from contrada_material import texture
from contrada_mesh import Model, Y, Z
from cook import KIT, load_cooker, write_json

SCRIPT = "tools/assets/aurelia/passeggio.py"


def rod(m, points, radius=0.025, slot="iron", n=8):
    m.cable(np.array(points, dtype=float), radius, slot, n=n)


def vase(m, center, profile, slot="cotto"):
    m.turn(np.array(center, dtype=float), Y, profile, slot, n=24)


def double_patch(m, points, slot):
    """Two independent faces, so backfaces do not require a shader flag."""
    points = np.asarray(points, dtype=float)
    m.patch(points, slot)
    m.patch(points, slot, reverse=True)


def petal(m, origin, angle, length, width, slot, rise=0.04, droop=0):
    """Slightly cupped curved petal or leaf, with a rounded tip."""
    origin = np.asarray(origin, dtype=float)
    direction = np.array([cos(angle), 0, sin(angle)])
    across = np.array([-sin(angle), 0, cos(angle)])
    rows = []
    for t in np.linspace(0, 1, 5):
        half = width * (0.035 + 0.965 * sin(pi * t) ** 0.75)
        center = (
            origin + direction * length * t + Y * (rise * sin(pi * t) - droop * t * t)
        )
        rows.append(
            [
                center + across * half * u + Y * (0.022 * abs(u) ** 2 * sin(pi * t))
                for u in (-1, 0, 1)
            ]
        )
    double_patch(m, rows, slot)


def flower(m, center, size, slot="marble"):
    """A visible calyx, two staggered rings of petals, stamens and pollen."""
    center = np.array(center, dtype=float)
    for j in range(6):
        petal(m, center, 2 * pi * j / 6, size * 0.80, size * 0.16, "leaf", rise=0.014)
    for count, length, width, h, phase in (
        (9, 1, 0.20, 0.012, 0),
        (7, 0.68, 0.17, 0.032, 0.24),
    ):
        for j in range(count):
            petal(
                m,
                center + Y * h,
                2 * pi * j / count + phase,
                size * length,
                size * width,
                slot,
                rise=size * 0.22,
            )
    vase(m, center + Y * 0.03, [(0, 0.012), (0.055, 0.016), (0.07, 0.025)], "brass")
    for j in range(6):
        a = 2 * pi * j / 6
        rod(
            m,
            [
                center + [0.012 * cos(a), 0.04, 0.012 * sin(a)],
                center + [0.035 * cos(a), 0.085, 0.035 * sin(a)],
            ],
            0.004,
            "brass",
        )


def ivy_leaf(m, center, angle, scale):
    """Three lobes with a tapered tip, center ridge and back face."""
    center = np.array(center, dtype=float)
    direction = np.array([cos(angle), sin(angle), 0])
    across = np.array([-sin(angle), cos(angle), 0])
    rows = []
    for t in np.linspace(0, 1, 7):
        half = scale * (
            0.02
            + 0.33 * sin(pi * t) ** 0.65
            + 0.13 * sin(3 * pi * t) ** 2 * sin(pi * t)
        )
        c = center + direction * scale * t + Z * (0.014 * sin(pi * t))
        rows.append(
            [
                c + across * half * u + Z * (0.012 * (1 - abs(u)) * sin(pi * t))
                for u in (-1, -0.5, 0, 0.5, 1)
            ]
        )
    double_patch(m, rows, "leaf")
    rod(
        m,
        [center + Z * 0.018, center + direction * scale * 0.72 + Z * 0.026],
        0.0025,
        "ochre",
        n=5,
    )


def panca():
    m = Model("spolia")
    for z in (-0.26, -0.13, 0, 0.13, 0.26):
        m.board((0, 0.48, z), (1.85, 0.055, 0.11), "oak")
    for y in (0.63, 0.78, 0.93):
        m.board((0, y, -0.29), (1.85, 0.10, 0.045), "oak")
    for x in (-0.74, 0.74):
        for z in (-0.24, 0.24):
            rod(m, [(x, 0.03, z), (x, 0.45, z), (x, 0.54, z)], 0.035)
        rod(m, [(x, 0.44, 0.25), (x, 0.46, -0.27), (x, 1.04, -0.30)], 0.035)
        rod(m, [(x, 0.57, -0.27), (x, 0.73, -0.08), (x, 0.66, 0.23)], 0.027)
        for s in (-1, 1):
            pts = [
                (x + 0.06 * cos(t), 0.27 + 0.11 * sin(t), s * 0.13 + 0.09 * cos(t))
                for t in np.linspace(0, 2 * pi, 25)
            ]
            rod(m, pts, 0.014)
    return m


def anfora():
    m = Model("spolia")
    vase(
        m,
        (0, 0, 0),
        [
            (0, 0.16),
            (0.07, 0.22),
            (0.16, 0.27),
            (0.40, 0.35),
            (0.68, 0.30),
            (0.78, 0.20),
            (0.88, 0.20),
            (0.92, 0.24),
            (0.97, 0.24),
        ],
        "cotto",
    )
    for side in (-1, 1):
        rod(
            m,
            [
                (side * 0.19, 0.73, 0),
                (side * 0.34, 0.77, 0),
                (side * 0.40, 0.65, 0),
                (side * 0.34, 0.53, 0),
                (side * 0.30, 0.52, 0),
            ],
            0.034,
            "cotto",
        )
    for j in range(17):
        a = j * 2 * pi / 17
        reach = 0.22 + 0.09 * sin(j * 4) ** 2
        start = np.array([0, 0.93, 0])
        end = np.array([reach * cos(a), 1.08 + 0.07 * sin(j * 3), reach * sin(a)])
        rod(m, [start, (start + end) / 2 + Y * 0.1, end], 0.007, "leaf")
        for side in (-1, 1):
            petal(
                m,
                (start + end) / 2,
                a + side * 0.8,
                0.16,
                0.045,
                "leaf",
                rise=0.04,
                droop=0.06,
            )
        if j % 3 == 0:
            flower(m, end, 0.07, "orange" if j % 4 else "marble")
        else:
            petal(m, end, a, 0.24, 0.055, "leaf", rise=0.015, droop=0.24)
    return m


def lampione():
    m = Model("spolia")
    vase(
        m,
        (0, 0, 0),
        [
            (0, 0.21),
            (0.08, 0.21),
            (0.12, 0.15),
            (0.3, 0.10),
            (0.38, 0.07),
            (2.25, 0.04),
            (2.32, 0.08),
        ],
        "iron",
    )
    for side in (-1, 1):
        rod(
            m,
            [
                (0, 2.1, 0),
                (side * 0.18, 2.31, 0),
                (side * 0.34, 2.38, 0),
                (side * 0.43, 2.29, 0),
                (side * 0.40, 2.23, 0),
            ],
            0.024,
        )
        spiral = [
            (side * (0.33 + 0.055 * cos(t)), 2.27 + 0.055 * sin(t), 0)
            for t in np.linspace(0, 2 * pi, 25)
        ]
        rod(m, spiral, 0.009, "brass")
    vase(m, (0, 2.30, 0), [(0, 0.1), (0.04, 0.18), (0.08, 0.18)], "iron")
    # A frosted pane encloses an opal capsule, radius 43 mm. Its optical
    # image is solved per ray in downlight.glsl. Keep the iron and two
    # brass retaining rings as opaque geometry in front of the glass.
    panes = []
    for side in range(6):
        a = side * 2 * pi / 6
        b = (side + 1) * 2 * pi / 6
        lower = [0.153 * cos(a), 2.39, 0.153 * sin(a)]
        lower2 = [0.153 * cos(b), 2.39, 0.153 * sin(b)]
        upper = [0.125 * cos(a), 2.75, 0.125 * sin(a)]
        upper2 = [0.125 * cos(b), 2.75, 0.125 * sin(b)]
        first = len(m.positions)
        m.patch([[lower, lower2], [upper, upper2]], "marble", reverse=True)
        panes.append((first, (a + b) / 2))
        rod(m, [lower, upper], 0.014, "iron")
        for y, r in ((2.42, 0.156), (2.72, 0.133)):
            rod(m, [(r * cos(t), y, r * sin(t)) for t in (a, b)], 0.006, "brass")
    vase(
        m,
        (0, 2.76, 0),
        [
            (0, 0.19),
            (0.035, 0.21),
            (0.08, 0.16),
            (0.14, 0.12),
            (0.18, 0.07),
            (0.22, 0.04),
            (0.25, 0.06),
            (0.29, 0.012),
        ],
        "iron",
    )
    vase(m, (0, 2.86, 0), [(0, 0.08), (0.03, 0.085), (0.05, 0.06)], "brass")
    # Second UV set is reserved for the glass. Offsets from (+64,-64)
    # are the pane coordinates in decimetres, relative to the socket.
    m.texcoords1 = np.zeros((len(m.positions), 2), dtype="<f4")
    for first, angle in panes:
        for i in range(first, first + 4):
            x, y, z = m.positions[i]
            m.texcoords1[i] = (64 + 10 * (z * cos(angle) - x * sin(angle)),
                               -64 + 10 * (y - 2.57))
    return m


def ninfee():
    m = Model("spolia")
    for x, z, r in [
        (-0.42, 0, 0.27),
        (0, 0.2, 0.31),
        (0.4, -0.14, 0.24),
        (0.2, -0.38, 0.19),
    ]:
        center = np.array([x, 0.028, z])
        rings = []
        angles = np.linspace(0.19, 2 * pi - 0.19, 33)
        for scale in (0.035, 0.35, 0.72, 1):
            rings.append(
                [
                    center
                    + np.array(
                        [
                            r * scale * cos(a),
                            0.008 * scale * sin(4 * a),
                            r * scale * sin(a),
                        ]
                    )
                    for a in angles
                ]
            )
        double_patch(m, rings, "leaf")
        for a in np.linspace(0.45, 2 * pi - 0.45, 9):
            pts = [
                center
                + np.array(
                    [r * t * cos(a), 0.012 + 0.008 * t * sin(4 * a), r * t * sin(a)]
                )
                for t in np.linspace(0.08, 0.92, 6)
            ]
            rod(m, pts, 0.002, "ochre", n=5)
        flower(m, center + Y * 0.018, r * 0.38)
    return m


def canne():
    m = Model("spolia")
    for j in range(13):
        a = j * 2.4
        x = 0.28 * cos(a)
        z = 0.28 * sin(a)
        h = 1 + 0.36 * sin(j * 3) ** 2
        rod(
            m,
            [(x, 0, z), (x * 1.2, h * 0.6, z * 1.2), (x * 1.5, h, z * 1.5)],
            0.009,
            "leaf",
        )
        vase(
            m,
            (x * 1.5, h - 0.2, z * 1.5),
            [(0, 0.022), (0.12, 0.04), (0.22, 0.015)],
            "oak",
        )
        for k in range(3):
            b = a + k * 2.2
            rows = []
            for t in np.linspace(0, 1, 9):
                width = 0.003 + 0.045 * sin(pi * t) ** 0.7
                c = (
                    np.array([x, 0.10 + k * 0.12 + t * 0.65 - 0.23 * t * t, z])
                    + np.array([cos(b), 0, sin(b)]) * 0.48 * t * t
                )
                side = np.array([-sin(b), 0, cos(b)])
                rows.append([c - side * width, c, c + side * width])
            double_patch(m, rows, "leaf")
    return m


def tenda():
    m = Model("spolia")
    for i in range(12):
        x = -1.3 + i * 2.6 / 12
        x2 = x + 2.6 / 12
        rows = []
        for t in np.linspace(0, 1, 7):
            z = -0.48 + 0.96 * t
            y = 1.2 - 0.65 * t - 0.08 * sin(pi * t)
            rows.append([[x, y, z], [(x + x2) / 2, y - 0.008, z], [x2, y, z]])
        double_patch(m, rows, "marble" if i % 2 else "cotto")
        bottom = []
        for t in np.linspace(0, 1, 7):
            xx = x + (x2 - x) * t
            bottom.append([[xx, 0.55, 0.48], [xx, 0.45 - 0.055 * sin(pi * t), 0.48]])
        double_patch(m, bottom, "marble" if i % 2 else "cotto")
    for x in (-1.25, 1.25):
        rod(m, [(x, 1.22, -0.48), (x, 0.55, 0.48)], 0.022, "iron")
        rod(
            m,
            [(x, 0.66, -0.48), (x, 0.57, -0.25), (x, 0.68, -0.08), (x, 0.75, -0.16)],
            0.016,
            "brass",
        )
    rod(m, [(-1.3, 1.22, -0.48), (1.3, 1.22, -0.48)], 0.027, "iron")
    m.positions = [np.asarray(p) - np.array([0, 0.385, 0]) for p in m.positions]
    return m


def edera():
    """Climbing foliage against a facade, offset slightly toward +Z."""
    m = Model("spolia")
    for k in range(5):
        x = (k - 2) * 0.28
        points = [
            (x + 0.09 * sin(t * 4 + k), t * 1.7, 0.025 + 0.018 * cos(t * 5 + k))
            for t in np.linspace(0, 1, 16)
        ]
        rod(m, points, 0.009, "oak")
        for j in range(1, 10):
            y = 0.13 + j * 0.16
            a = x + 0.09 * sin(y / 1.7 * 4 + k)
            side = (-1) ** j
            ivy_leaf(
                m, (a, y, 0.035), side * 0.72 + pi / 2, 0.16 + 0.025 * sin(j + k) ** 2
            )
            if (j + k) % 4 == 0:
                for b in range(5):
                    petal(
                        m,
                        (a + 0.05 * side, y + 0.06, 0.08),
                        b * 2 * pi / 5,
                        0.035,
                        0.008,
                        "orange",
                        rise=0.008,
                    )
    return m


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output-root", type=Path, required=True)
    out = parser.parse_args().output_root
    (out / KIT).mkdir(parents=True, exist_ok=True)
    cooker = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    images = texture("spolia")
    records = []
    for fn in (panca, anfora, lampione, ninfee, canne, tenda, edera):
        name = "env_aur_passeggio_" + fn.__name__
        key = KIT / (name + ".glb")
        model = fn()
        data, triangles, dims, sizes = pack(
            cooker,
            name,
            images,
            *model.arrays(),
            material_name="Passeggio shared atlas",
            metallic_factor=1,
            texcoords1=getattr(model, "texcoords1", None),
        )
        path = out / key
        path.write_bytes(data)
        write_json(
            path.with_suffix(".metadata.json"),
            {
                "id": name,
                "source": SCRIPT,
                "export": key.as_posix(),
                "category": "environment",
                "scale_meters": True,
                "runtime_up_axis": "Y",
                "gameplay_forward_axis": "+Z",
                "origin": "base_center",
                "dimensions_m": dims,
                "collision": "visual_only",
                "sockets": [],
                "lods": [],
                "triangles": triangles,
                "texture_sizes": sizes,
                "license": "Original Nemisis artwork",
                "sha256": sha256(data).hexdigest(),
            },
        )
        records.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": key.as_posix(),
                "priority": 44,
                "streamable": True,
                "estimated_bytes": len(data),
                "tags": [
                    "aurelia",
                    "environment",
                    "original",
                    "pbr",
                    "passeggio",
                    "category:Environment/Park Props",
                ],
            }
        )
        print(name, triangles, dims, len(data))
    write_json(out / "rows.json", records)


if __name__ == "__main__":
    main()
