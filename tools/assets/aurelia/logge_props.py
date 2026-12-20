"""Original detachable street and room furnishings for the Aurelia houses."""

from itertools import pairwise
from math import cos, sin, tau

import numpy as np
from contrada_mesh import Model, X, Y, Z, unit
from logge_material import PANELS


class Logge(Model):
    def __init__(self):
        super().__init__("spolia")
        self.slots = PANELS

    def rod(self, start, end, radius, finish, n=8):
        vector = end - start
        self.turn(
            start,
            unit(vector),
            [(0, radius), (np.linalg.norm(vector), radius)],
            finish,
            n,
        )

    def colored_face(self, center, right, up, finish):
        # Explicit UVs for a front-facing square on the easel.
        normal = unit(np.cross(right, up))
        ids = [
            self.vertex(
                center + x * right + y * up, normal, finish, (x + 1) / 2, (1 - y) / 2
            )
            for x, y in ((-1, 1), (-1, -1), (1, -1), (1, 1))
        ]
        self.tri(*ids[:3])
        self.tri(ids[0], ids[2], ids[3])

    def ring(self, center, a, b, radius, wire, finish, n=20):
        self.cable(
            [
                center + radius * (cos(t) * a + sin(t) * b)
                for t in np.linspace(0, tau, n + 1)
            ],
            wire,
            finish,
            ref=np.cross(a, b),
            caps=False,
        )


def clock():
    """Double-sided, projecting station clock on a scrolled iron wall bracket."""
    m = Logge()
    m.board([0, 0.83, 0], [0.20, 0.68, 0.06], "patina")
    for x in (-0.065, 0.065):
        for y in (0.55, 1.10):
            m.turn([x, y, 0.03], Z, [(0, 0.022), (0.015, 0.016)], "brass", 7)
    m.board([0, 1.04, 0.71], [1.42, 0.066, 0.064], "iron", along_z=True)
    for k in (0, 1):
        m.cable(
            [
                [0, 0.61 + 0.395 * sin(t), 0.039 + 0.68 * (1 - cos(t))]
                for t in np.linspace(0, tau / 4, 14)
            ]
            if not k
            else [
                [0, 1.06 + 0.145 * sin(t), 0.92 + 0.42 * cos(t)]
                for t in np.linspace(0, tau / 2, 15)
            ],
            0.017,
            "iron",
            ref=X,
        )
    m.ring([0, 0.89, 0.142], Y, Z, 0.105, 0.014, "brass")
    p = 0.45 * Y + 0.88 * Z
    m.turn(
        p,
        X,
        [(-0.109, 0.404), (-0.078, 0.429), (0.078, 0.429), (0.109, 0.404)],
        "patina",
        44,
    )
    for sign in (-1, 1):
        axis, right = sign * X, -sign * Z
        m.rod(
            p + 0.392 * Y + sign * 0.13 * Z,
            p + 0.572 * Y + sign * 0.13 * Z,
            0.017,
            "brass",
        )
        m.turn(p, axis, [(0.088, 0.439), (0.112, 0.435), (0.124, 0.412)], "brass", 44)
        face = p + 0.126 * axis
        center = m.vertex(face, axis, "dial", 0.5, 0.5)
        rim = [
            m.vertex(
                face + 0.407 * (cos(a) * right + sin(a) * Y),
                axis,
                "dial",
                0.5 + 0.465 * cos(a),
                0.5 - 0.494 * sin(a),
            )
            for a in np.linspace(0, tau, 49)
        ]
        for a, b in pairwise(rim):
            m.tri(center, a, b)
        for minutes, length, offset in ((10, 0.30, 0.014), (50.83, 0.225, 0.027)):
            angle = minutes * tau / 60
            unit_hand = cos(angle) * Y + sin(angle) * right
            start = face + offset * axis
            m.turn(
                start,
                unit_hand,
                [
                    (-0.07, 0.009),
                    (0.036, 0.019),
                    (length * 0.83, 0.014),
                    (length, 0.003),
                ],
                "iron",
                6,
            )
        m.turn(face, axis, [(0, 0.037), (0.038, 0.032), (0.048, 0.019)], "brass", 14)
    return m


def luggage():
    """Bedroll, letter and strapped leather case on a bench."""
    m = Logge()
    m.board([0.09, 0.159, 0], [0.59, 0.294, 0.315], "leather")
    m.board([0.09, 0.266, 0], [0.60, 0.026, 0.323], "walnut")
    for x in (-0.093, 0.273):
        m.board([x, 0.161, 0], [0.047, 0.313, 0.336], "ink")
        m.board([x, 0.216, -0.172], [0.058, 0.056, 0.011], "brass")
        m.board([x, 0.218, -0.18], [0.04, 0.031, 0.009], "leather")
        for y in (0.067, 0.104, 0.141):
            m.turn([x, y, -0.17], -Z, [(0, 0.005), (0.004, 0.005)], "brass", 6)
    for x in (-0.19, 0.37):
        for y in (0.026, 0.289):
            for z in (-0.146, 0.146):
                m.board([x, y, z], [0.052, 0.052, 0.044], "brass")
    m.board([0.09, 0.219, -0.163], [0.088, 0.068, 0.014], "brass")
    m.turn([0.09, 0.222, -0.171], -Z, [(0, 0.011), (0.005, 0.01)], "iron", 8)
    m.cable(
        [
            [0.09 + 0.092 * cos(a), 0.30 + 0.079 * sin(a), 0]
            for a in np.linspace(0, tau / 2, 13)
        ],
        0.015,
        "walnut",
    )
    p = np.array([-0.345, 0, 0])
    m.turn(p, Y, [(0, 0.112), (0.018, 0.128), (0.375, 0.125), (0.416, 0.103)], "blue")
    for y in (0.064, 0.298):
        m.turn(p, Y, [(y, 0.132), (y + 0.036, 0.132)], "leather")
    for radius in (0.036, 0.063, 0.092):
        m.ring(p + 0.416 * Y, X, Z, radius, 0.006, "patina")
    m.board([-0.015, 0.107, -0.166], [0.119, 0.08, 0.012], "ivory")
    m.turn([-0.012, 0.104, -0.173], -Z, [(0, 0.015), (0.006, 0.015)], "ruby", 10)
    return m


def mandolin():
    m = Logge()
    # Bent ribs on the bowl, spruce top and a walnut binding.
    profile = [
        (0.0, 0.054),
        (0.036, 0.121),
        (0.129, 0.168),
        (0.21, 0.155),
        (0.288, 0.111),
        (0.367, 0.060),
        (0.406, 0.036),
    ]
    # Interpolate intermediate rib stations to soften the shoulders.
    curve = np.array(profile)
    smooth = [curve[0]]
    for lo, hi in pairwise(curve):
        smooth.extend([0.75 * lo + 0.25 * hi, 0.25 * lo + 0.75 * hi])
    profile = [*smooth, curve[-1]]
    angles = np.linspace(0, tau / 2, 17)
    m.patch(
        [[[-r * cos(a), y, r * sin(a) * 0.82] for a in angles] for y, r in profile],
        "walnut",
    )
    for (y, r), (h, s) in pairwise(profile):
        m.quad([[-r, y, 0], [-s, h, 0], [s, h, 0], [r, y, 0]], "maple")
    for y, radius in (profile[0], profile[-1]):
        m.cap(
            [[-radius * cos(a), y, radius * sin(a) * 0.82] for a in angles]
            + [[-radius, y, 0]],
            Y if y else -Y,
            "walnut",
        )
    for sign in (-1, 1):
        m.cable([[sign * r, y, 0] for y, r in profile], 0.0045, "ivory", n=5)
    m.board([0, 0.561, 0.017], [0.055, 0.429, 0.054], "walnut")
    m.board([0, 0.513, -0.006], [0.054, 0.371, 0.013], "ink")
    m.board([0, 0.755, 0], [0.079, 0.122, 0.033], "maple")
    for i in range(13):
        m.board(
            [0, 0.697 - 0.59 * (1 - 2 ** (-i / 12)), -0.014],
            [0.056, 0.003, 0.003],
            "brass",
        )
    for side in (-1, 1):
        for i in range(4):
            p = (0.712 + 0.028 * i) * Y
            m.rod(p, p + side * 0.058 * X, 0.005, "brass")
            m.fruit(p + side * 0.059 * X, (0.012, 0.008, 0.012), "ivory", 0, 0, 7, 4)
    center = 0.239 * Y
    m.turn(center, -Z, [(0, 0.045), (0.003, 0.045)], "ink", 24)
    for r, slot in ((0.048, "ivory"), (0.053, "walnut"), (0.058, "ivory")):
        m.ring(center, X, Y, r, 0.0024, slot, 30)
    m.board([0, 0.092, -0.01], [0.159, 0.020, 0.021], "ink")
    m.board([0, 0.019, -0.006], [0.087, 0.036, 0.017], "brass")
    for pair in (-0.019, -0.0064, 0.0064, 0.019):
        for dx in (pair - 0.00165, pair + 0.00165):
            m.cable(
                [[dx, 0.023, -0.013], [dx, 0.092, -0.021], [dx, 0.712, -0.017]],
                0.00087,
                "ivory",
                n=4,
                ref=X,
                caps=False,
            )
    # Tilt into the backrest. The cooker resets the pivot to the seat.
    a = 0.168
    m.positions = list(
        np.asarray(m.positions)
        @ np.array([[1, 0, 0], [0, cos(a), sin(a)], [0, -sin(a), cos(a)]])
    )
    m.normals = list(
        np.asarray(m.normals)
        @ np.array([[1, 0, 0], [0, cos(a), sin(a)], [0, -sin(a), cos(a)]])
    )
    return m


def easel():
    m = Logge()
    for side in (-1, 1):
        m.beam(
            np.array([side * 0.31, 0, 0]),
            np.array([side * 0.07, 0.939, 0.079]),
            0.035,
            0.041,
            "walnut",
        )
    m.beam(np.array([0, 0, 0.213]), np.array([0, 0.82, 0.058]), 0.035, 0.04, "walnut")
    m.board([0, 0.207, -0.034], [0.823, 0.034, 0.15], "maple")
    m.board([0, 0.531, -0.021], [0.821, 0.614, 0.033], "ivory")
    m.colored_face(np.array([0, 0.531, -0.039]), -0.400 * X, 0.30 * Y, "study")
    for x in (-0.403, 0.403):
        m.board([x, 0.531, -0.042], [0.025, 0.614, 0.031], "walnut")
    for y in (0.24, 0.822):
        m.board([0, y, -0.043], [0.812, 0.027, 0.031], "walnut")
    p = np.array([-0.51, 0, 0])
    m.turn(p, Y, [(0, 0.066), (0.026, 0.071), (0.15, 0.057), (0.16, 0.061)], "blue", 14)
    for i in range(5):
        d = unit(Y + 0.41 * (cos(i * 2.39) * X + sin(i * 2.39) * Z))
        h = 0.258 + i * 0.017
        m.turn(p + Y * 0.067, d, [(0, 0.006), (h, 0.006)], "maple", 6)
        m.turn(p + Y * 0.067, d, [(h - 0.034, 0.008), (h, 0.009)], "brass", 6)
        m.turn(p + Y * 0.067, d, [(h, 0.011), (h + 0.038, 0.004)], "ink", 6)
    return m
