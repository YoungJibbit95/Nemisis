"""Map-specific background traffic. All models fly forward along local +Z."""

from math import cos, sin, tau
from geometry import Mesh
from dressing import pipe
from surfaces import HULL, FRAME, ALLOY, PANEL, GLASS, SIGNAL, STRIP, WHITE, COPPER


def hull(m, mid, length, width, height):
    # Watertight faceted pressure body, rounded lower hull and pinched bow.
    x, y, z = mid
    sections = []
    for along, r, drop in (
        (-0.50, 0.56, 0),
        (-0.42, 0.95, 0),
        (-0.22, 1, 0),
        (0.18, 0.94, 0.04),
        (0.37, 0.72, 0.09),
        (0.49, 0.21, 0.09),
        (0.5, 0.035, 0.09),
    ):
        sections.append(
            [
                (
                    x + width * r * cos(tau * i / 12),
                    y + height * (r * sin(tau * i / 12) + drop),
                    z + along * length,
                )
                for i in range(12)
            ]
        )
    for a, b in zip(sections, sections[1:]):
        for j in range(12):
            k = (j + 1) % 12
            m.quad(HULL, a[j], a[k], b[k], b[j])
    for cap in (sections[0], sections[-1][::-1]):
        for j in range(1, len(cap) - 1):
            m.triangle(FRAME, cap[0], cap[j + 1], cap[j])


def thruster(m, x, y, z, r):
    pipe(m, FRAME, (x, y, z), (x, y, z - 1.9 * r), r, 24)
    pipe(m, ALLOY, (x, y, z - 1.8 * r), (x, y, z - 2.02 * r), r * 1.11, 24)
    # Luminous throat inset beneath a machined lip.
    for j in range(24):
        a = tau * j / 24
        b = tau * (j + 1) / 24
        m.triangle(
            STRIP,
            (x, y, z - 2 * r),
            (x + r * 0.77 * cos(b), y + r * 0.77 * sin(b), z - 2 * r),
            (x + r * 0.77 * cos(a), y + r * 0.77 * sin(a), z - 2 * r),
        )


def solar_fan(m, x, y, z, sign, segments):
    for i in range(segments):
        xx = x + sign * (i + 0.5) * 1.63
        m.box(ALLOY, xx, y, z, 1.58, 0.13, 2.47)
        m.box(GLASS, xx, y + 0.082, z, 1.46, 0.06, 2.31)
        for j in range(3):
            m.box(ALLOY, xx, y + 0.12, z + (j - 1) * 0.58, 1.49, 0.035, 0.024)
    m.beam(
        FRAME, (x, y - 0.16, z), (x + sign * segments * 1.63, y - 0.16, z), 0.18, 0.2
    )


def freighter(m, slug):
    hull(m, (0, 0, 0), 10.0, 1.5, 1.1)
    m.box(GLASS, 0, 0.62, 2.62, 1.84, 0.44, 1.32)
    for side in (-1, 1):
        for i in range(3):
            zz = -2.6 + i * 1.65
            m.box(SIGNAL, side * 1.36, -0.19, zz, 0.85, 0.93, 1.46)
            m.box(FRAME, side * 1.39, -0.16, zz, 0.92, 1.03, 0.13)
        thruster(m, side * 1.41, -0.02, -3.30, 0.60)
    if slug == "kairon":
        m.box(FRAME, 0, -1.9, -0.25, 1.9, 1.2, 4.1)
        for zz in (-1.6, 1.15):
            for xx in (-0.8, 0.8):
                pipe(m, COPPER, (xx, -0.72, zz), (xx, -1.69, zz), 0.088)
    else:
        for side in (-1, 1):
            solar_fan(m, side * 1.43, 0.18, -1.45, side, 2)
        if slug == "helion":
            for xx, zz in [(-5.8, -7.6), (4.65, -9.4)]:
                hull(m, (xx, -0.59, zz), 2.75, 0.49, 0.36)
                thruster(m, xx, -0.63, zz - 1.0, 0.19)


def nysa_interceptor():
    m = Mesh()
    hull(m, (0, 0, 0), 4.85, .56, .37)
    hull(m, (0, .26, .55), 2.07, .39, .26)
    for s in (-1, 1):
        root = (s * .35, .16, .87)
        tip = (s * 2.15, -.16, -1.58)
        heel = (s * .38, .05, -1.74)
        m.triangle(ALLOY, root, tip, heel)
        m.triangle(HULL, heel, tip, (s * .34, -.16, .87))
        m.beam(SIGNAL, heel, (s * .89, .73, -2.13), .10, .21)
        thruster(m, s * .37, -.06, -1.8, .21)
    return m


def nysa_corvette(m):
    hull(m, (0, 0, 0), 12.5, 1.58, .98)
    hull(m, (0, .68, 1.44), 5.2, 1.13, .63)
    m.box(GLASS, 0, 1.03, 2.78, 1.82, .39, .61)
    for s in (-1, 1):
        hull(m, (s * 2.07, -.12, -1.52), 6.34, .66, .76)
        m.beam(ALLOY, (s * .62, .23, .42), (s * 2.12, -.12, -1.42), .93, .32)
        for z in (-3.75, -2.86, -1.97):
            m.box(SIGNAL, s * 2.08, .49, z, .83, .17, .27)
        thruster(m, s * 2.08, -.12, -4.37, .55)
        m.beam(FRAME, (s * 1.18, .52, -3.03), (s * 1.65, 1.83, -4.7), .21, .58)


def scenic_mesh(slug):
    m = Mesh()
    if slug in ("helion", "kairon", "khepra"):
        freighter(m, slug)
    elif slug == "orison":
        hull(m, (0, 0, 0), 9.2, 1.18, 0.88)
        for s in (-1, 1):
            m.triangle(
                HULL,
                (s * 0.6, 0.05, 2.55),
                (s * 6.4, -0.44, -1.79),
                (s * 0.69, 0.32, -3.6),
            )
            m.triangle(
                HULL,
                (s * 0.69, 0.32, -3.6),
                (s * 6.4, -0.44, -1.79),
                (s * 0.6, -0.19, 2.55),
            )
            hull(m, (s * 3.7, -0.52, -0.6), 3.1, 0.46, 0.43)
            thruster(m, s * 3.70, -0.52, -1.54, 0.33)
            m.beam(SIGNAL, (s * 0.75, 0.2, -2.4), (s * 1.61, 1.75, -3.46), 0.32, 0.36)
    elif slug == "nysa":
        nysa_corvette(m)
    elif slug == "boreas":
        # Tethered instrument gondola beneath an elliptical atmospheric balloon.
        m.lathe(
            WHITE,
            0,
            0,
            0,
            [
                (0, 0.16),
                (0.56, 1.2),
                (1.32, 1.86),
                (2.49, 1.98),
                (3.55, 1.55),
                (4.32, 0.66),
                (4.42, 0.11),
            ],
            32,
            0.83,
        )
        m.box(SIGNAL, 0, -1.4, 0, 0.96, 0.77, 0.83)
        for x in (-0.45, 0.45):
            for z in (-0.35, 0.35):
                pipe(m, FRAME, (x, -1.06, z), (x * 0.96, 0.49, z * 0.96), 0.024, 6)
        m.beam(ALLOY, (0, -1.78, 0), (0.08, -2.83, 0), 0.06, 0.06)
    else:
        # A fractured orbital relay with exposed truss and missing collector segments.
        hull(m, (0, 0, 0), 5.3, 1.05, 0.8)
        solar_fan(m, 1.01, 0.04, -0.48, 1, 3)
        solar_fan(m, -1.01, 0.04, -0.48, -1, 1)
        for k in range(6):
            x = -3.2 - k * 0.36
            m.beam(
                ALLOY, (x, -0.1, -0.4), (x - 0.74, 0.6 - k * 0.12, -0.57), 0.07, 0.08
            )
        for i in range(5):
            x = -4.8 - i * 0.63
            z = -0.61 + i * 0.34
            m.box(FRAME, x, 0.7 + i * 0.23, z, 0.47, 0.22, 0.64)
        thruster(m, 0, 0, -2.29, 0.52)
    return m
