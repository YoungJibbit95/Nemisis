"""Per-instance hero props with a silhouette-preserving distance mesh."""

from math import cos, sin, tau
from geometry import Mesh
from surfaces import HULL, FRAME, STRIP, SIGNAL, GLASS, ALLOY, PANEL, WHITE, COPPER
from dressing import pipe

# Bases avoid the central aisle of each interior and the run-up to each stair.
PLACEMENTS = {
    "helion": [(-10, 0, -12), (12.5, 0, 2), (1.8, 0, 19), (-20, 0, -17), (21, 0, -17)],
    "kairon": [(-15, 4, -12), (15, 4, -11), (-17, 4, 15), (19, 4, 19), (4.3, 4, -20)],
    "orison": [(-4, 4, -23), (4, 4, -18), (-18, 4, 20.8), (26, 4, 4.1), (4.4, 4, 3)],
    "nysa": [(-13, 0, -10), (14, 0, 11), (34, 0, -3), (-28, 0, 12), (4, 0, 19)],
    "khepra": [(-23, 3, -11), (24, 3, 9), (-12, 0, 23), (14, 0, 25), (47, 3, -12)],
    "boreas": [(-13, 0, -12), (11.8, 0, -11), (23, 0, 19), (-23, 0, 8), (5, 0, -13)],
    "umbra": [(-12, 0, -13), (15, 0, 3), (12, 0, 24), (-32, 0, 3), (31, 0, -17)],
}


def prop_mesh(slug, near):
    m = Mesh(bevels=near)
    n = 36 if near else 10
    widths = {
        "helion": 0.60,
        "kairon": 0.69,
        "orison": 0.68,
        "nysa": 0.51,
        "khepra": 0.56,
        "boreas": 0.64,
        "umbra": 0.58,
    }
    radius = widths[slug]
    m.lathe(
        FRAME,
        0,
        0,
        0,
        [(0, radius), (0.09, radius), (0.16, radius * 0.83), (0.24, radius * 0.79)],
        n,
    )
    if slug in ("orison", "umbra"):
        m.lathe(
            HULL,
            0,
            0.2,
            0,
            [
                (0, radius * 0.8),
                (0.22, radius * 0.85),
                (0.84, 0.26),
                (1.16, 0.23),
                (1.43, 0.32),
            ],
            n,
        )
        m.lathe(
            STRIP, 0, 1.51, 0, [(0, 0.20), (0.40, 0.31), (0.95, 0.13), (1.08, 0.035)], 8
        )
        # Three protective blades leave a view through the luminescent centre.
        for k in range(3):
            a = tau * k / 3
            u, v = cos(a), sin(a)
            m.beam(
                ALLOY, (u * 0.3, 1.39, v * 0.3), (u * 0.53, 1.72, v * 0.53), 0.15, 0.16
            )
            m.beam(
                SIGNAL,
                (u * 0.53, 1.72, v * 0.53),
                (u * 0.42, 2.66, v * 0.42),
                0.12,
                0.14,
            )
        if near:
            for i in range(10):
                m.lathe(
                    ALLOY,
                    0,
                    0.36 + i * 0.082,
                    0,
                    [(0, 0.40 - i * 0.009), (0.028, 0.40 - i * 0.009)],
                    n,
                )
    elif slug == "khepra":
        m.box(SIGNAL, 0, 0.64, 0, 0.8, 0.81, 0.7)
        for dx in (-0.23, 0.23):
            m.lathe(COPPER, dx, 1.02, 0, [(0, 0.10), (1.24, 0.10)], n)
            for i in range(6 if near else 4):
                y = 1.09 + i * (0.17 if near else 0.255)
                m.lathe(
                    WHITE,
                    dx,
                    y,
                    0,
                    [(0, 0.10), (0.06, 0.192), (0.09, 0.192), (0.13, 0.105)],
                    n,
                )
        pipe(m, COPPER, (-0.25, 2.24, 0), (0.25, 2.24, 0), 0.06)
    elif slug in ("boreas", "nysa"):
        m.lathe(
            SIGNAL,
            0,
            0.20,
            0,
            [
                (0, radius * 0.80),
                (0.18, radius * 0.9),
                (0.32, radius * 0.82),
                (1.08, radius * 0.82),
                (1.23, radius * 0.64),
            ],
            n,
        )
        m.lathe(GLASS, 0, 1.43, 0, [(0, 0.32), (0.56, 0.32), (0.62, 0.24)], n)
        m.lathe(ALLOY, 0, 2.0, 0, [(0, 0.42), (0.12, 0.43), (0.21, 0.25)], n)
        for k in range(3 if not near else 6):
            a = tau * k / (3 if not near else 6)
            pipe(
                m,
                FRAME,
                (0.355 * cos(a), 1.42, 0.355 * sin(a)),
                (0.355 * cos(a), 2.04, 0.355 * sin(a)),
                0.031,
                6,
            )
        if near:
            for i in range(8):
                m.lathe(
                    COPPER,
                    0,
                    0.34 + i * 0.111,
                    0,
                    [(0, radius * 0.84), (0.048, radius * 0.87)],
                    n,
                )
            m.lathe(STRIP, 0, 1.47, 0, [(0, 0.327), (0.055, 0.327)], n)
    else:
        # Cargo reader or a mine survey flood with independent swivel yoke.
        m.box(SIGNAL, 0, 0.82, 0, 0.49, 1.19, 0.44)
        for i in (-1, 1):
            m.beam(ALLOY, (i * 0.19, 1.34, 0), (i * 0.46, 1.62, 0), 0.093, 0.13)
            m.box(FRAME, i * 0.46, 1.87, 0, 0.09, 0.55, 0.13)
        m.box(HULL, 0, 1.96, 0, 0.86, 0.65, 0.54)
        m.box(PANEL, 0, 1.96, -0.282, 0.75, 0.54, 0.035)
        if slug == "helion":
            m.box(GLASS, 0, 1.99, -0.307, 0.68, 0.35, 0.02)
            if near:
                m.plate(0, 1.91, -0.326, 0.6, 1)
        else:
            for i in (-1, 1):
                m.box(STRIP, i * 0.18, 1.96, -0.31, 0.29, 0.36, 0.023)
        if near:
            for j in range(7):
                m.box(FRAME, 0, 1.76 + j * 0.067, 0.294, 0.79, 0.035, 0.077)
    if near:
        for k in range(8):
            a = tau * k / 8
            m.lathe(
                ALLOY,
                0.84 * radius * cos(a),
                0.083,
                0.84 * radius * sin(a),
                [(0, 0.036), (0.047, 0.035)],
                6,
            )
        # Manufacturer's equipment tag, row-specific work order and rivets.
        m.box(PANEL, 0, 0.76, -radius * 0.87, 0.36, 0.20, 0.032)
        m.plate(0, 0.83, -radius * 0.87 - 0.019, 0.32, 3)
    return m
