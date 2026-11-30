"""Environment pass over the blockout. Assembly is staged in world metres."""

from math import sin, cos, tau, dist, ceil
from geometry import axis, cross, minus
from surfaces import (
    HULL,
    FRAME,
    STRIP,
    SIGNAL,
    GLASS,
    STONE,
    LEAF,
    ALLOY,
    PANEL,
    WHITE,
    COPPER,
)


def pipe(c, m, start, end, r, sides=12):
    direction = axis(minus(end, start))
    ref = (0, 0, 1) if abs(direction[2]) < 0.85 else (0, 1, 0)
    u = axis(cross(direction, ref))
    v = cross(direction, u)
    rings = []
    for p in (start, end):
        rings.append(
            [
                tuple(
                    p[k]
                    + r * (u[k] * cos(tau * i / sides) + v[k] * sin(tau * i / sides))
                    for k in range(3)
                )
                for i in range(sides)
            ]
        )
    a, b = rings
    for i in range(sides):
        j = (i + 1) % sides
        c.quad(m, a[i], a[j], b[j], b[i])


def guard(c, x0, z0, x1, z1, y):
    length = dist((x0, z0), (x1, z1))
    for top in (0.48, 1.02):
        pipe(c, SIGNAL, (x0, y + top, z0), (x1, y + top, z1), 0.048, 8)
    count = ceil(length / 2.6)
    for i in range(count + 1):
        t = i / count
        x = x0 + (x1 - x0) * t
        z = z0 + (z1 - z0) * t
        c.box(FRAME, x, y + 0.50, z, 0.085, 1.0, 0.085)
        c.box(ALLOY, x, y + 0.04, z, 0.24, 0.075, 0.24)


def canopy(w, key, x, y, z, width, depth, h):
    """Asymmetric bus-shelter section with ribs and inset glass roof panels."""
    c = w.core
    for i in range(4):
        xx = x + (i / 3 - 0.5) * (width - 0.5)
        w.block(
            f"{key}_upright{i}",
            FRAME,
            xx,
            y + h * 0.48,
            z + depth * 0.4,
            0.18,
            h * 0.96,
            0.23,
        )
        c.beam(
            ALLOY,
            (xx, y + h * 0.68, z + depth * 0.4),
            (xx, y + h + 0.14, z - depth * 0.43),
            0.14,
            0.18,
        )
        c.beam(
            FRAME,
            (xx, y + h, z - depth * 0.5),
            (xx, y + h, z + depth * 0.5),
            0.19,
            0.20,
        )
    c.box(GLASS, x, y + h + 0.02, z, width, 0.12, depth)
    c.box(STRIP, x, y + h - 0.03, z - depth * 0.5, width, 0.065, 0.07)
    w.collider(key + "_roof", GLASS, x, y + h + 0.02, z, width, 0.12, depth, "ledge")


def console_bay(w, key, x, y, z, row):
    """Free-standing low civil information kiosk and protected print fascia."""
    c = w.core
    w.block(key, FRAME, x, y + 1.2, z, 1.8, 2.4, 0.72, "cover")
    c.box(HULL, x, y + 1.37, z - 0.38, 1.75, 1.86, 0.10)
    c.box(GLASS, x, y + 1.64, z - 0.45, 1.51, 0.67, 0.08)
    c.plate(x, y + 1.47, z - 0.496, 1.37, row)
    c.box(SIGNAL, x, y + 0.77, z - 0.51, 1.55, 0.11, 0.32)


def envelope(w):
    """External service ribs, segmented roof systems and depth at threshold."""
    c = w.core
    e = w.detail
    for index, (key, x, y, z, width, depth, h) in enumerate(w.rooms):
        for side in (-1, 1):
            xx = x + side * (width / 2 + 0.66)
            for k in range(4):
                zz = z + (k / 3 - 0.5) * (depth - 2)
                c.beam(
                    FRAME,
                    (xx, y + 0.06, zz),
                    (xx + side * 0.46, y + h * 0.68, zz),
                    0.22,
                    0.4,
                )
                c.beam(
                    FRAME,
                    (xx + side * 0.46, y + h * 0.68, zz),
                    (x + side * width * 0.43, y + h + 0.48, zz),
                    0.22,
                    0.41,
                )
                c.box(SIGNAL, xx, y + 0.36, zz, 0.56, 0.63, 0.59)
                w.collider(
                    f"{key}_rib_{side}_{k}",
                    FRAME,
                    xx,
                    y + h * 0.44,
                    zz,
                    0.48,
                    h * 0.88,
                    0.46,
                    "wall",
                )
            for k in range(2):
                off = side * (width / 2 + 0.29)
                pipe(
                    c,
                    COPPER,
                    (x + off, y + h - 0.64 + k * 0.28, z - depth / 2 + 0.7),
                    (x + off, y + h - 0.64 + k * 0.28, z + depth / 2 - 0.7),
                    0.09,
                )
        # Roof louvers, ventilation crown and horizontal service seams.
        for k in range(5):
            zz = z + (k / 4 - 0.5) * (depth - 2.4)
            c.box(FRAME, x, y + h + 0.245, zz, width - 0.8, 0.085, 0.13)
        for j in range(2):
            xx = x - width * 0.25 + j * 1.52
            c.box(PANEL, xx, y + h + 0.31, z, 1.31, 0.2, depth * 0.40)
            for k in range(11):
                e.box(
                    ALLOY,
                    xx,
                    y + h + 0.43,
                    z + (k / 10 - 0.5) * (depth * 0.38),
                    1.17,
                    0.08,
                    0.09,
                )
        # Door hoods and colored portal edges shelter threshold markings.
        for side in (-1, 1):
            zz = z + side * (depth * 0.5 + 0.74)
            if key == "nw_sample_lab":
                # A short rain cap clears the 3.88 m identification header.
                cap_z = z + side * (depth * 0.5 + 0.47)
                c.box(FRAME, x, y + 4.15, cap_z, 5.55, 0.12, 0.60)
            else:
                c.box(FRAME, x, y + 2.97, zz, 5.55, 0.21, 1.85)
                c.box(SIGNAL, x, y + 2.99, zz + side * 0.92, 5.65, 0.24, 0.11)
                c.box(STRIP, x, y + 2.84, zz, 3.1, 0.045, 0.09)
            for k in range(6):
                c.box(
                    WHITE,
                    x - 1.4 + k * 0.55,
                    y + 0.023,
                    zz + side * 0.92,
                    0.26,
                    0.035,
                    0.15,
                )
        for side in (-1, 1):
            xx = x + side * (width * 0.5 - 0.28)
            for k in range(3):
                zz = z + (k - 1) * depth * 0.22
                c.box(PANEL, xx, y + h * 0.55, zz, 0.13, 0.85, 1.85)
                for i in range(5):
                    e.box(
                        ALLOY,
                        xx - side * 0.079,
                        y + h * 0.55 - 0.28 + i * 0.14,
                        zz,
                        0.03,
                        0.044,
                        1.70,
                    )
        if w.slug in ("orison", "umbra", "helion"):
            for k in range(2):
                r = 1.07 + k * 0.13
                xx = x - width * 0.29 + 2.5 * k
                c.lathe(
                    FRAME,
                    xx,
                    y + h + 0.21,
                    z + depth * 0.33,
                    [(0, r), (0.42, r), (0.54, r * 0.87)],
                    24,
                )
                c.lathe(
                    ALLOY,
                    xx,
                    y + h + 0.73,
                    z + depth * 0.33,
                    [(0, r * 0.89), (0.12, r * 0.83)],
                    24,
                )


def dock(w):
    c = w.core
    # Cranes and tanks sit on a continuous dockside foundation behind the playable yard.
    c.box(HULL, 0, -2.85, 42, 86, 5.8, 18)
    c.box(FRAME, 0, -1.0, 33.8, 86, 1.4, 1.7)
    for x in (-28, 10):
        for z in (31.5, 34.4):
            w.block(f"gantry{x}_{z}", FRAME, x, 4.55, z, 1.2, 9.1, 1.3)
            c.beam(SIGNAL, (x, 1.1, z), (x + 1.8, 7.9, z), 0.32, 0.47)
        c.box(SIGNAL, x, 9.15, 33, 6.2, 0.75, 5.1)
    for x in (-26, 22):
        c.box(HULL, x, 3.1, 43, 12, 6.2, 9)
        for k in range(7):
            c.box(FRAME, x - 5 + k * 1.7, 3.4, 38.46, 0.20, 5.9, 0.24)
        c.box(GLASS, x, 4.8, 38.35, 11, 1.04, 0.12)
    for x in (-25, 24):
        for k in range(4):
            xx = x + (k % 2) * 3.3
            yy = (k // 2) * 2.55
            c.box(SIGNAL, xx, yy + 1.25, 48, 3.2, 2.5, 6.4)
            for j in range(9):
                c.box(FRAME, xx + 1.61, yy + 1.25, 45.3 + j * 0.65, 0.05, 2.3, 0.09)
    canopy(w, "transfer_canopy", 16, 0, -9, 13, 5.4, 4.3)
    for x in (12.5, 18.2):
        w.block(f"waiting_bench{x}", PANEL, x, 0.48, -7.9, 3.9, 0.20, 0.86, "cover")
        for j in (-1, 1):
            c.box(ALLOY, x + j * 1.23, 0.21, -7.9, 0.39, 0.42, 0.74)
        c.box(HULL, x, 0.90, -7.52, 3.9, 0.72, 0.16)
    console_bay(w, "manifest", 8.5, 0, -9.3, 1)
    # Loading echelons stagger the freight and leave the central sprint lane open.
    for i, (x, z) in enumerate(((-26, -8), (-23, -12), (25, 2), (24, 29), (-24, 20))):
        w.cargo(f"freight_{i}", x, 0, z, 4.7, 2.4, 2.25)
    c.plate(-11, 6.5, 32.22, 13.5, 0)


def mine(w):
    c = w.core
    for z in (1.18, 4.83):
        guard(c, -10.7, z, 10.7, z, 4)
    for x in (-10.8, 10.8):
        for z in (-6.8, 8):
            guard(c, x, z, x, z + 5, 4)
    for i in range(10):
        xx = -9 + i * 2.0
        c.box(FRAME, xx, 3.69, 3, 0.24, 0.35, 4.25)
    # Excavation benches expose stacked rock strata behind the mine equipment.
    for side in (-1, 1):
        for i in range(3):
            yy = 1.5 + i * 3.6
            xx = side * (41 + i * 2.8)
            c.box(STONE, xx, yy - 1.3, 1, 5, 2.6, 76)
            for n in range(11):
                w.ridge(xx, yy, -33 + n * 6.4, 3.8, 1.2 + (n % 3) * 0.5)
    for i, (x, z) in enumerate([(-33, -21), (31, -19), (-28, 22), (30, 26)]):
        w.cargo("ore_hopper" + str(i), x, 4, z, 4.4, 2.6, 1.85)
        for k in range(6):
            w.ridge(
                x + w.rng.uniform(-1.4, 1.4),
                5.79,
                z + w.rng.uniform(-0.62, 0.62),
                0.71,
                0.58,
            )
    # Tiered survey floodlight pole and a shelter identify the deep-sector gate.
    canopy(w, "shift_shelter", -8, 4, 26, 11, 4, 4.2)
    console_bay(w, "workforce_terminal", -11.5, 4, 26, 3)
    for z in (11, 15):
        pipe(c, COPPER, (30, 8, z), (42, 8, z), 0.34)


def skyworks(w):
    c = w.core
    for x, z, ww, dd in ((0, -21, 24, 22), (-21, 12, 18, 22), (21, 14, 24, 22)):
        for side in (-1, 1):
            for h in (0.44, 1.25):
                c.box(FRAME, x, 4 - h, z + side * dd / 2, ww + 0.5, 0.23, 0.34)
            for i in range(6):
                xx = x + (i / 5 - 0.5) * (ww - 1)
                c.beam(
                    ALLOY,
                    (xx, 3.7, z + side * dd / 2),
                    (xx + side * 1.6, 1.5, z + side * dd * 0.29),
                    0.28,
                    0.26,
                )
    for z in (-9, -5):
        c.box(SIGNAL, 0, 4.01, z, 3.86, 0.025, 0.13)
    for i in (-1, 1):
        guard(c, i * 1.89, -10, i * 1.89, -3.8, 4)
        canopy(w, "wind_shelter" + str(i), i * 8.9, 4, -17, 4, 5, 4.1)
    # Calibrated induction coils with external vanes under each apron.
    for x in (-8.2, 8.2):
        for h, r in ((0, 1.55), (0.36, 1.38), (0.72, 1.26)):
            c.lathe(ALLOY, x, 4 + h, -25, [(0, r), (0.16, r), (0.23, r * 0.92)], 32)
        c.lathe(STRIP, x, 5.01, -25, [(0, 0.94), (0.06, 0.94)], 32)
        w.collider(f"arc_anchor_{x}", ALLOY, x, 4.5, -25, 2.5, 1, 2.5, "cover")


def greenhouse(w):
    c = w.core
    for i in range(8):
        x = -14 + i * 4
        c.box(HULL, x, 0.11, 18.4, 0.4, 0.22, 3)
    for x, z in [(-31, -15), (24, -27), (33, 18), (-25, 28)]:
        w.ridge(x, 0, z, 2.7, 1.1)
        w.collider(f"rootbed{x}", STONE, x, 0.42, z, 3.7, 0.84, 2.2, "cover")
        for k in range(4):
            w.habitat(
                x + w.rng.uniform(-1.3, 1.3), z + w.rng.uniform(-0.8, 0.8), 2.1, 1.8
            )
    console_bay(w, "survey_reader", -23, 0, 12, 3)
    for i in range(7):
        xx = -36 + i * 10
        # These distant silhouettes follow the expanded northern boundary.
        # The former 39.7 m line now crosses the sample laboratory interior.
        w.ridge(xx, -0.35, w.s["size"][1] / 2 - 2.3, 4.2, 2.6)
    for x in (-8, 8):
        for k in range(4):
            w.habitat(x + 0.83 * k, 9.5, 1.46 + 0.25 * k, 1.1)


def solar(w):
    c = w.core
    # Multiple rows outside the play edge establish the field's energy output.
    from layouts import mirror

    for k in range(13):
        for z in (-55, -65):
            mirror(c, -72 + k * 12, 1 + (k % 3) * 0.45, z, 10.4, 1)
    for y in (0.68, 1.32):
        pipe(c, COPPER, (-47, y, 28.75), (47, y, 28.75), 0.19)
    for x in (-34, 32):
        for j in range(3):
            xx = x + j * 2.3
            w.block("power_bus" + str(xx), FRAME, xx, 4.1, 8, 1.31, 2.2, 1.52, "cover")
            for k in range(6):
                c.lathe(
                    WHITE,
                    xx,
                    5.2 + k * 0.24,
                    8,
                    [(0, 0.18), (0.08, 0.37), (0.13, 0.37), (0.16, 0.19)],
                    20,
                )
    canopy(w, "maintenance_berth", 40, 3, -14, 11, 5.6, 4.8)
    console_bay(w, "colony_feeder", 37, 3, -14, 1)
    for x, z in ((-56, 7), (53, 37), (25, -37), (-24, -38)):
        w.ridge(x, 2.7, z, 4.8, 2.4)
        w.collider(f"fused_outcrop{x}", STONE, x, 3.92, z, 6.3, 1.84, 3.7, "cover")
    for side in (-1, 1):
        guard(c, side * 5, -25.84, side * 25, -25.84, 6)


def glacial(w):
    c = w.core
    for x in (-29, 28):
        canopy(w, "ice_shelter" + str(x), x, 0, -9, 7.6, 4.7, 3.8)
    for k in range(9):
        x = -38 + k * 9
        z = 31 + sin(k) * 2
        w.ridge(x, 0, z, 5.7, 3 + (k % 3) * 1.3)
        w.collider(f"moraine{k}", STONE, x, 1.1, z, 7, 2.2, 4.8, "cover")
    for i in (-1, 1):
        for k in range(3):
            z = 8.6 + k * 0.39
            pipe(c, COPPER, (i * 12.8, 4.3, z), (i * 23, 4.3, z), 0.14)
        c.box(FRAME, i * 23, 2.25, 9, 1.2, 4.5, 2)
        w.collider("heat_spur" + str(i), FRAME, i * 23, 2.25, 9, 1.2, 4.5, 2, "wall")
    for i in range(5):
        x = 6.5 + i * 0.7
        c.lathe(GLASS, x, 3.13, -21.7, [(0, 0.025), (1.04, 0.15)], 7, 1, 0.02)
    console_bay(w, "archive_policy", -11.9, 0, -11, 3)


def orbital(w):
    c = w.core
    from layouts import ring

    for side in (-1, 1):
        for k in range(4):
            z = -21 + k * 14
            x = side * 48.5
            w.block(f"hull_buttress{side}_{k}", FRAME, x, 4.3, z, 1.9, 8.6, 2.2)
            c.beam(HULL, (x, 8.4, z), (x - side * 4.3, 12.6, z), 1.1, 1.5)
            c.beam(
                ALLOY, (x - side * 4.3, 12.6, z), (x - side * 9, 13.5, z), 0.46, 0.79
            )
        c.box(FRAME, side * 43, 12.9, 0, 0.84, 0.91, 48)
        c.box(STRIP, side * 43, 12.4, 0, 0.18, 0.10, 45)
    for z in (-12, 12):
        for x in (-10, 10):
            c.beam(HULL, (x, 0, z), (x * 0.77, 5.0, z * 0.85), 1.1, 1.53)
            w.collider(f"arm{x}_{z}", HULL, x, 1.45, z, 1.4, 2.9, 1.55, "wall")
        c.box(SIGNAL, 0, 0.018, z, 17, 0.035, 0.16)
    for k in range(3):
        y = 18 + k * 1.5
        ring(c, FRAME, 0, y, 0, 10 + k * 0.9, 2.4, 0.44, 0.69, tilt=1.3)
    console_bay(w, "oracle_access", 18, 0, 10, 3)
    for x in (-19, 20):
        for z in (-15, 18):
            c.lathe(
                HULL, x, 0, z, [(0, 2.1), (0.37, 1.92), (1.0, 1.19), (1.58, 0.95)], 24
            )
            w.collider(f"field_pylon{x}_{z}", HULL, x, 0.72, z, 2.5, 1.44, 2.5, "cover")
            c.lathe(STRIP, x, 1.51, z, [(0, 1), (0.21, 0.99)], 24)


def dress(w):
    envelope(w)
    {
        "helion": dock,
        "kairon": mine,
        "orison": skyworks,
        "nysa": greenhouse,
        "khepra": solar,
        "boreas": glacial,
        "umbra": orbital,
    }[w.slug](w)
    rooflines(w)


def rooflines(w):
    c = w.core
    for index, (key, x, y, z, width, depth, h) in enumerate(w.rooms):
        top = y + h + 0.23
        if w.slug == "helion" and index == 0:
            # The freight terminal roof remains a playable route.
            continue
        if w.slug in ("orison", "kairon", "boreas"):
            # Ribbed barrel vault, insulated snow shell or smaller corrugated shed.
            span = width * 0.42
            rise = {"orison": 3.8, "kairon": 1.6, "boreas": 2.35}[w.slug]
            length = depth * 0.35

            def arch(i, zz):
                t = i / 14 * 3.14159265
                return (x + span * cos(t), top + rise * sin(t), zz)

            for k in range(14):
                a, b = arch(k, z - length), arch(k + 1, z - length)
                p, q = arch(k, z + length), arch(k + 1, z + length)
                c.quad(HULL if k % 6 else ALLOY, b, q, p, a)
                for j in range(5):
                    zz = z - length + length * j * 0.5
                    c.beam(FRAME, arch(k, zz), arch(k + 1, zz), 0.13, 0.15)
                for zz in (z - length, z + length):
                    if k not in (0, 13):
                        u, v = arch(k, zz), arch(k + 1, zz)
                        c.quad(GLASS, u, v, (v[0], top, zz), (u[0], top, zz))
            # Use stepped convex roof collision so an operator can traverse the crown.
            for k in range(14):
                left = arch(k, z)
                right = arch(k + 1, z)
                height = (left[1] + right[1]) * 0.5 - top
                w.collider(
                    f"{key}_vault{k}",
                    HULL,
                    (left[0] + right[0]) * 0.5,
                    top + height * 0.5,
                    z,
                    abs(right[0] - left[0]),
                    height,
                    2 * length,
                    "ledge",
                )
        elif w.slug == "nysa":
            # The former laboratory skylight occupied the space now used by the
            # playable upper floor. Other buildings keep their own roof glazing.
            if key == "laboratory" and any(room[0] == "upper_lab" for room in w.rooms):
                continue
            for i in range(5):
                xx = x - width * 0.32 + i * width * 0.16
                c.beam(
                    HULL,
                    (xx, top, z - depth * 0.31),
                    (xx, top + 2.0, z + depth * 0.25),
                    0.14,
                    0.23,
                )
                c.beam(
                    ALLOY,
                    (xx, top + 2.0, z + depth * 0.25),
                    (xx, top, z + depth * 0.32),
                    0.15,
                    0.18,
                )
                if i < 4:
                    c.quad(
                        GLASS,
                        (xx, top, z - depth * 0.31),
                        (xx, top + 2, z + depth * 0.25),
                        (xx + width * 0.16, top + 2, z + depth * 0.25),
                        (xx + width * 0.16, top, z - depth * 0.31),
                    )
            for i in range(6):
                zz = z - depth * 0.24 + i * depth * 0.096
                c.box(LEAF, x - width * 0.41, top + 0.16, zz, 1.62, 0.27, 0.38)
            w.collider(
                key + "_skylight",
                GLASS,
                x,
                top + 0.61,
                z,
                width * 0.64,
                1.22,
                depth * 0.5,
                "ledge",
            )
        else:
            # Stacked mechanical penthouse, louvers and readable roof silhouette.
            w.block(
                key + "_plant",
                HULL,
                x - width * 0.19,
                top + 0.84,
                z + depth * 0.15,
                width * 0.39,
                1.68,
                depth * 0.43,
                "cover",
            )
            c.box(
                SIGNAL,
                x - width * 0.19,
                top + 1.68,
                z + depth * 0.15,
                width * 0.43,
                0.22,
                depth * 0.48,
            )
            for k in range(6):
                c.box(
                    FRAME,
                    x - width * 0.19,
                    top + 0.28 + k * 0.19,
                    z - depth * 0.067,
                    width * 0.33,
                    0.074,
                    0.16,
                )
