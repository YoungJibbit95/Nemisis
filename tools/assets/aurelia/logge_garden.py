"""Planting and pavement details for the water garden and the Vicoli."""

from math import cos, sin, tau
from random import Random

import numpy as np
from contrada_mesh import X, Y, Z, unit
from logge_props import Logge


def petal(m, point, forward, up, length, width, bend, color, droop=0.0):
    """Fold a coloured blade along its midrib. Give both sides real normals."""
    lateral = unit(np.cross(forward, up))
    normal = unit(np.cross(lateral, forward))
    rows = []
    for t, w in ((0, 0.06), (0.32, 0.69), (0.71, 1), (0.92, 0.64), (1, 0.055)):
        mid = point + forward * t * length + normal * bend * t**2 - Y * droop * t**3
        rows.append(
            [
                mid + w * width * (d * lateral + 0.32 * abs(d) * normal)
                for d in (-1, 0, 1)
            ]
        )
    m.patch(rows, color)
    m.patch(rows, color, reverse=True)


def bloom(m, center, size, phase, color):
    # A central boss and a whorl of cupped petals.
    m.fruit(center, [size * 0.36] * 3, "cream", 0, 0, 6, 3)
    for i in range(5):
        a = phase + i * tau / 5
        radial = cos(a) * X + sin(a) * Z
        petal(m, center, radial, Y, size, 0.53 * size, 0.46 * size, color)


def geraniums():
    """A window trough held by curled cast iron brackets."""
    m = Logge()
    rng = Random(878)
    for x in (-0.39, 0.39):
        m.cable(
            [
                [x, 0.43, 0.139],
                [x, 0.138, 0.139],
                [x, 0.114, -0.164],
                [x, -0.101, -0.164],
            ],
            0.015,
            "iron",
            ref=X,
        )
        m.ring([x, 0.026, -0.063], Y, Z, 0.088, 0.009, "patina", n=14)
    for y, h, w, d, slot in (
        (0.199, 0.135, 1.134, 0.23, "brick"),
        (0.265, 0.069, 1.165, 0.26, "brick"),
        (0.311, 0.046, 1.194, 0.288, "ivory"),
        (0.336, 0.013, 1.156, 0.255, "ink"),
    ):
        m.board([0, y, 0], [w, h, d], slot)
    for y in (0.175, 0.246):
        m.rod(
            -0.605 * X + y * Y + 0.153 * Z,
            0.605 * X + y * Y + 0.153 * Z,
            0.012,
            "patina",
        )
    for x in np.linspace(-0.51, 0.51, 7):
        m.turn([x, 0.21, 0.117], Z, [(0, 0.033), (0.019, 0.026)], "ivory", 8)
        m.turn([x, 0.21, 0.136], Z, [(0, 0.017), (0.005, 0.014)], "blue", 7)
    for i in range(10):
        x = i * 0.114 - 0.50
        p = x * X + 0.333 * Y + rng.uniform(-0.06, 0.065) * Z
        tip = (
            p
            + rng.uniform(0.113, 0.239) * Y
            + rng.uniform(-0.029, 0.054) * X
            + 0.029 * Z
        )
        m.rod(p, tip, 0.006, "leaf", 5)
        for k in range(4):
            a = k * 1.66 + x
            m.leaf(
                p + (tip - p) * (0.1 + 0.11 * k),
                rng.uniform(0.08, 0.148),
                a,
                "sage" if k == 1 else "leaf",
            )
        bloom(m, tip, rng.uniform(0.048, 0.078), i, "ruby" if i % 4 else "cream")
    for j in (-0.22, 0.16, 0.493):
        pts = [
            [
                j + 0.042 * sin(2 * t),
                0.369 - 0.26 * t * t,
                0.03 + 0.212 * (1 - (1 - t) ** 3),
            ]
            for t in np.linspace(0, 1, 7)
        ]
        m.cable(pts, 0.005, "leaf", 5, ref=X, caps=False)
        for i, p in enumerate(pts[2:]):
            m.leaf(p, 0.095, i * 2.35, "leaf" if i % 2 else "sage")
    return m


def rose_vine():
    """Sleeve around the original fluted pergola post, open at both ends."""
    m = Logge()
    rng = Random(481)
    for strand in range(2):
        pts = []
        for i in range(37):
            t = i / 36
            angle = 3.08 * strand + t * 8.6 + 0.41 * sin(t * 16)
            r = 0.123 + 0.084 * (abs(2 * t - 1) ** 6)
            side = cos(angle) * X + sin(angle) * Z
            p = 1.64 * t * Y + r * side
            pts.append(p)
            if i % 2:
                tip = p + side * rng.uniform(0.064, 0.137) + 0.078 * Y
                m.rod(p, tip, 0.006, "leaf", 5)
                for k in (-1, 1):
                    m.leaf(
                        (p + tip) * 0.5,
                        0.136,
                        angle + 1.23 * k,
                        "sage" if i % 3 else "leaf",
                    )
                if i % 6 == 3:
                    bloom(m, tip, 0.083, angle, "ruby" if strand else "cream")
                else:
                    m.leaf(tip, 0.114, angle, "leaf")
        m.cable(pts, 0.012, "walnut", 6, ref=X)
    return m


def iris():
    """A fan of swordlike foliage, drooping standards and rust-coloured reed heads."""
    m = Logge()
    rng = Random(742)
    for i in range(7):
        x, z = (i - 3) * 0.178, rng.uniform(-0.16, 0.16)
        p = x * X + z * Z
        for j in range(8):
            angle = rng.uniform(0, tau)
            height = rng.uniform(0.363, 0.866)
            r = cos(angle) * X + sin(angle) * Z
            petal(
                m,
                p,
                unit(Y + r * rng.uniform(0.09, 0.44)),
                r,
                height,
                rng.uniform(0.016, 0.04),
                height * 0.274,
                "leaf" if j % 3 else "sage",
                height * 0.24,
            )
        dest = p + rng.uniform(0.63, 0.98) * Y + rng.uniform(-0.11, 0.12) * X
        m.rod(p, dest, 0.009, "sage", 6)
        if i in (0, 3, 5):
            m.turn(
                dest,
                Y,
                [
                    (-0.035, 0.015),
                    (0, 0.023),
                    (0.148, 0.021),
                    (0.167, 0.006),
                    (0.20, 0.003),
                ],
                "walnut",
                8,
            )
            continue
        for j in range(3):
            angle = i + tau * j / 3
            r = cos(angle) * X + sin(angle) * Z
            petal(m, dest, unit(r + 0.86 * Y), Y, 0.153, 0.046, -0.026, "lilac", 0.125)
            petal(m, dest, unit(Y + 0.19 * r), r, 0.119, 0.034, 0.02, "lilac")
            petal(
                m,
                dest + 0.005 * Y,
                unit(r + 0.86 * Y),
                Y,
                0.073,
                0.014,
                -0.014,
                "cream",
                0.008,
            )
    return m


def drain():
    """Radial cast iron insert, segmented stone surround and a trail of broken tiles."""
    m = Logge()
    rng = Random(822)
    m.turn([0, 0, 0], Y, [(0, 0.414), (0.012, 0.412)], "ink", 28)
    for radius in (0.091, 0.245, 0.374, 0.408):
        m.turn(
            [0, 0, 0],
            Y,
            [
                (0, radius),
                (0.02, radius),
                (0.021, radius - 0.022),
                (0.012, radius - 0.022),
            ],
            "iron",
            28,
            caps=False,
        )
    m.turn([0, 0, 0], Y, [(0, 0.092), (0.021, 0.084)], "patina", 14)
    for i in range(16):
        a = tau * i / 16
        b = a + tau / 16
        out = cos(a) * X + sin(a) * Z
        m.beam(0.065 * out + 0.013 * Y, 0.399 * out + 0.013 * Y, 0.014, 0.033, "iron")
        if not i % 2:
            m.turn(0.393 * out + 0.021 * Y, Y, [(0, 0.017), (0.006, 0.014)], "brass", 6)
        pts = [cos(u) * X + sin(u) * Z for u in (a + 0.012, b - 0.012)]
        outer = rng.uniform(0.512, 0.57)
        top = rng.uniform(0.016, 0.028)
        corners = [0.424 * pts[0], 0.424 * pts[1], outer * pts[1], outer * pts[0]]
        finish = "brick" if i in (0, 1, 14) else "stone"
        m.quad([p + top * Y for p in corners], finish)
        for p, q in zip(corners, corners[1:] + corners[:1]):
            m.quad([p, q, q + top * Y, p + top * Y], finish)
    for i in range(38):
        a = rng.uniform(-0.55, 0.95) + tau / 2 * (i % 2)
        r = rng.uniform(0.59, 1.04)
        p = r * (cos(a) * X + sin(a) * Z)
        m.fruit(
            p + 0.005 * Y,
            [rng.uniform(0.022, 0.073), rng.uniform(0.009, 0.024), 0.033],
            "brick" if i % 3 else "stone",
            a + i,
            0.18,
            5,
            3,
        )
    return m
