"""An osteria with banquettes and a florist with porcelain vases."""

from math import cos, pi, sin, tau
from random import Random

import numpy as np
from contrada_mesh import X, Y, Z


def bottle(m, p, h, key):
    m.turn(
        p,
        Y,
        [
            (a * h, b * h)
            for a, b in (
                (0, 0.144),
                (0.07, 0.152),
                (0.63, 0.14),
                (0.732, 0.063),
                (0.926, 0.054),
                (1, 0.067),
            )
        ],
        key,
        9,
    )
    m.turn(
        p,
        Y,
        [(0.22 * h, 0.157 * h), (0.51 * h, 0.153 * h)],
        "porcelain" if key == "olive" else "clay",
        9,
    )
    m.turn(p, Y, [(0.915 * h, 0.074 * h), (0.989 * h, 0.075 * h)], "brass", 8)


def arrangement(m, p, rng, h, stems):
    # Flared ceramic lip, gold slip and a fan of stems with a loose outer tier.
    m.turn(
        p,
        Y,
        [
            (a * h, b * h)
            for a, b in (
                (0, 0.29),
                (0.076, 0.29),
                (0.234, 0.386),
                (0.502, 0.45),
                (0.731, 0.37),
                (0.861, 0.239),
                (0.97, 0.315),
                (1, 0.31),
            )
        ],
        rng.choice(("porcelain", "clay", "panel")),
        12,
    )
    m.turn(p, Y, [(0.885 * h, 0.271 * h), (0.936 * h, 0.31 * h)], "brass", 12)
    m.turn(p, Y, [(0.998 * h, 0.253 * h), (1.004 * h, 0.252 * h)], "wine", 10)
    base = p + h * Y
    color = rng.choice(("rose", "petal", "porcelain"))
    for j in range(stems):
        t = rng.random() * 0.4 + j * 2.4
        reach = h * rng.uniform(0.31, 0.67)
        tip = base + reach * (cos(t) * X + sin(t) * Z) + rng.uniform(0.61, 1.05) * h * Y
        m.cable([base, tip], 0.006, "olive", 4, caps=False)
        m.leaf(0.66 * base + 0.34 * tip, 0.4 * h, t + 0.66, "leaf")
        if j % 2 == 0:
            m.leaf(0.57 * base + 0.43 * tip, 0.419 * h, t - 0.92, "olive")
        m.fruit(
            tip,
            (0.142 * h, 0.176 * h, 0.144 * h),
            color if j % 3 else "petal",
            t,
            0.45,
            6,
            4,
        )
        m.fruit(
            tip + 0.123 * h * Y,
            (0.078 * h, 0.062 * h, 0.078 * h),
            "porcelain",
            0,
            0,
            5,
            3,
        )


def lantern(m, x, z):
    p = np.array([x, 2.218, z])
    m.turn(
        p,
        Y,
        [(0, 0.049), (0.061, 0.108), (0.098, 0.135), (0.272, 0.111), (0.32, 0.058)],
        "glow",
        10,
    )
    m.turn(p, Y, [(0.287, 0.155), (0.355, 0.109), (0.376, 0.034)], "brass", 10)
    m.turn(
        p, Y, [(0.36, 0.017), (0.652, 0.017), (0.66, 0.079), (0.689, 0.079)], "iron", 8
    )
    m.turn(p, Y, [(-0.031, 0.033), (0.046, 0.108), (0.064, 0.12)], "brass", 9)
    for i in range(5):
        d = cos(i * tau / 5) * X + sin(i * tau / 5) * Z
        m.cable(
            [
                p + 0.05 * Y + 0.111 * d,
                p + 0.131 * Y + 0.14 * d,
                p + 0.296 * Y + 0.121 * d,
            ],
            0.009,
            "iron",
            4,
            caps=False,
        )


def buffet(m, rng):
    # Local +Z points into the room.
    m.box(0, 0.448, 0, 1.855, 0.872, 0.561, "panel")
    m.box(0, 0.914, 0, 1.912, 0.086, 0.626, "plank")
    for x in (-0.446, 0.446):
        m.frame(x, 0.46, 0.287, 0.756, 0.674, 0.036, "oak")
        m.turn(np.array([x, 0.516, 0.303]), Z, [(0, 0.026), (0.058, 0.034)], "brass", 8)
    m.box(0, 1.606, -0.234, 1.84, 1.37, 0.092, "plank")
    for s in (-1, 1):
        m.box(s * 0.886, 1.639, 0.026, 0.067, 1.376, 0.435, "plank")
    m.box(0, 2.311, 0, 1.925, 0.091, 0.585, "panel")
    m.box(0, 2.38, 0, 1.954, 0.048, 0.604, "brass")
    if m.style == "osteria":
        for j in range(3):
            y = 0.957 + j * 0.434
            if j:
                m.box(0, y - 0.029, 0, 1.77, 0.058, 0.452, "oak")
            for i in range(8):
                if rng.random() < 0.258:
                    continue
                p = np.array([-0.721 + 0.202 * i, y, rng.uniform(-0.041, 0.062)])
                bottle(
                    m,
                    p,
                    rng.uniform(0.245, 0.359),
                    rng.choice(("wine", "olive", "clay")),
                )
    else:
        m.box(0, 1.563, 0, 1.771, 0.061, 0.445, "oak")
        for j in range(2):
            for i in range(4):
                p = np.array(
                    [
                        -0.621 + i * 0.411,
                        0.957 if j == 0 else 1.594,
                        rng.uniform(-0.041, 0.065),
                    ]
                )
                arrangement(m, p, rng, rng.uniform(0.207, 0.277), 3)


def counter(m, rng):
    # The central screen obscures the opposite doorway at standing eye height.
    m.box(0, 0.534, 0, 3.126, 1.041, 1.076, "panel")
    m.box(0, 1.078, 0, 3.218, 0.091, 1.182, "stone")
    m.box(0, 1.838, 0.314, 2.83, 1.437, 0.152, "plank")
    m.box(0, 2.599, 0.306, 3.025, 0.106, 0.346, "oak")
    m.box(0, 2.655, 0.306, 3.087, 0.038, 0.373, "brass")
    m.solid("island", (0, 0.54, 0), (3.102, 1.037, 1.05))
    m.solid("screen", (0, 1.835, 0.314), (2.811, 1.45, 0.132))
    for s in (-1, 1):
        m.box(s * 1.436, 1.834, 0.313, 0.107, 1.425, 0.235, "panel")
        m.box(s * 1.438, 2.481, 0.313, 0.173, 0.147, 0.283, "brass")
        m.box(0, 0.148, 0.546 * s, 3.139, 0.148, 0.041, "oak")
        for j in range(4):
            m.frame((j - 1.5) * 0.753, 0.571, 0.559 * s, 0.666, 0.637, 0.043, "plank")
    # Render one face toward each approach. A gilded sign identifies the shop
    # on one side and a framed landscape greets the other.
    m.panel(0, 1.838, 0.398, 2.528, 1.17, "fresco")
    m.frame(0, 1.838, 0.409, 2.552, 1.197, 0.063, "brass")
    start = len(m.positions)
    m.panel(0, 1.917, 0.006, 2.519, 0.91, "sign")
    m.frame(0, 1.917, 0.018, 2.548, 0.94, 0.06, "brass")
    m.decorate(start, 0, 0.238, pi)
    for x in (-1.124, 0.0, 1.124):
        p = np.array([x, 1.1235, -0.205])
        if m.style == "osteria":
            bottle(m, p, 0.448, "olive")
            for s in (-1, 1):
                q = p + 0.194 * s * X
                m.turn(
                    q,
                    Y,
                    [
                        (0, 0.066),
                        (0.018, 0.056),
                        (0.038, 0.013),
                        (0.11, 0.014),
                        (0.159, 0.06),
                        (0.241, 0.063),
                    ],
                    "brass",
                    9,
                )
        else:
            arrangement(m, p, rng, 0.379, 6)


def niche(m, rng, side):
    # Against the long wall with two closed street windows, local +Z inward.
    front = side == -1
    x, z = (-side * 1.438, side * 3.814)
    start = len(m.positions)
    if m.style == "osteria":
        m.box(0, 0.24, 0, 3.636, 0.45, 0.611, "plank")
        m.box(0, 0.819, -0.233, 3.659, 0.913, 0.164, "panel")
        m.box(0, 1.318, -0.229, 3.696, 0.085, 0.202, "brass")
        for j in range(4):
            m.box((j - 1.5) * 0.892, 0.524, 0.043, 0.873, 0.146, 0.551, "panel")
            m.box((j - 1.5) * 0.892, 0.929, -0.136, 0.873, 0.652, 0.079, "panel")
        m.solid(f"bench-{int(front)}", (x, 0.293, z), (3.61, 0.547, 0.59))
        m.solid(
            f"seatback-{int(front)}", (x, 0.941, z + 0.225 * side), (3.6, 0.778, 0.145)
        )
        for j, cx in enumerate((-0.948, 0.948)):
            m.box(cx, 0.386, 0.957, 0.879, 0.742, 0.547, "plank")
            m.box(cx, 0.789, 0.958, 1.184, 0.077, 0.746, "cloth")
            m.frame(cx, 0.392, 1.231, 0.718, 0.525, 0.021, "brass")
            for offset in (-0.333, 0.333):
                p = np.array([cx + offset, 0.829, 0.942])
                m.turn(
                    p, Y, [(0, 0.108), (0.019, 0.152), (0.029, 0.151)], "porcelain", 13
                )
                m.turn(p, Y, [(0.024, 0.137), (0.028, 0.141)], "brass", 13)
            bottle(m, np.array([cx, 0.828, 0.868]), 0.363, "wine")
            m.solid(
                f"table-{int(front)}-{j}",
                (x - side * cx, 0.395, z - side * 0.957),
                (0.857, 0.739, 0.523),
            )
    else:
        m.box(0, 0.449, 0, 3.649, 0.869, 0.621, "panel")
        m.box(0, 0.912, 0, 3.703, 0.084, 0.677, "stone")
        for j in range(6):
            cx = (j - 2.5) * 0.599
            m.frame(cx, 0.465, 0.324, 0.529, 0.738, 0.031, "oak")
            arrangement(m, np.array([cx, 0.954, 0]), rng, rng.uniform(0.318, 0.467), 6)
        m.solid(f"planter-{int(front)}", (x, 0.445, z), (3.62, 0.837, 0.597))
    m.decorate(start, x, z, 0 if front else pi)


def furnish(m):
    rng = Random(118)
    counter(m, rng)
    for side in (-1, 1):
        niche(m, rng, side)
        for end in (-1, 1):
            start = len(m.positions)
            buffet(m, rng)
            x = 4.345 * side
            z = 2.394 * end
            m.decorate(start, x, z, -side * pi / 2)
            tag = f"{(side + 1) // 2}-{(end + 1) // 2}"
            m.solid("buffet-" + tag, (x, 0.451, z), (0.537, 0.851, 1.84))
            m.solid(
                "shelves-" + tag, (x + side * 0.234, 1.619, z), (0.076, 1.339, 1.811)
            )
            lantern(m, 2.627 * side, 1.893 * end)
