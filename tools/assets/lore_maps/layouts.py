"""Seven metre-authored FPS arenas. The civil purpose determines each industrial kit."""

from math import sin, cos, tau
from world import World
from field_kit import nysa_verges
from surfaces import (
    HULL,
    GROUND,
    FRAME,
    STRIP,
    SIGNAL,
    GLASS,
    PUDDLE,
    STONE,
    LEAF,
    ALLOY,
    PANEL,
    WHITE,
    COPPER,
)


def ring(mesh, mat, x, y, z, rx, ry, width, depth, start=0, end=tau, tilt=0):
    """Faceted box-section structural ring in the vertical plane."""
    n = max(3, int(64 * abs(end - start) / tau))

    def corners(a):
        return [
            (
                x + (rx + w) * cos(a),
                y + (ry + w) * sin(a),
                z + d + tilt * (ry + w) * sin(a),
            )
            for w, d in (
                (-width / 2, -depth / 2),
                (-width / 2, depth / 2),
                (width / 2, depth / 2),
                (width / 2, -depth / 2),
            )
        ]

    for i in range(n):
        a = corners(start + (end - start) * i / n)
        b = corners(start + (end - start) * (i + 1) / n)
        for j in range(4):
            mesh.quad(mat, a[(j + 1) % 4], b[(j + 1) % 4], b[j], a[j])
        if i == 0:
            mesh.quad(mat, *a[::-1])
        if i == n - 1:
            mesh.quad(mat, *b)


def truss(c, a, b, top=2.8):
    x, y, z = a
    X, Y, Z = b
    for side in (-0.45, 0.45):
        for h in (0, top):
            c.beam(FRAME, (x, y + h, z + side), (X, Y + h, Z + side), 0.26, 0.24)
        for i in range(10):
            p = i / 10
            q = (i + 1) / 10
            c.beam(
                ALLOY,
                (x + (X - x) * p, y + top * (i % 2), z + (Z - z) * p + side),
                (x + (X - x) * q, y + top * ((i + 1) % 2), z + (Z - z) * q + side),
                0.15,
                0.14,
            )


def tank(c, x, y, z, r, h, body=HULL):
    c.lathe(
        body,
        x,
        y,
        z,
        [
            (0, r * 0.84),
            (0.13 * h, r),
            (0.84 * h, r),
            (0.96 * h, 0.8 * r),
            (h, 0.44 * r),
        ],
        32,
    )
    for yy in (0.16, 0.58, 0.83):
        c.lathe(FRAME, x, y + yy * h, z, [(0, r * 1.008), (0.11, r * 1.018)], 32)
    c.lathe(ALLOY, x, y + h, z, [(0, r * 0.49), (0.14, r * 0.49)], 24)


def court(w, y=0):
    a, b = w.s["size"]
    w.deck("ground", 0, y, 0, a, b)
    # Perimeter parapets end the playable zone and anchor its silhouette.
    for side in (-1, 1):
        w.block(
            "rim_x" + str(side),
            FRAME,
            side * (a / 2 - 0.20),
            y + 0.55,
            0,
            0.40,
            1.10,
            b,
        )
        w.block(
            "rim_z" + str(side),
            FRAME,
            0,
            y + 0.55,
            side * (b / 2 - 0.20),
            a,
            1.10,
            0.40,
        )


def cover_route(w, points, y):
    for i, (x, z) in enumerate(points):
        w.cargo(
            f"route_break_{i}",
            x,
            y,
            z,
            3.6 if i % 2 == 0 else 2.3,
            1.6,
            1.08 if i % 2 else 1.52,
        )


def access_wings(w, x, z, y=0):
    for i in (-1, 1):
        w.block(f"access_wing_{x}_{i}", HULL, x + i * 4.0, y + 1.8, z, 1.4, 3.6, 3.1)
        w.core.box(STRIP, x + i * 4.0, y + 2, z - 1.58, 0.72, 0.12, 0.06)
    w.core.box(FRAME, x, y + 3.9, z, 9.7, 0.75, 2.6)


def helion(w):
    c = w.core
    court(w)
    w.room("customs", -14, 0, 2, 14, 20, 3, 1, "desk")
    w.room("transit", 17, 0, 14, 14, 16, 3, 2, "desk")
    w.stairs("customs_access", -4.9, 0, -8, 3.8, 3.2, 10)
    w.deck("roof_link", -6, 3.2, 2, 2.5, 3, HULL)
    cover_route(w, [(-3, 10), (5, 5), (12, -13), (-8, 22), (-19, -19), (19, -6)], 0)
    for j in (-1, 1):
        c.box(WHITE, j * 2.1, 0.013, -1, 0.12, 0.025, 55)
        for k in range(-24, 26, 4):
            c.box(SIGNAL, j * 2.1, 0.032, k, 0.26, 0.03, 0.55)
    for x in (-37, 37):
        for z in (32, 45):
            tank(c, x, 0, z, 2.8, 12 + (z % 4))
    for z in (44, 46.8):
        ring(c, HULL, -3, 7, z, 26, 26, 0.8, 1.1, -0.50, 1.24)
        ring(c, HULL, -3, 7, z, 26, 26, 0.8, 1.1, 1.62, 3.6)
    for k in range(28):
        a = -0.5 + k * 0.15
        if 1.24 < a < 1.63:
            continue
        x = -3 + 26 * cos(a)
        y = 7 + 26 * sin(a)
        c.beam(FRAME, (x, y, 43.7), (x, y, 47.2), 0.36, 0.35)
    truss(c, (-31, 9, 33), (15, 9, 33))
    for x, z in [(-28, -15), (29, -18), (-28, 22), (29, 26)]:
        w.block(
            "planter" + str(x) + "_" + str(z), HULL, x, 0.49, z, 4.0, 0.98, 3.5, "cover"
        )
        w.habitat(x, z, 4.8, 2.6)


def kairon(w):
    c = w.core
    # The open extraction pit is at datum zero, the ore floor is raised 4 m.
    w.deck("shaft_bed", 0, 0, 4, 22, 22, STONE)
    w.deck("upper_west", -25.5, 4, 0, 29, 76, GROUND, 4)
    w.deck("upper_east", 25.5, 4, 0, 29, 76, GROUND, 4)
    w.deck("upper_south", 0, 4, -22.5, 22, 31, GROUND, 4)
    w.deck("upper_north", 0, 4, 26.5, 22, 23, GROUND, 4)
    w.deck("conveyor_crossing", 0, 4, 3, 22, 4, HULL)
    w.stairs("pit_egress", -8.4, 0, 4, 4, 4, 11)
    w.room("survey", -23, 4, 0, 12, 18, 5, 1, "lab")
    w.room("tip_control", 23, 4, 6, 12, 16, 4.8, 2, "pumps")
    cover_route(w, [(-9, -16), (12, -20), (-9, 24), (13, 23), (29, -9)], 4)
    truss(c, (-34, 16, 4), (34, 16, 4), 4)
    for x in (-32, 32):
        w.block("drill_support" + str(x), FRAME, x, 10, 4, 2.4, 12, 3)
        c.beam(SIGNAL, (x, 4, 8), (x, 16, 4), 0.5, 0.65)
    c.lathe(
        FRAME,
        0,
        7.4,
        4,
        [
            (0, 0.22),
            (2, 1.5),
            (2.2, 1.25),
            (3.2, 2.1),
            (3.5, 1.8),
            (5.1, 3),
            (5.4, 2.5),
            (6, 3.1),
            (9, 3.4),
            (10, 3.8),
        ],
        48,
    )
    for k in range(8):
        yy = 11.4 + k * 0.69
        r = 2.14 + k * 0.19
        c.lathe(SIGNAL if k in (4, 7) else ALLOY, 0, yy, 4, [(0, r), (0.22, r)], 40)
    for k in range(15):
        a = tau * k / 15
        x = 8 * cos(a)
        z = 4 + 8 * sin(a)
        if abs(x + 8) < 3 or abs(z - 3) < 2.5:
            continue
        c.lathe(
            STRIP,
            x,
            0,
            z,
            [(0, 0.57), (0.75, 0.4), (2 + w.rng.random(), 0.031)],
            6,
            1,
            0.13,
        )
    for k in range(22):
        a = tau * k / 22
        w.ridge(
            49 * cos(a),
            -1,
            48 * sin(a),
            10 + w.rng.random() * 9,
            12 + w.rng.random() * 15,
        )


def orison(w):
    c = w.core
    # A recovery deck beneath the machinery catches missed traversals.
    w.deck("safety_field", 0, 0, 0, 80, 80, GLASS, 0.15)
    for x, z, ww, dd, n in [
        (0, -21, 24, 22, "south"),
        (-21, 12, 18, 22, "archive"),
        (21, 14, 24, 22, "hangar"),
        (0, 2, 12, 13, "coil"),
    ]:
        w.deck(n, x, 4, z, ww, dd, GROUND, 1.1)
        c.lathe(
            FRAME,
            x,
            0.7,
            z,
            [
                (0, ww * 0.18),
                (0.3, ww * 0.28),
                (1.1, ww * 0.34),
                (1.5, ww * 0.31),
                (2.15, ww * 0.42),
            ],
            32,
            0.79,
        )
        c.lathe(STRIP, x, 1.52, z, [(0, ww * 0.338), (0.16, ww * 0.34)], 32, 0.8)
    w.deck("spine", 0, 4, -7, 4, 9, HULL)
    w.deck("archive_link", -9.0, 4, 4, 7, 4, HULL)
    w.deck("hangar_link", 8, 4, 5.2, 5, 4, HULL)
    w.deck("rear_catwalk", 0, 4, 16, 24, 4, HULL)
    w.room("prototype_vault", -21, 4, 12, 14, 16, 5.8, 1, "lab")
    w.room("aegis_works", 21, 4, 14, 17, 17, 8.1, 2, "archive")
    w.stairs("recovery_south", 0, 0, -39, 4, 4, 7)
    w.stairs("recovery_east", 33, 0, 30, 3.4, 4, 8, False, -1)
    w.deck("rescue_landing", 32, 4, 21.8, 4.2, 4.2, HULL)
    for x in (-9, 9):
        w.cargo(f"calibration_{x}", x, 4, -22, 3.1, 2, 1.18)
    for z in (3, 4.4):
        ring(c, ALLOY, 0, 9, z, 3.1, 3.1, 0.40, 0.7)
    ring(c, STRIP, 0, 9, 2.65, 2.87, 2.87, 0.10, 0.09)
    for k in range(12):
        a = tau * k / 12
        x = 59 * cos(a)
        z = 57 * sin(a)
        tank(c, x, -5, z, 5.2, 12 + k % 4 * 2)
        c.lathe(HULL, x, 7 + k % 4 * 2, z, [(0, 7), (1, 9), (2, 8), (2.5, 7)], 32)
        if k % 2 == 0:
            ring(c, SIGNAL, x, 18, z, 4, 5, 0.45, 0.9)
    for x in (-9, 9):
        c.beam(ALLOY, (x, 4, -27), (x, 12, -27), 0.21, 0.25)
        c.triangle(SIGNAL, (x, 12, -27), (x, 10, -27), (x + 3.4, 11.3, -27.4))


def nysa(w):
    import nysa_biome
    import nysa_labs
    import nysa_terrain

    c = w.core
    court(w)
    nysa_terrain.build(w)
    nysa_biome.build(w)
    nysa_verges(c)
    w.room("laboratory", 0, 0, 0, 22, 18, 5.15, 1, "lab")
    w.room("observation", 29, 0, -13, 9.4, 13, 4.0, 2, "archive")
    nysa_labs.build(w)
    w.gallery(0, 0, -23)
    w.block("facade_wall", HULL, 0, 4.55, -25.1, 19, 3.10, 0.36, "wallrun")
    for x in (-9, 9):
        c.box(GLASS, x, 5.0, -25.30, 1.1, 0.66, 0.08)
    c.box(PUDDLE, 0, 0.015, 23, 40, 0.03, 8.8)
    w.deck("dry_walk", 0, 0.16, 23, 40, 3.2, HULL, 0.16)
    cover_route(w, [(-25, 15), (-6, 17), (13, 26), (22, 5), (-22, -14)], 0)
    for i, (x, z) in enumerate(
        [
            (-46, -24),
            (-37, -32),
            (-23, 34),
            (18, 30.5),
            (44, 18),
            (54, -56),
            (-58, 27),
            (34, 31),
        ]
    ):
        h = w.rng.uniform(8, 14)
        w.habitat(x, z, h, 5.8)
        w.collider(
            "trunk" + str(i),
            COPPER,
            x,
            h * 0.32,
            z,
            h * 0.16,
            h * 0.64,
            h * 0.16,
            "wall",
        )
    import nysa_skyline
    nysa_skyline.build(w)


def mirror(c, x, y, z, size, angle=1):
    # Twelve distinct optical facets, dark gaps and articulated support.
    c.lathe(
        FRAME,
        x,
        y,
        z,
        [(0, 1.25), (0.28, 1.3), (0.46, 0.68), (2.55, 0.54), (2.88, 0.77)],
        20,
    )
    c.beam(ALLOY, (x, y + 0.74, z), (x, y + 3.8, z + angle * 0.64), 0.24, 0.24)
    for i in range(4):
        for j in range(3):
            u = (i - 2) * size / 4
            v = (j - 1.5) * size * 0.58 / 3

            def p(dx, dy):
                return (
                    x + u + dx,
                    y + 3.9 + (v + dy) * 0.67,
                    z + (v + dy) * 0.72 * angle,
                )

            c.quad(
                GLASS,
                p(0.035, 0.035),
                p(0.035, size * 0.58 / 3 - 0.035),
                p(size / 4 - 0.035, size * 0.58 / 3 - 0.035),
                p(size / 4 - 0.035, 0.035),
            )
            c.quad(
                ALLOY,
                p(size / 4, 0),
                p(size / 4, size * 0.58 / 3),
                p(0, size * 0.58 / 3),
                p(0, 0),
            )
    c.beam(FRAME, (x - size / 2, y + 3.83, z), (x + size / 2, y + 3.83, z), 0.16, 0.18)


def khepra(w):
    c = w.core
    w.deck("coolant_floor", 0, 0, 24, 140, 14, GROUND)
    w.deck("field", 0, 3, -15.5, 140, 65, GROUND, 3)
    w.deck("north_shoulder", 0, 3, 39.5, 140, 17, GROUND, 3)
    for x in (-58, 57):
        w.stairs("trench_access" + str(x), x, 0, 20, 4, 3, 11)
        w.stairs("field_access" + str(x), x + 5, 0, 28, 4, 3, 11, sign=-1)
    w.room("coolant_pumps", 1, 0, 24, 17, 8, 3.35, 2, "pumps")
    w.room("grid_dispatch", -37, 3, -1, 14, 13, 4.3, 1, "desk")
    w.gallery(0, 3, -24, 54)
    for x in (-8, 0, 8):
        for z in (-4, 5):
            mirror(c, x, 3, z, 7, 1 if z < 0 else -1)
            w.collider(
                f"heliostat_{x}_{z}", FRAME, x, 4.35, z, 1.65, 2.7, 1.65, "cover"
            )
    for k in range(12):
        x = -62 + k * 11
        mirror(c, x, 0, 53, 9)
    cover_route(w, [(-50, -16), (-23, 7), (20, -12), (35, 11), (48, -15)], 3)
    for k in range(22):
        a = tau * k / 22
        w.ridge(
            82 * cos(a),
            0,
            65 * sin(a),
            12 + w.rng.random() * 11,
            4 + w.rng.random() * 13,
            STONE,
        )


def boreas(w):
    c = w.core
    court(w)
    w.room("archive", 0, 0, 0, 20, 16, 5, 1, "archive")
    w.room("heat_exchange", 32, 0, 14, 12, 14, 4.2, 2, "pumps")
    w.gallery(0, 0, -20)
    access_wings(w, -42, -19)
    access_wings(w, 42, 19)
    for x in (-13, 13):
        tank(c, x, 0, 6, 1.5, 7, COPPER)
        w.collider("thermal_" + str(x), COPPER, x, 3.5, 6, 2.8, 7, 2.8, "cover")
    cover_route(w, [(-25, -13), (-19, 15), (21, -5), (13, 24)], 0)
    for k in range(30):
        a = tau * k / 30
        w.ridge(
            64 * cos(a),
            -1,
            48 * sin(a),
            11 + w.rng.random() * 11,
            9 + w.rng.random() * 15,
            STONE,
        )
    for k in range(7):
        x = -31 + k * 9
        z = 23 + 2 * sin(k)
        w.ridge(x, 0, z, 2, 1.3, STONE)
        w.collider("ice_fin" + str(k), STONE, x, 0.50, z, 2.5, 1, 1.5, "cover")


def umbra(w):
    c = w.core
    court(w)
    w.room("core_control", 0, 0, 27, 18, 10, 4.6, 1, "desk")
    w.room("relay", -30, 0, -9, 11, 14, 4.8, 2, "archive")
    w.gallery(0, 0, -29, 41)
    for i in range(4):
        x = (-1 if i % 2 else 1) * 8
        z = (-1 if i < 2 else 1) * 8
        w.block(f"core_foot{i}", FRAME, x, 4, z, 2.6, 8, 2.8)
        c.beam(ALLOY, (x, 8, z), (x * 0.43, 15, z * 0.22), 0.72, 0.90)
    for k in range(4):
        r = 8 - k * 0.96
        ring(
            c,
            HULL if k % 2 == 0 else ALLOY,
            0,
            10,
            k * 0.23,
            r,
            r,
            0.66,
            0.83,
            tilt=(k - 1.4) * 0.39,
        )
        ring(
            c,
            STRIP,
            0,
            10,
            k * 0.23 - 0.45,
            r + 0.04,
            r + 0.04,
            0.075,
            0.061,
            tilt=(k - 1.4) * 0.39,
        )
    c.lathe(STRIP, 0, 5, 0, [(0, 0.19), (3, 1.5), (6, 1.1), (9, 0.17)], 12)
    w.block("reactor_plinth", PANEL, 0, 0.57, 0, 5.8, 1.14, 5.8, "cover")
    cover_route(w, [(-18, 10), (14, -8), (29, 18), (-30, 22), (34, -13)], 0)
    access_wings(w, -43, -24)
    access_wings(w, 43, 24)
    # Horizon: dark planet and distant industrial arcs.
    c.lathe(
        PANEL,
        42,
        -14,
        107,
        [
            (0, 0.15),
            (2, 12),
            (8, 22),
            (18, 28),
            (29, 29),
            (41, 26),
            (51, 18),
            (57, 4),
            (57.3, 0.12),
        ],
        80,
    )
    for k in range(3):
        ring(
            c,
            FRAME,
            -28,
            9,
            66 + k * 2,
            29 + k * 3,
            27,
            0.75,
            1.4,
            -0.2,
            3.19,
            tilt=0.18,
        )


SPECS = [
    (
        "helion",
        helion,
        (70, 70),
        (0, 0, -26),
        (194, 192, 178),
        (113, 121, 122),
        (186, 133, 51),
        (112, 221, 227),
        ("HELION STATION", "CUSTOMS OFFICE", "CIVIL TRANSIT", "BONDED CARGO"),
        (0.046, 0.078, 0.14, 0.47, 0.45, 0.38),
    ),
    (
        "kairon",
        kairon,
        (80, 76),
        (0, 4, -30),
        (137, 140, 147),
        (82, 77, 94),
        (186, 133, 64),
        (180, 126, 242),
        ("KAIRON-9", "SURVEY LAB", "ORE CONTROL", "DEEP SECTOR"),
        (0.037, 0.049, 0.084, 0.32, 0.27, 0.34),
    ),
    (
        "orison",
        orison,
        (80, 80),
        (0, 4, -27),
        (222, 209, 182),
        (163, 157, 142),
        (174, 76, 55),
        (125, 230, 192),
        ("ORISON PRIME", "ARC ARCHIVE", "VECTOR YARD", "RESCUE GRID"),
        (0.21, 0.14, 0.26, 0.96, 0.62, 0.45),
    ),
    (
        "nysa",
        nysa,
        (156, 124),
        (-43, 0, 20),
        (159, 164, 145),
        (101, 111, 87),
        (90, 116, 94),
        (247, 183, 91),
        ("NYSA-3", "FIELD LAB", "OBSERVATION", "BIO SAMPLES"),
        (0.093, 0.16, 0.14, 0.58, 0.68, 0.51),
    ),
    (
        "khepra",
        khepra,
        (140, 96),
        (-58, 3, -24),
        (186, 173, 143),
        (176, 133, 92),
        (167, 90, 52),
        (128, 213, 219),
        ("KHEPRA", "CIVIL GRID", "COOLANT PUMPS", "ENERGY TRANSFER"),
        (0.20, 0.32, 0.44, 0.89, 0.68, 0.45),
    ),
    (
        "boreas",
        boreas,
        (104, 72),
        (-42, 0, -19),
        (207, 209, 196),
        (159, 193, 203),
        (107, 127, 139),
        (152, 221, 246),
        ("BOREAS-17", "COLD ARCHIVE", "GEOTHERMAL", "SEALED RECORD"),
        (0.15, 0.24, 0.36, 0.70, 0.80, 0.84),
    ),
    (
        "umbra",
        umbra,
        (108, 88),
        (-43, 0, -24),
        (152, 148, 157),
        (86, 82, 98),
        (174, 165, 142),
        (183, 119, 250),
        ("UMBRA NULL", "CORE CONTROL", "PHASE RELAY", "ASCENSION"),
        (0.012, 0.015, 0.033, 0.14, 0.11, 0.23),
    ),
]


def worlds():
    for slug, author, size, spawn, hull, soil, paint, light, labels, sky in SPECS:
        spec = dict(
            slug=slug,
            size=size,
            spawn=spawn,
            hull=hull,
            soil=soil,
            paint=paint,
            light=light,
            labels=labels,
            sky=sky,
        )
        arena = World(spec)
        author(arena)
        yield arena
