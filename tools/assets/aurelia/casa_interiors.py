"""Florist and osteria wall displays, lanterns and upper-floor ornaments."""

from math import cos, sin, tau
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


def furnish(m):
    # Shallow wall displays leave a clear lane beside the stair core.
    rng = Random(452)
    for side in (-1, 1):
        for end in (-1, 1):
            x, z = 4.35 * side, 2.45 * end
            lantern(m, 2.627 * side, 1.893 * end)
            m.box(x, 0.48, z, 0.40, 0.90, 1.36, "panel")
            m.box(x, 0.95, z, 0.46, 0.06, 1.42, "oak")
            m.solid(f"display-{side}-{end}", (x, 0.48, z), (0.38, 0.897, 1.34))
            if m.style == "osteria":
                for offset in (-0.38, 0, 0.38):
                    bottle(m, np.array([x, 0.99, z + offset]), 0.30, "wine")
            else:
                arrangement(m, np.array([x, 0.99, z]), rng, 0.20, 3)
