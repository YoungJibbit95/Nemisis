"""Broken fluted column, displaced Ionic capital, shards of tile and mortar."""

import random
from math import cos, pi, sin, tau

import numpy as np
from contrada_mesh import Model, X, Y, Z


def stump(mesh, p, axis, length):
    # Split each flute at the fillet, so the arrises stay crisp in raking light.
    a, b = (Z, X) if axis[1] else (Y, -Z)
    flute = 16

    def rim(t):
        theta = t * tau / flute
        end = (
            length
            + 0.14 * sin(theta + 0.21)
            + 0.096 * sin(3 * theta)
            + 0.053 * sin(13 * theta)
            + 0.026 * cos(21 * theta)
        )
        radius = 0.329 + 0.006 * sin(4 * theta) - 0.032 * abs(sin(t * pi))
        ray = radius * (a * cos(theta) + b * sin(theta))
        return [
            p + ray * 1.038,
            p + 0.066 * axis + ray * 1.03,
            p + (end - 0.046) * axis + ray,
            p + end * axis + ray * 0.924,
        ]

    top = []
    for i in range(flute):
        rows = np.array([rim(i + u / 5) for u in range(6)]).transpose(1, 0, 2)
        # Veins run continuously around the drum, including across sharp arrises.
        mesh.patch(rows[:3], "marble", u0=i / flute, u1=(i + 1) / flute)
        mesh.patch(rows[2:], "ashlar", u0=i / flute, u1=(i + 1) / flute)
        top.extend(rows[-1, :-1])
    # Broken core, recessed irregularly. Each triangle has its own rock facet.
    center = p + (length - 0.068) * axis

    def vertex(pt, normal):
        d = pt - center
        return mesh.vertex(
            pt, normal, "ashlar", 0.5 + 1.5 * (d @ a), 0.5 + 1.5 * (d @ b)
        )

    for p0, p1 in zip(top, top[1:] + top[:1]):
        normal = np.cross(p0 - center, p1 - center)
        normal /= np.linalg.norm(normal)
        mesh.tri(*(vertex(pt, normal) for pt in (center, p0, p1)))


def chip(mesh, rng, x, z, w, d, h, angle, slot):
    """Irregular wedges with a chipped top, flat seat and individually shaded facets."""
    a = cos(angle) * X + sin(angle) * Z
    b = sin(angle) * X - cos(angle) * Z
    p = np.array([x, 0, z])
    n = rng.randrange(5, 9)
    rays = [
        rng.uniform(0.69, 1.08)
        * (0.5 * w * cos(t * tau / n) * a + 0.5 * d * sin(t * tau / n) * b)
        for t in range(n)
    ]
    base = [p + r for r in rays]
    shoulder = [p + r * 1.03 + h * rng.uniform(0.39, 0.68) * Y for r in rays]
    top = [p + r * rng.uniform(0.59, 0.87) + h * rng.uniform(0.81, 1) * Y for r in rays]
    for i in range(n):
        mesh.quad([base[i - 1], base[i], shoulder[i], shoulder[i - 1]], slot)
        mesh.quad(
            [shoulder[i - 1], shoulder[i], top[i], top[i - 1]],
            "ashlar" if slot == "marble" else slot,
        )
    mesh.cap(top + [top[0]], Y, slot)
    mesh.cap(base + [base[0]], -Y, slot)


def capital(mesh, p):
    # Abacus with a recessed frieze and chamfered lip.
    for x, w, d, slot in (
        (-0.056, 0.079, 0.931, "ashlar"),
        (0.01, 0.079, 0.974, "frieze"),
        (0.076, 0.061, 1.024, "marble"),
    ):
        mesh.board(p + x * X, (d, d, w), slot, True)
    mesh.turn(
        p,
        -X,
        [(0.079, 0.423), (0.13, 0.41), (0.2, 0.355), (0.255, 0.334), (0.32, 0.33)],
        "marble",
        40,
    )
    for x, r in ((0.192, 0.38), (0.252, 0.354), (0.319, 0.359)):
        mesh.turn(
            p,
            -X,
            [(x - 0.024, r - 0.022), (x, r), (x + 0.017, r - 0.019)],
            "ashlar",
            36,
        )
    for side in (-1, 1):
        center = p + 0.33 * side * Y - 0.222 * X
        mesh.turn(
            center,
            Z,
            [
                (-0.461, 0.151),
                (-0.401, 0.165),
                (-0.348, 0.15),
                (0, 0.121),
                (0.348, 0.15),
                (0.401, 0.165),
                (0.461, 0.151),
            ],
            "marble",
            22,
        )
        for end in (-1, 1):
            face = center + 0.461 * end * Z
            mesh.turn(face, end * Z, [(0, 0.15), (0.007, 0.144)], "ashlar", 24)
            mesh.turn(
                face,
                end * Z,
                [(0.007, 0.043), (0.023, 0.043), (0.033, 0.023)],
                "marble",
                12,
            )

            def volute(t, face=face, end=end, side=side):
                r = 0.154 - 0.012 * t
                return face + 0.015 * end * Z + r * (cos(t) * X + side * sin(t) * Y)

            mesh.cable([volute(t) for t in np.linspace(0, 3 * pi, 34)], 0.019, "marble")
            mesh.cable(
                [
                    face + 0.015 * end * Z + 0.154 * X,
                    face + 0.015 * end * Z + 0.154 * X - 0.335 * side * Y,
                ],
                0.021,
                "marble",
                caps=False,
            )
            for i in range(3):
                bud = p + 0.428 * end * Z + (0.031 + 0.052 * i) * side * Y - 0.145 * X
                mesh.fruit(bud, (0.061, 0.026, 0.046), "marble", 0, 0.1 * side, 8, 5)


def spolia():
    mesh = Model("spolia")
    rng = random.Random(9217)
    p = np.array([-1.225, 0, -0.078])
    mesh.board(p + 0.077 * Y, (1.178, 0.154, 1.178), "ashlar")
    mesh.board(p + 0.189 * Y, (1.092, 0.083, 1.092), "frieze")
    mesh.board(p + 0.257 * Y, (1.113, 0.065, 1.113), "marble")
    mesh.turn(
        p,
        Y,
        [
            (0.281, 0.494),
            (0.31, 0.516),
            (0.35, 0.507),
            (0.375, 0.464),
            (0.384, 0.437),
            (0.432, 0.379),
            (0.458, 0.376),
            (0.476, 0.421),
            (0.524, 0.403),
            (0.548, 0.357),
        ],
        "marble",
        40,
    )
    mesh.turn(p, Y, [(0.367, 0.474), (0.385, 0.467), (0.396, 0.445)], "ashlar", 40)
    stump(mesh, p + 0.533 * Y, Y, 0.807)
    # The shaft rests on the abacus and on the surviving mass of the lower drum.
    q = np.array([1.267, 0.512, 0.018])
    capital(mesh, q)
    stump(mesh, q - 0.298 * X, -X, 1.297)
    mesh.turn(q, -X, [(0.363, 0.34), (0.38, 0.354), (0.408, 0.346)], "marble", 32)
    for x, z, w, d, h in [
        (-0.274, 0.027, 0.63, 0.74, 0.281),
        (0.193, -0.065, 0.47, 0.69, 0.261),
        (0.69, 0.484, 0.49, 0.347, 0.315),
        (-0.624, 0.579, 0.41, 0.42, 0.29),
        (-0.156, 0.397, 0.603, 0.413, 0.357),
        (1.54, 0.18, 0.45, 0.52, 0.408),
    ]:
        chip(mesh, rng, x, z, w, d, h, rng.random() * tau, "marble")
    for i in range(70):
        x = rng.uniform(-1.81, 1.842)
        z = rng.uniform(0.46, 0.876) if i % 4 else rng.uniform(-0.793, -0.502)
        w = rng.uniform(0.082, 0.305) * (1.47 if i < 9 else 0.72)
        chip(
            mesh,
            rng,
            x,
            z,
            w,
            w * rng.uniform(0.5, 1.12),
            w * rng.uniform(0.317, 0.831),
            rng.random() * tau,
            rng.choice(("cotto", "ashlar", "coal", "marble", "ashlar")),
        )
    return mesh
