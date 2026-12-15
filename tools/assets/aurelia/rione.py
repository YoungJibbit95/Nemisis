"""Cook Rione's stone borders, compass inlay, courtyard paving and garden parapet."""

import argparse
import itertools
import random
from hashlib import sha256
from math import cos, sin, tau
from pathlib import Path

import numpy as np
from canopy import pack
from contrada_material import texture
from contrada_mesh import Model, X, Y, Z
from cook import KIT, load_cooker, write_json

SCRIPT = "tools/assets/aurelia/rione.py"


def paving_piece(model, contour, height, material, *, slope=0.007, base=0.0):
    """Slightly pitched bevel, separate continuous top and a recessed mortar edge."""
    corners = np.asarray(contour, dtype=float)
    center = corners.mean(axis=0)
    radii = corners - center
    inset = (
        corners
        - radii * (slope / np.maximum(np.linalg.norm(radii, axis=1), 0.0001))[:, None]
    )
    uv = (corners - corners.min(axis=0)) / np.maximum(np.ptp(corners, axis=0), 0.001)
    cap = [
        model.vertex((x, height, z), Y, material, u, v)
        for (x, z), (u, v) in zip(inset, uv)
    ]
    for j in range(1, len(cap) - 1):
        model.tri(cap[0], cap[j], cap[j + 1])
    for j in range(len(cap)):
        a, b = corners[j - 1], corners[j]
        dx, dz = b - a
        normal = dz * X - dx * Z
        normal /= np.linalg.norm(normal)
        plane = normal + Y
        plane /= np.linalg.norm(plane)

        def pair(k, u, normal=normal, plane=plane):
            x, z = corners[k]
            ix, iz = inset[k]
            return [
                model.vertex((x, base, z), normal, material, u, 0),
                model.vertex((x, height - slope, z), normal, material, u, 0.4),
                model.vertex((ix, height, iz), plane, material, u, 0.55),
            ]

        model.skin([pair(j - 1, 0), pair(j, 1)])


def block(m, x, z, w, d, h, slot, **kw):
    rect = [
        (x + a * w / 2, z + b * d / 2) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))
    ]
    paving_piece(m, rect, h, slot, **kw)


def cordolo():
    """A four-metre curb with chipped coping and a narrow setted drainage channel."""
    m = Model("spolia")
    rng = random.Random(391)
    for i in range(8):
        x = (i - 3.5) * 0.5
        h = rng.uniform(0.081, 0.093)
        block(
            m, x, -0.105, 0.491, 0.284, h, "ashlar" if i % 3 else "marble", slope=0.017
        )
        if i in (2, 3):
            block(m, x, 0.144, 0.493, 0.194, 0.03, "coal")
            for j in range(7):
                block(
                    m,
                    x + (j - 3) * 0.07,
                    0.144,
                    0.034,
                    0.192,
                    0.044,
                    "iron",
                    slope=0.004,
                )
        else:
            for j in (-1, 1):
                block(
                    m,
                    x + j * 0.125,
                    0.144,
                    0.241,
                    0.194,
                    rng.uniform(0.042, 0.052),
                    rng.choice(("ashlar", "cotto", "ashlar")),
                    slope=0.01,
                )
    return m


def selciato():
    """Running-bond stone slabs broken by fired clay and contrasting edge courses."""
    rng = random.Random(2311)
    m = Model("spolia")
    for j in range(10):
        edges = (
            [-2.0] + [i * 0.8 - 2 + 0.4 * (j % 2) for i in range(1 - j % 2, 5)] + [2.0]
        )
        for k, (a, b) in enumerate(itertools.pairwise(edges)):
            shade = rng.choice(("ashlar", "ashlar", "marble", "ashlar", "marble"))
            if j in (0, 9):
                shade = "cotto" if k % 2 else "marble"
            block(
                m,
                (a + b) / 2,
                (j - 4.5) * 0.4,
                b - a - 0.012,
                0.39,
                rng.uniform(0.035, 0.044),
                shade,
                slope=0.016,
            )
    return m


def rosa():
    """A polychrome eight-point wind rose set into concentric rings of tesserae."""
    m = Model("spolia")

    def radial(r, theta):
        return r * cos(theta), r * sin(theta)

    for r1, r2, n, slot, other in (
        (0.023, 0.16, 8, "brass", "brass"),
        (0.171, 0.635, 32, "coal", "coal"),
        (0.643, 0.716, 32, "cotto", "brass"),
        (0.724, 0.891, 48, "marble", "ashlar"),
        (0.9, 0.975, 48, "coal", "iron"),
        (0.98, 1.12, 48, "marble", "marble"),
    ):
        for i in range(n):
            a, b = (i + 0.018) * tau / n, (i + 0.982) * tau / n
            paving_piece(
                m,
                [radial(r1, a), radial(r2, a), radial(r2, b), radial(r1, b)],
                0.028,
                slot if i % 2 else other,
                slope=0.004,
            )
    for i in range(8):
        theta = i * tau / 8
        tip = 0.618 if i % 2 == 0 else 0.498
        for sign, slot in ((1, "marble"), (-1, "cotto")):
            pts = [
                radial(0.171, theta),
                radial(tip, theta),
                radial(0.251, theta + sign * 0.369),
            ]
            paving_piece(m, pts[::sign], 0.035, slot, base=0.027, slope=0.003)
    return m


def balaustra():
    """Pale stone rail with eight turned spindles and bronze finial bands."""
    m = Model("spolia")
    for y, h, depth, slot in (
        (0, 0.14, 0.56, "ashlar"),
        (0.14, 0.075, 0.49, "marble"),
        (0.215, 0.04, 0.41, "ashlar"),
        (1.01, 0.066, 0.41, "ashlar"),
        (1.076, 0.125, 0.51, "frieze"),
        (1.201, 0.06, 0.55, "marble"),
    ):
        block(m, 0, 0, 4, depth, y + h, slot, base=y, slope=0.014)
    for x in (-1.78, 1.78):
        block(m, x, 0, 0.43, 0.42, 1.014, "marble", base=0.25)
        block(m, x, 0, 0.48, 0.48, 1.342, "marble", base=1.255)
        block(m, x, 0, 0.374, 0.374, 1.422, "ashlar", base=1.34)
        for dx in (-0.155, 0.155):
            block(m, x + dx, 0, 0.036, 0.45, 0.957, "brass", base=0.324)
    profile = (
        (0.25, 0.137),
        (0.314, 0.137),
        (0.357, 0.091),
        (0.47, 0.122),
        (0.606, 0.122),
        (0.78, 0.066),
        (0.858, 0.056),
        (0.91, 0.101),
        (0.95, 0.11),
        (0.96, 0.136),
        (1.016, 0.136),
    )
    for j in range(8):
        origin = X * ((j - 3.5) * 0.385)
        for a, b in itertools.pairwise(profile):
            rings = [
                [
                    origin + r * (cos(i * tau / 12) * X - sin(i * tau / 12) * Z) + Y * y
                    for i in range(13)
                ]
                for y, r in (a, b)
            ]
            m.patch(rings, "brass" if a[0] == 0.91 else "marble", closed=True)
    return m


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, required=True)
    out = parser.parse_args().output_root
    (out / KIT).mkdir(exist_ok=True, parents=True)
    architecture = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    images = texture("spolia")
    records = []
    for build, label in (
        (cordolo, "Curb and iron drain"),
        (selciato, "Coursed paving"),
        (rosa, "Mosaic wind rose"),
        (balaustra, "Turned parapet"),
    ):
        name = "env_aur_rione_" + build.__name__
        key = KIT / (name + ".glb")
        data, triangles, dims, sizes = pack(
            architecture,
            name,
            images,
            *build().arrays(),
            material_name=label,
            metallic_factor=1,
        )
        path = out / key
        path.write_bytes(data)
        meta = {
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
        }
        write_json(path.with_suffix(".metadata.json"), meta)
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
                    "architecture",
                    "pbr",
                    "environment",
                    "original",
                    "rione",
                    "category:Architecture/Street",
                ],
            }
        )
        print(name, triangles, dims)
    write_json(out / "rows.json", records)


if __name__ == "__main__":
    main()
