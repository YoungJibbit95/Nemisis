"""Hand-authored, metre-scaled salvage assets for the seven lore arenas (Y-up)."""

from math import cos, sin, tau
from geometry import Mesh
from dressing import pipe
from surfaces import (
    HULL,
    SIGNAL,
    FRAME,
    ALLOY,
    PANEL,
    COPPER,
    GLASS,
    STRIP,
    LEAF,
    FROND,
)


_SITES = {
    "helion": [(-12, 0, -19), (13, 0, -22)],
    "kairon": [(-25, 4, -16), (22, 4, -13)],
    "orison": [(-8, 4, -30), (9, 4, -18)],
    "nysa": [(-20, 0, 5), (18, 0, -9)],
    "khepra": [(-25, 0, 25), (26, 0, 24)],
    "boreas": [(-16, 0, -5), (23, 0, 6)],
    "umbra": [(-19, 0, 13), (21, 0, -10)],
}


def placements(slug):
    return list(_SITES[slug])


def tubing(mesh, material, points, radius, sides):
    for a, b in zip(points, points[1:]):
        pipe(mesh, material, a, b, radius, sides)


def foot(mesh, x, z):
    mesh.box(FRAME, x, 0.075, z, 0.45, 0.15, 0.42)


def drum(mesh, material, center, profile, sides):
    """Turn a profile around the X axis. Open ends permit recessed bell interiors."""
    x, y, z = center
    for (a, r), (b, s) in zip(profile, profile[1:]):
        for j in range(sides):
            u, v = tau * j / sides, tau * (j + 1) / sides
            mesh.quad(
                material,
                (x + a, y + r * cos(u), z + r * sin(u)),
                (x + a, y + r * cos(v), z + r * sin(v)),
                (x + b, y + s * cos(v), z + s * sin(v)),
                (x + b, y + s * cos(u), z + s * sin(u)),
                (
                    (j / sides, 0),
                    ((j + 1) / sides, 0),
                    ((j + 1) / sides, 1),
                    (j / sides, 1),
                ),
            )


def fuselage(m, near):
    # Removed skin segments expose internal hoops and the fixed cargo deck.
    sides = 24 if near else 12

    def point(x, a, r):
        return (x, 1.25 + r * cos(a), -0.29 + r * sin(a))

    for j in range(sides):
        a, b = tau * j / sides, tau * (j + 1) / sides
        tear = 0.25 * sin(3 * a) + 0.12 * cos(7 * a)
        tear_b = 0.25 * sin(3 * b) + 0.12 * cos(7 * b)
        length = 1.52 + tear
        if 0.45 < a < 1.9:
            length -= 0.8
        length_b = length + tear_b - tear
        # The rim buckles over the final span. Its dark reverse is visible from the open end.
        for r, material, reverse in [
            (1.22, SIGNAL if j in (0, sides // 2) else HULL, False),
            (1.16, PANEL, True),
        ]:
            spans = [(-1.92, -1.92, length, length_b)]
            if 0.48 < (a + b) / 2 < 1.92:
                # An impact peeled away an entire side bay; the curled skin and floor remain.
                spans = [
                    (-1.92, -1.92, -1.17 + 0.18 * sin(8 * a), -1.17 + 0.18 * sin(8 * b))
                ]
                if (a + b) / 2 < 0.96:
                    spans.append((0.35, 0.35, length, length_b))
            for start_a, start_b, end_a, end_b in spans:
                p = [
                    point(start_a, a, r),
                    point(start_b, b, r),
                    point(end_b, b, r),
                    point(end_a, a, r),
                ]
                m.quad(material, *(p[::-1] if reverse else p))
        m.quad(
            ALLOY,
            point(length, a, 1.16),
            point(length_b, b, 1.16),
            point(length_b, b, 1.22),
            point(length, a, 1.22),
        )
    for x in (-1.88, -0.82, 0.25):
        drum(
            m,
            FRAME,
            (x, 1.25, -0.29),
            [(-0.06, 1.16), (-0.06, 1.05), (0.06, 1.05), (0.06, 1.16)],
            sides,
        )
    m.box(FRAME, -0.14, 0.54, -0.29, 3.85, 0.12, 1.75)
    for j in range(10 if near else 5):
        a = tau * j / (10 if near else 5)
        m.beam(
            ALLOY,
            point(-1.89, a, 1.07),
            point(1.72 + 0.16 * cos(a), a, 1.07),
            0.08,
            0.065,
        )
    # Set-down bell is open at its flared end; the throat ends inside the part.
    drum(
        m,
        FRAME,
        (0.77, 0.51, 1.12),
        [
            (-0.48, 0.24),
            (-0.28, 0.27),
            (0.43, 0.50),
            (0.47, 0.50),
            (0.47, 0.45),
            (-0.18, 0.19),
        ],
        sides,
    )
    for j in range(4 if near else 2):
        x = 0.13 * j
        tubing(
            m,
            PANEL,
            [
                (0.35 + x, 1.72, 0.76),
                (0.82 + x, 1.18, 0.93),
                (0.99 + x, 0.3, 0.9),
                (1.24 + x, 0.12, 1.06),
            ],
            0.028,
            6,
        )
    if near:
        # Split barrel into repairable panels. Fastener rows follow the load-bearing hoops.
        for x in (-1.86, -0.84, 0.24):
            for j in range(22):
                a = tau * j / 22
                if x > 0.2 and 0.45 < a < 1.9:
                    continue
                pipe(m, ALLOY, point(x, a, 1.207), point(x, a, 1.234), 0.033, 6)
            drum(m, FRAME, (x, 1.25, -0.29), [(0, 1.223), (0.022, 1.223)], 32)
        for j in range(7):
            a = 0.62 + j * 0.155
            # Corrugated foil at the exposed fracture edge with two scorched broken ribs.
            tip = 1.02 + 0.07 * cos(j * 1.3)
            q = [
                point(0.49, a, 1.135),
                point(0.50, a + 0.134, 1.135),
                point(tip, a + 0.134, 1.085 + 0.036 * (j % 2)),
                point(tip - 0.09, a, 1.085),
            ]
            m.quad(COPPER if j % 3 else PANEL, *q)
            m.beam(
                ALLOY,
                point(0.09, a, 1.08),
                point(tip + 0.18, a, 1.08 - 0.056 * (j % 3)),
                0.032,
                0.046,
            )
        for x in (-1.56, -1.21):
            m.box(FRAME, x, 0.83, -0.73, 0.24, 0.50, 0.44)
            for k in range(4):
                m.box(ALLOY, x, 0.68 + 0.088 * k, -0.966, 0.18, 0.021, 0.035)
        for j in range(6):
            a = tau * j / 6
            points = [
                (0.50, 0.52 + 0.29 * cos(a), 1.12 + 0.29 * sin(a)),
                (0.79, 0.52 + 0.36 * cos(a), 1.12 + 0.36 * sin(a)),
                (1.19, 0.52 + 0.49 * cos(a), 1.12 + 0.49 * sin(a)),
            ]
            tubing(m, ALLOY, points, 0.024, 6)
    for x in (-1.28, 0.76):
        m.box(FRAME, x, 0.07, -0.29, 0.34, 0.14, 1.52)


def conveyor(m, near):
    for x in (-1.72, 1.52):
        for z in (-0.62, 0.62):
            foot(m, x, z)
            m.beam(FRAME, (x, 0.13, z), (x, 0.91 + (x + 1.72) * 0.37, z), 0.15, 0.16)
    for z in (-0.74, 0.74):
        m.beam(SIGNAL, (-1.99, 0.73, z), (1.92, 2.18, z), 0.19, 0.23)
        m.beam(FRAME, (-1.73, 0.24, z), (1.52, 0.25, z), 0.13, 0.17)
        m.beam(ALLOY, (-1.65, 0.33, z), (1.45, 1.95, z), 0.10, 0.10)
    m.beam(PANEL, (-1.92, 0.85, 0), (1.87, 2.26, 0), 0.13, 1.36)
    # Belt cleats span the two long side rails.
    for j in range(14 if near else 6):
        t = j / (13 if near else 5)
        x = -1.84 + 3.62 * t
        m.box(FRAME, x, 0.968 + 1.34 * t, 0, 0.05, 0.075, 1.33)
    for x in (-1.76, -0.22, 1.72):
        y = 0.69 + (x + 1.76) * 0.36
        pipe(m, ALLOY, (x, y, -0.86), (x, y, 0.86), 0.2, 16 if near else 8)
    m.box(SIGNAL, 1.07, 1.31, 0.95, 1.01, 0.78, 0.52)
    drum(
        m,
        FRAME,
        (0.92, 1.27, 1.28),
        [(-0.5, 0.08), (-0.43, 0.28), (0.39, 0.28), (0.48, 0.18), (0.49, 0.04)],
        18 if near else 8,
    )
    if near:
        for j in range(8):
            x = 0.52 + 0.102 * j
            drum(m, ALLOY, (x, 1.27, 1.28), [(0, 0.286), (0.034, 0.305)], 14)


def glider(m, near):
    # Chord sections taper and sweep back to a torn right wingtip.
    sections = [
        (-2.43, 2.31, 0.62, 0.78),
        (-1.3, 2.19, 0.28, 1.21),
        (-0.28, 2.0, -0.02, 1.46),
        (0.44, 1.96, 0.02, 1.27),
        (1.42, 2.05, 0.32, 0.91),
        (2.22, 2.22, 0.65, 0.56),
    ]

    def section(x, y, z, chord):
        return [
            (x, y, z - chord),
            (x, y + 0.16, z - 0.22 * chord),
            (x, y + 0.025, z + chord * 0.57),
            (x, y - 0.09, z - 0.20 * chord),
        ]

    rings = [section(*s) for s in sections]
    for j, (a, b) in enumerate(zip(rings, rings[1:])):
        for i in range(4):
            k = (i + 1) % 4
            if j == 4 and i == 1:
                continue
            m.quad(SIGNAL if j == 2 else HULL, a[i], a[k], b[k], b[i])
    for ring in (rings[0], rings[-1]):
        m.quad(FRAME, *ring)
    for j in (-1, 1):
        x = 1.04 * j
        for z in (-0.57, 0.55):
            foot(m, x, z)
            tubing(
                m,
                SIGNAL,
                [(x, 0.13, z), (0.74 * j, 0.91, z * 0.58), (0.25 * j, 1.97, z * 0.44)],
                0.103,
                10 if near else 6,
            )
            pipe(
                m,
                ALLOY,
                (x * 0.84, 0.67, z * 0.8),
                (0.42 * j, 1.7, z * 0.5),
                0.057,
                10 if near else 6,
            )
    for z in (-0.59, 0.55):
        m.beam(FRAME, (-1.04, 0.20, z), (1.04, 0.20, z), 0.14, 0.15)
    for i in range(3 if near else 2):
        m.beam(
            ALLOY,
            (1.38, 2.06, 0.19 + i * 0.16),
            (2.31 - 0.14 * i, 2.18, 0.50 + i * 0.16),
            0.055,
            0.035,
        )
    if near:
        # The absent upper tip skin reveals the honeycomb core and its bent spar caps.
        for col in range(5):
            for row in range(3):
                x = 1.47 + col * 0.123
                z = 0.25 + row * 0.133 + (col % 2) * 0.062
                y = 2.095 + (x - 1.45) * 0.19
                radius = 0.079
                ring = [
                    (
                        x + radius * cos(tau * i / 6),
                        y + 0.013,
                        z + radius * sin(tau * i / 6),
                    )
                    for i in range(6)
                ]
                for i, a in enumerate(ring):
                    b = ring[(i + 1) % 6]
                    m.quad(
                        COPPER,
                        a,
                        b,
                        (b[0], b[1] - 0.067, b[2]),
                        (a[0], a[1] - 0.067, a[2]),
                    )
        # Exposed actuator, clevis pivots, cable termination boots and a finned avionics unit.
        m.box(FRAME, -0.02, 1.71, -0.42, 0.88, 0.35, 0.53)
        for i in range(9):
            m.box(ALLOY, -0.36 + i * 0.088, 1.72, -0.70, 0.030, 0.28, 0.075)
        for i in range(3):
            x = -0.28 + 0.19 * i
            tubing(
                m,
                COPPER if i == 0 else PANEL,
                [
                    (x, 1.60, -0.68),
                    (x, 1.46, -0.81),
                    (x + 0.13, 1.25, -0.82),
                    (x + 0.32, 1.26, -0.70),
                    (x + 0.48, 1.55, -0.54),
                ],
                0.018,
                8,
            )
            pipe(m, ALLOY, (x, 1.59, -0.69), (x, 1.51, -0.75), 0.042, 8)
        for x in (-1.04, 1.04):
            for z in (-0.57, 0.55):
                sign = 1 if x > 0 else -1
                for xx, yy, zz in [
                    (x, 0.23, z),
                    (0.74 * sign, 0.91, z * 0.58),
                    (0.25 * sign, 1.82, z * 0.44),
                ]:
                    pipe(m, ALLOY, (xx, yy, zz - 0.10), (xx, yy, zz + 0.10), 0.115, 14)
                    pipe(m, FRAME, (xx, yy, zz - 0.116), (xx, yy, zz - 0.102), 0.069, 6)
                pipe(
                    m,
                    FRAME,
                    (x * 0.84, 0.64, z * 0.80),
                    (x * 0.60, 1.27, z * 0.60),
                    0.084,
                    14,
                )
        # Fastener lines follow the crown of each wing section.
        for j in (0, 1, 2, 3):
            a, b = sections[j], sections[j + 1]
            for k in range(1, 6):
                t = k / 6
                x, y, z, ch = (u + (v - u) * t for u, v in zip(a, b))
                m.lathe(
                    FRAME, x, y + 0.159, z - 0.22 * ch, [(0, 0.024), (0.014, 0.024)], 6
                )
    tubing(
        m,
        PANEL,
        [
            (-0.47, 1.95, -0.67),
            (-0.5, 1.41, -0.74),
            (0.12, 1.18, -0.69),
            (0.63, 1.82, -0.54),
        ],
        0.041,
        8,
    )


def filter_bank(m, near):
    n = 24 if near else 10
    for i in range(3):
        a = tau * i / 3
        x, z = 1.22 * cos(a), 1.22 * sin(a)
        foot(m, x, z)
        m.beam(ALLOY, (x, 0.1, z), (0.72 * x, 1.28, 0.72 * z), 0.16, 0.18)
    m.lathe(
        HULL,
        0,
        0.35,
        0,
        [
            (0, 0.35),
            (0.29, 0.7),
            (0.54, 0.9),
            (0.65, 0.92),
            (1.79, 0.92),
            (1.97, 0.68),
            (2.04, 0.42),
        ],
        n,
    )
    for y in (0.87, 2.12):
        m.lathe(
            SIGNAL, 0, y, 0, [(0, 0.89), (0.05, 1.03), (0.12, 1.03), (0.17, 0.89)], n
        )
    for i in range(6):
        a = tau * i / 6
        x, z = 0.98 * cos(a), 0.98 * sin(a)
        m.lathe(
            GLASS,
            x,
            0.97,
            z,
            [(0, 0.13), (0.09, 0.19), (0.98, 0.19), (1.09, 0.13)],
            12 if near else 6,
        )
        for y in (0.98, 1.99):
            m.lathe(ALLOY, x, y, z, [(0, 0.20), (0.075, 0.20)], 10 if near else 6)
    tubing(
        m,
        COPPER,
        [(-0.68, 2.22, 0), (-0.68, 2.57, 0), (0.43, 2.57, 0), (0.43, 2.24, 0)],
        0.075,
        10,
    )
    vine = [
        (-0.2, 2.45, -0.39),
        (-0.53, 2.37, -0.78),
        (-0.71, 2.08, -0.87),
        (-0.98, 1.86, -0.65),
        (-1.01, 1.51, -0.58),
        (-1.18, 1.14, -0.38),
    ]
    tubing(m, LEAF, vine, 0.033, 6)
    for i, (x, y, z) in enumerate(vine[1:]):
        for sign in (-1, 1):
            mid = (x + 0.12 * sign, y - 0.025, z - 0.05)
            tip = (x + 0.28 * sign, y + 0.08, z - 0.10)
            m.triangle(FROND, (x, y, z), mid, tip)
            m.triangle(LEAF, (x, y, z), tip, (x + 0.11 * sign, y + 0.095, z))


def skid(m, near):
    n = 28 if near else 12
    for x in (-1.8, 1.8):
        for z in (-0.88, 0.88):
            foot(m, x, z)
        m.box(FRAME, x, 0.22, 0, 0.16, 0.25, 1.9)
    for z in (-0.88, 0.88):
        m.box(SIGNAL, 0, 0.28, z, 3.88, 0.24, 0.15)
    for x in (-1.03, 0.94):
        m.box(FRAME, x, 0.62, 0, 0.26, 0.65, 1.08)
    drum(
        m,
        HULL,
        (0, 1.32, -0.06),
        [
            (-1.72, 0.04),
            (-1.68, 0.39),
            (-1.54, 0.62),
            (-1.29, 0.72),
            (1.21, 0.72),
            (1.44, 0.66),
            (1.63, 0.44),
            (1.68, 0.04),
        ],
        n,
    )
    for x in (-1.17, 0.86):
        drum(m, SIGNAL, (x, 1.32, -0.06), [(0, 0.726), (0.12, 0.726)], n)
    for z in (-0.25, 0.25):
        tubing(
            m,
            COPPER,
            [
                (-1.04, 1.97, z),
                (-1.04, 2.28, z),
                (-0.87, 2.46, z),
                (0.89, 2.46, z),
                (1.12, 2.23, z),
                (1.12, 1.98, z),
            ],
            0.088,
            12 if near else 6,
        )
    m.box(SIGNAL, 1.5, 0.75, 0.68, 0.58, 0.65, 0.57)
    if near:
        for j in range(7):
            m.box(ALLOY, 1.27 + j * 0.077, 0.76, 0.72, 0.027, 0.55, 0.56)
        m.lathe(
            FRAME, 0, 2.0, 0, [(0, 0.17), (0.13, 0.17), (0.15, 0.22), (0.18, 0.22)], 16
        )


def server(m, near):
    for x in (-0.89, 0.89):
        for z in (-0.55, 0.55):
            foot(m, x, z)
            m.box(FRAME, x, 1.46, z, 0.15, 2.64, 0.16)
    m.box(HULL, 0, 0.29, 0, 2.04, 0.30, 1.33)
    m.box(HULL, 0, 2.78, 0, 2.04, 0.21, 1.33)
    m.box(PANEL, 0, 1.49, 0.48, 1.76, 2.34, 0.23)
    for i in range(7):
        z = -0.32 - (0.39 if i in (2, 4) else 0)
        y = 0.55 + i * 0.315
        m.box(FRAME, 0, y, z, 1.64, 0.27, 0.83)
        m.box(HULL, 0, y, z - 0.428, 1.55, 0.208, 0.052)
        m.box(STRIP, -0.56, y + 0.027, z - 0.46, 0.128, 0.03, 0.025)
        if near:
            for k in range(9):
                m.box(PANEL, -0.28 + k * 0.097, y, z - 0.456, 0.052, 0.113, 0.026)
            m.beam(
                ALLOY,
                (0.57, y - 0.042, z - 0.52),
                (0.70, y - 0.042, z - 0.52),
                0.045,
                0.045,
            )
    for i in range(3 if near else 2):
        x = 0.72 + i * 0.085
        tubing(
            m,
            COPPER,
            [
                (x, 0.48, -0.58),
                (x, 2.6, -0.58),
                (x, 2.82, -0.43),
                (x, 2.82, 0.34),
                (x, 2.59, 0.55),
                (x, 0.45, 0.55),
            ],
            0.034,
            8,
        )


def relay(m, near):
    n = 32 if near else 12
    m.lathe(FRAME, 0, 0, 0, [(0, 0.89), (0.11, 1.02), (0.22, 0.93), (0.26, 0.63)], n)
    m.lathe(HULL, 0, 0.22, 0, [(0, 0.52), (0.32, 0.44), (0.82, 0.24)], n)

    # Tilted parabolic reflector. Outer rim remains identical at both LODs.
    def bowl(r, a):
        depth = 0.39 * r * r
        return (
            r * cos(a),
            1.53 + 0.67 * r * sin(a) + 0.74 * depth,
            0.74 * r * sin(a) - 0.67 * depth,
        )

    radii = [0.13, 0.5, 0.94, 1.32] if near else [0.13, 0.70, 1.32]
    for inner, outer in zip(radii, radii[1:]):
        for i in range(n):
            a, b = tau * i / n, tau * (i + 1) / n
            p = [bowl(inner, a), bowl(inner, b), bowl(outer, b), bowl(outer, a)]
            m.quad(HULL, *p)
            m.quad(FRAME, *[(x, y - 0.045, z + 0.04) for x, y, z in p[::-1]])
    for i in range(n):
        a, b = tau * i / n, tau * (i + 1) / n
        pipe(m, ALLOY, bowl(1.32, a), bowl(1.32, b), 0.033, 6)
    feed = (0, 2.37, -0.82)
    for i in range(3):
        pipe(m, SIGNAL, bowl(1.17, tau * i / 3), feed, 0.055, 8)
    pipe(m, STRIP, feed, (0, 2.52, -0.95), 0.11, 12)
    if near:
        for i in range(8):
            a = tau * i / 8
            pipe(m, FRAME, bowl(0.22, a), bowl(1.29, a), 0.021, 6)


_BUILDERS = dict(
    helion=fuselage,
    kairon=conveyor,
    orison=glider,
    nysa=filter_bank,
    khepra=skid,
    boreas=server,
    umbra=relay,
)


def build(slug, near):
    mesh = Mesh(bevels=near)
    _BUILDERS[slug](mesh, near)
    if near:
        # Floor anchoring bolts are contained in the existing flanges.
        for x, z in {
            "helion": [(-1.28, 0.29), (0.76, 0.29)],
            "kairon": [(-1.72, -0.62), (1.52, 0.62)],
            "orison": [(-1.04, -0.57), (1.04, 0.55)],
            "nysa": [(1.22, 0)],
            "khepra": [(-1.8, -0.88), (1.8, 0.88)],
            "boreas": [(-0.89, -0.55), (0.89, 0.55)],
            "umbra": [(0.84, 0), (-0.84, 0)],
        }[slug]:
            for dx in (-0.12, 0.12):
                mesh.lathe(ALLOY, x + dx, 0.143, z, [(0, 0.037), (0.028, 0.037)], 6)
    return mesh


def bounds(slug):
    """Conservative origin-centered width, height, depth shared by both detail levels."""
    return {
        "helion": (4.18, 2.5, 3.3),
        "kairon": (4.4, 2.55, 3.2),
        "orison": (5.0, 2.52, 3.1),
        "nysa": (3.0, 2.68, 2.9),
        "khepra": (4.1, 2.58, 2.2),
        "boreas": (2.3, 2.91, 2.56),
        "umbra": (2.8, 2.98, 2.98),
    }[slug]
